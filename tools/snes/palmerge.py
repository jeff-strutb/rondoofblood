#!/usr/bin/env python3
"""palmerge.py -- whether one frame's palettes fit the SNES's 8 + 8, from a pcesnap video snapshot.

    python3 tools/snes/palmerge.py SNAP.vid [...]

A snapshot (pcesnap's vdump: VRAM 64K words, the SAT 256 words, the colour table 512 words, the VDC registers)
is read the way pcesnap's census reads it: the BAT cells under the screen at the frame's last scroll, the SAT
entries on the screen. For each palette the frame shows, the colours its pixels really use are found by decoding
the tiles (BG: 8x8, 32 bytes, planes 0-1 then 2-3, a word a row; sprites: 16x16 cells, 128 bytes, a plane of
sixteen words after another) and looking their indices up in the colour table; index 0 is transparent and not
counted. The PC Engine's 9-bit colours are all SNES colours, so two palettes merge when their used colours,
together, are 15 or fewer.

Printed per snapshot, for the background and for the sprites: the palettes shown, the distinct colours they use,
the fewest SNES palettes that could hold them (at least the colours / 15, rounded up) and a merge that does fit
(first fit, largest set first: an upper bound), and for the background the palettes on each 8-line row of the
screen (what an HDMA palette rewrite between rows would have to change).
"""
import struct
import sys

SAT_AT, CT_AT, REG_AT = 65536 * 2, 65536 * 2 + 512, 65536 * 2 + 512 + 1024
HTAB, HMASK = (16, 32, 64, 64), (~0, ~2, ~6, ~6)


def load(path):
    b = open(path, "rb").read()
    vram = struct.unpack_from("<65536H", b, 0)
    sat = struct.unpack_from("<256H", b, SAT_AT)
    ct = struct.unpack_from("<512H", b, CT_AT)
    reg = struct.unpack_from("<19I", b, REG_AT)
    return vram, sat, ct, reg


def bg_pixels(vram, tile):
    base = tile * 16
    used = set()
    for r in range(8):
        w0, w1 = vram[(base + r) & 0xFFFF], vram[(base + 8 + r) & 0xFFFF]
        for x in range(8):
            bit = 7 - x
            used.add((w0 >> bit & 1) | (w0 >> (8 + bit) & 1) << 1 | (w1 >> bit & 1) << 2 | (w1 >> (8 + bit) & 1) << 3)
    return used


def spr_pixels(vram, cell):
    base = cell * 64
    used = set()
    for r in range(16):
        p = [vram[(base + 16 * k + r) & 0xFFFF] for k in range(4)]
        for x in range(16):
            bit = 15 - x
            used.add(sum((p[k] >> bit & 1) << k for k in range(4)))
    return used


def pack(sets):
    bins = []
    for s in sorted(sets, key=len, reverse=True):
        for b in bins:
            if len(b | s) <= 15:
                b |= s
                break
        else:
            bins.append(set(s))
    return len(bins)


def report(path):
    vram, sat, ct, reg = load(path)
    cr, bxr, byr, mwr, hdr, vdr = reg[2], reg[4], reg[5], reg[6], reg[8], reg[10]
    sw, sh = ((hdr & 0x7F) + 1) * 8, min((vdr & 0x1FF) + 1, 263)
    bw, bh = (32, 64, 128, 128)[(mwr >> 4) & 3], 64 if mwr & 0x40 else 32
    bgcol, rows = {}, []
    for py in range(0, sh + 8, 8):
        row = set()
        for px in range(0, sw + 8, 8):
            w = vram[(((byr + py) // 8) % bh) * bw + ((bxr + px) // 8) % bw]
            pal = w >> 12
            row.add(pal)
            idx = bg_pixels(vram, w & 0xFFF) - {0}
            bgcol.setdefault(pal, set()).update(ct[pal * 16 + i] & 0x1FF for i in idx)
        rows.append(row)
    spcol = {}
    for i in range(64):
        y, x, pat, a = sat[4 * i] & 0x3FF, sat[4 * i + 1] & 0x3FF, sat[4 * i + 2], sat[4 * i + 3]
        w, cgy = 32 if a & 0x100 else 16, (a >> 12) & 3
        h = HTAB[cgy]
        sy, sx = y - 64, x - 32
        if sy + h <= 0 or sy >= sh or sx + w <= 0 or sx >= sw:
            continue
        no = (pat >> 1) & 0x3FF
        if w == 32:
            no &= ~1
        no &= HMASK[cgy]
        pal = a & 15
        for dy in range(h // 16):
            for dx in range(w // 16):
                idx = spr_pixels(vram, (no + dx + 2 * dy) & 0x3FF) - {0}
                spcol.setdefault(pal, set()).update(ct[256 + pal * 16 + i] & 0x1FF for i in idx)
    print(f"{path}: CR {cr:04X}, screen {sw}x{sh}")
    for name, cols in (("background", bgcol), ("sprites", spcol)):
        sets = [s for s in cols.values() if s]
        union = set().union(*sets) if sets else set()
        print(f"  {name}: {len(cols)} palettes shown ({' '.join('%X' % p for p in sorted(cols))}), "
              f"colours used each {[len(cols[p]) for p in sorted(cols)]}, {len(union)} distinct; SNES palettes "
              f"needed: at least {-(-len(union) // 15)}, a merge that fits: {pack(sets)}")
    most = max(len(r) for r in rows)
    changes = sum(1 for a, b in zip(rows, rows[1:]) if a != b)
    print(f"  background rows: at most {most} palettes on one 8-line row; the row's set changes {changes} times "
          f"down the screen: " + " | ".join("".join("%X" % p for p in sorted(r)) for r in rows))


if __name__ == "__main__":
    for p in sys.argv[1:]:
        report(p)
