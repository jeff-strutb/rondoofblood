#!/usr/bin/env python3
"""nprof.py -- where the SA-1's time goes, from the profile build (ncart.py --prof): its timer interrupt at every
line records where the SA-1 was (PB:PC, a ring at BW-RAM $43:0000, 14,336 samples: about 55 frames).

    python3 tools/snes/nprof.py DIR NAME [--top N]     DIR/NAME.bwram (snesbox bwram)

Each sample is put to the routine whose code holds it: a translated routine (game.s's "; ---- NAME" units) or a
native one (the nearest label in cart.lbl). Printed: the share of the samples by routine, the idle loop included.
"""
import bisect
import collections
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(TOP, "build", "snes", "native")


def main():
    d, name = sys.argv[1], sys.argv[2]
    top = int(sys.argv[sys.argv.index("--top") + 1]) if "--top" in sys.argv else 40
    # the translated units: each label of game.s belongs to the unit above it
    unit_of, unit = {}, None
    for ln in open(os.path.join(OUT, "game.s")):
        m = re.match(r"; ---- (\S+)", ln)
        if m:
            unit = m.group(1)
            continue
        m = re.match(r"(\w+):", ln)
        if m and unit:
            unit_of[m.group(1)] = unit
    labs = []
    for ln in open(os.path.join(OUT, "cart.lbl")):
        p = ln.split()
        if len(p) >= 3:
            nm = p[2].lstrip(".")
            if nm.startswith("@") or nm.startswith("__"):
                continue
            labs.append((int(p[1], 16), nm))
    labs.sort()
    addrs = [a for a, _ in labs]
    bw = open(os.path.join(d, name + ".bwram"), "rb").read()
    base = 0x30000
    samples = []
    for i in range(0, 0xE000, 4):
        pc, pb = struct.unpack_from("<HB", bw, base + i)
        if pc == 0 and pb == 0:
            continue
        samples.append(pb << 16 | pc)
    by = collections.Counter()
    for a in samples:
        k = bisect.bisect_right(addrs, a) - 1
        nm = labs[k][1] if k >= 0 else "?"
        by[unit_of.get(nm, nm)] += 1
    n = len(samples)
    print("%d samples (one a line: %.1f frames)" % (n, n / 262))
    for nm, c in by.most_common(top):
        print("  %5.1f%%  %6d  %s" % (100 * c / n, c, nm))
    return 0


if __name__ == "__main__":
    sys.exit(main())
