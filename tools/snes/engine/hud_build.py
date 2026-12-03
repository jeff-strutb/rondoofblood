#!/usr/bin/env python3
"""hud_build.py -- the in-game HUD on BG2 as run-time data (snes/engine/hud_frame.s reads it).

    python3 tools/snes/engine/hud_build.py [DUMPBASE ...] [--out build/snes/engine/hud]

DUMPBASE is a measure dump (default build/snes/measure/play_06_1/entered). tools/snes/assets/hudbg.py's machinery (the HUD
sprites found from the objects, laid as pixels, packed into SNES palettes by colour entry) converts the HUD of the dump's stage
into BG2 cells; this tool then asks the game's own drawing model (tools/snes/assets/hud.py) what each thing the game draws
into the HUD's pattern memory changes in the picture, and writes that as pixel patches:

  - a digit place 0-9 (the original's steps: stock 0-1, score 1-6, score to add 3-6, hearts 8-9) drawn with a value 0-15
    (Hud.draw: BlendStageTileRows' row of StageTileRows);
  - a health bar level 1-92 set or clear (Or/AndVramData $0F00 at SetHealthBarAddress's word).

The base picture is the HUD with every digit at 0 and the bar empty. A patch is the pixels one (place, value) or (level, state)
owns, as rows of a cell: cell, row, mask (bit 7 the left pixel), planes 0-3 (the SNES 4bpp tile bytes of the pixels under the mask).
Digits' and levels' pixels are disjoint (checked), so the run time lays a patch over its cell tile with
tile = (tile & ~mask) | planes, in any order.

Writes into the out directory: hud_data.inc (ca65 data included by snes/engine/hud_frame.s), hudtiles.bin (base tiles, tile 0 blank),
hudmap.bin (1024 words), hudpal.bin, hud.json (counts, sizes, cells, places, the other dumps' agreement).
"""
import argparse
import json
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
import background  # noqa: E402
import hud  # noqa: E402
import hudbg  # noqa: E402
import player  # noqa: E402
import room  # noqa: E402
import still  # noqa: E402
import video as vram_lists  # noqa: E402

PLACES = 10
VALUES = 16
LEVELS = 92                       # hud.HEALTH_FULL
MAP_W = 32
PRIORITY = 0x2000


def model(dumpbase):
    """(hud model, vram after the HUD's lists, colours, entries, vdc increment, ram)."""
    first, end, _ = hudbg.hud_entries(dumpbase)
    video = open(dumpbase + ".video", "rb").read()
    entries = [struct.unpack_from("<4H", video, still.SPRITES_AT + 8 * i) for i in range(first, end)]
    ram = hudbg.base_ram(dumpbase)
    stage, step, _, character = hudbg.dump_state(ram)
    m, _, vram, colours = background.section_view(stage, step, character)
    if ram[player.CHANNEL_KIND] == 0:
        v = vram_lists.Video(m, 0)
        m.on_call = None
        v.vram = vram
        vram_lists.run_numbered(v, m, player.Player(m).list_for(ram[player.OBJ_FRAME]))
    h = hud.Hud(m)
    h.apply(vram, colours, ram)
    inc = (1, 32, 64, 128)[(ram[hud.R["vdc_cr_hi"]] >> 3) & 3]
    return h, vram, colours, entries, inc, ram


def blank_state(h, vram, inc):
    """vram with every digit place at 0 and the health bar clear."""
    v = list(vram)
    for p in range(PLACES):
        h.draw(hud.Vdc(v, inc), p, 0)
    vdc = hud.Vdc(v, inc)
    for level in range(1, LEVELS + 1):
        vdc.set_addresses(h.bar_address(level))
        lo, hi = vdc.read()
        vdc.set_addresses(h.bar_address(level))
        vdc.write(lo, hi & 0xF0)
    return v


def pixels(entries, vram):
    return hudbg.lay(entries, vram)[0]


def convert(dumpbase):
    h, vram, colours, entries, inc, ram = model(dumpbase)
    base_vram = blank_state(h, vram, inc)
    base = pixels(entries, base_vram)

    digit = {}                    # (place, value) -> {(x, y): entry or None} over the place's footprint
    footprint = {p: set() for p in range(PLACES)}
    for p in range(PLACES):
        for val in range(VALUES):
            v = list(base_vram)
            try:
                h.draw(hud.Vdc(v, inc), p, val)
            except ValueError:
                continue
            c = pixels(entries, v)
            diff = {k for k in set(base) | set(c) if base.get(k) != c.get(k)}
            footprint[p] |= diff
            digit[(p, val)] = c
    bar = {}                      # level -> canvas with that level set
    barfoot = {}
    for level in range(1, LEVELS + 1):
        v = list(base_vram)
        vdc = hud.Vdc(v, inc)
        vdc.set_addresses(h.bar_address(level))
        lo, hi = vdc.read()
        vdc.set_addresses(h.bar_address(level))
        vdc.write(lo, hi | 0x0F)
        c = pixels(entries, v)
        barfoot[level] = {k for k in set(base) | set(c) if base.get(k) != c.get(k)}
        bar[level] = c

    owners = {}
    clashes = 0
    for name, fp in [(("d", p), footprint[p]) for p in range(PLACES)] + [(("b", l), barfoot[l]) for l in range(1, LEVELS + 1)]:
        for k in fp:
            if k in owners:
                clashes += 1
            owners[k] = name
    if clashes:
        raise ValueError(f"{clashes} pixels belong to more than one digit place or bar level: the patches would not be independent")

    # the entries each cell may hold
    need = {}
    for k, e in base.items():
        need.setdefault((k[0] // 8, k[1] // 8), set()).add(e)
    for (p, val), c in digit.items():
        for k in footprint[p]:
            e = c.get(k)
            need.setdefault((k[0] // 8, k[1] // 8), set())
            if e:
                need[(k[0] // 8, k[1] // 8)].add(e)
    for level, c in bar.items():
        for k in barfoot[level]:
            e = c.get(k)
            need.setdefault((k[0] // 8, k[1] // 8), set())
            if e:
                need[(k[0] // 8, k[1] // 8)].add(e)
    bins = [sorted(b) for b in room.fewest([s for s in need.values() if s] or [set()])]
    if len(bins) > 8:
        raise ValueError(f"the HUD needs {len(bins)} palettes")
    cell_bin = {}
    for c, s in need.items():
        cell_bin[c] = next(i for i, b in enumerate(bins) if s <= set(b)) if s else 0
    cells = sorted(need)
    index = {c: i for i, c in enumerate(cells)}           # cell number; its tile is number + 1

    def idx(c, e):
        return 0 if not e else bins[cell_bin[c]].index(e) + 1

    def tilebytes(c, canvas):
        rows = [[idx(c, canvas.get((c[0] * 8 + x, c[1] * 8 + y))) for x in range(8)] for y in range(8)]
        return background.snes_tile(rows)

    base_tiles = [tilebytes(c, base) for c in cells]

    def patch(canvas, fp):
        out = []
        grouped = {}
        for (x, y) in fp:
            grouped.setdefault(((x // 8, y // 8), y % 8), []).append(x % 8)
        for (c, row), xs in sorted(grouped.items(), key=lambda t: (index[t[0][0]], t[0][1])):
            mask = 0
            planes = [0, 0, 0, 0]
            for x in xs:
                bit = 0x80 >> x
                mask |= bit
                e = canvas.get((c[0] * 8 + x, c[1] * 8 + row))
                i = idx(c, e)
                for pl in range(4):
                    if i >> pl & 1:
                        planes[pl] |= bit
            out.append((index[c], row, mask, *planes))
        return out

    digit_patches = {(p, val): patch(c, footprint[p]) for (p, val), c in digit.items()}
    bar_set = {l: patch(bar[l], barfoot[l]) for l in range(1, LEVELS + 1)}
    bar_clear = {l: patch(base, barfoot[l]) for l in range(1, LEVELS + 1)}

    palette_base = 8 - len(bins)
    tilemap = [0] * (MAP_W * MAP_W)
    for c, i in index.items():
        if need[c] or any(k // 8 == c for k in ()):
            tilemap[c[1] * MAP_W + c[0]] = (i + 1) | (palette_base + cell_bin[c]) << 10 | PRIORITY
    cgram = [0] * (16 * len(bins))
    for k, b in enumerate(bins):
        for j, e in enumerate(b, 1):
            col = colours[256 + e[0] * 16 + e[1]]
            cgram[k * 16 + j] = background.snes_colour(col or 0)
    meta = {
        "dumpbase": dumpbase, "cells": [list(c) for c in cells], "palettes": len(bins), "palette_base": palette_base,
        "places": {str(p): sorted({(x // 8, y // 8) for x, y in footprint[p]}) for p in range(PLACES)},
        "bar_cells": sorted({(x // 8, y // 8) for l in barfoot for x, y in barfoot[l]}),
        "snes_to_pce": [[f"{256 + p * 16 + i:03X}" for p, i in b] for b in bins],
    }
    return base_tiles, tilemap, cgram, digit_patches, bar_set, bar_clear, meta


def emit(out, base_tiles, tilemap, cgram, digit_patches, bar_set, bar_clear, meta):
    os.makedirs(out, exist_ok=True)
    blob = bytes(32) + b"".join(base_tiles)
    open(os.path.join(out, "hudtiles.bin"), "wb").write(blob)
    open(os.path.join(out, "hudmap.bin"), "wb").write(b"".join(w.to_bytes(2, "little") for w in tilemap))
    open(os.path.join(out, "hudpal.bin"), "wb").write(b"".join(w.to_bytes(2, "little") for w in cgram))
    lines = ["; generated by tools/snes/engine/hud_build.py: do not edit",
             f"HUD_CELLS = {len(base_tiles)}", f"HUD_PAL_N = {meta['palettes']}", f"HUD_PAL_BASE = {meta['palette_base']}",
             f"HUD_LEVELS = {LEVELS}", "", "HudBaseTiles:"]
    for i in range(0, len(base_tiles)):
        lines.append("    .byte " + ",".join(f"${b:02X}" for b in base_tiles[i]))
    lines += ["HudPalette:"]
    lines.append("    .word " + ",".join(f"${w:04X}" for w in cgram))
    lines += ["HudMapWords:"]
    for r in range(MAP_W):
        lines.append("    .word " + ",".join(f"${w:04X}" for w in tilemap[r * MAP_W:(r + 1) * MAP_W]))
    # patch pool
    pool, ptr = [], {}

    def add(name, patches):
        ptr[name] = len(pool)
        pool.append(len(patches))
        for p in patches:
            pool.extend(p)
    for p in range(PLACES):
        for val in range(VALUES):
            add(("d", p, val), digit_patches.get((p, val), []))
    for l in range(1, LEVELS + 1):
        add(("s", l), bar_set[l])
        add(("c", l), bar_clear[l])
    lines += ["HudDigitPtr:"]
    for p in range(PLACES):
        lines.append("    .word " + ",".join(f"HudPatches+{ptr[('d', p, v)]}" for v in range(VALUES)))
    lines += ["HudBarSetPtr:", "    .word 0"]
    for l in range(1, LEVELS + 1):
        lines.append(f"    .word HudPatches+{ptr[('s', l)]}")
    lines += ["HudBarClearPtr:", "    .word 0"]
    for l in range(1, LEVELS + 1):
        lines.append(f"    .word HudPatches+{ptr[('c', l)]}")
    lines += ["HudPatches:"]
    for i in range(0, len(pool), 32):
        lines.append("    .byte " + ",".join(f"${b:02X}" for b in pool[i:i + 32]))
    lines.append("HudDataEnd:")
    open(os.path.join(out, "hud_data.inc"), "w").write("\n".join(lines) + "\n")
    meta["bytes"] = {"tiles": len(blob), "patches": len(pool), "pointers": 2 * (PLACES * VALUES + 2 * (LEVELS + 1)),
                     "map": 2048, "palette": 2 * len(cgram)}
    json.dump(meta, open(os.path.join(out, "hud.json"), "w"), indent=1)
    return meta


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("dumps", nargs="*")
    ap.add_argument("--out", default=os.path.join(TOP, "build", "snes", "engine", "hud"))
    a = ap.parse_args()
    dumps = a.dumps or [os.path.join(TOP, "build", "snes", "measure", "play_06_1", "entered")]
    res = convert(dumps[0])
    meta = emit(a.out, *res)
    same = []
    for d in dumps[1:]:
        try:
            other = convert(d)[-1]
            same.append((d, other["cells"] == meta["cells"] and other["places"] == meta["places"]))
        except ValueError as e:
            same.append((d, f"refused: {e}"))
    meta["others"] = [[d, str(s)] for d, s in same]
    json.dump(meta, open(os.path.join(a.out, "hud.json"), "w"), indent=1)
    print(f"hud: {len(meta['cells'])} cells, {meta['palettes']} palettes from {meta['palette_base']}, bytes {meta['bytes']}, others {meta['others']}")


if __name__ == "__main__":
    main()
