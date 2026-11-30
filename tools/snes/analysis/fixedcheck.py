#!/usr/bin/env python3
"""fixedcheck.py -- the fixed sprite places against their cells' graphics (Richter's set 0 in T2 and, with design B,
T4): in a dump (snesbox iram, bwram, video), VRAM with the rings' queued loads applied (as the next vertical blank
makes it) at each of Richter's cells' fixed places, compared with the graphics CellSrc names for the cell. sprcheck.py
reads both sides from CellSrc, so it cannot see a fixed place holding something else; this can.

    python3 tools/snes/analysis/fixedcheck.py DIR NAME [--rom ROM] [--t4]
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [os.path.join(os.path.dirname(HERE), "port"), os.path.dirname(HERE),
                os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(HERE))), "tools", "rondo")]
import sprcheck as C
import sprlayout as S


def main():
    d, n = sys.argv[1], sys.argv[2]
    rom = open(sys.argv[sys.argv.index("--rom") + 1] if "--rom" in sys.argv else
               os.path.join(C.TOP, "build", "snes", "native", "rondo-native.sfc"), "rb").read()
    ir, bw, vid = C.load(d, n)
    pv, lower = C.pending(ir, bw, vid, rom)
    vram = pv[:0x10000]
    cs = bw[0x1000:0x1600]
    bases = [0x2000] + ([0x4000] if "--t4" in sys.argv else [])
    bad = []
    for cell, (x, y) in S.RICHTER.items():
        s = cs[3 * cell] | cs[3 * cell + 1] << 8 | cs[3 * cell + 2] << 16
        if s >> 16 == 0x41:
            src = bw[0x10000 + (s & 0xFFFF):][:256]
        elif s >> 16 >= 0xC0:
            o = ((s >> 16) - 0xC0) << 16 | (s & 0xFFFF)
            src = rom[o:o + 256]
        else:
            bad.append((hex(cell), "source %06X" % s))
            continue
        want = bytes(src[0:64]) + bytes(src[128:192])
        for b in bases:
            w = b + 16 * (2 * x + 32 * y)
            have = bytes(vram[2 * w:2 * w + 64]) + bytes(vram[2 * (w + 256):2 * (w + 256) + 64])
            if have != want:
                bad.append((hex(cell), "T%d" % (b >> 12), sum(1 for a, c in zip(have, want) if a != c)))
    print("%s: Richter's fixed places: %s" % (n, "all as CellSrc" if not bad else bad))


if __name__ == "__main__":
    main()
