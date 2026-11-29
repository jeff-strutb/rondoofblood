#!/usr/bin/env python3
"""check.py -- the native SPC700 driver, tick by tick, against the decompilation's own driver.

    python3 tools/snes/sound/check.py RUNDIR [--log | --sched FILE] [TICKS]

RUNDIR is soundbox's output (state.txt, dsp.txt, wram.bin). The commands and ticks the driver was sent are
the test cart's schedule (test/main.s, SCHEDULE; with --sched, another, as cover.py's cover.inc), or with --log
the mailbox's entries as the S-CPU took them
(a --diag build of the native cart: sndscpu.s SND_LOG, WRAM $7F:2000). They are run through psgref, the
game's C driver on the host, in the same order: each of the driver's ticks is one SoundFrameTick.

1. The driver's state after each tick: every channel field (driver.asm's 93 arrays of 8) and its globals
   and direct page state, against the original's RAM ($22D0-$25FF, $2050-$205D, $2071) by name (ram.h).
   Sequence addresses are compared through the relocation (spc.json "moved"): the native address must be
   the moved place of the original's.
2. The S-DSP after each tick: SRCN, pitch, GAIN and VOL of voices 0-5, and the key-ons (waveform loads),
   against the conversion applied to the original's own state (its chip writes, and the note and fine part
   behind each period: psgref PSGREF_NOTES).
3. The pitch the S-DSP plays against the original's period, in cents, over the voices that sound.
"""
import json
import math
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
OUT = os.environ.get("SND_OUT") or os.path.join(TOP, "build", "snes", "sound")
sys.path.insert(0, HERE)
import sounddata as sd  # noqa: E402

POINTERS = ("Sequence", "LoopAStart", "LoopBStart", "RepeatMark", "RepeatReturn", "Return")
GLOBALS = {"CommandIn": "SoundCommandIn", "Fading": "SoundFading", "FadeStep": "SoundFadeStep",
           "InCommand": "SoundInCommand", "Paused": "SoundPaused", "FullTempo": "SoundFullTempo",
           "zChannelsOn": "zSoundChannelsOn", "zAltBalance": "zSoundAltBalance", "zChannel": "zSoundChannel"}
DP_ORIG, RAM_ORIG = 0x2050, 0x22D0


def schedule(path=None):
    src = open(path or os.path.join(HERE, "test", "main.s")).read()
    body = src[src.index("SCHEDULE:"):]
    items = re.findall(r"\.word (\$?[0-9A-Fa-f]+)\s*\n\s*\.byte (MB_\w+), \$?([0-9A-Fa-f]+)", body)
    out = {}
    for frame, kind, value in items:
        f = int(frame[1:], 16) if frame.startswith("$") else int(frame)
        if kind == "MB_SOUND":
            out.setdefault(f, []).append("cmd %02X" % int(value, 16))
        elif kind == "MB_TEST_PAUSE":
            out.setdefault(f, []).append("pause %d" % int(value))
    return out


def script_from_schedule(ticks, path=None):
    sched = schedule(path)
    script = []
    for f in range(ticks):
        script.extend(sched.get(f, []))
        script.append("run 1")
    return script


def script_from_log(run):
    """The mailbox's entries as taken (sound.s LogEntry): a byte count at $7F:2000, then kind and value."""
    w = open(os.path.join(run, "wram.bin"), "rb").read()
    n = w[0x12000] | w[0x12001] << 8
    script = []
    for i in range(0, n, 2):
        kind, value = w[0x12002 + i], w[0x12003 + i]
        if kind == 0x00:
            script.append("cmd %02X" % value)
        elif kind == 0x01:
            script.append("pause %d" % (value & 1))
            script.append("run 1")
    return script


def symbols():
    sym = {}
    for line in open(os.path.join(OUT, "driver.sym")):
        m = re.match(r"00:([0-9A-F]{4}) (\w+)$", line.strip())
        if m:
            sym[m.group(2)] = int(m.group(1), 16)
    return sym


def ram_names():
    names = {}
    for line in open(os.path.join(TOP, "src", "rondo", "include", "ram.h")):
        m = re.match(r"#define (\w+) 0x([0-9A-Fa-f]+)", line)
        if m:
            names[m.group(1)] = int(m.group(2), 16)
    return names


def fields():
    src = open(os.path.join(HERE, "spc", "driver.asm")).read()
    return re.findall(r"^%field\((\w+)\)", src, re.M)


def original_name(f, names):
    for n in ("Sound" + f, "SoundChannel" + f):
        if n in names:
            return n
    return None


class Moved:
    def __init__(self, moved):
        self.runs = moved

    def back(self, a):
        """The original's address of a native one; None if it is not in what was moved."""
        if a == 0:
            return 0
        for orig, snes, n in self.runs:         # inside a run first, then one past a run's end
            if snes <= a < snes + n:
                return orig + a - snes
        for orig, snes, n in self.runs:
            if a == snes + n:
                return orig + n
        return None


def run_psgref(run, script):
    path = os.path.join(run, "psgref.txt")
    open(path, "w").write("\n".join(script) + "\n")
    env = dict(os.environ, PSGREF_RAM="1", PSGREF_NOTES="1")
    out = subprocess.run([os.path.join(OUT, "psgref"), os.path.join(TOP, "build", "rondo", "disc", "track02.bin"),
                          path], capture_output=True, text=True, check=True, env=env, timeout=600).stdout
    open(os.path.join(run, "psgref.out"), "w").write(out)
    rams, traces = [], []
    for line in out.splitlines():
        if line.startswith("M "):
            _, _, dp, alt, ram = line.split()
            rams.append((bytes.fromhex(dp), int(alt, 16), bytes.fromhex(ram)))
        elif line.startswith("F "):
            traces.append(line)
    return rams, traces


def check_state(got, rams, sym, info):
    names = ram_names()
    moved = Moved(info["moved"])
    plan = []           # (label, native address, the original's address, a pointer's high byte's native address)
    missing = []
    for f in fields():
        on = original_name(f, names)
        if on is None:
            missing.append(f)
            continue
        for c in range(8):
            plan.append(("%s+%d" % (f, c), sym[f] + c, names[on] + c))
    for f, on in GLOBALS.items():
        plan.append((f, sym[f], names[on]))
    if missing:
        print("state: no name in ram.h for %s" % ", ".join(missing))

    def native(line, a):
        return line[0][a] if a < 0x30 else line[1][a - 0x200]

    def orig(r, a):
        dp, alt, ram = r
        if a == 0x2071:
            return alt
        if DP_ORIG <= a < DP_ORIG + len(dp):
            return dp[a - DP_ORIG]
        return ram[a - RAM_ORIG]

    pointer_lo = {}
    for p in POINTERS:
        for c in range(8):
            pointer_lo[sym[p + "Lo"] + c] = (sym[p + "Hi"] + c, names[original_name(p + "Lo", names)] + c,
                                             names[original_name(p + "Hi", names)] + c)
    pointer_hi = {v[0] for v in pointer_lo.values()}
    bad = checked = 0
    first = []
    for k in range(min(len(got), len(rams))):
        line, r = got[k], rams[k]
        for label, na, oa in plan:
            if na in pointer_hi:
                continue
            if na in pointer_lo:
                nh, olo, ohi = pointer_lo[na]
                nv = native(line, na) | native(line, nh) << 8
                ov = orig(r, olo) | orig(r, ohi) << 8
                ok = moved.back(nv) == ov
                shown = "$%04X (the original's $%s), the original $%04X" % (
                    nv, "%04X" % moved.back(nv) if moved.back(nv) is not None else "----", ov)
            else:
                nv, ov = native(line, na), orig(r, oa)
                ok = nv == ov
                shown = "$%02X, the original $%02X" % (nv, ov)
            checked += 1
            if not ok:
                bad += 1
                if len(first) < 12:
                    first.append("tick %d %s: %s" % (k, label, shown))
    for line in first:
        print("  " + line)
    print("state: %d ticks, %d values compared (%d fields of 8 channels, %d globals), %d differ" % (
        min(len(got), len(rams)), checked, len(fields()) - len(missing), len(GLOBALS), bad))
    return bad


def parse_trace(line):
    parts = line.split("|")
    main = int(parts[0].split()[3], 16)
    voices = []
    for v in range(6):
        f = parts[1 + v].split()
        resets = 0
        for x in f[7:]:
            if x.startswith("R"):
                resets = int(x[1:])
        voices.append(dict(ctl=int(f[0], 16), bal=int(f[1], 16), per=int(f[2], 16), noise=int(f[3], 16),
                           wave=int(f[4]), note=int(f[5][1:]), fine=int(f[6][1:]), resets=resets))
    return main, voices


def check_dsp(run, got, traces, sym, info):
    regs = [0] * 128
    by_tick = {}
    for line in open(os.path.join(run, "dsp.txt")):
        t, r, v = line.split()
        regs[int(r, 16)] = int(v, 16)
        by_tick[int(t)] = list(regs)
    wavesrc = {int(w): s for w, s in info["wavesrc"].items()}
    spitch, sstep, sform = info["spitch"], info["sstep"], info["sform"]
    loads = sym["Loads"] - 0x200
    blk = sd.Block(sd.disc())
    regs = [0] * 128
    bad = checked = 0
    cents = []
    first = []
    for k in range(min(len(traces), len(got))):
        if k in by_tick:
            regs = by_tick[k]
        main, voices = parse_trace(traces[k])
        for v, c in enumerate(voices):
            base = v << 4
            vol = c["ctl"] & 31
            on = bool(c["ctl"] & 0x80) and vol > 0
            exp = {}
            if not on:
                exp[7] = 0
            else:
                exp[7] = sd.gain(vol)
                for reg, nib in ((0, c["bal"] >> 4), (1, c["bal"] & 15)):
                    att = 31 - sd.SCALE_TAB[nib]
                    exp[reg] = 0 if main == 0 or vol <= att else round(sd.VOL_FULL * 2 ** (-att / 4))
            pitch = None
            if v >= 4 and c["noise"] & 0x80:
                p = sd.noise_pitch(c["noise"] & 31)
                exp.update({4: sd.NOISESRC, 2: p & 255, 3: p >> 8})
            elif c["wave"] < 0:
                exp[4] = sd.SILENTSRC
            elif c["note"] >= 0:
                n = c["note"] & 127
                if sform[n] == 0xFF:
                    exp[4] = sd.SILENTSRC
                else:
                    pitch = spitch[n] + (c["fine"] * sstep[n] >> 8)
                    exp.update({4: wavesrc[c["wave"]] + sform[n], 2: pitch & 255, 3: pitch >> 8})
            for reg, val in exp.items():
                checked += 1
                if regs[base + reg] != val:
                    bad += 1
                    if len(first) < 12:
                        first.append("tick %d voice %d reg %X: $%02X, the conversion says $%02X (%s)" % (
                            k, v, reg, regs[base + reg], val, c))
            checked += 1
            nl = got[k][1][loads + v]
            if nl != c["resets"]:
                bad += 1
                if len(first) < 12:
                    first.append("tick %d voice %d: %d waveform loads, the original %d" % (k, v, nl, c["resets"]))
            if on and pitch is not None and c["per"] >= 7:
                hz = pitch / (4096 * sd.FORMS[sform[c["note"] & 127]]) * sd.DSP_RATE
                n = c["note"] & 127
                lo, hi = blk[sd.SoundPeriods + 2 * n], blk[sd.SoundPeriods + 2 * n + 1]
                exact = ((hi << 8 | lo) & 0xFFF) - ((lo - blk[sd.SoundPeriods + 2 * n + 2]) & 255) * c["fine"] / 256
                cents.append((c["per"] >= 28, 1200 * math.log2(hz / (sd.PSG_CLOCK / 32 / c["per"])),
                              1200 * math.log2(hz / (sd.PSG_CLOCK / 32 / exact))))
    for line in first:
        print("  " + line)
    print("S-DSP: %d values checked against the conversion of the original's state, %d differ" % (checked, bad))
    for low, name in ((True, "periods of 28 and up"), (False, "periods under 28 (above 4 kHz)")):
        cs = [(c, e) for k, c, e in cents if k == low]
        if cs:
            print("pitch, %s: %d sounding voice-ticks; against the original's period: worst %.1f cents, mean "
                  "|%.2f|, %d over 5 cents; against its period before the rounding to a whole period: worst %.1f"
                  % (name, len(cs), max(abs(c) for c, _ in cs), sum(abs(c) for c, _ in cs) / len(cs),
                     sum(1 for c, _ in cs if abs(c) > 5), max(abs(e) for _, e in cs)))
    return bad


def main():
    args = [a for i, a in enumerate(sys.argv[1:], 1) if not a.startswith("--") and sys.argv[i - 1] != "--sched"]
    run = args[0]
    got = []
    for line in open(os.path.join(run, "state.txt")):
        _, _, dp, ram = line.split()
        got.append((bytes.fromhex(dp), bytes.fromhex(ram)))
    ticks = int(args[1]) if len(args) > 1 else len(got)
    got = got[:ticks]
    sched = sys.argv[sys.argv.index("--sched") + 1] if "--sched" in sys.argv else None
    script = script_from_log(run) if "--log" in sys.argv else script_from_schedule(ticks, sched)
    rams, traces = run_psgref(run, script)
    sym = symbols()
    info = json.load(open(os.path.join(OUT, "spc.json")))
    if len(rams) != len(got):
        print("ticks: the driver ran %d, the original %d (compared: the first %d)" % (
            len(got), len(rams), min(len(got), len(rams))))
    bad = check_state(got, rams, sym, info)
    bad += check_dsp(run, got, traces, sym, info)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
