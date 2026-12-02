#!/usr/bin/env python3
"""roomcheck.py -- prove a room's converted background on bsnes against the original's picture.

    python3 tools/snes/roomcheck.py STAGE STEP ENTRY DUMPBASE [--out DIR] [--pack mixed]

STAGE and ENTRY are hex; DUMPBASE is a `dump` and `shot` of tools/snes/measure taken in that room
(DUMPBASE.video, DUMPBASE.ram, DUMPBASE.ppm). The room is converted twice by
tools/snes/assets/room.py: from the disc alone, and with DUMPBASE's video memory and colours
(--from-dump). For each, the screens the original's view touches are laid into the background test
cartridge's 64 by 64 map, built (tools/snes/build.py --show), run on bsnes by snesbox, and the
picture compared with DUMPBASE.ppm by tools/snes/piccmp.py, leaving out every sprite's box exactly
as tools/snes/bgcheck.py does (its sprite_boxes).

The view:

  - the scroll is the original's registers, read as bgcheck reads them: HOFS = BXR mod 512 and
    VOFS = (BYR - 1) mod 512, so that the SNES's first line shows background row BYR mod 512;
  - the registers hold the view's place only modulo the 512 by 512 tilemap, so its place in the
    level is taken as the X (and Y) with that remainder nearest the scroll position in the dump's
    RAM (ScrollXHiScreen $3E96 * 256 + ScrollXLo $3E08; ScrollYHiScreen $3E8E * 256 + ScrollYLo
    $3E20; the lower on a tie);
  - the map cells the 256 by 224 view touches are laid as background.py lays them: the room's
    screen of cell (column, row) in quadrant (column & 1, row & 1), from room.py's screens.bin;
    a cell of the room's rectangle that holds 0 is left blank, as background.py leaves it;
  - a cell outside the room's rectangle (meta.json's "rectangle") is said, left blank, and its
    pixels are left out of the comparison as a sprite's box is: only the columns and rows of the
    picture inside the rectangle's cells are compared;
  - a room of more than 8 palettes has the palettes the laid words use given the cartridge's 8 in
    ascending order; when the view needs more than 8 it cannot be shown and is not compared.

The dump must have the background on (the control register, register 2, bit 7) and no raster
effect (zRasterEffect, RAM $2045, 0): a band changes the view part way down, which this view does
not model. Either refuses with exit 2.

The test cartridge's path is fixed by build.py (build/snes/bgshow.sfc, made in build/snes/show/),
so each build runs under an exclusive lock on build/snes/show.lock and the cartridge is copied into
the run's own directory before the lock is let go; runs can then go in parallel.

Prints, for each conversion, the cells laid, the pixels compared and those that differ, with the
columns and rows they lie in. Writes DIR/result.json (both conversions' counts). Exit 1 when the
from-dump conversion differs anywhere, could not be shown, or had no pixel left to compare (the
whole view outside the rectangle or under sprites), 2 when the dump is refused, 0 otherwise. Its files go to DIR, by default build/snes/roomcheck/STAGE_STEP_ENTRY/.

With --pack mixed, room.py is run with --pack mixed (its palettes packed by entry only for the
entries writers.py finds written in play, by colour for the rest) and DIR defaults to
build/snes/roomcheck/STAGE_STEP_ENTRY_mixed/; result.json then also holds "pack": "mixed".
Without it nothing changes.
"""
import argparse
import fcntl
import json
import os
import shutil
import struct
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bgcheck  # noqa: E402
import piccmp  # noqa: E402

VIEW_W, VIEW_H = 256, 224
RAM_ZP = 32 * 8192              # bank $F8 in a .ram dump: byte $20xx at RAM_ZP + xx
RASTER_EFFECT = 0x45
SCROLL_X_SCREEN, SCROLL_X_LO = 0x1E96, 0x1E08
SCROLL_Y_SCREEN, SCROLL_Y_LO = 0x1E8E, 0x1E20
LOCK = os.path.join(TOP, "build", "snes", "show.lock")


def place(register, near):
    """The level position with remainder `register` mod 512 nearest `near` (the lower on a tie)."""
    base = near - (near - register) % 512
    return base if near - base <= base + 512 - near else base + 512


def view(base):
    """The dump's scroll registers, control register, raster effect, and the view's level place."""
    video = open(base + ".video", "rb").read()
    ram = open(base + ".ram", "rb").read()[RAM_ZP:RAM_ZP + 8192]
    cr, bxr, byr = (struct.unpack_from("<I", video, bgcheck.REGISTERS_AT + 4 * r)[0] for r in (2, 4, 5))
    x = place(bxr % 512, ram[SCROLL_X_SCREEN] * 256 + ram[SCROLL_X_LO])
    y = place(byr % 512, ram[SCROLL_Y_SCREEN] * 256 + ram[SCROLL_Y_LO])
    return video, cr, bxr, byr, ram[RASTER_EFFECT], x, y


def lay(data, x, y):
    """The 64 x 64 map and palettes of the view at level (x, y) from room.py's output in `data`:
    (map words, palette words or None when the view needs more than 8, cells laid, cells outside
    the rectangle, palettes the view uses)."""
    meta = json.load(open(os.path.join(data, "meta.json")))
    raw = open(os.path.join(data, "screens.bin"), "rb").read()
    screens = {s["screen"]: [raw[2048 * k + 2 * i] | raw[2048 * k + 2 * i + 1] << 8 for i in range(1024)]
               for k, s in enumerate(meta["screens"])}
    at = {tuple(c): s["screen"] for s in meta["screens"] for c in s["cells"]}
    r = meta["rectangle"]
    laid, outside, tilemap = [], [], [0] * 4096
    for row in sorted({y >> 8, (y + VIEW_H - 1) >> 8}):
        for col in sorted({x >> 8, (x + VIEW_W - 1) >> 8}):
            if not (r["x_min"] <= col <= r["x_max"] and r["y_min"] <= row <= r["y_max"]):
                outside.append((col, row))
                continue
            n = at.get((col, row))
            laid.append((col, row, n or 0))
            if n:
                for i, w in enumerate(screens[n]):
                    tilemap[((row & 1) * 2 + (col & 1)) * 0x400 + i] = w
    pal = open(os.path.join(data, "palette.bin"), "rb").read()
    words = [pal[2 * i] | pal[2 * i + 1] << 8 for i in range(len(pal) // 2)]
    used = sorted({w >> 10 for w in tilemap if w})
    if meta["palettes"] <= 8:
        return tilemap, words[:128], laid, outside, used
    if len(used) > 8:
        return tilemap, None, laid, outside, used
    slot = {p: k for k, p in enumerate(used)}
    cgram = [0] * 128
    cgram[0] = words[0]
    for p, k in slot.items():
        cgram[k * 16 + 1:k * 16 + 16] = words[p * 16 + 1:p * 16 + 16]
    return [(w & 0x3FF) | slot[w >> 10] << 10 if w else 0 for w in tilemap], cgram, laid, outside, used


def show(data, show_dir, tilemap, cgram, x, y):
    """Build the test cartridge from the laid map and run it on bsnes: the picture's path."""
    os.makedirs(show_dir, exist_ok=True)
    shutil.copyfile(os.path.join(data, "tiles.bin"), os.path.join(show_dir, "tiles.bin"))
    open(os.path.join(show_dir, "map.bin"), "wb").write(b"".join(w.to_bytes(2, "little") for w in tilemap))
    open(os.path.join(show_dir, "palette.bin"), "wb").write(b"".join(w.to_bytes(2, "little") for w in cgram))
    with open(os.path.join(show_dir, "meta.json"), "w") as f:
        json.dump({"hofs": x % 512, "vofs": (y - 1) % 512}, f)
        f.write("\n")
    rom = os.path.join(show_dir, "bgshow.sfc")
    with open(LOCK, "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        bgcheck.run([os.path.join(TOP, "tools", "snes", "build.py"), "--show", show_dir])
        shutil.copyfile(os.path.join(TOP, "build", "snes", "bgshow.sfc"), rom)
    script = os.path.join(show_dir, "show.txt")
    with open(script, "w") as f:
        f.write(f"wait {bgcheck.FRAMES}\nshot show\n")
    bgcheck.run([os.path.join(TOP, "build", "snes", "tools", "snesbox"),
                 "--core", os.path.join(TOP, "tools", "toolchains", "bsnes", "bsnes_libretro.dylib"),
                 "--rom", rom, "--script", script, "--out", show_dir])
    return os.path.join(show_dir, "show.ppm")


def one(stage, step, entry, base, out, dump, video, x, y, packing="entry"):
    data = os.path.join(out, "dump" if dump else "disc")
    cmd = [os.path.join(TOP, "tools", "snes", "assets", "room.py"), f"{stage:02X}", str(step), f"{entry:02X}",
           "--out", data] + (["--pack", packing] if packing != "entry" else [])
    sys.stdout.write(bgcheck.run(cmd + (["--from-dump", base] if dump else [])))
    meta = json.load(open(os.path.join(data, "meta.json")))
    tilemap, cgram, laid, outside, used = lay(data, x, y)
    res = {"palettes": meta["palettes"], "palettes_by_colour": meta["palettes_by_colour"], "tiles": meta["tiles"],
           "beyond_record": meta["beyond_record"], "laid": laid, "outside": outside, "view_palettes": len(used)}
    if cgram is None:
        return dict(res, shown=False)
    boxes = bgcheck.sprite_boxes(video)
    for col, row in outside:
        x0, y0 = col * 256 - x, row * 256 - y
        boxes.append((x0, y0, x0 + 256, y0 + 256))
    ppm = show(data, data + "_show", tilemap, cgram, x, y)
    compared = sum(1 for yy in range(VIEW_H) for xx in range(VIEW_W) if not piccmp.ignored(boxes, xx, yy))
    bad = piccmp.compare(piccmp.pce_levels(base + ".ppm"), piccmp.snes_levels(ppm), 3, 0, VIEW_H, boxes)
    where = None
    if bad:
        xs, ys = [b[0] for b in bad], [b[1] for b in bad]
        where = [min(xs), max(xs), min(ys), max(ys)]
    return dict(res, shown=True, compared=compared, differ=len(bad), where=where, first=[list(b[:2]) for b in bad[:10]])


def main():
    ap = argparse.ArgumentParser(description="prove a room's converted background on bsnes")
    ap.add_argument("stage")
    ap.add_argument("step", type=int)
    ap.add_argument("entry")
    ap.add_argument("base")
    ap.add_argument("--out")
    ap.add_argument("--pack", choices=("entry", "mixed"), default="entry")
    a = ap.parse_args()
    stage, step, entry, base = int(a.stage, 16), a.step, int(a.entry, 16), a.base
    out = a.out or os.path.join(TOP, "build", "snes", "roomcheck", f"{stage:02X}_{step}_{entry:02X}"
                                + ("_mixed" if a.pack == "mixed" else ""))
    os.makedirs(out, exist_ok=True)
    video, cr, bxr, byr, effect, x, y = view(base)
    name = f"roomcheck {stage:02X} step {step} entry {entry:02X}"
    if not cr & 0x80:
        print(f"{name}: the control register is ${cr:04X}, the background is off: refused")
        return 2
    if effect:
        print(f"{name}: raster effect {effect} in the dump: refused")
        return 2
    print(f"{name}: BXR {bxr}, BYR {byr}; the view at level ({x}, {y})")
    results = {"stage": stage, "step": step, "entry": entry, "dumpbase": base, "x": x, "y": y}
    if a.pack != "entry":
        results["pack"] = a.pack
    failed = False
    for dump in (False, True):
        r = one(stage, step, entry, base, out, dump, video, x, y, a.pack)
        what = "from the dump" if dump else "from the disc"
        results["dump" if dump else "disc"] = r
        cells = ", ".join(f"({c}, {w}) screen {n}" for c, w, n in r["laid"])
        print(f"{name} {what}: cells laid {cells or 'none'}"
              + "".join(f"; cell ({c}, {w}) is outside the room's rectangle, left out" for c, w in r["outside"]))
        if not r["shown"]:
            print(f"{name} {what}: the view uses {r['view_palettes']} of the room's {r['palettes']} palettes, "
                  f"more than the cartridge's 8: not compared")
            failed |= dump
            continue
        print(f"{name} {what}: {r['compared']} pixels compared, {r['differ']} differ"
              + (" in columns %d-%d, rows %d-%d" % tuple(r["where"]) if r["where"] else ""))
        if dump and (r["differ"] or not r["compared"]):
            failed = True
            if not r["compared"]:
                print(f"{name} {what}: no pixel compared, nothing proved")
    with open(os.path.join(out, "result.json"), "w") as f:
        json.dump(results, f, indent=1)
        f.write("\n")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
