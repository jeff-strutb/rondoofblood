#!/usr/bin/env python3
"""hotram.py -- which game RAM the SA-1's time touches, and how much of that time is BW-RAM accesses, from the
profile build's samples on translated instructions (game.s's N<disc>_<run>_<copy> labels, decoded from the disc).

    python3 tools/snes/analysis/hotram.py BUILD RUNDIR [--json OUT]

The game's zero page is in the SA-1's I-RAM (full speed); its work RAM $2000-$3FFF is in BW-RAM bank $40, which
the SA-1 reaches at half speed. Per sample on a translated instruction: does it read or write work RAM through an
absolute address (a BW-RAM access), the zero page (I-RAM), or neither. Printed: the shares, and the work RAM by
region (ram.inc's names, the object arrays as one region each), weighted by samples.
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


def region_names():
    out = []
    for ln in open(os.path.join(TOP, "asm", "rondo", "include", "ram.inc")):
        m = re.match(r"(\w+) = \$([0-9A-F]{4})\b", ln)
        if m and 0x2000 <= int(m.group(2), 16) < 0x4000:
            out.append((int(m.group(2), 16), m.group(1)))
    out.sort()
    return out


def main():
    build, run = sys.argv[1], sys.argv[2]
    out = sys.argv[sys.argv.index("--json") + 1] if "--json" in sys.argv else None
    import huc
    disc = open(os.path.join(TOP, "build", "rondo", "disc", "track02.bin"), "rb").read()
    regs = region_names()
    raddr = [a for a, _ in regs]

    def region(a):
        k = bisect.bisect_right(raddr, a) - 1
        if k < 0:
            return "$%04X" % a
        b, n = regs[k]
        if n.startswith("OBJ_"):
            return "object arrays (OBJ_*, 88 slots each, $2750-$3B00)"
        return n if a - b < 0x40 else "$%04X" % (a & 0xFFF0)
    labs = []
    for ln in open(os.path.join(build, "cart.lbl")):
        p = ln.split()
        if len(p) >= 3:
            n = p[2].lstrip(".")
            if not n.startswith("@") and not n.startswith("__"):
                labs.append((int(p[1], 16), n))
    labs.sort()
    addrs = [a for a, _ in labs]
    kind = collections.Counter()
    hot = collections.Counter()
    prev = None
    for p in sorted(glob.glob(os.path.join(run, "b*.bwram"))):
        bw = open(p, "rb").read()
        idx = struct.unpack_from("<H", bw, IDX)[0]
        if prev is not None:
            for i in range(0, (idx - prev) % RING_BYTES, 4):
                pc, pb = struct.unpack_from("<HB", bw, RING + (prev + i) % RING_BYTES)
                k = bisect.bisect_right(addrs, pb << 16 | pc) - 1
                n = labs[k][1] if k >= 0 else "?"
                m = re.match(r"N([0-9A-F]{6})_([0-9A-F]{4})_\d+$", n)
                if not m:
                    continue
                ln, name, mode, ops, target = huc.decode(disc, int(m.group(1), 16), int(m.group(2), 16))
                if name in ("jmp", "jsr") or not ops:
                    kind["other"] += 1
                elif mode in ("abs", "abx", "aby") and 0x2000 <= ops[0] < 0x4000:
                    kind["work RAM (BW-RAM)"] += 1
                    hot[region(ops[0])] += 1
                elif mode.startswith("zp") or mode in ("zrel",):
                    kind["zero page (I-RAM)"] += 1
                else:
                    kind["other"] += 1
        prev = idx
    T = sum(kind.values())
    print("samples on translated instructions: %d" % T)
    for k, c in kind.most_common():
        print("  %5.1f%%  %s" % (100 * c / T, k))
    H = sum(hot.values())
    print("work RAM by region (of the BW-RAM samples):")
    for k, c in hot.most_common(15):
        print("  %5.1f%%  %s" % (100 * c / H, k))
    if out:
        json.dump({"kinds": kind, "regions": hot}, open(out, "w"), indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
