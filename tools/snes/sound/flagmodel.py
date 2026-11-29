#!/usr/bin/env python3
"""flagmodel.py -- what decides the C and V SoundCommand returns, as a model the SA-1 can run, and its check.

    python3 tools/snes/sound/flagmodel.py tables         build/snes/sound/soundcall.bin (the SA-1's tables)
    python3 tools/snes/sound/flagmodel.py check [N]      N random schedules against the decomp's own driver

SOUND.md, "C and V after SoundCommand", is the derivation. In short: C and V come from the path
SoundDriverCommand takes (driver_command_exit_shim), and the path is decided by a few bytes of the
driver's state: SoundCommandIn, zSoundChannelsOn's bits 0, 6 and 7, the effect channels' commands and
priorities, the fade, the pause, and for a voice, SoundStartVoice's priority, flags and whether ADPCM
plays. Those change at commands (known where the command is made), at the frame tick's pause and fade
(known), and when a channel's sequence ends, which happens a fixed number of ticks after it starts:
measured from the decomp's C for every effect, after every other one, and the same each time. So the
model below gives the same C and V without the SPC700.

The tables (from the disc and the driver's C, via ref/psgref):
  +0    85: each effect's priority (SoundEffectTable)
  +85   85 x 2 words: ticks to the end of each effect's channels 6 and 7 ($FFFF never; 0 unused)
  +425  word: ticks music $60's channel 0 plays (its piece is the only one $60's hold reads)
  +427  136: the first voice set's priorities ($62-$E9); +563 34: the second's ($72-$93)
  +597  256: the context of a mailbox $10 value (as voices.bin's), $FF none
  +853  contexts: count, then each 136 words: the frames each command's clip plays (0 none)
"""
import os
import random
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
OUT = os.path.join(TOP, "build", "snes", "sound")
TRACK02 = os.path.join(TOP, "build", "rondo", "disc", "track02.bin")
PSGREF = os.path.join(OUT, "psgref")
NEVER = 0xFFFF


def driver_block():
    d = open(TRACK02, "rb").read()
    return lambda a: d[0x4D * 2048 + a - 0x8000]


def psgref(script, voices=None, context=0):
    path = os.path.join(OUT, "flagmodel.txt")
    open(path, "w").write(script)
    env = dict(os.environ, PSGREF_FLAGS="1")
    if voices:
        env.update(PSGREF_VOICES=voices, PSGREF_CONTEXT=str(context))
    out = subprocess.run([PSGREF, TRACK02, path], capture_output=True, text=True, env=env, check=True).stdout
    return out.splitlines()


def durations():
    """Ticks from each effect's start to each of its channels' end; music $60's channel 0's."""
    def ends(cmd, bits):
        lines = [l.split() for l in psgref("cmd %02X\nrun 4000\n" % cmd) if l.startswith("S ")]
        res = []
        for bit in bits:
            k = next((i for i, l in enumerate(lines) if not int(l[2], 16) & bit), None)
            res.append(NEVER if k is None else k + 1)
        return res
    eff = {}
    for c in range(1, 0x55):
        eff[c] = ends(c, (0x40, 0x80)) if c >= 0x3D else [0] + ends(c, (0x80,))
    return eff, ends(0x60, (0x01,))[0]


class Model:
    """The driver's state that decides SoundCommand's C and V, and its changes."""

    def __init__(self, tables):
        self.t = tables
        self.cmd_in = 0
        self.on = 0
        self.cmd = {6: 0, 7: 0}
        self.pri = {6: 0, 7: 0}
        self.left = {0: 0, 6: 0, 7: 0}
        self.fading = 0
        self.fade_step = 0
        self.paused = 0
        self.vpri = 0
        self.vflags = 0
        self.vleft = 0
        self.ctx = None
        self.stage = 0

    def effect(self, c):
        pri = self.t["epri"][c]
        if c >= 0x3D:
            ch = 6 if self.pri[6] >= self.pri[7] else 7
        else:
            ch = 7
            if self.cmd[7] and c != self.cmd[7]:
                if c == self.cmd[6] or self.pri[6] < self.pri[7]:
                    ch = 6
        if pri < self.pri[ch]:
            return 0, 0
        before = self.on
        d6, d7 = self.t["edur"][c]
        if c >= 0x3D:
            self.pri[6] = self.pri[7] = pri
            self.on |= 0xC0
            self.cmd[6] = self.cmd[7] = c
            self.left[6], self.left[7] = d6, d7
        else:
            self.pri[ch] = pri
            self.on |= 0x40 if ch == 6 else 0x80
            self.cmd[ch] = c
            self.left[ch] = d7
        return 1, (before >> 6) & 1

    def voice(self, c):
        if not self.vleft and not self.vflags & 1:
            self.vpri = 0
        second = c >= 0x72 and c <= 0x93 and (self.stage & 0x7F) >= 0x0C
        self.vflags = (self.vflags | 0x80) if second else (self.vflags & 0x7F)
        pri = self.t["v2pri"][c - 0x72] if second else self.t["v1pri"][c - 0x62]
        if pri < self.vpri:
            if self.vflags == 0:
                return 0, 0
            pri = self.vpri
        self.vpri = pri
        self.vleft = self.t["frames"][self.ctx][c - 0x62] if self.ctx is not None and c <= 0xE9 else 0
        self.vflags = 0
        return 1, 0

    def command(self, c):
        """SoundDriverCommand: the state on, and (C, V)."""
        if c == 0xFF:
            self.cmd = {6: 0, 7: 0}
            self.pri = {6: 0, 7: 0}
            self.fading = 0
            self.on = 0
            return 1, 0
        if c == 0xFE:
            if not self.fading:
                self.fading, self.fade_step = 1, 0x10
            return 1, 0
        if c in (0xFD, 0xFC):
            return 1, 0
        if c != 0x61 and self.cmd_in == 0x60 and self.on & 1:
            return 1, 0
        self.cmd_in = c
        if c >= 0x62:
            return self.voice(c)
        if c >= 0x55:
            self.on |= 0x3F
            self.fading = 0
            self.left[0] = self.t["m60"] if c == 0x60 else NEVER
            return 1, 0
        return self.effect(c)

    def end(self, ch):
        self.left[ch] -= 1
        if self.left[ch] == 0:
            self.on &= ~(1 << ch)
            if ch >= 6:
                self.cmd[ch] = 0
                self.pri[ch] = 0

    def tick(self, paused):
        """SoundDriverTick (and the ADPCM unit's frame)."""
        if paused != self.paused:
            self.paused = paused
            if paused:
                self.vleft = 0
                self.command(0x53)
            else:
                for ch in (6, 7):
                    self.cmd[ch] = 0
                    self.on &= ~(1 << ch)
                    self.pri[ch] = 0
        if self.paused:
            self.vleft = 0
            chans = (6, 7)
        else:
            if self.fading:
                self.fade_step -= 1
                if not self.fade_step:
                    self.fade_step = 0x10
                    self.fading += 1
                    if self.fading == 0x14:
                        self.fading = 0
                        self.on &= ~0x3F
            chans = (0, 6, 7)
        for ch in chans:
            if self.on & (1 << ch) and self.left[ch] != NEVER:
                self.end(ch)
        if self.vleft:
            self.vleft -= 1


def load_tables():
    drv = driver_block()
    eff, m60 = durations()
    vox = open(os.path.join(OUT, "voices.bin"), "rb").read()
    ncx = vox[10] | vox[11] << 8
    dir_at = vox[5] | vox[6] << 8 | vox[7] << 16
    frames = []
    for k in range(ncx):
        row = []
        for i in range(136):
            e = 272 + 408 * k + 3 * i
            clip = vox[e] | vox[e + 1] << 8
            row.append(0 if clip == 0xFFFF else
                       vox[dir_at + 11 * clip + 9] | vox[dir_at + 11 * clip + 10] << 8)
        frames.append(row)
    return {
        "epri": [drv(0xB7FB + 3 * c) for c in range(0x55)],
        "edur": {c: eff[c] for c in eff},
        "m60": m60,
        "v1pri": [drv(0xB914 + 6 * i) for i in range(136)],
        "v2pri": [drv(0xBC44 + 6 * i) for i in range(34)],
        "frames": frames,
        "ctx_of": list(vox[16:272]),
    }


def write_tables(t):
    out = bytes(t["epri"])
    for c in range(0x55):
        d6, d7 = t["edur"].get(c, (0, 0))
        out += struct.pack("<HH", d6, d7)
    out += struct.pack("<H", t["m60"]) + bytes(t["v1pri"]) + bytes(t["v2pri"])
    assert len(out) == 597
    out += bytes(t["ctx_of"])
    out += struct.pack("<H", len(t["frames"]))
    for row in t["frames"]:
        out += struct.pack("<136H", *row)
    path = os.path.join(OUT, "soundcall.bin")
    open(path, "wb").write(out)
    print("%s: %d bytes" % (path, len(out)))


def check(n):
    """Random schedules: every command's C and V from the model against the decomp's exit flags."""
    t = load_tables()
    vox = os.path.join(OUT, "voices.bin")
    ctx = t["ctx_of"][0x0A]                     # stage 1's image, Richter, first set
    rng = random.Random(1)
    cmds = list(range(1, 0x55)) + list(range(0x55, 0x62)) + [0xFF, 0xFE, 0xFD, 0xFC] + \
        [c for c in range(0x62, 0xEA) if t["frames"][ctx][c - 0x62]]
    total = bad = 0
    for s in range(n):
        m = Model(t)
        m.ctx = ctx
        script, expect = [], []
        paused = 0
        for step in range(400):
            r = rng.random()
            if r < 0.25:
                c = rng.choice(cmds)
                script.append("cmd %02X" % c)
                expect.append(("X", c) + m.command(c))
            elif r < 0.27:
                paused ^= 1
                script.append("pause %d" % paused)
            else:
                k = rng.randint(1, 40)
                script.append("run %d" % k)
                for _ in range(k):
                    m.tick(paused)
        got = [l.split() for l in psgref("\n".join(script) + "\n", vox, ctx) if l.startswith("X ")]
        for (x, c, cc, vv), g in zip(expect, got):
            total += 1
            if int(g[1], 16) != c or int(g[2]) != cc or int(g[3]) != vv:
                if bad < 10:
                    print("schedule %d: command $%02X: the model says C %d V %d, the decomp %s %s"
                          % (s, c, cc, vv, g[2], g[3]))
                bad += 1
    print("%d commands in %d random schedules: %d differ" % (total, n, bad))
    return bad


if __name__ == "__main__":
    if sys.argv[1] == "tables":
        write_tables(load_tables())
    else:
        sys.exit(1 if check(int(sys.argv[2]) if len(sys.argv) > 2 else 20) else 0)
