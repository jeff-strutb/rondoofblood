#!/usr/bin/env python3
"""census.py -- the measured half of the SNES census: pcesnap's per-frame counts, worst frame per scene.

    python3 tools/snes/census.py        reads build/snes/census/*/census.csv, prints the table CENSUS.md carries

Runs (build/snes/census/<run>/s.txt): stage00 is the new-game run (build/rondo/runs/game1) with the census on from
the title on; jumpNN are the jump runs (build/rondo/runs/jumpNN: zStage poked to NN through the continue screen)
with the census on for their last 3,000 frames (1,500 standing, then 1,500 of seeded random play). A row is one
run's frames of one game mode ($2030) and stage ($2081), with the display on (VDC CR bit 6 or 7).

Counts are of SAT entries on the screen (pcesnap). SNES objects use the sizes 16x16 and 32x32: a PC Engine sprite
of 16x16 or 32x32 is one object, 16x32, 32x16 and 32x64 two, 16x64 four. The per-line columns are what the game
asks for: the PC Engine itself shows 16 16-pixel cells a line (32 slivers) and drops the rest.
"""
import csv
import glob
import os

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SIZES = ("s16x16", "s16x32", "s16x64", "s32x16", "s32x32", "s32x64")
OAM = {"s16x16": 1, "s16x32": 2, "s16x64": 4, "s32x16": 2, "s32x32": 1, "s32x64": 2}
MODES = {"04": "menus", "05": "stage", "06": "game over", "0A": "opening"}
# raster effects that rewrite sprite palette 0's colours 1-15 mid-frame (raster.s: 8, 14, 23, 25, 29)
FLATTEN = {0x08, 0x0E, 0x17, 0x19, 0x1D}


def groups(path):
    out = {}
    for r in csv.DictReader(open(path)):
        if not int(r["cr"], 16) & 0xC0:
            continue
        out.setdefault((r["game_mode"], r["stage"]), []).append(r)
    return out


def row(name, rs):
    n = lambda r, k: int(r[k])
    h = lambda r, k: int(r[k], 16)
    oam = lambda r: sum(OAM[s] * n(r, s) for s in SIZES)
    pop = lambda v: bin(v).count("1")
    worst = max(rs, key=oam)
    mx = lambda k: max(n(r, k) for r in rs)
    sizes = " ".join(f"{s[1:]}" for s in SIZES if mx(s))
    spal = max(rs, key=lambda r: n(r, "spr_palettes"))
    bgs = max(rs, key=lambda r: n(r, "bg_palettes_screen"))
    bgb = max(rs, key=lambda r: n(r, "bg_palettes_bat"))
    rasters = sorted({h(r, "raster_effect") for r in rs})
    flat = any(h(r, "raster_effect") in FLATTEN and h(r, "spr_pal_mask") & 1 for r in rs)
    union_s = union_b = 0
    for r in rs:
        union_s |= h(r, "spr_pal_mask")
        union_b |= h(r, "bg_pal_mask_bat")
    return {
        "name": name, "frames": len(rs),
        "sprites": (mx("sprites"), max(rs, key=lambda r: n(r, "sprites"))["frame"]),
        "oam": (oam(worst), worst["frame"]), "sizes": sizes,
        "spr_pal": (n(spal, "spr_palettes"), spal["frame"], pop(union_s)), "flatten": flat,
        "line": (mx("max_line_sprites"), mx("max_line_slivers"), mx("max_line_cells"), mx("max_line_snes_objects")),
        "cells": mx("sprite_cells"),
        "bg": (n(bgs, "bg_palettes_screen"), bgs["frame"], n(bgb, "bg_palettes_bat"), bgb["frame"], pop(union_b)),
        "ct": (mx("ct_bg_palettes"), mx("ct_spr_palettes")),
        "raster": " ".join("%d" % x for x in rasters if x),
    }


def main():
    base = os.path.join(TOP, "build", "snes", "census")
    rows = []
    # jump8N (zStage poked to $8N) never reach their stage: a continue from a stage with bit 7 restarts at
    # zStageRequested & $7F (ModeDead, game_mode.c), so those runs play stage 00 and are left out
    runs = [os.path.join(base, "stage00")] + sorted(d for d in glob.glob(os.path.join(base, "jump*"))
                                                    if not os.path.basename(d).startswith("jump8"))
    for d in runs:
        p = os.path.join(d, "census.csv")
        if not os.path.exists(p):
            continue
        for (mode, stage), rs in sorted(groups(p).items()):
            if len(rs) < 30:                                    # a mode's last frames before the next scene
                continue
            rows.append(row(f"{os.path.basename(d)} {MODES.get(mode, mode)} zStage {stage}", rs))
    print("| run, mode, stage | frames | sprites, most (frame) | SNES objects, most (frame) | sizes | "
          "sprite palettes in a frame, most (frame) / in the run | sprites / slivers / cells / SNES objects on a "
          "line, most | 16x16 pattern cells, most | BG palettes on the screen, most (frame) | BG palettes in "
          "the BAT, most (frame) / in the run | colour table palettes holding a colour (BG / sprite) | raster effects |")
    print("|---|---|---|---|---|---|---|---|---|---|---|---|")
    for r in rows:
        print(f"| {r['name']} | {r['frames']} | {r['sprites'][0]} ({r['sprites'][1]}) | {r['oam'][0]} ({r['oam'][1]}) "
              f"| {r['sizes']} | {r['spr_pal'][0]} ({r['spr_pal'][1]}) / {r['spr_pal'][2]}"
              f"{' + palette 0 split' if r['flatten'] else ''} | {' / '.join(map(str, r['line']))} | {r['cells']} | "
              f"{r['bg'][0]} ({r['bg'][1]}) | {r['bg'][2]} ({r['bg'][3]}) / {r['bg'][4]} | {r['ct'][0]} / {r['ct'][1]} "
              f"| {r['raster']} |")


if __name__ == "__main__":
    main()
