#!/usr/bin/env python3
"""metasprite.py -- a stage's sprite definitions converted at build time into SNES metasprites (PLAN.md 4a, 4b).

    python3 tools/snes/port/metasprite.py [--memory stage00-R] [--check]

The definitions (layer_draw.s EmitObjectSprites; spritedefs.py reads the same): the frame overlay's SpriteSetTable
($81A3: a word a set, the set's frame table; frame 0 is no frame), a frame a count then five bytes a part: SAT word 3's
high byte (bit 0 32 wide, bits 4-5 the height 16/32/64, bit 3 flipped across, bit 7 flipped down), the Y offset, the X
offset (signed), the pattern's low byte, a byte with the pattern's bits 8-10 (bits 4-6), the priority (bit 7) and the
palette (bits 0-3). SpriteMirrorWidth ($819F) gives the X a part takes when the object faces left (width - X, the
horizontal flip toggled).

Each part becomes SNES objects, 16 x 16 or 32 x 32 (a 16-wide part 16 x 16 objects down its height, a 32 x 16 two
side by side, a 32 x 32 one, a 32 x 64 two), each with its own Y and X offset from the object's place and its own
flips, for both facings, so the run time only adds the object's place and its palette byte. A metasprite object (6
bytes): dy (signed), dx (signed, two bytes: a part's X reaches -32 - 127), the cell (the frame's graphics: bits 0-9 the
16 x 16 cell, the first of a 32 x 32's four; bound to an SNES tile at build time by the stage part's placement,
PLAN.md 4b), flags (bit 0 32 x 32, bit 6 flipped across, bit 7 flipped down, bit 5 the part's priority), the part's
palette (bits 0-3). Out: build/snes/port/<memory>-meta.json (the tables and counts).

--check: every frame, both facings, drawn the PC Engine's way (the SAT entry each part makes) and from its
metasprite, pixel by pixel as (cell, pixel in the cell): they must be the same.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.dirname(HERE))
import spritedefs as sd  # noqa: E402
import codemap  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "port")
MIRROR = 0x819F                 # SpriteMirrorWidth: 2 bytes (16 wide, 32 wide)
HT = {0: 16, 1: 32, 2: 64, 3: 64}


def view(memname):
    disc = codemap.Disc()
    mems = codemap.Memories(disc)
    for name, mem in mems.all():
        if name == memname:
            return sd.View(disc, mem, sd.BASE, sd.BASE + 0x0A, sd.BASE + 0x07, None)
    raise SystemExit("metasprite: no memory " + memname)


def parts_of(v, f):
    n = v.byte(f)
    return [[v.byte(f + 1 + 5 * k + i) for i in range(5)] for k in range(n)]


def sat_entry(part, left, mirror):
    """The SAT entry EmitObjectSprites makes from a part (as offsets from the object's place): y, x, hi, cell."""
    hi, yo, xo, plo, phi = part
    y = yo - 256 if yo >= 128 else yo
    w = 32 if hi & 1 else 16
    if left:
        hi ^= 0x08
        x = mirror[hi & 1] - xo
        x = x - 256 if x >= 128 else x
    else:
        x = xo - 256 if xo >= 128 else xo
    pat = ((phi & 0x70) >> 4) << 8 | plo
    return y, x, hi, pat >> 1, w


def objects(part, left, mirror):
    """The part's SNES objects: (dy, dx, cell, big, hflip, vflip), as sprites.s draws a SAT entry (SatEntry)."""
    y, x, hi, cell, w = sat_entry(part, left, mirror)
    h = HT[(hi >> 4) & 3]
    hf, vf = bool(hi & 8), bool(hi & 0x80)
    out = []
    if w == 16:
        if h == 32:
            cell &= ~2
        elif h == 64:
            cell &= ~6
        n = h // 16
        for k in range(n):
            pt = 2 * k if not vf else 2 * (n - 1 - k)
            out.append((y + 16 * k, x, cell + pt, False, hf, vf))
    else:
        cell &= ~1
        if h == 16:
            a, b = (cell + 1, cell) if hf else (cell, cell + 1)
            out += [(y, x, a, False, hf, vf), (y, x + 16, b, False, hf, vf)]
        elif h == 32:
            out.append((y, x, cell & ~3, True, hf, vf))
        else:
            c = cell & ~7
            top, bot = (c + 4, c) if vf else (c, c + 4)
            out += [(y, x, top, True, hf, vf), (y + 32, x, bot, True, hf, vf)]
    return out


def draw_pce(part, left, mirror, px):
    """The PC Engine's drawing of the SAT entry: each pixel (cell, cx, cy)."""
    y, x, hi, cell, w = sat_entry(part, left, mirror)
    h = HT[(hi >> 4) & 3]
    hf, vf = bool(hi & 8), bool(hi & 0x80)
    base = cell
    if w == 32:
        base &= ~1
    if h == 32:
        base &= ~2
    if h == 64:
        base &= ~6
    cols, rows = w // 16, h // 16
    for r in range(rows):
        for c in range(cols):
            cc = base + c + 2 * r
            sc = (cols - 1 - c) if hf else c
            sr = (rows - 1 - r) if vf else r
            for yy in range(16):
                for xx in range(16):
                    px[(x + 16 * sc + xx, y + 16 * sr + yy)] = (cc, 15 - xx if hf else xx, 15 - yy if vf else yy)


def draw_snes(obj, px):
    dy, dx, cell, big, hf, vf = obj
    n = 2 if big else 1
    for r in range(n):
        for c in range(n):
            cc = cell + c + 2 * r
            sc = (n - 1 - c) if hf else c
            sr = (n - 1 - r) if vf else r
            for yy in range(16):
                for xx in range(16):
                    px[(dx + 16 * sc + xx, dy + 16 * sr + yy)] = (cc, 15 - xx if hf else xx, 15 - yy if vf else yy)


def main():
    memname = sys.argv[sys.argv.index("--memory") + 1] if "--memory" in sys.argv else "stage00-R"
    v = view(memname)
    mirror = (v.byte(MIRROR), v.byte(MIRROR + 1))
    sets, report = {}, {"frames": 0, "parts": 0, "objects": 0, "most objects in a frame": 0, "checked": 0,
                       "differ": 0}
    for st in range(sd.SET_COUNT):
        p = v.word(sd.SPRITE_SETS + 2 * st)
        if not p or p >= 0xC000:
            continue
        frames = []
        for f in sd.table(v, p, 256)[1:]:
            if not 0x6000 <= f < 0xC000 or v.byte(f) is None or v.byte(f) > sd.SPRITE_BUDGET:
                frames.append(None)
                continue
            parts = parts_of(v, f)
            if any(None in pt or pt[0] & 0x46 for pt in parts):
                frames.append(None)
                continue
            fr = {}
            for left in (False, True):
                objs = []
                for pt in parts:
                    for o in objects(pt, left, mirror):
                        objs.append({"dy": o[0], "dx": o[1], "cell": o[2], "big": o[3], "hf": o[4], "vf": o[5],
                                     "pri": bool(pt[4] & 0x80), "pal": pt[4] & 15})
                fr["left" if left else "right"] = objs
                if "--check" in sys.argv:
                    for pt in parts:
                        a, b = {}, {}
                        draw_pce(pt, left, mirror, a)
                        for o in objects(pt, left, mirror):
                            draw_snes(o, b)
                        report["checked"] += 1
                        report["differ"] += a != b
            report["frames"] += 1
            report["parts"] += len(parts)
            report["objects"] += len(fr["right"])
            report["most objects in a frame"] = max(report["most objects in a frame"], len(fr["right"]))
            frames.append(fr)
        sets[st] = {"table": p, "frames": frames}
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, memname + "-meta.json"), "w") as f:
        json.dump({"mirror": mirror, "sets": sets, "report": report}, f)
    print("metasprite %s: %s" % (memname, json.dumps(report)))
    return 1 if report["differ"] else 0


if __name__ == "__main__":
    sys.exit(main())
