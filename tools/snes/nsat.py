#!/usr/bin/env python3
"""nsat.py DIR NAME ROM: the native cart's sprite table on screen, checked (a --diag build's dump: snesbox iram, bwram,
video). The table as the PC Engine's SAT would hold it (sprites.s VSatDone) is drawn the PC Engine's way from each
cell's graphics as they were when the table was made (VSatDone + $420: each OAM object's cell and CellSrc then;
CellSrc now for a cell not recorded) in the table's own sprite colours (SprCg, TablePalOf), against the SNES's OAM
drawn from the PPU's VRAM and CGRAM. Writes DIR/NAME-pce.ppm and DIR/NAME-snes.ppm; prints the pixels that differ.

    python3 tools/snes/nsat.py DIR NAME ROM [FLATLINE FLATPAL]
"""
import struct, sys
d, name, romp = sys.argv[1], sys.argv[2], sys.argv[3]
FLAT = int(sys.argv[4]) if len(sys.argv) > 4 else None
FPAL = int(sys.argv[5]) if len(sys.argv) > 5 else 0
bw = open(f"{d}/{name}.bwram", "rb").read()
vid = open(f"{d}/{name}.vid", "rb").read()
rom = open(romp, "rb").read()
VRAM, OAM, CG = vid[:0x10000], vid[0x10000:0x10220], vid[0x10220:0x10420]
W, H = 256, 224
SPLIT = 160

def B(a):  # a BW-RAM long address -> bytes view index
    return a - 0x400000

REC = {}


def cellsrc(c):
    if c in REC:
        return REC[c]
    o = B(0x401000) + 3 * c
    a = bw[o] | bw[o + 1] << 8 | bw[o + 2] << 16
    return a

def mem(a, n):
    bank = a >> 16
    if 0x40 <= bank <= 0x43:
        o = a - 0x400000
        return bw[o:o + n]
    if bank >= 0xC0:
        o = (bank - 0xC0) * 0x10000 + (a & 0xFFFF)
        return rom[o:o + n]
    raise ValueError(hex(a))

def snes_tile(data, t_off):  # 32 bytes 4bpp -> 8x8 indices
    px = []
    for y in range(8):
        p0, p1, p2, p3 = data[t_off + 2 * y], data[t_off + 2 * y + 1], data[t_off + 16 + 2 * y], data[t_off + 17 + 2 * y]
        px.append([((p0 >> (7 - x)) & 1) | ((p1 >> (7 - x)) & 1) << 1 | ((p2 >> (7 - x)) & 1) << 2 | ((p3 >> (7 - x)) & 1) << 3
                   for x in range(8)])
    return px

def cell_pixels(c):  # the cart's SNES-format cell (128 bytes: tiles TL, TR, BL, BR) -> 16x16
    a = cellsrc(c)
    if a >> 16 == 0:
        return None
    data = mem(a, 64) + mem(a + 128, 64)   # quad rows: the bottom half 128 bytes on
    out = [[0] * 16 for _ in range(16)]
    for q, (ox, oy) in enumerate(((0, 0), (8, 0), (0, 8), (8, 8))):
        t = snes_tile(data, 32 * q)
        for y in range(8):
            for x in range(8):
                out[oy + y][ox + x] = t[y][x]
    return out

shadow = bw[B(0x401A00):B(0x401A00) + 512]   # PC Engine sprite palettes as SNES colours, 16 x 16 words
ir = open(f"{d}/{name}.iram", "rb").read()
buf = ir[0x2C1] & 3            # the shown table's SprFrame AND 3
TB = 0x423000 + 0x800 * buf
n, = struct.unpack_from("<H", bw, B(TB + 0x700))
for i in range(128):                     # the table's cells' graphics when it was made
    o = B(TB + 0x420) + 5 * i
    cell, src = bw[o] | bw[o + 1] << 8, bw[o + 2] | bw[o + 3] << 8 | bw[o + 4] << 16
    if src >> 16 and not cell & 0x8000:
        REC.setdefault(cell & 0x3FF, src)
sat = [bw[B(TB) + 8 * i:B(TB) + 8 * i + 8] for i in range(n)]
pce = [[None] * W for _ in range(H)]
SB = ir[0x2C2] & 1           # the shown table's buffer: its own colours (SprCg) and palette map (TablePalOf)
SCG = bw[B(0x421000 + 256 * SB):B(0x421000 + 256 * SB) + 256]
TPO = bw[B(0x421410 + 16 * SB):B(0x421410 + 16 * SB) + 16]
entries = []
for i in reversed(range(n)):
    e = sat[i]
    y = (e[6] << 8 | e[7]) - 64
    x = (e[4] << 8 | e[5]) - 32
    pat = ((e[2] << 8 | e[3]) >> 1) & 0x3FF
    lo, hi = e[1], e[0]
    w = 32 if hi & 1 else 16
    h = {0: 16, 1: 32, 2: 64, 3: 64}[hi >> 4 & 3]
    hf, vf = bool(hi & 8), bool(hi & 0x80)
    pal = lo & 15
    base = pat
    if w == 32: base &= ~1
    if h == 32: base &= ~2
    if h == 64: base &= ~6
    entries.append((i, x, y, w, h, base, pal, hf, vf, lo >> 7))
    cols, rows = w // 16, h // 16
    for r in range(rows):
        for cc in range(cols):
            cell = base + cc + 2 * r
            px = cell_pixels(cell)
            if px is None:
                continue
            sc = (cols - 1 - cc) if hf else cc
            sr = (rows - 1 - r) if vf else r
            for yy in range(16):
                for xx in range(16):
                    v = px[15 - yy if vf else yy][15 - xx if hf else xx]
                    if not v:
                        continue
                    X, Y = x + sc * 16 + xx, y + sr * 16 + yy
                    if 0 <= X < W and 0 <= Y < H:
                        sp = TPO[pal]
                        if sp < 8:
                            col = SCG[2 * (16 * sp + v)] | SCG[2 * (16 * sp + v) + 1] << 8
                        else:
                            col = shadow[2 * (16 * pal + v)] | shadow[2 * (16 * pal + v) + 1] << 8
                        if pal == FPAL and FLAT is not None and Y >= FLAT:
                            col = 0x7C00
                        pce[Y][X] = (col, i, cell)
snes = [[None] * W for _ in range(H)]
objs = []
for i in reversed(range(128)):
    ox, oy, t, at = OAM[4 * i:4 * i + 4]
    hb = OAM[0x200 + i // 4] >> (2 * (i & 3)) & 3
    X = ox | (hb & 1) << 8
    if X >= 256: X -= 512
    big = hb >> 1
    sz = 32 if big else 16
    tile = t | (at & 1) << 8
    pal = at >> 1 & 7
    hf, vf = bool(at & 0x40), bool(at & 0x80)
    Y = oy + 1
    if oy >= 224 and oy + 1 + sz <= 256: continue
    if Y >= 256: Y -= 256
    objs.append((i, X, Y, sz, tile, pal, hf, vf))
    nt = sz // 8
    for ty in range(nt):
        for tx in range(nt):
            tt = (tile & 0x100) | ((((tile >> 4) + ty) & 15) << 4) | (((tile & 15) + tx) & 15)
            for yy in range(8):
                for xx in range(8):
                    sx = (nt - 1 - tx) if hf else tx
                    sy = (nt - 1 - ty) if vf else ty
                    PX = X + sx * 8 + (7 - xx if hf else xx)
                    PY = Y + sy * 8 + (7 - yy if vf else yy)
                    if PY >= 256: PY -= 256
                    base = 0x6000 if PY >= SPLIT else 0x4000   # the OBSEL window by picture row
                    v = snes_tile(VRAM, 2 * (base + 16 * tt))[yy][xx]
                    if not v: continue
                    if 0 <= PX < W and 0 <= PY < H:
                        cg = 2 * (128 + 16 * pal + v)
                        snes[PY][PX] = (CG[cg] | CG[cg + 1] << 8, i, tt)

def save(img, fn):
    with open(fn, "wb") as f:
        f.write(b"P6\n%d %d\n255\n" % (W, H))
        for row in img:
            for p in row:
                if p is None:
                    f.write(b"\x20\x20\x20")
                else:
                    c = p[0]
                    f.write(bytes(((c & 31) << 3, (c >> 5 & 31) << 3, (c >> 10 & 31) << 3)))
save(pce, f"{d}/{name}-pce.ppm")
save(snes, f"{d}/{name}-snes.ppm")
# same table? the PPU's OAM against the cart's last whole table's
vo = bw[B(TB + 0x200):B(TB + 0x200) + 544]
print("shown buffer %d: table entries %d; SprFrame %d (shown %d); PPU OAM equals its OAM: %s (%d bytes differ)" % (
    buf, n, bw[B(TB + 0x702)], ir[0x2C1], vo == OAM, sum(a != b for a, b in zip(vo, OAM))))
for dy in (0, 1):
    diff = sum(1 for Y in range(H - 1) for X in range(W) if (pce[Y][X] and pce[Y][X][0]) != (snes[Y + dy][X] and snes[Y + dy][X][0]))
    print("pixels differ with the SNES %d line(s) lower: %d" % (dy, diff))
import collections
bad = collections.Counter()
for Y in range(H - 1):
    for X in range(W):
        p, s = pce[Y][X], snes[Y][X]
        if (p and p[0]) != (s and s[0]):
            bad[p[1] if p else ("snes", s[1])] += 1
print("differing pixels by SAT entry (or SNES-only object):")
ent = {e[0]: e for e in entries}
for k, v in bad.most_common(40):
    if isinstance(k, tuple):
        print("  SNES object %d: %d px  %s" % (k[1], v, [o for o in objs if o[0] == k[1]]))
    else:
        print("  entry %d: %d px  x %d y %d %dx%d cell $%03X pal %d hf %d vf %d pri %d" % ((k, v) + ent[k][1:]))
