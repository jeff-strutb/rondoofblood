#!/usr/bin/env python3
"""blank.py -- the fully transparent 8x8 tiles in the input-driven cells (ANALYSIS-STAGE0.md 3.19): each cell's
graphics as the cart holds them (CellSrc from a BW-RAM dump of the cart, the ROM; a cell 256 bytes: its top half's two
tiles, then 128 bytes on its bottom half's two), a tile blank when its 32 bytes are 0. tiles(cell) -> 4 flags (top
left, top right, bottom left, bottom right); BW-RAM sources (edited cells) counted as not blank.

    python3 tools/snes/analysis/blank.py ROM BWRAM
"""
import sys

_cs = None


def load(rom_path, bw_path):
    global _cs
    rom, bw = open(rom_path, "rb").read(), open(bw_path, "rb").read()
    cs = bw[0x1000:0x1600]
    out = {}
    for c in range(0x200):
        a = cs[3 * c] | cs[3 * c + 1] << 8 | cs[3 * c + 2] << 16
        if a >> 16 < 0xC0:
            out[c] = (False, False, False, False)
            continue
        o = ((a >> 16) - 0xC0) << 16 | (a & 0xFFFF)
        t = [rom[o:o + 32], rom[o + 32:o + 64], rom[o + 128:o + 160], rom[o + 160:o + 192]]
        out[c] = tuple(not any(x) for x in t)
    _cs = out
    return out


def tiles(cell):
    return _cs.get(cell & 0x1FF, (False,) * 4)


if __name__ == "__main__":
    b = load(sys.argv[1], sys.argv[2])
    n = sum(1 for v in b.values() if any(v))
    print("cells with a blank tile: %d of %d; blank tiles %d of %d" % (n, len(b), sum(sum(v) for v in b.values()),
                                                                       4 * len(b)))
