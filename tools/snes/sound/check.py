#!/usr/bin/env python3
"""check.py -- the native driver's voices, tick by tick, against the decompilation's own driver.

    python3 tools/snes/sound/check.py RUNDIR [TICKS]

RUNDIR is soundbox's output for the test cart (its voices.txt). The cart's schedule (test/main.s,
SCHEDULE) is read from its source and run through psgref, the game's C driver on the host, one tick a
frame with the frame's commands before it, as the cart posts them. Each tick's voice parameters must be
the same: on and volume, balance, period, noise, the waveform and its loads, and the main volume.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
OUT = os.path.join(TOP, "build", "snes", "sound")


def schedule():
    src = open(os.path.join(HERE, "test", "main.s")).read()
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


def main():
    run = sys.argv[1]
    got = open(os.path.join(run, "voices.txt")).read().splitlines()
    ticks = int(sys.argv[2]) if len(sys.argv) > 2 else len(got)
    sched = schedule()
    script = []
    for f in range(ticks):
        script.extend(sched.get(f, []))
        script.append("run 1")
    path = os.path.join(run, "psgref.txt")
    open(path, "w").write("\n".join(script) + "\n")
    want = subprocess.run([os.path.join(OUT, "psgref"), os.path.join(TOP, "build", "rondo", "disc", "track02.bin"),
                           path], capture_output=True, text=True, check=True).stdout
    open(os.path.join(run, "psgref.out"), "w").write(want)
    want = [line for line in want.splitlines() if line.startswith("F ")]
    bad = 0
    for k in range(min(ticks, len(got), len(want))):
        if got[k] != want[k]:
            if bad < 8:
                print("tick %d\n  original %s\n  native   %s" % (k, want[k], got[k]))
            bad += 1
    print("voices: %d ticks compared, %d differ" % (min(ticks, len(got), len(want)), bad))
    bad += dsp_law(run)
    return 1 if bad else 0


def dsp_law(run):
    """The S-DSP registers each tick left, against the output law applied to the original's voices."""
    sys.path.insert(0, HERE)
    import sounddata as sd
    import json
    info = json.load(open(os.path.join(OUT, "spc.json")))
    wavesrc = {w: 4 * j for j, w in enumerate(info["waveforms"])}
    regs = [0] * 128
    state = {}
    for line in open(os.path.join(run, "dsp.txt")):
        t, r, v = line.split()
        regs[int(r, 16)] = int(v, 16)
        state[int(t)] = list(regs)
    want = open(os.path.join(run, "psgref.out")).read().splitlines()
    attn = [31 - s for s in sd.SCALE_TAB]
    bad = checked = 0
    for k, line in enumerate(want):
        if k not in state:
            continue
        parts = line.split("|")
        main = int(parts[0].split()[3], 16)
        for v in range(6):
            f = parts[1 + v].split()
            ctl, bal, per, noise, wave = int(f[0], 16), int(f[1], 16), int(f[2], 16), int(f[3], 16), int(f[4])
            r = state[k]
            base = v << 4
            vol = ctl & 31
            on = ctl & 0x80 and vol
            exp = {}
            if not on:
                exp = {7: 0}
            elif v >= 4 and noise & 0x80:
                p = sd.noise_pitch(noise & 31)
                exp = {4: sd.NOISESRC, 2: p & 255, 3: p >> 8}
            elif wave < 0 or sd.pitch_entry(per) == 0:
                exp = {7: 0}
            else:
                e = sd.pitch_entry(per)
                exp = {4: wavesrc[wave] + (e >> 14), 2: e & 255, 3: (e >> 8) & 0x3F}
            if on and 7 not in exp:
                a = 31 - vol
                exp[7] = round(sd.GAIN_FULL * 2 ** (-a / 4))
                for side, shift in ((0, 4), (1, 0)):
                    b = attn[(bal >> shift) & 15] + attn[(main >> shift) & 15]
                    exp[side] = 0 if a + b >= 31 else round(sd.VOL_FULL * 2 ** (-b / 4))
            for reg, val in exp.items():
                checked += 1
                if r[base + reg] != val:
                    if bad < 8:
                        print("tick %d voice %d reg %X: %02X, the law says %02X (%s)" % (k, v, reg, r[base + reg], val, f))
                    bad += 1
    print("S-DSP registers: %d checked against the output law, %d differ" % (checked, bad))
    return bad


if __name__ == "__main__":
    sys.exit(main())
