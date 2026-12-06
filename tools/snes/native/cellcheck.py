#!/usr/bin/env python3
"""cellcheck.py -- the background of a room, cell by cell, in the original's dump and in the port's dump (snesbox `dump`): scroll- and sprite-independent.

    python3 tools/snes/native/cellcheck.py PCE.video SNES.video [--map-base HEX] [--list N]

The original's 64 x 64 tile map is its video memory words $0000-$0FFF (row * 64 + column; word = palette << 12 | tile); a tile's 16 pattern words are at tile * 16
(tools/snes/assets/background.py indices); a colour is VCE entry palette * 16 + index (the 512 colours after the sprite table, 9 bits GRB). The port's is BG1
of mode 3: 64 x 64 map of four 32 x 32 screens at the map base ($5000, or $3000 in the stage-0 profile; stage 0 only: --map-base 3000), tile = word & $3FF at
tile * 32 words, 8 bits a pixel (word r planes 0/1, word 8 + r planes 2/3, 16 + r planes 4/5, 24 + r planes 6/7, bit 7 the left pixel), flips bits 14/15, a pixel
index 0 transparent, else its CGRAM colour (BGR555). Each cell of both is turned into 8 x 8 pixels of 15-bit colours (index 0 = transparent); the original's colours by
the port's colour rule (tools/snes/assets/background.snes_colour). A cell is compared when either side holds a non-transparent pixel.
Prints: cells with pixels on either side, cells equal, cells that differ (and of these: the port blank / the original blank / both drawn with the same transparent pixels but other colours / both drawn with other shapes).
"""
import argparse
import struct
import sys

PALETTE_AT = 131584
SATB_AT = 131072


def level(v):
    return v << 2 | v >> 1


def snes_colour(c):
    return level((c >> 3) & 7) | level((c >> 6) & 7) << 5 | level(c & 7) << 10


def pce_cells(path):
    d = open(path, "rb").read()
    vram = struct.unpack_from("<32768H", d, 0)
    vce = [snes_colour((d[PALETTE_AT + 2 * i] | d[PALETTE_AT + 2 * i + 1] << 8) & 0x1FF) for i in range(512)]
    cells = {}
    for cell in range(4096):
        w = vram[cell]
        pal, tile = w >> 12, w & 0xFFF
        if tile * 16 + 16 > 0x8000:
            cells[cell] = None
            continue
        pat = vram[tile * 16: tile * 16 + 16]
        px = []
        for r in range(8):
            a, b = pat[r], pat[8 + r]
            for bit in range(7, -1, -1):
                i = ((a >> bit) & 1) | ((a >> (8 + bit)) & 1) << 1 | ((b >> bit) & 1) << 2 | ((b >> (8 + bit)) & 1) << 3
                px.append(vce[pal * 16 + i] if i else None)
        cells[cell] = tuple(px)
    return cells


def snes_tile(vram, tile, cg):
    base = tile * 32
    if base + 32 > 0x8000:
        return None
    px = []
    for r in range(8):
        w = [vram[base + r + 8 * k] for k in range(4)]
        for bit in range(7, -1, -1):
            i = 0
            for k in range(4):
                i |= ((w[k] >> bit) & 1) << (2 * k) | ((w[k] >> (8 + bit)) & 1) << (2 * k + 1)
            px.append(cg[i] if i else None)
    return px


def snes_cells(path, base=None):
    d = open(path, "rb").read()
    vram = struct.unpack_from("<32768H", d, 0)
    cg = struct.unpack_from("<256H", d, 65536 + 544)
    if base is None:
        base = 0x5000                               # the GENERAL profile (every stage but stage 0, whose STAGE0 profile has its map at $3000)
    cache = {}
    cells = {}
    for r in range(64):
        for c in range(64):
            w = vram[base + (r // 32) * 2048 + (c // 32) * 1024 + (r % 32) * 32 + (c % 32)]
            t = w & 0x3FF
            if t not in cache:
                cache[t] = snes_tile(vram, t, cg)
            px = cache[t]
            if px is not None and w & 0xC000:
                g = [px[8 * y:8 * y + 8] for y in range(8)]
                if w & 0x8000:
                    g = g[::-1]
                if w & 0x4000:
                    g = [row[::-1] for row in g]
                px = [p for row in g for p in row]
            cells[r * 64 + c] = tuple(px) if px is not None else None
    return cells, base


def compare(pce, snes):
    both = same = 0
    diff = []
    for cell in range(4096):
        a, b = pce[cell], snes[cell]
        ta = a is not None and any(p is not None for p in a)
        tb = b is not None and any(p is not None for p in b)
        if not ta and not tb:
            continue
        both += 1
        if a == b:
            same += 1
        else:
            if not tb:
                kind = "port blank"
            elif not ta:
                kind = "original blank"
            else:
                kind = "colours only" if [p is None for p in a] == [p is None for p in b] else "shape"
            diff.append((cell, kind))
    return both, same, diff


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("pce")
    ap.add_argument("snes")
    ap.add_argument("--map-base", type=lambda s: int(s, 16))
    ap.add_argument("--list", type=int, default=0)
    a = ap.parse_args()
    s, base = snes_cells(a.snes, a.map_base)
    n, same, diff = compare(pce_cells(a.pce), s)
    kinds = {}
    for _, k in diff:
        kinds[k] = kinds.get(k, 0) + 1
    print("map base $%04X: cells %d, equal %d, differ %d %s" % (base, n, same, len(diff), kinds))
    for cell, k in diff[:a.list]:
        print("  row %d col %d: %s" % (cell // 64, cell % 64, k))
    return 0 if not diff else 1


if __name__ == "__main__":
    sys.exit(main())
