#!/usr/bin/env python3
"""bgfx_words.py -- the tilemap words a stage draws that are in none of a room's own screens (snes/engine/bgfx_NOTES.txt, NEEDS 5 of bg_map).

    python3 tools/snes/engine/bgfx_words.py [--stages 02,05,..]      (a report of the words per stage)

The game draws background cells besides the level map's blocks: tile scripts (DrawTileScript: the overlay's OverlayTileScripts at $8014 leads to a
group table, each group to a table of scripts; RunTileScript's ops, tile_script.s / bg_map_core.s RunTileScript), tile pieces and the objects that
draw a script by number (all of them reach the stage's script tables), and a few objects that write words from a table of their own (SPECIAL below).
`stage_words(m)` is the set of PC Engine words (palette << 12 | tile) of a loaded stage image `m` (tools/snes/assets/disc.py Memory after .stage()):
the words of every script of every group, the base attribute 0 (what the converted callers leave in zTemp04: none of them sets it), plus the SPECIAL tables.
The words are made the rule's way: the tile of a run, ascending, alternating or literal tile ORed with the attribute's high byte as the script sets it.
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))

# the banks the stage overlay's pointers lead into: the overlay at $8000 is bank 6B, the object code's two banks follow at $A000 and $C000 (disc.py BASE + 8, + 9)
WINDOW = {0x80: 0x6B, 0xA0: 0x70, 0xC0: 0x71}
SCRIPTS_PTR = 0x8014

# objects that write a table of tiles with a fixed attribute byte: (stage id, run address, length, attribute high byte): DrawColumnWhenReady161E
# (calls_b41.s: 32 tile bytes at 71:CDC5, each written with ST2 #$B1).
SPECIAL = [(0x0E, 0xCDC5, 32, 0xB1)]


def _byte(m, a):
    b = WINDOW.get((a >> 8) & 0xE0)
    if b is None:
        return None
    return m.bank[b][a & 0x1FFF]


def _word(m, a):
    lo, hi = _byte(m, a), _byte(m, a + 1)
    return None if lo is None or hi is None else lo | hi << 8


def script_words(m, start, attr=0, limit=4096):
    """The words one tile script at logical address `start` draws (the script's first two bytes are its address), RunTileScript's rules."""
    out = set()
    a = start + 2
    seen = 0
    while seen < limit:
        seen += 1
        op = _byte(m, a)
        if op is None:
            break
        a += 1
        if op == 0xFF:
            break
        if op == 0xFE:
            a += 2
        elif op == 0xF0:
            pass
        elif op == 0xE0:
            t = _word(m, a)
            if t is None or t == a - 1:
                break
            a = t
        elif op >= 0xD0:
            attr = (attr & 0xF0) | (op & 0x0F)
        elif op >= 0xC0:
            attr = (attr & 0x0F) | (op & 0x0F) << 4
        elif op == 0x00:
            out.add(_byte(m, a) | _byte(m, a + 1) << 8)
            a += 2
        elif op < 0x20:
            out.add(attr << 8 | _byte(m, a))
            a += 1
        elif op < 0x40:
            t = _byte(m, a)
            a += 1
            for i in range(op & 0x1F):
                out.add(attr << 8 | (t + i) & 0xFF)
        elif op < 0x80:
            t = _byte(m, a)
            a += 1
            up = op < 0x60
            n = op & 0x1F
            for _ in range(n):
                out.add(attr << 8 | t & 0xFF)
                t += 1 if up else -1
                up = not up
        else:
            for i in range(op & 0x3F):
                out.add(attr << 8 | _byte(m, a + i))
            a += op & 0x3F
    return out


def script_starts(m):
    """Every script's address of the stage overlay: OverlayTileScripts -> groups -> items (the tables are packed one after the other)."""
    p = _word(m, SCRIPTS_PTR)
    if p is None or not 0x8000 <= p < 0xE000:
        return []
    g0 = _word(m, p)
    if g0 is None or not p < g0 < p + 64:
        return []
    ngroups = (g0 - p) // 2
    starts = []
    for g in range(ngroups):
        table = _word(m, p + 2 * g)
        first = _word(m, table)
        if first is None or not table < first < table + 512:
            continue
        for i in range((first - table) // 2):
            s = _word(m, table + 2 * i)
            if s is not None and 0x8000 <= s < 0xE000:
                starts.append(s)
    return sorted(set(starts))


def stage_words(m, sid):
    words = set()
    for s in script_starts(m):
        words |= script_words(m, s)
    for stage, at, n, hi in SPECIAL:
        if stage == sid & 0x7F:
            for i in range(n):
                words.add(hi << 8 | _byte(m, at + i))
    return words


def main():
    import disc
    ap = argparse.ArgumentParser()
    ap.add_argument("--stages")
    a = ap.parse_args()
    ids = [int(x, 16) for x in a.stages.split(",")] if a.stages else [0, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14, 16]
    for sid in ids:
        m = disc.Memory()
        m.start()
        m.stage(sid & 0x7F, 0, bool(sid & 0x80))
        st = script_starts(m)
        w = stage_words(m, sid)
        print(f"stage {sid:02X}: {len(st)} scripts, {len(w)} words, tiles {len({x & 0xFFF for x in w})}, palettes {sorted({x >> 12 for x in w})}")


if __name__ == "__main__":
    main()
