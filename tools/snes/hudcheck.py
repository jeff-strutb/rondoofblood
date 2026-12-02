#!/usr/bin/env python3
"""hudcheck.py -- prove a whole still frame with the HUD on BG2 on bsnes against the original's picture.

    python3 tools/snes/hudcheck.py STAGE STEP DUMPBASE [--out DIR]

STAGE is hex; DUMPBASE is a `dump` and `shot` of tools/snes/measure (DUMPBASE.ram, .video, .ppm)
taken in that section step. The room is the dump's own entry (base RAM $2083) and must match STAGE
and STEP ($2081 bits 0-6, $2082). The frame is converted twice: from the disc and the game's state,
and with DUMPBASE's video memory and colours (--from-dump). Each conversion is three parts in one
test cartridge (snes/test/hudshow.s), on the layers docs/rondo/SNES_PLAN.md section 8.1 rules for
Mode 1:

  - the playfield on BG1 at low priority: tools/snes/assets/room.py's conversion of the room, laid
    at the dump's view by tools/snes/roomcheck.py (its view() and lay(): the scroll is the
    original's registers, the screens the view touches in their quadrants). Only the BG1 palettes
    and tiles the laid map uses are kept, renumbered from 0 in ascending order;
  - the sprites other than the HUD's as OBJ: tools/snes/assets/still.py's conversion of a copy of
    DUMPBASE.video whose picture sprite table has the HUD's entries cleared (x and y 0: an unused
    entry, which still.py skips), DUMPBASE.ram unchanged (a symbolic link): priority 2 where the
    original's attribute bit 7 is set, else 1;
  - the HUD on BG2 at high priority: tools/snes/assets/hudbg.py, its palettes right after BG1's.
    Which entries are the HUD's is hudbg.py's proof from the objects (slots 85-87, kind 0).

BG1's palettes and the HUD's share CGRAM 0-127: BG1's n first (colour 0 the backdrop), then the
HUD's. More than 8 between them fails the frame.

The cartridge is assembled from snes/boot/header.s, sa1.s and ports.s and snes/test/hudshow.s with
the pinned ca65 and linked by snes/test/hudshow.cfg with ld65, exactly as tools/snes/build.py's
show() does for bgshow, but in this run's own directory, then padded and checksummed by build.py's
finish(); it is run on bsnes by snesbox (wait 10 frames, shot), and the picture compared with
DUMPBASE.ppm by tools/snes/piccmp.py over the whole 256 x 224 (the original's rows 3 to 226),
nothing left out; of the differing pixels it also says how many lie in the HUD's sprites' boxes.
Every process has a time limit (subprocess timeout).

For the proof that sprites meeting the HUD are behind it, it also counts, from the from-dump
patterns, the pixels of the non-HUD sprites (all, priority bit set or not) inside the HUD's
sprites' boxes, and those under a HUD pixel that is not transparent.

The dump is refused (exit 2) when the background is off or a raster effect runs (zRasterEffect,
RAM $2045, not 0; roomcheck.py's rule), when a cell of the view is outside the room's rectangle
(the whole picture could not be laid), or when hudbg.py cannot tell the HUD's entries. Exit 1 when
the from-dump picture differs anywhere or the frame does not fit; 0 otherwise. Writes
DIR/result.json; DIR is by default build/snes/hudshow/RUN, RUN the dump's path under
build/snes/measure with / as _.
"""
import argparse
import json
import os
import shutil
import struct
import subprocess
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "assets"))
import build  # noqa: E402
import hudbg  # noqa: E402
import piccmp  # noqa: E402
import room  # noqa: E402
import roomcheck  # noqa: E402
import still  # noqa: E402

FRAMES = 10
ROWS = 224
LIMIT = 600                     # seconds, any one process
BG1_TILES_MAX = 0x3000 // 16    # $0000-$2FFF words
SNESBOX = os.path.join(TOP, "build", "snes", "tools", "snesbox")
CORE = os.path.join(TOP, "tools", "toolchains", "bsnes", "bsnes_libretro.dylib")


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=LIMIT)
    if r.returncode != 0:
        sys.exit(f"hudcheck: {' '.join(cmd)} failed\n{r.stdout}{r.stderr}")
    return r.stdout


def words(ws):
    return b"".join(w.to_bytes(2, "little") for w in ws)


def bg1(stage, step, entry, character, base, data, x, y):
    """Layer 1: (tiles bytes, 64 x 64 map words, palette words of its n palettes, n, room meta)."""
    tiles, screens, cgram, meta = room.convert(stage, step, entry, character, base)
    os.makedirs(data, exist_ok=True)
    open(os.path.join(data, "tiles.bin"), "wb").write(tiles)
    open(os.path.join(data, "screens.bin"), "wb").write(words(w for s in screens for w in s))
    open(os.path.join(data, "palette.bin"), "wb").write(words(cgram))
    with open(os.path.join(data, "meta.json"), "w") as f:
        json.dump(meta, f, indent=1)
    tilemap, pal, laid, outside, _ = roomcheck.lay(data, x, y)
    if outside:
        raise LookupError(f"cells {outside} of the view are outside the room's rectangle: the picture cannot be laid whole")
    if pal is None:
        raise LookupError("the view needs more than 8 of the room's palettes")
    used = sorted({w >> 10 & 7 for w in tilemap if w})
    slot = {p: k for k, p in enumerate(used)}
    numbers = sorted({w & 0x3FF for w in tilemap if w & 0x3FF})
    renumber = {t: k + 1 for k, t in enumerate(numbers)}
    if len(numbers) + 1 > BG1_TILES_MAX:
        raise ValueError(f"the view uses {len(numbers) + 1} tiles, more than layer 1's {BG1_TILES_MAX}")
    out_tiles = bytes(32) + b"".join(tiles[32 * t:32 * t + 32] for t in numbers)
    out_map = [(renumber.get(w & 0x3FF, 0) | slot[w >> 10 & 7] << 10) if w else 0 for w in tilemap]
    out_pal = [0] * (16 * len(used))
    out_pal[0] = pal[0]
    for p, k in slot.items():
        out_pal[k * 16 + 1:k * 16 + 16] = pal[p * 16 + 1:p * 16 + 16]
    return out_tiles, out_map, out_pal, len(used), dict(meta, laid=laid)


def sprites_without_hud(stage, step, character, base, first, end, work, dump):
    """still.py's OBJ for the picture's table with entries first to end - 1 cleared."""
    os.makedirs(work, exist_ok=True)
    fbase = os.path.join(work, "nohud")
    video = bytearray(open(base + ".video", "rb").read())
    for i in range(first, end):
        video[still.SPRITES_AT + 8 * i:still.SPRITES_AT + 8 * i + 8] = bytes(8)
    open(fbase + ".video", "wb").write(video)
    if os.path.lexists(fbase + ".ram"):
        os.remove(fbase + ".ram")
    os.symlink(os.path.abspath(base + ".ram"), fbase + ".ram")
    return still.convert(stage, step, fbase, character, dump)


def cartridge(data, inc):
    """Assemble, link, pad and checksum hudshow in `data`: the .sfc's path."""
    with open(os.path.join(data, "hudshow.inc"), "w") as f:
        f.write(inc)
    objs = []
    for s in ("boot/header.s", "boot/sa1.s", "boot/ports.s", "test/hudshow.s"):
        o = os.path.join(data, s.replace("/", "_")[:-2] + ".o")
        run([build.CA65, "--cpu", "65816", "-I", os.path.join(build.SRC, "include"), "-I", data,
             "--bin-include-dir", data, "-o", o, os.path.join(build.SRC, s)])
        objs.append(o)
    image = os.path.join(data, "hudshow.bin")
    run([build.LD65, "-C", os.path.join(build.SRC, "test", "hudshow.cfg"), "-m", os.path.join(data, "hudshow.map"),
         "-o", image] + objs)
    sfc = os.path.join(data, "hudshow.sfc")
    build.finish(image, sfc)
    return sfc


def one(stage, step, entry, character, base, out, dump, x, y, first, end):
    data = os.path.join(out, "dump" if dump else "disc")
    if os.path.isdir(data):
        shutil.rmtree(data)
    os.makedirs(data)
    tiles, tilemap, bgpal, n, rmeta = bg1(stage, step, entry, character, base if dump else None,
                                          os.path.join(data, "room"), x, y)
    htiles, hmap, hpal, hmeta = hudbg.convert(base, dump, n)
    obj, oam, objpal, smeta = sprites_without_hud(stage, step, character, base, first, end,
                                                 os.path.join(data, "sprites"), dump)
    cg = bgpal + hpal
    cg += [0] * (128 - len(cg))
    files = {"bg1tiles": tiles, "bg1map": words(tilemap), "bgpal": words(cg), "hudtiles": htiles,
             "hudmap": words(hmap), "obj": obj, "oam": oam, "objpal": words(objpal)}
    for name, b in files.items():
        open(os.path.join(data, name + ".bin"), "wb").write(b)
    inc = (f"; Made by tools/snes/hudcheck.py from {os.path.relpath(base, TOP)}.\n"
           f"HUD_BG1_HOFS = ${x % 512:04X}\nHUD_BG1_VOFS = ${(y - 1) % 512:04X}\n"
           + "".join(f"HUD_{k.upper()}_SIZE = ${len(v):04X}\n" for k, v in files.items()))
    sfc = cartridge(data, inc)
    script = os.path.join(data, "show.txt")
    with open(script, "w") as f:
        f.write(f"wait {FRAMES}\nshot show\n")
    run([SNESBOX, "--core", CORE, "--rom", sfc, "--script", script, "--out", data])
    bad = piccmp.compare(piccmp.pce_levels(base + ".ppm"), piccmp.snes_levels(os.path.join(data, "show.ppm")),
                         3, 0, ROWS)
    with open(os.path.join(data, "hud.json"), "w") as f:
        json.dump(hmeta, f, indent=1)
    hboxes, _, _ = hudbg.boxes(base)
    in_hud = sum(1 for b in bad if piccmp.ignored(hboxes, b[0], b[1]))
    return {"compared": 256 * ROWS, "differ": len(bad), "differ_in_hud_boxes": in_hud, "first": [list(b[:2]) for b in bad[:10]],
            "where": ([min(b[0] for b in bad), max(b[0] for b in bad), min(b[1] for b in bad), max(b[1] for b in bad)]
                      if bad else None),
            "bg1_palettes": n, "bg1_tiles": len(tiles) // 32, "room_palettes": rmeta["palettes"],
            "hud_tiles": hmeta["tiles"], "hud_palettes": hmeta["palettes"],
            "hud_palettes_by_colour": hmeta["palettes_by_colour"], "hud_colours": hmeta["colours"],
            "hud_most_in_a_tile": hmeta["most_in_a_tile"], "hud_map_cells": hmeta["map_cells"],
            "hud_places": hmeta["places"], "hud_model": hmeta["hud_model"],
            "bg_palettes": n + hmeta["palettes"], "obj": smeta["obj"], "obj_palettes": smeta["palettes"],
            "obj_cells": smeta["slots"], "player_cells": smeta["player_cells"],
            "unset": [hmeta["unset_pattern_words"], hmeta["unset_colours"], smeta["unset_pattern_words"],
                      smeta["unset_colours"]]}


def overlap(base, first, end):
    """(non-HUD sprite pixels inside the HUD's boxes, those under a HUD pixel that is not 0), from
    the dump's patterns, with the entries that have them."""
    video = open(base + ".video", "rb").read()
    vram, _ = hudbg.background.from_dump(base)
    table = [struct.unpack_from("<4H", video, still.SPRITES_AT + 8 * i) for i in range(64)]
    hud_px, _, _ = hudbg.lay(table[first:end], vram)
    hboxes, _, _ = hudbg.boxes(base)
    inside = under = 0
    who = []
    for i, e in enumerate(table):
        if first <= i < end or (e[0] == 0 and e[1] == 0):
            continue
        px, _, _ = hudbg.lay([e], vram, hud_only=False)
        a = sum(1 for (x, y) in px if any(x0 <= x < x1 and y0 <= y < y1 for x0, y0, x1, y1 in hboxes))
        b = sum(1 for p in px if p in hud_px)
        if a:
            who.append({"entry": i, "inside": a, "under": b, "in_front_of_background": bool(e[3] & 0x80),
                        "before_hud": i < first})
        inside += a
        under += b
    return inside, under, who


def main():
    ap = argparse.ArgumentParser(description="prove a still frame with the HUD on BG2")
    ap.add_argument("stage")
    ap.add_argument("step", type=int)
    ap.add_argument("base")
    ap.add_argument("--out")
    a = ap.parse_args()
    stage, step, base = int(a.stage, 16), a.step, a.base
    ram = hudbg.base_ram(base)
    d_stage, d_step, entry, character = hudbg.dump_state(ram)
    name = f"hudcheck {stage:02X} step {step} {os.path.relpath(base, TOP)}"
    if (d_stage, d_step) != (stage, step):
        sys.exit(f"{name}: the dump is stage {d_stage:02X} step {d_step}")
    run_name = os.path.relpath(base, os.path.join(TOP, "build", "snes", "measure")).replace(os.sep, "_")
    out = a.out or os.path.join(TOP, "build", "snes", "hudshow", run_name)
    os.makedirs(out, exist_ok=True)
    _, cr, bxr, byr, effect, x, y = roomcheck.view(base)
    if not cr & 0x80:
        print(f"{name}: the control register is ${cr:04X}, the background is off: refused")
        return 2
    if effect:
        print(f"{name}: raster effect {effect} in the dump: refused")
        return 2
    try:
        first, end, slots = hudbg.hud_entries(base)
    except ValueError as e:
        print(f"{name}: {e}: refused")
        return 2
    inside, under, who = overlap(base, first, end)
    print(f"{name}: entry {entry:02X}, the view at ({x}, {y}); HUD entries {first}-{end - 1} (slots {sorted(set(slots))}); "
          f"non-HUD sprite pixels inside the HUD's boxes {inside}, under a HUD pixel {under}")
    results = {"stage": stage, "step": step, "entry": entry, "dumpbase": base, "x": x, "y": y,
               "hud_entries": [first, end], "hud_slots": slots, "overlap": {"inside": inside, "under": under, "by": who}}
    failed = False
    for dump in (False, True):
        what = "from the dump" if dump else "from the disc"
        try:
            r = one(stage, step, entry, character, base, out, dump, x, y, first, end)
        except LookupError as e:
            print(f"{name} {what}: {e}: refused")
            return 2
        except ValueError as e:
            print(f"{name} {what}: does not fit: {e}")
            results["dump" if dump else "disc"] = {"error": str(e)}
            failed |= dump
            continue
        results["dump" if dump else "disc"] = r
        print(f"{name} {what}: {r['compared']} pixels compared, {r['differ']} differ"
              + (" in columns %d-%d, rows %d-%d, %d of them in the HUD's boxes" % (*r["where"], r["differ_in_hud_boxes"])
                 if r["where"] else "")
              + f"; BG palettes {r['bg_palettes']} (BG1 {r['bg1_palettes']}, HUD {r['hud_palettes']}, "
              f"by colour {r['hud_palettes_by_colour']}); HUD tiles {r['hud_tiles']}; BG1 tiles {r['bg1_tiles']}; "
              f"OBJ {r['obj']}, {r['obj_palettes']} sprite palettes"
              + (f"; the HUD model: {r['hud_model']}" if isinstance(r["hud_model"], str) else ""))
        failed |= dump and bool(r["differ"])
    with open(os.path.join(out, "result.json"), "w") as f:
        json.dump(results, f, indent=1)
        f.write("\n")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
