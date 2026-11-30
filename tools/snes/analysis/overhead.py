#!/usr/bin/env python3
"""overhead.py -- how much of the translated code's time is the translation's own expansion, from the profile.

    python3 tools/snes/analysis/overhead.py BUILD RUNDIR INV.json [--json OUT]

Every instruction of game.s carries its original's label (N<disc>_<run>_<copy>); its translation is the code from
that label to the next. A sample on an instruction whose translation is no longer than the original (the same
65816 instruction, at the same speed hand-ported) is plain; one on an instruction the translation expanded (a jump
through a pointer turned into a compare chain over the build-time list, the data bank switched to read an overlay's
table, the HuC6280's TST through NativeTst, flags kept around a bank switch) is split by bytes: the share of the
translation beyond the original's length is the expansion a hand port removes. Per subsystem set (translated.py's
INV.json) and per routine: samples, plain, expanded, and the expansion's estimated share.
"""
import bisect
import collections
import glob
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
RING, RING_BYTES, IDX = 0x30000, 0xE000, 0x3E000


def main():
    build, run, invp = sys.argv[1], sys.argv[2], sys.argv[3]
    out = sys.argv[sys.argv.index("--json") + 1] if "--json" in sys.argv else None
    import huc
    disc = open(os.path.join(TOP, "build", "rondo", "disc", "track02.bin"), "rb").read()
    inv = json.load(open(invp))
    set_of = {n: s["set"][:1] for s in inv["sets"] for n in s["routines"]}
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
            if not n.startswith("@") and not n.startswith("__"):
                labs.append((int(p[1], 16), n))
    labs.sort()
    addrs = [a for a, _ in labs]
    orig = {}
    for i, (a, n) in enumerate(labs):
        m = re.match(r"N([0-9A-F]{6})_([0-9A-F]{4})_\d+$", n)
        if m and i + 1 < len(labs):
            d, pc = int(m.group(1), 16), int(m.group(2), 16)
            orig[n] = (huc.decode(disc, d, pc)[0], labs[i + 1][0] - a)
    plain, expd, total = collections.Counter(), collections.Counter(), collections.Counter()
    prev = None
    for p in sorted(glob.glob(os.path.join(run, "b*.bwram"))):
        bw = open(p, "rb").read()
        idx = struct.unpack_from("<H", bw, IDX)[0]
        if prev is not None:
            for i in range(0, (idx - prev) % RING_BYTES, 4):
                pc, pb = struct.unpack_from("<HB", bw, RING + (prev + i) % RING_BYTES)
                k = bisect.bisect_right(addrs, pb << 16 | pc) - 1
                n = labs[k][1] if k >= 0 else "?"
                u = unit_of.get(n)
                if u is None or u not in set_of:
                    continue
                total[u] += 1
                o, t = orig.get(n, (0, 0))
                if t <= o or o == 0:
                    plain[u] += 1
                else:
                    plain[u] += o / t
                    expd[u] += (t - o) / t
        prev = idx
    allsamp = sum(1 for _ in [])  # noqa
    by_set = collections.defaultdict(lambda: [0, 0.0, 0.0])
    for u in total:
        s = set_of[u]
        by_set[s][0] += total[u]
        by_set[s][1] += plain[u]
        by_set[s][2] += expd[u]
    T = sum(total.values())
    print("translated samples %d: plain %.1f%%, the translation's expansion %.1f%%" % (
        T, 100 * sum(plain.values()) / T, 100 * sum(expd.values()) / T))
    for s in sorted(by_set):
        t, pl, ex = by_set[s]
        print("  set %s: %7d samples, expansion %.1f%%" % (s, t, 100 * ex / t))
    print("routines by expansion samples:")
    for u, c in sorted(expd.items(), key=lambda kv: -kv[1])[:15]:
        print("  %8.0f of %7d  %s" % (c, total[u], u))
    if out:
        json.dump({"total": T, "sets": {s: v for s, v in by_set.items()},
                   "routines": {u: [total[u], plain[u], expd[u]] for u in total}}, open(out, "w"), indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
