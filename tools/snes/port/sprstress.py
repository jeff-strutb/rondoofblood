#!/usr/bin/env python3
"""sprstress.py -- the sprite path under random input (PLAN 4c): a snesbox script per seed (the pad released to frame
START, then random buttons held 1-30 frames; START never pressed), dumps every EVERY frames for sprcheck.py, and the
counters, the trap and the frames finished at the end.

    python3 tools/snes/port/sprstress.py script SEED FRAMES [START [EVERY]] > S
    python3 tools/snes/port/sprstress.py check DIR
"""
import os
import random
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
COUNTERS = ["late vblanks (queued)", "most queued", "dynamic pieces with no place", "palettes 3 and 4",
            "past OAM's 128", "no metasprite", "loads posted late", "unplaced on the picture", "late vblanks (due)",
            "late halves", "room fewest", "room most", "most late at once", "pool peak (places)",
            "dynamic cell uploads"]


def script(seed, frames, start=2000, every=1000):
    r = random.Random(seed)
    out, t, nxt, k = ["wait %d" % start], start, start + every, 0
    pads = ["B", "Y", "A", "X", "L", "R", "UP", "DOWN", "LEFT", "RIGHT", "SELECT"]
    while t < frames:
        n = min(r.randint(1, 30), nxt - t)
        bs = r.sample(pads, r.randint(0, 3))
        out.append(("press %s %d" % ("+".join(bs), n)) if bs else ("wait %d" % n))
        t += n
        if t == nxt:
            out += ["%s d%d" % (c, k) for c in ("iram", "bwram", "video", "shot")]
            k += 1
            nxt += every
    return "\n".join(out) + "\n"


def check(d):
    names = sorted({f[:-5] for f in os.listdir(d) if f.endswith(".iram")}, key=lambda s: int(s[1:]))
    last = names[-1]
    bw = open(os.path.join(d, last + ".bwram"), "rb").read()
    ir = open(os.path.join(d, last + ".iram"), "rb").read()
    c = [bw[0x21480 + 2 * i] | bw[0x21481 + 2 * i] << 8 for i in range(len(COUNTERS))]
    print("%s: frames finished %d, trap %04X; %s" % (d, ir[0x210] | ir[0x211] << 8, ir[0x200] | ir[0x201] << 8,
                                                  ", ".join("%s %d" % kv for kv in zip(COUNTERS, c))))
    for n in names:
        out = subprocess.run([sys.executable, os.path.join(HERE, "sprcheck.py"), d, n], capture_output=True, text=True)
        print("   ", (out.stdout or out.stderr).strip().splitlines()[0] if (out.stdout or out.stderr) else n)


if __name__ == "__main__":
    if sys.argv[1] == "script":
        a = [int(x) for x in sys.argv[2:]]
        sys.stdout.write(script(*a))
    else:
        check(sys.argv[2])
