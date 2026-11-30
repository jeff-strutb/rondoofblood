#!/usr/bin/env python3
"""profile.py -- where the SA-1's time goes over a whole run, from the profile build (ncart.py --prof) dumped
often enough that its sample ring (14,336 samples at BW-RAM $43:0000, one each line: ~54.7 frames; its index in
bytes at $43:E000) never wraps between two dumps.

    python3 tools/snes/analysis/profile.py BUILD RUNDIR [--out P.json] [--top N]

BUILD holds the profile build's game.s and cart.lbl; RUNDIR the snesbox dumps bNNNNN.bwram in frame order (a
dump every 50 frames or less). Each sample is put to the routine holding it: a translated unit (game.s's
"; ---- NAME") or a native label (cart.lbl). Output: the samples by routine, the idle share, and the JSON for
translated.py.
"""
import bisect
import collections
import glob
import json
import os
import re
import struct
import sys

RING, RING_BYTES, IDX = 0x30000, 0xE000, 0x3E000


def labels(build):
    unit_of, unit = {}, None
    for ln in open(os.path.join(build, "game.s")):
        m = re.match(r"; ---- (\S+)", ln)
        if m:
            unit = m.group(1)
            continue
        m = re.match(r"(\w+):", ln)
        if m and unit:
            unit_of[m.group(1)] = unit
    labs = []
    for ln in open(os.path.join(build, "cart.lbl")):
        p = ln.split()
        if len(p) >= 3:
            n = p[2].lstrip(".")
            if n.startswith("@") or n.startswith("__"):
                continue
            labs.append((int(p[1], 16), n))
    labs.sort()
    return unit_of, labs


def main():
    build, run = sys.argv[1], sys.argv[2]
    out = sys.argv[sys.argv.index("--out") + 1] if "--out" in sys.argv else None
    top = int(sys.argv[sys.argv.index("--top") + 1]) if "--top" in sys.argv else 30
    unit_of, labs = labels(build)
    addrs = [a for a, _ in labs]
    by = collections.Counter()
    prev = None
    n = 0
    for p in sorted(glob.glob(os.path.join(run, "b*.bwram"))):
        bw = open(p, "rb").read()
        idx = struct.unpack_from("<H", bw, IDX)[0]
        if prev is None:
            prev = idx
            continue
        span = (idx - prev) % RING_BYTES
        for i in range(0, span, 4):
            at = RING + (prev + i) % RING_BYTES
            pc, pb = struct.unpack_from("<HB", bw, at)
            a = pb << 16 | pc
            k = bisect.bisect_right(addrs, a) - 1
            name = labs[k][1] if k >= 0 else "?"
            by[unit_of.get(name, name)] += 1
            n += 1
        prev = idx
    print("%d samples (%.0f frames of 262 lines)" % (n, n / 262))
    for name, c in by.most_common(top):
        print("  %5.1f%%  %7d  %s" % (100 * c / n, c, name))
    if out:
        json.dump({"samples": n, "units": dict(by)}, open(out, "w"), indent=1, sort_keys=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
