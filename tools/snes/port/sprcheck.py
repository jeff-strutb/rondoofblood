#!/usr/bin/env python3
"""sprcheck.py -- the cart's sprites against the PC Engine's drawing of the same game state, pixel by pixel (PLAN 4c).

    python3 tools/snes/port/sprcheck.py DIR NAME [--rom ROM]

DIR/NAME.iram, .bwram, .vid (snesbox iram, bwram, video at one frame, with the SA-1 idle and the last table shown).
The PC Engine's: the C's WriteObjectSprites/EmitObjectSprites over the game's RAM (each part's tests, the 64-sprite
budget), each pixel from the cell's graphics as CellSrc gives them (ROM or CellPool) and its colour from
SprPalShadow. The SNES's: the PPU's sprite layer from that frame's OAM, VRAM, CGRAM and OBSEL by line (T2 and T3 above
line 120, T2 and the table the shown hand-over names below): the first opaque object in OAM order. Compared: the
colour (BGR555) and whether it is in front of the background, at every pixel either draws. Prints the pixels that
differ, by the PC Engine object drawn there.
"""
import collections
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, HERE)
CUT = 120


def load(d, n):
    return (open(os.path.join(d, n + ".iram"), "rb").read(), open(os.path.join(d, n + ".bwram"), "rb").read(),
            open(os.path.join(d, n + ".vid"), "rb").read())


def tile_px(vram, word, x, y):
    a = (word * 2 + 2 * y) & 0xFFFF
    b = 7 - x
    p0, p1 = vram[a], vram[(a + 1) & 0xFFFF]
    p2, p3 = vram[(a + 16) & 0xFFFF], vram[(a + 17) & 0xFFFF]
    return (p0 >> b & 1) | (p1 >> b & 1) << 1 | (p2 >> b & 1) << 2 | (p3 >> b & 1) << 3


def snes_sprites(vid, obsel_lower):
    vram, oam, cg = vid[:0x10000], vid[0x10000:0x10220], vid[0x10220:0x10420]
    px = {}
    for i in range(128):
        x, y, t, at = oam[4 * i], oam[4 * i + 1], oam[4 * i + 2], oam[4 * i + 3]
        hb = oam[512 + i // 4] >> (2 * (i % 4)) & 3
        x |= (hb & 1) << 8
        x = x - 512 if x >= 256 else x
        size = 32 if hb & 2 else 16
        hf, vf, pr, pal, n = at >> 6 & 1, at >> 7, at >> 4 & 3, at >> 1 & 7, at & 1
        for yy in range(size):
            line = (y + 1 + yy) & 0xFF
            if line >= 224:
                continue
            obsel = 0x61 if line < CUT else obsel_lower
            base = (obsel & 7) << 13
            second = base + (((obsel >> 3) & 3) + 1 << 12)
            sy = size - 1 - yy if vf else yy
            for xx in range(size):
                sx = x + xx
                if not 0 <= sx < 256 or (sx, line) in px:
                    continue
                tx = size - 1 - xx if hf else xx
                tt = ((t & 0x0F) + (tx >> 3) & 0x0F) | ((t & 0xF0) + ((sy >> 3) << 4) & 0xF0)
                word = (second if n else base) + 16 * tt
                c = tile_px(vram, word, tx & 7, sy & 7)
                if c:
                    col = cg[2 * (128 + 16 * pal + c)] | cg[2 * (128 + 16 * pal + c) + 1] << 8
                    px[sx, line] = (col & 0x7FFF, pr >= 2, i)
    return px


def pce_sprites(ir, bw, rom):
    sys.path.insert(0, os.path.join(TOP, "build", "snes", "s4c", "tools"))
    import writer as W
    game = bw[0x2000:0xE000]
    es = W.write(game, ir)
    cs = bw[0x1000:0x1600]
    pal = bw[0x1A00:0x1C00]
    px = {}
    for e in es:
        if e.get("bad"):
            continue
        p = e["attr"] & 15
        front = bool(e["attr"] & 0x80)
        for dy, dx, cell, big, hf, vf in W.snes_objs(e):
            n = 2 if big else 1
            for r in range(n):
                for c in range(n):
                    cc = cell + c + 2 * r
                    s = cs[3 * cc] | cs[3 * cc + 1] << 8 | cs[3 * cc + 2] << 16
                    if s >> 16 == 0x41:
                        src = bw[0x10000 + (s & 0xFFFF): 0x10000 + (s & 0xFFFF) + 256]
                    else:
                        o = ((s >> 16) - 0xC0) << 16 | (s & 0xFFFF)
                        src = rom[o:o + 256]
                    sc = (n - 1 - c) if hf else c
                    sr = (n - 1 - r) if vf else r
                    for yy in range(16):
                        for xx in range(16):
                            X = dx + 16 * sc + (15 - xx if hf else xx)
                            Y = dy + 16 * sr + (15 - yy if vf else yy)
                            if not (0 <= X < 256 and 0 <= Y < 224) or (X, Y) in px:
                                continue
                            t = src[(yy >> 3) * 128 + (xx >> 3) * 32:]
                            rr, b = yy & 7, 7 - (xx & 7)
                            v = (t[2 * rr] >> b & 1) | (t[2 * rr + 1] >> b & 1) << 1 | \
                                (t[16 + 2 * rr] >> b & 1) << 2 | (t[17 + 2 * rr] >> b & 1) << 3
                            if v:
                                col = pal[32 * p + 2 * v] | pal[32 * p + 2 * v + 1] << 8
                                px[X, Y] = (col & 0x7FFF, front, (e["slot"], e["set"], e["frame"]))
    return px


def pending(ir, bw, vid, rom):
    """The picture the next vertical blank makes: the table finished last (SprSeq), its OAM and sprite colours, VRAM
    with the ring's loads and the slots' wanted graphics applied (as scpu.s SprVblank and SprRing)."""
    seq = ir[0x2D0]
    b = seq & 1
    vram = bytearray(vid[:0x10000])
    rd = lambda a, n: (bw[0x10000 * ((a >> 16) - 0x40) + (a & 0xFFFF):][:n] if 0x40 <= a >> 16 < 0x44 else
                       rom[(((a >> 16) - 0xC0) << 16 | (a & 0xFFFF)):][:n])
    head, tail = ir[0x2D4] | ir[0x2D5] << 8, ir[0x2D2] | ir[0x2D3] << 8
    while head != tail:
        e = bw[0x20400 + 8 * (head & 0xFF):][:8]
        src = e[0] | e[1] << 8 | e[2] << 16
        w, n = e[4] | e[5] << 8, e[6] | e[7] << 8
        vram[2 * w:2 * w + n] = rd(src, n)
        head = (head + 1) & 0xFFFF
    sys.path.insert(0, HERE)
    sym = {l.split()[0]: int(l.split()[2][1:], 16) for l in open(os.path.join(TOP, "build", "snes", "native",
                                                                              "sprdata.inc")) if "=" in l}
    slot = sym["SdSlot"]
    for i in range(6):
        h = bw[0x21400 + 32 * b + 4 + 4 * i:][:4]
        src, rows = h[0] | h[1] << 8 | h[2] << 16, h[3]
        if not src:
            continue
        sd = rd(slot + 8 * i, 8)
        w, width = sd[2] | sd[3] << 8, sd[4]
        if width == 8:
            vram[2 * w:2 * w + rows * 1024] = rd(src, rows * 1024)
        else:
            for r in range(2 * rows):
                vram[2 * (w + 256 * r):2 * (w + 256 * r) + width * 64] = rd(src + r * width * 64, width * 64)
    oam = bw[0x200 + 0x220 * b:0x200 + 0x220 * b + 0x220]
    cg = bytes(vid[0x10220:0x10320]) + bytes(bw[0x21000 + 256 * b:0x21000 + 256 * b + 256])
    return bytes(vram) + bytes(oam) + cg, bw[0x21400 + 32 * b + 2]


def check(d, n, rom):
    ir, bw, vid = load(d, n)
    pv, lower = pending(ir, bw, vid, rom)
    a = pce_sprites(ir, bw, rom)
    b = snes_sprites(pv, lower)
    diff = collections.Counter()
    for p in set(a) | set(b):
        pa, pb = a.get(p), b.get(p)
        if pa is None or pb is None or pa[0] != pb[0] or pa[1] != pb[1]:
            diff[pa[2] if pa else ("snes only", pb[2])] += 1
    return len(a), sum(diff.values()), diff


if __name__ == "__main__":
    rom = open(sys.argv[sys.argv.index("--rom") + 1] if "--rom" in sys.argv else
               os.path.join(TOP, "build", "snes", "native", "rondo-native.sfc"), "rb").read()
    na, nd, diff = check(sys.argv[1], sys.argv[2], rom)
    print("%s: %d sprite pixels, %d differ" % (sys.argv[2], na, nd))
    for k, v in diff.most_common(12):
        print("   ", k, v)
