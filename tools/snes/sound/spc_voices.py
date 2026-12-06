#!/usr/bin/env python3
"""spc_voices.py -- the in-game ADPCM voices as BRR clips for the SPC700, streamed from the MSU-1's data.

    python3 tools/snes/sound/spc_voices.py [--refresh] [--only IMAGE:SET:CHAR ...]

On the PC Engine a voice (sound command $62 up, SoundStartVoice) is a span of the 64 KB ADPCM image that
AdpcmLoad last put in ADPCM memory: SoundVoicesFirst ($62-$E9) or SoundVoicesSecond ($72-$93 on stages $0C
up) give its priority, address, length and rate; for the second character (zCharacter bit 0) every second-set
voice and the first set's above $70 start $3FF6 on (SoundVoiceAddressBack). So a voice's sound is the image's
bytes at that span, decoded from the MSM5205's start ($800, step 0), then converted to BRR here.

Which voices can play with which image comes from the code: the decomp's code map (tools/rondo/codemap.py)
follows every memory the game builds and knows A where the code calls SoundCommand (the result is cached in
build/snes/sound/spc_voiceuse.json; --refresh makes it again). A memory's voices go with the image its mode loads:
a stage's (StageAdpcm/StageAdpcmSecret + character), the boss's ($22 + character), the menus' ($24). The A values
the code takes from a table are read from the tables listed below; those it passes through a vector the code map
cannot follow (ex_setvec) are listed in spc_voices.json under "unresolved", and a voice with no clip in the set
loaded plays nothing.

The SPC700 has 64 KB, of which the voice buffer gets SET_BYTES (spc_core.json): too little for a context's clips (54-80 KB
of BRR), and the original's one image of 64 KB is in ADPCM memory whole. So a clip is not held: the S-CPU streams the clip
a voice plays from the MSU-1's data into that one buffer while it plays (snes/sound/spc/apu.s, StreamTick), ahead of the
S-DSP. A clip must fit the buffer (checked here).

Outputs (build/snes/sound/): spc_msu.bin (every distinct clip, once: its triplet count (2), its bytes left over (1) and
the BRR), spc_rom.s (the ROM data the S-CPU side reads: the driver, the core, the context tables) and spc_voices.json (the
report).
"""
import argparse
import cmath
import hashlib
import json
import math
import os
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, HERE)
import spc_data     # noqa: E402

TRACK02 = os.path.join(TOP, "build", "rondo", "disc", "track02.bin")
OUT = os.path.join(TOP, "build", "snes", "sound")
USE = os.path.join(OUT, "spc_voiceuse.json")
KERNEL_SECTOR, KERNEL_BASE, TRACK_START = 0x43, 0x4000, 0xF32
ADPCM_RECORDS = 0x7135
STAGE_ADPCM, STAGE_ADPCM_SECRET = 0x7230, 0x7241
ADPCM_BOSS, ADPCM_MENU = 0x22, 0x24
DRIVER_SECTOR, DRIVER_BASE = 0x4D, 0x8000
VOICES_FIRST, VOICES_SECOND = 0xB914, 0xBC44
FIRST, LAST, SECOND_FIRST, SECOND_LAST = 0x62, 0xE9, 0x72, 0x93
SOUND_COMMAND, VEC_SOUND_COMMAND = 0x4393, 0x401B
FRAME_HZ = 60.0988               # the NTSC SNES's frame rate
BRRENC = os.path.join(OUT, "spc_brrenc")
DSP_RATE = 32000.0
# levels (SOUND.md, "Levels"): the ADPCM's 12-bit sample against the CD at the same MSU-1 volume, on a
# voice at VOL 127, GAIN 127 under MVOL 127
VOICE_VOL = 127
SCALE = 0.42735 * 65536 / 4096 * (128 / 255) / 0.5 * 128 * 128 / (2032 / 2048 * VOICE_VOL * 127)


TABLE_WINDOW = 256               # an 8-bit index reaches 256 bytes of a table
# The tables the game reads a sound from just before it sends it (every SoundCommand call's A traced back
# along its routine: an immediate, the routine's own entry A, these tables, zFadeSound, or a PLA of the
# entry's A), and how many entries each has, from the decomp's C and its comments; None: up to the next
# code byte of the memory (within TABLE_WINDOW).
SOUND_TABLES = {
    0xD843: 2,      # RichterKind18Sounds: by bit 7 of the step's sum
    0xD305: 2,      # MariaCrash1Sounds: $39 right, $38 left
    0x849E: 2,      # ContinueVoices: by zCharacter
    0x8268: 2,      # StageSelectVoices: a sound for each character
    0xB941: 4,      # StartAtCountWithSound0CACSounds: four sounds in turn
    0xA5B0: 2,      # CollectHearts' sounds (the table at $A5B2 follows)
    0xA3B6: None,   # MariaCrashSounds: by the crash's kind less $0D
    0xB7AC: None,   # StrikeSoundsByStep13FBSounds: by OBJ_WORK_I
    0xD2D6: None,   # SegmentDies051BSounds: by segment
    0xAF29: None,   # PickNextActionState's records (+1)
    0xBB12: None,   # StartSoundedPiece's records
}
FADE_SOUND = 0x209D             # zFadeSound: StageStartSound stores the sound it sends there
BOSS_EVENT = 0x12DB * 2048 + 0x08D      # ClearUnlessScriptFive12DB: sets zModeEvents bit 0, the boss
BOSS_SCENE = 0x5E               # SCENE_BOSS, which ModeStage loads with ADPCM_BOSS
# The attract and title scene script (attract.c): ScriptSound sends a command's operand. Its scripts, in the
# menus' code block (sector $C1 at $8000): each command a byte, its length from $87F0, its handler from
# $8827; $8852 ScriptSound (the operand at +3), $87DD the closing command.
SCRIPT_SECTOR, SCRIPT_BASE = 0xC1, 0x8000
SCRIPTS = (0x8F98, 0x9192)      # AttractBegin's, AttractRestart's and the title's restart
SCRIPT_LENGTHS, SCRIPT_COMMANDS, SCRIPT_SOUND, SCRIPT_END = 0x87F0, 0x8827, 0x8852, 0x87DD


def script_sounds(data):
    rd = lambda a: data[SCRIPT_SECTOR * 2048 + a - SCRIPT_BASE]
    out = set()
    for a in SCRIPTS:
        for _ in range(1000):
            c = rd(a)
            handler = rd(SCRIPT_COMMANDS + 2 * c) | rd(SCRIPT_COMMANDS + 2 * c + 1) << 8
            if handler == SCRIPT_SOUND:
                out.add(rd(a + 3))
            if handler == SCRIPT_END or rd(SCRIPT_LENGTHS + c) == 0:
                break
            a += rd(SCRIPT_LENGTHS + c)
    return out


def voice_use(refresh):
    """By memory, the sound commands its code can give: {memory name: [commands]}, and anything not
    resolved: {memory name: [what]}. A boss memory is the stage's that reaches the boss event with the
    boss scene loaded over it, as ModeStage loads it."""
    if not refresh and os.path.exists(USE):
        u = json.load(open(USE))
        return u["use"], u["unresolved"]
    sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
    import codemap as cm
    calls = {}
    orig = cm.Map.call

    def call(self, d, pc, st, how):
        a = st.a if isinstance(st.a, int) else (st.a if isinstance(st.a, tuple) and st.a[:1] == ("tbl",) else None)
        c = self.caller
        calls.setdefault(self.name, {}).setdefault(pc, set()).add((a, c[1] if c else None, tuple(st.mpr), how))
        return orig(self, d, pc, st, how)

    cm.Map.call = call
    disc = cm.Disc()
    mems = cm.Memories(disc)
    maps = cm.follow_all(disc, mems)
    scenes = dict(mems.layered)
    for name in [n for n in maps if n.startswith(("stage", "secret"))]:
        if BOSS_EVENT in maps[name].starts and name in scenes:
            key = "boss-" + name
            mem = mems.stack(scenes[name] + [BOSS_SCENE])
            m = cm.scene_map(disc, mem, key, mems.kernel_mpr, None)
            consts = {a: next(iter(v)) for a, v in m.gstores.items() if len(v) == 1 and None not in v}
            maps[key] = cm.scene_map(disc, mem, key, mems.kernel_mpr, consts, m.table_limits())
    use, unresolved = {}, {}
    for mem, c in calls.items():
        m = maps.get(mem)
        if m is None:
            continue
        code = set()
        for body in m.bodies.values():
            for (d, _), n in body.items():
                code.update(range(d, d + n))
        vals, todo, done, unk = set(), [SOUND_COMMAND, VEC_SOUND_COMMAND], set(), set()
        while todo:
            pc = todo.pop()
            if pc in done:
                continue
            done.add(pc)
            for a, cpc, mpr, how in c.get(pc, ()):
                if isinstance(a, int):
                    vals.add(a)
                elif isinstance(a, tuple) and a[1] in SOUND_TABLES:
                    # A from a sound table: its entries, or up to the next code byte
                    n = SOUND_TABLES[a[1]] or TABLE_WINDOW
                    for i in range(n):
                        dd, _ = m.place((a[1] + i) & 0xFFFF, mpr)
                        if dd is None or dd in code:
                            break
                        vals.add(disc.buf[dd])
                elif isinstance(a, tuple):
                    pass        # a table read before a call into code that loads its own A
                elif cpc is not None:
                    todo.append(cpc)
                elif how in ("kernel vector",):
                    pass                # a vector entry followed as a root: its callers are followed too
                else:
                    unk.add("A unknown entering %04X (%s)" % (pc, how))
        for v in m.gstores.get(FADE_SOUND, ()):
            if isinstance(v, int):
                vals.add(v)     # (an unknown store is StageStartSound's, whose A goes out by its own call)
        use[mem] = sorted(v for v in vals if FIRST <= v <= LAST)
        unresolved[mem] = sorted(unk)
    os.makedirs(OUT, exist_ok=True)
    json.dump({"use": use, "unresolved": unresolved}, open(USE, "w"), indent=0)
    return use, unresolved


def contexts(use, data):
    """(image, second set, character) -> the commands that can play with it."""
    ker = lambda a: data[KERNEL_SECTOR * 2048 + a - KERNEL_BASE]
    ctx = {}
    every = {0: set(), 1: set()}
    for mem, cmds in use.items():
        parts = mem.split("-")
        if parts[0][:5] in ("stage", "secre") and len(parts) == 2:
            secret = parts[0].startswith("secret")
            k = int(parts[0][-2:], 16)
            ch = "RM".index(parts[1])
            base = ker((STAGE_ADPCM_SECRET if secret else STAGE_ADPCM) + k)
            if base == 0xFF:
                continue
            key = (base + ch, 1 if k >= 0x0C else 0, ch)
            ctx.setdefault(key, set()).update(cmds)
            every[ch].update(cmds)
    for mem, cmds in use.items():
        if mem.startswith("boss-"):
            parts = mem[5:].split("-")
            k = int(parts[0][-2:], 16)
            ch = "RM".index(parts[1])
            ctx.setdefault((ADPCM_BOSS + ch, 1 if k >= 0x0C else 0, ch), set()).update(cmds)
    menu = set(v for v in script_sounds(data) if FIRST <= v <= LAST)
    for mem, cmds in use.items():
        if not mem.startswith(("stage", "secret", "boss-", "unloaded")):
            menu.update(cmds)
    for ch in (0, 1):
        ctx.setdefault((ADPCM_MENU, 0, ch), set()).update(menu)
        # the image AdpcmLoadFixed loads (no record of AdpcmRecords names it) serves the modes outside the stages:
        # the commands the menus' and scenes' code can give, read from that image
        ctx.setdefault((FIXED_IMAGE, 0, ch), set()).update(menu)
    return ctx


STEPS = [16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
         157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
         1060, 1166, 1282, 1411, 1552]
INDEX = [-1, -1, -1, -1, 2, 4, 6, 8]
FIXED_SECTOR, FIXED_COUNT = 0x10AB + 0x20, 0x20     # AdpcmLoadFixed: $20 sectors from $20 past disc address $10AB
FIXED_IMAGE = 0x3E                                  # the number this tool gives it (the records have 0-53)


def rate_hz(code):
    """The ADPCM unit's rate for a rate byte (the BIOS's ad_play): 32087.5 / (16 - rate)."""
    return 32087.5 / (16 - (code & 0x0F))


def decode(data):
    """MSM5205 4-bit ADPCM to signed samples (the DAC's 10 bits, in 12-bit units), the high nibble first,
    from sample $800 and step 0 at the play's start."""
    sample, step, out = 0x800, 0, []
    for byte in data:
        for nib in (byte >> 4, byte & 15):
            st = STEPS[step]
            d = st >> 3
            if nib & 1:
                d += st >> 2
            if nib & 2:
                d += st >> 1
            if nib & 4:
                d += st
            sample = (sample + (-d if nib & 8 else d)) & 0xFFF
            step = max(0, min(48, step + INDEX[nib & 7]))
            out.append((sample & ~3) - 2048)
    return out


# The sound the PC Engine gives out is AC-coupled: its output stage takes the running mean off (a one-pole high-pass: the mean
# follows the signal by 2^-14 a step of the chip's 21.477 MHz / 12 clock, a time constant of 9.15 ms, about 17 Hz). A
# voice's decoded clip carries a DC level (the MSM5205's sample is a running sum; a held level is silence to the ear):
# the original's listener hears it fade out in a few time constants, and after the clip's end the held last level fade
# out too. Both are made here, once, so the S-DSP's output carries no DC step.
AC_TAU = 16384 / (21477272.7 / 12)


def ac_couple(xs, rate):
    """xs (samples at rate Hz, held between samples) as the AC-coupled output has them, with the decay after the
    last one (until it is under one 12-bit unit, at most 8 time constants)."""
    a = math.exp(-1.0 / (rate * AC_TAU))
    out, y, prev = [], 0.0, 0.0
    for x in xs:
        y = a * y + (x - prev)
        prev = x
        out.append(y)
    for _ in range(int(8 * AC_TAU * rate) + 1):
        if abs(y) < 1.0:
            break
        y *= a
        out.append(y)
    return out


# THE S-DSP'S INTERPOLATION loses the clip's treble (its gaussian: -4 dB at a quarter of the clip's sample rate, -17 dB at
# half of it, where the ADPCM chip's staircase, the PC Engine's output filter in the way, loses 1 to 4 dB: measured on
# the two machines, tools/snes/sound/NOTES). The clip is given the inverse, a zero-phase FIR from the two responses, up to
# 0.45 of its sample rate (and no more than +14 dB). The images the staircase has above half the sample rate cannot be
# made at the clip's rate; they are not (a gap, in NOTES_sound.md).
ENG_CLOCK = 21477272.7 / 12            # the PC Engine's output rate (its filters run at it)
PRE_TAPS = 7                            # the FIR is 2 x 7 + 1 taps


def dsp_response(f):
    """The S-DSP's interpolation's gain at f (cycles a sample of the clip), relative to f 0."""
    gauss = spc_data.GAUSS
    tot = 0
    for i in range(256):
        u = i / 256
        for uu, w in ((u, gauss[511 - i]), (u - 1, gauss[256 + i]), (u + 1, gauss[255 - i]), (u - 2, gauss[i])):
            tot += w * cmath.exp(-2j * math.pi * f * uu)
    return abs(tot) / sum(gauss[511 - i] + gauss[256 + i] + gauss[255 - i] + gauss[i] for i in range(256)) * 256


def pce_response(f, rate):
    """The PC Engine's ADPCM output's gain at f cycles a sample of a clip at rate Hz, relative to f 0: the sample-and-hold
    (sinc), the two-pole low pass of its output (poles from pcecd.cpp's constants) and the one-pole after it."""
    hz = f * rate
    z1 = cmath.exp(-2j * math.pi * hz / ENG_CLOCK)
    two = 1 / (1 - 1.95527 * z1 + 0.95626 * z1 * z1)
    two0 = 1 / (1 - 1.95527 + 0.95626)
    one = 0.25 / (1 - 0.75 * z1)
    hold = 1.0 if f == 0 else math.sin(math.pi * f) / (math.pi * f)
    return hold * abs(two / two0) * abs(one)


_pre_cache = {}


def pre_filter(rate):
    key = round(rate)
    if key not in _pre_cache:
        n = 256
        want = []
        for k in range(n + 1):
            f = 0.5 * k / n
            g = pce_response(f, rate) / dsp_response(f) * dsp_response(0)
            if f > 0.45:                       # above: the gain at 0.45, rolled off to 1 at 0.5
                g = (1 - (f - 0.45) / 0.05) * g0 + (f - 0.45) / 0.05 if k else g
            else:
                g0 = g
            want.append(min(g, 5.0))
        taps = []
        for m in range(-PRE_TAPS, PRE_TAPS + 1):
            acc = sum((want[k] * math.cos(2 * math.pi * (0.5 * k / n) * m)) * (0.5 if k in (0, n) else 1.0) for k in range(n + 1))
            win = 0.5 + 0.5 * math.cos(math.pi * m / (PRE_TAPS + 1))
            taps.append(acc * win / n)
        total = sum(taps)
        _pre_cache[key] = [t / total for t in taps]     # the gain at 0 stays 1
    return _pre_cache[key]


def pre_emphasis(xs, rate):
    taps = pre_filter(rate)
    out = []
    pad = [0.0] * PRE_TAPS
    ext = pad + list(xs) + pad
    for i in range(len(xs) + PRE_TAPS):
        j = i + PRE_TAPS
        out.append(sum(taps[m + PRE_TAPS] * (ext[j - m] if 0 <= j - m < len(ext) else 0.0) for m in range(-PRE_TAPS, PRE_TAPS + 1)))
    return out


def build_brrenc():
    src = os.path.join(HERE, "spc_brrenc.c")
    if not os.path.exists(BRRENC) or os.path.getmtime(BRRENC) < os.path.getmtime(src):
        os.makedirs(OUT, exist_ok=True)
        subprocess.run(["cc", "-std=c11", "-O2", "-Wall", src, "-o", BRRENC], check=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--refresh", action="store_true")
    ap.add_argument("--only", nargs="*", default=[])
    args = ap.parse_args()
    try:
        data = open(TRACK02, "rb").read()
    except OSError:
        sys.exit("spc_voices: %s missing: run tools/rondo/disc.py first" % TRACK02)
    try:
        core = json.load(open(os.path.join(OUT, "spc_core.json")))
    except OSError:
        sys.exit("spc_voices: build/snes/sound/spc_core.json missing: run spc_data.py first")
    set_base, set_bytes, voice_first = core["set_base"], core["set_bytes"], core["voice_first"]
    build_brrenc()
    ker = lambda a: data[KERNEL_SECTOR * 2048 + a - KERNEL_BASE]
    drv = lambda a: data[DRIVER_SECTOR * 2048 + a - DRIVER_BASE]
    use, unresolved = voice_use(args.refresh)
    ctx = contexts(use, data)
    if args.only:
        want = {tuple(int(x, 16) for x in o.split(":")) for o in args.only}
        ctx = {k: v for k, v in ctx.items() if k in want}

    def record(n):
        r = [ker(ADPCM_RECORDS + 4 * n + k) for k in range(4)]
        return r[0] | r[1] << 8 | r[2] << 16, r[3]

    def image(n):
        if n == FIXED_IMAGE:
            addr, count = FIXED_SECTOR, FIXED_COUNT
        else:
            addr, count = record(n)
        sec = addr - TRACK_START
        return data[sec * 2048:(sec + count) * 2048]

    fixed = [FIXED_IMAGE]

    def entry(cmd, second):
        a = (VOICES_SECOND + 6 * (cmd - SECOND_FIRST)) if second else (VOICES_FIRST + 6 * (cmd - FIRST))
        return [drv(a + k) for k in range(6)]

    brr_cache = {}

    def brr_of(raw, rate):
        h = hashlib.sha1(raw + bytes([rate])).hexdigest()
        if h not in brr_cache:
            xs = [max(-32768, min(32767, round(v * SCALE))) for v in pre_emphasis(ac_couple(decode(raw), rate_hz(rate)), rate_hz(rate))]
            blob = subprocess.run([BRRENC], input=struct.pack("<%dh" % len(xs), *xs), capture_output=True,
                                  check=True).stdout
            brr_cache[h] = (bytes(blob), round(rate_hz(rate) * 4096 / DSP_RATE))
        return h, brr_cache[h]

    ctx_rows, report_ctx = {}, {}
    for key in sorted(ctx):
        img, s2, ch = key
        im = image(img)
        rows = {}                                   # cmd -> (clip hash, priority)
        for cmd in range(FIRST, LAST + 1):
            second = bool(s2) and SECOND_FIRST <= cmd <= SECOND_LAST
            e = entry(cmd, second)
            if cmd not in ctx[key]:
                rows[cmd] = (None, e[0])
                continue
            addr, length, rate = e[1] | e[2] << 8, e[3] | e[4] << 8, e[5]
            if ch and (second or cmd - FIRST > 0x0E):
                addr = (addr + 0x3FF6) & 0xFFFF
            raw = (im + im)[addr:addr + length]         # the unit's address wraps at 64 KB
            h, _ = brr_of(raw, rate)
            rows[cmd] = (h, e[0])
        order = []
        for cmd in range(FIRST, LAST + 1):
            h = rows[cmd][0]
            if h is not None and h not in order:
                order.append(h)
        for h in order:
            n = len(brr_cache[h][0])
            if n > set_bytes:
                sys.exit("spc_voices: a clip of %d bytes is larger than the voice buffer (%d)" % (n, set_bytes))
            if n % 3:
                sys.exit("spc_voices: a clip of %d bytes is not whole triplets" % n)
        table = []
        for cmd in range(FIRST, LAST + 1):
            h, pri = rows[cmd]
            table.append((None if h is None else h, None if h is None else brr_cache[h][1], pri))
        ctx_rows[key] = table
        report_ctx["%02X:%d:%d" % key] = {
            "clips": len(order), "brr_bytes": sum(len(brr_cache[h][0]) for h in order),
            "largest_clip": max([len(brr_cache[h][0]) for h in order] or [0]),
            "commands": ["%02X" % c for c in range(FIRST, LAST + 1) if rows[c][0] is not None]}

    if len(ctx_rows) >= 0xFF:
        sys.exit("spc_voices: %d contexts" % len(ctx_rows))
    keys = sorted(ctx_rows)
    ctx_of = bytearray([0xFF] * 256)
    for n, (img, s2, ch) in enumerate(keys):
        ctx_of[img | s2 << 6 | ch << 7] = n
    # THE CLIPS ARE MSU-1 DATA (spc_msu.bin, at SpcMsuBase in rondo.msu: tools/snes/logic/gamebuild.py), each distinct clip once:
    # its triplet count (2), its bytes left over (1, always 0: BRR is 9-byte blocks) and the BRR. SpcCtxCommands has each command's
    # clip as an offset (24 bits) from the start of spc_msu.bin.
    used = []
    for k in keys:
        for h, _, _ in ctx_rows[k]:
            if h is not None and h not in used:
                used.append(h)
    clip_at, msu = {}, bytearray()
    for h in used:
        clip_at[h] = len(msu)
        nb = len(brr_cache[h][0])
        msu += struct.pack("<HB", nb // 3, nb % 3) + brr_cache[h][0]
    open(os.path.join(OUT, "spc_msu.bin"), "wb").write(bytes(msu))

    lines = [
        "; spc_rom.s -- written by tools/snes/sound/spc_voices.py: the SPC700's data in the cartridge, which snes/sound/spc/apu.s",
        "; reads. Place the segment SPCDATA in ROM (a 24-bit address is enough: nothing here is read with a 16-bit pointer). The voices' clips are NOT here:",
        "; they are spc_msu.bin, in the MSU-1's data file at SpcMsuBase; SpcCtxCommands has each command's clip offset in it.",
        ".p816", ".export SpcDriverImage, SpcDriverCode, SpcCoreBlob, SpcCtxOf, SpcCtxCommands",
        ".export SpcContexts, SpcFixedImage, SpcVoiceFirst",
        "SpcContexts = %d" % len(keys),
        "SpcFixedImage = %d" % (fixed[0] if fixed else 0xFF), "SpcVoiceFirst = %d" % voice_first,
        ".segment \"SPCDATA\"",
        "; the driver's code: its length (2), then the bytes; it goes in through the IPL to $0600 and starts there",
        "SpcDriverImage:", "    .word SpcDriverEnd - SpcDriverCode", "SpcDriverCode:",
        "    .incbin \"%s\"" % os.path.join(OUT, "spc_driver.bin"), "SpcDriverEnd:",
        "; the core (tables, waveforms, sequences, noise) in the loader's block format",
        "SpcCoreBlob:", "    .incbin \"%s\"" % os.path.join(OUT, "spc_core.bin"),
    ]
    lines += ["; the context of a load's key (image | second set << 6 | character << 7), $FF none", "SpcCtxOf:"]
    for r in range(0, 256, 16):
        lines.append("    .byte " + ",".join("$%02X" % v for v in ctx_of[r:r + 16]))
    lines += ["; each context's commands $62-$E9: the clip's offset in spc_msu.bin (3, $FFFFFF none), pitch (2), priority (1)",
              "SpcCtxCommands:"]
    for k in keys:
        for h, pitch, pri in ctx_rows[k]:
            off = 0xFFFFFF if h is None else clip_at[h]
            lines.append("    .faraddr $%06X\n    .word $%04X\n    .byte $%02X" % (off, pitch or 0, pri))
    open(os.path.join(OUT, "spc_rom.s"), "w").write("\n".join(lines) + "\n")

    info = {
        "contexts": report_ctx, "context_count": len(keys),
        "clips_unique": len(brr_cache), "brr_bytes_unique": len(msu), "buffer_bytes": set_bytes,
        "largest_clip": max(len(v[0]) for v in brr_cache.values()), "fixed_image": fixed,
        "unresolved": {k: v for k, v in unresolved.items() if v},
        "commands_used": {"%02X:%d:%d" % k: ["%02X" % c for c in sorted(v)] for k, v in sorted(ctx.items())},
    }
    json.dump(info, open(os.path.join(OUT, "spc_voices.json"), "w"), indent=1)
    print("spc_voices: %d contexts, %d unique clips (%d bytes of BRR in the MSU-1's data), the largest %d (buffer %d); "
          "AdpcmLoadFixed loads image %s"
          % (len(keys), len(brr_cache), len(msu), info["largest_clip"], set_bytes, fixed))


if __name__ == "__main__":
    main()
