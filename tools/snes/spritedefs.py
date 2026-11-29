#!/usr/bin/env python3
"""spritedefs.py -- the static half of the SNES census: every stage's sprite definitions, read
from the disc through the code map's memories. Nothing is run.

Sprites (layer_draw.s, EmitObjectSprites 00D1:066 and WriteObjectSprites 00D1:000). The frame interrupt maps
MPR3 = base+$00, MPR4 = base+$0A, MPR5 = base+$07 (interrupt.s, before OverlayEntry0) and the overlay at $8000
in MPR4 draws the objects: an object's sprite set indexes SpriteSetTable ($81A3, a word a set: the set's table of
frame pointers), its frame indexes that table (a word a frame; frame 0 is no frame), and a frame is a count and
five bytes a part: the SAT word 3 high byte (bit 0 CGX, bits 4-5 CGY, bit 3 X flip, bit 7 Y flip), the Y and X
offsets, the pattern's low byte, and a byte with the pattern's high bits (4-6), the priority (7) and the palette
(0-3; the object's palette byte replaces or adds to it, so the part's own is not always the one shown). The
frame interrupt draws at most 63 sprites (WriteObjectSprites' budget $3F).

A set's frame table is read up to the first frame it points at (the tables lie before their frames); a pointer
into $C000-$DFFF (MPR6, which the interrupt does not set before the draw) is counted as unresolved, not read.

A frame whose part has a flag bit the SAT does not have (1, 2 or 6) or a count over 63 is counted as unread:
the table bound then ran past the set's pointers into other data, and that memory's numbers are not exact.

Not here: the palette lists. Which bank holds the stage overlay's $9400 list pointers while the palette effects
run is not established by this reading (in every stage memory the code map gives, MPR4 = base+$04 at $9400
holds the character scene's sector $01C3, the same in all stages), so they are not walked.

    python3 tools/snes/spritedefs.py        writes build/snes/static/spritedefs.json and prints a table
"""
import collections
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
RONDO = os.environ.get("RONDO", os.path.join(os.path.dirname(TOP), "rondoofblood"))
sys.path.insert(0, os.path.join(RONDO, "tools", "rondo"))
import codemap  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "static")
BASE = codemap.BASE
SPRITE_SETS, SET_COUNT, SPRITE_BUDGET = 0x81A3, 9, 63
SIZE_NAMES = {(0, 0): "16x16", (0, 1): "16x32", (0, 2): "16x64", (0, 3): "16x64",
              (1, 0): "32x16", (1, 1): "32x32", (1, 2): "32x64", (1, 3): "32x64"}
OAM = {"16x16": 1, "16x32": 2, "16x64": 4, "32x16": 2, "32x32": 1, "32x64": 2}


class View:
    """A memory seen through four MPRs for $6000-$DFFF (None: not fixed)."""

    def __init__(self, disc, mem, mpr3, mpr4, mpr5, mpr6):
        self.buf, self.mem = disc.buf, mem
        self.mpr = {3: mpr3, 4: mpr4, 5: mpr5, 6: mpr6}

    def byte(self, a):
        pb = self.mpr.get(a >> 13)
        if pb is None:
            return None
        d = self.mem.at(pb, a & 0x1FFF)
        return None if d < 0 else self.buf[d]

    def word(self, a):
        lo, hi = self.byte(a), self.byte(a + 1)
        return None if lo is None or hi is None else lo | hi << 8


def table(view, at, limit):
    """Words from at, up to the first word that points past at into the same table's memory, or limit."""
    out, end = [], at + 2 * limit
    i = 0
    while at + 2 * i < end and i < limit:
        w = view.word(at + 2 * i)
        if w is None:
            break
        out.append(w)
        if at < w < end and view.byte(w) is not None:
            end = w
        i += 1
    return out


def sprites(view):
    sizes, pals = collections.Counter(), collections.Counter()
    frames = parts_max = oam_max = bad = unresolved = 0
    seen = set()
    for s in range(SET_COUNT):
        p = view.word(SPRITE_SETS + 2 * s)
        if not p:
            continue
        if p >= 0xC000:
            unresolved += 1
            continue
        for f in table(view, p, 256)[1:]:                                       # frame 0 is no frame
            if f in seen or not 0x6000 <= f < 0xC000:
                unresolved += f >= 0xC000
                continue
            n = view.byte(f)
            if n is None or n > SPRITE_BUDGET:
                bad += 1
                continue
            seen.add(f)
            frames += 1
            oam = 0
            for k in range(n):
                part = [view.byte(f + 1 + 5 * k + i) for i in range(5)]
                if None in part or part[0] & 0x46:
                    bad += 1
                    break
                name = SIZE_NAMES[(part[0] & 1, (part[0] >> 4) & 3)]
                sizes[name] += 1
                pals[part[4] & 15] += 1
                oam += OAM[name]
            parts_max = max(parts_max, n)
            oam_max = max(oam_max, oam)
    return {"frames": frames, "parts_max": parts_max, "snes_objects_max": oam_max, "sizes": dict(sizes),
            "part_palettes": sorted(pals), "unread": bad, "unresolved": unresolved}


def main():
    disc = codemap.Disc()
    mems = codemap.Memories(disc)
    res = {}
    for name, mem in mems.all():
        if not (name.startswith("stage") or name.startswith("secret")) or not name.endswith("-R"):
            continue
        sv = View(disc, mem, BASE, BASE + 0x0A, BASE + 0x07, None)
        res[name[:-2]] = sprites(sv)
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, "spritedefs.json"), "w") as f:
        json.dump(res, f, indent=1, sort_keys=True)
    print("| memory | frames | parts, most in a frame | SNES objects, most in a frame | sizes (parts) | part palettes "
          "| unread / unresolved |")
    print("|---|---|---|---|---|---|---|")
    for k, s in res.items():
        print(f"| {k} | {s['frames']} | {s['parts_max']} | {s['snes_objects_max']} | "
              + " ".join(f"{z}:{n}" for z, n in sorted(s["sizes"].items()))
              + f" | {' '.join('%X' % x for x in s['part_palettes'])} | {s['unread']} / {s['unresolved']} |")
    return 0


if __name__ == "__main__":
    sys.exit(main())
