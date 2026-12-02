#!/usr/bin/env python3
"""hudbg.py -- a still frame's HUD, converted from sprites to the SNES's second background layer (BG2).

    python3 tools/snes/assets/hudbg.py DUMPBASE [--from-dump] [--palette-base N] --out DIR

DUMPBASE is a `dump` of tools/snes/measure (DUMPBASE.ram, DUMPBASE.video). The stage, the section
step and the character are the dump's (base RAM $2081 bits 0-6, $2082, $209F). The HUD is drawn on
BG2 as docs/rondo/SNES_PLAN.md section 8.1 rules: its tiles at high priority on BG2, in front of the
sprites (OBJ priority 2 and 1) and of the playfield (BG1, low priority), in Mode 1; its art
re-indexed tile by tile.

Which sprites are the HUD's. The HUD is the objects in slots 85, 86 and 87 whose kind (RAM $2750 +
slot) is 0 (plan 8.1; tools/snes/measure/owners.py). Their sprite-table entries are found from the
objects, not from the picture:

  - the sprite table is made from the dump's objects and the disc's frame tables as
    WriteObjectSprites does (sprites.Frames.table, its loop repeated here with each entry's slot
    noted: the slots in the order of the list for the dump's raster stage, each object's frame
    parts by sprites.Frames.emit);
  - every entry made, up to the HUD's last, must be the word-for-word entry the game wrote to
    VRAM $1000 in the dump (so the slot of each is the game's own), and the HUD's must be one run
    of entries [first, end);
  - the picture shows the VDC's copy of the table (still.py: one copy older than VRAM $1000), so
    that copy's entries [first, end) must equal VRAM $1000's: the HUD's sprites were the same, at
    the same places in the table, in the frame the picture shows. Anything else is refused
    (ValueError), not guessed.

The conversion, from the VDC's table (entries first to end - 1):

  - every entry must have attribute bit 7 set (in front of the background); a HUD sprite behind
    the background could not be drawn by a layer in front of everything, and is refused;
  - each entry's pixels are laid on the 256 x 224 picture as still.py places a sprite: top-left
    picture pixel (x - 32, y - 64), 16 x 16 cells p + cx + 2cy (still.py's first-cell rule),
    bit 15 of a row word leftmost, bit 11 a left-right flip and bit 15 a top-bottom flip of the
    whole sprite, index 0 transparent, palette attribute bits 0-3 (sprite palette, colour
    256 + palette * 16 + index); a lower entry is in front of a higher one, so entries are laid
    from the last to the first, each covering what is under its non-zero pixels;
  - BG2's scroll is HOFS 0, VOFS $3FF (-1): the SNES's first line shows background row VOFS + 1
    (background.py), so picture pixel (x, y) is BG2 pixel (x, y) and map cell (x // 8, y // 8).
    The picture is cut into those 8 x 8 tiles; a tile with no HUD pixel is map word 0 (tile 0,
    blank: transparent);
  - a tile's set is the (sprite palette, index) entries its pixels name, not their colours, so
    that a later write to one colour entry (the wave's colour script, plan 9.1) can be carried to
    the SNES entry that holds it (room.py's packing by entry). The sets are packed into the fewest
    palettes of 15 that pack.py's method finds (room.fewest); a palette's entries are in ascending
    (palette, index) order at positions 1 to 15; each tile goes to the first palette holding its
    set and is re-drawn with that palette's positions. For comparison the same tiles' sets of
    colours are packed the same way ("palettes_by_colour");
  - tiles are SNES 4bpp (background.snes_tile); identical tiles share a number; tile 0 is blank;
    at most 256 (the 4 KB words of HUD tile memory at VRAM $4000-$4FFF, plan section 17);
  - the map is 32 x 32 words, row by row: tile | (palette base + palette) << 10 | $2000 (the
    priority bit);
  - a palette's colours are background.snes_colour's; position 0 of each is 0 (transparent).

The patterns and colours: with --from-dump, DUMPBASE.video's VRAM and 512 colours
(background.from_dump). Without it, from the disc and the game's state, as still.py's disc-only
conversion builds them: background.section_view's VRAM and colours for the section, the
player's list run when list channel 7 is idle (player.py), and the HUD's own drawing applied from
the dump's RAM (hud.py); when hud.py declines (the HUD not settled) nothing of it is drawn and
hud.json says why.

Writes into DIR: hudtiles.bin (32 bytes a tile from tile 0), hudmap.bin (1024 words, low byte
first), hudpal.bin (16 words a palette, the HUD's palettes in order) and hud.json (the entries and
their places, whether each is on the 8-pixel grid, the tiles, the palettes, the colour entries
each SNES palette holds, and how many pattern words and colours the model had not set, taken as 0).
"""
import argparse
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import background  # noqa: E402
import disc  # noqa: E402
import hud  # noqa: E402
import player  # noqa: E402
import room  # noqa: E402
import sprites  # noqa: E402
import still  # noqa: E402
import video as vram_lists  # noqa: E402

HUD_SLOTS = (85, 86, 87)
KIND = 0x2750                   # an object's kind, RAM $2750 + slot
TABLE_AT = 0x1000               # the table the game writes, VRAM word $1000
PICTURE_W, PICTURE_H = 256, 224
MAP_W = 32
PRIORITY = 0x2000
MAX_TILES = 256
HOFS, VOFS = 0, 0x3FF
BASE_RAM = 32 * 8192            # base RAM ($2000-$3FFF) in a .ram dump


def base_ram(dumpbase):
    return open(dumpbase + ".ram", "rb").read()[BASE_RAM:BASE_RAM + 8192]


def dump_state(ram):
    """(stage, step, entry, character) from base RAM."""
    return ram[0x81] & 0x7F, ram[0x82], ram[0x83], ram[0x9F]


def made_table(frames, ram):
    """sprites.Frames.table's loop, each entry with the slot that made it: [(slot, entry)]."""
    def field(name, slot):
        return ram[sprites.OBJ[name] - 0x2000 + slot]
    out = []
    lst = frames.word(sprites.LIST_TABLE + 2 * ram[0x9E])
    for i in range(sprites.SLOTS):
        slot = frames.byte(lst + i)
        if field("frame", slot) == 0:
            continue
        attr = field("attr", slot)
        if attr & 0x10 and not (slot ^ ram[0x32]) & 1:
            continue
        got = frames.emit(frames.parts(field("set", slot), field("frame", slot)),
                          field("x_hi", slot) << 8 | field("x_lo", slot), field("y_hi", slot) << 8 | field("y_lo", slot),
                          field("facing", slot), attr, field("flip", slot), 64 - len(out))
        out += [(slot, g) for g in got]
        if len(out) == 64:
            break
    return out


def hud_entries(dumpbase):
    """The HUD's run of entries in the picture's sprite table: (first, end, slots), proved as the
    docstring says, else ValueError."""
    ram = base_ram(dumpbase)
    stage, _, _, character = dump_state(ram)
    m = disc.Memory()
    m.start()
    m.stage(stage, character)
    made = made_table(sprites.Frames(m), ram)
    video = open(dumpbase + ".video", "rb").read()
    written = [struct.unpack_from("<4H", video, 2 * (TABLE_AT + 4 * i)) for i in range(64)]
    shown = [struct.unpack_from("<4H", video, still.SPRITES_AT + 8 * i) for i in range(64)]
    idx = [i for i, (slot, _) in enumerate(made) if slot in HUD_SLOTS and ram[KIND - 0x2000 + slot] == 0]
    if not idx:
        raise ValueError("no HUD object (slots 85-87, kind 0) drew a sprite in this frame")
    first, end = idx[0], idx[-1] + 1
    if idx != list(range(first, end)):
        raise ValueError(f"the HUD's entries are not one run: {idx}")
    bad = [i for i in range(end) if made[i][1] != written[i]]
    if bad:
        raise ValueError(f"the table made from the objects differs from VRAM $1000 at entries {bad}: "
                         "the slots cannot be told")
    if shown[first:end] != written[first:end]:
        raise ValueError(f"the VDC's table (the picture's) differs from VRAM $1000's in the HUD's entries "
                         f"{first}-{end - 1}: the HUD the picture shows is not the one the objects make")
    return first, end, [made[i][0] for i in range(first, end)]


def model(dumpbase, from_dump):
    """(vram, colours, what the HUD model drew) for the conversion."""
    ram = base_ram(dumpbase)
    stage, step, _, character = dump_state(ram)
    if from_dump:
        vram, colours = background.from_dump(dumpbase)
        return vram, colours, None
    m, _, vram, colours = background.section_view(stage, step, character)
    if ram[player.CHANNEL_KIND] == 0:
        v = vram_lists.Video(m, 0)
        m.on_call = None
        v.vram = vram
        vram_lists.run_numbered(v, m, player.Player(m).list_for(ram[player.OBJ_FRAME]))
    try:
        drawn = hud.Hud(m).apply(vram, colours, ram)
    except ValueError as e:
        drawn = f"not drawn: {e}"
    return vram, colours, drawn


def lay(entries, vram, hud_only=True):
    """The picture's pixels of `entries` (in table order, the lower in front): {(x, y): (sprite
    palette, index)}, each entry's place and the pattern words the model had not set. With
    hud_only an entry behind the background is refused."""
    canvas, places, unset = {}, [], set()
    for entry in reversed(entries):
        y, x, pattern, attr = entry
        x, y = (x & 0x3FF) - 32, (y & 0x3FF) - 64
        w, h = 32 if attr & 0x100 else 16, still.HEIGHT[(attr >> 12) & 3]
        hflip, vflip, pal = bool(attr & 0x800), bool(attr & 0x8000), attr & 15
        if hud_only and not attr & 0x80:
            raise ValueError(f"a HUD sprite at ({x}, {y}) is behind the background (attribute bit 7 clear)")
        places.insert(0, {"x": x, "y": y, "w": w, "h": h, "palette": pal, "hflip": hflip, "vflip": vflip,
                          "on_grid": x % 8 == 0 and y % 8 == 0})
        p = (pattern >> 1) & 0x3FF
        if w == 32:
            p &= ~1
        if h == 32:
            p &= ~2
        if h == 64:
            p &= ~6
        cols, rows = w // 16, h // 16
        for cy in range(rows):
            for cx in range(cols):
                cell = p + cx + 2 * cy
                if cell * 64 + 63 >= len(vram):
                    raise ValueError(f"sprite cell ${cell:03X} is past video memory")
                words = []
                for i in range(64):
                    v = vram[cell * 64 + i]
                    if v is None:
                        unset.add(cell * 64 + i)
                        v = 0
                    words.append(v)
                pixels = still.cell_pixels(words)
                ox = x + 16 * (cols - 1 - cx if hflip else cx)
                oy = y + 16 * (rows - 1 - cy if vflip else cy)
                for py in range(16):
                    for px in range(16):
                        i = pixels[py][px]
                        if not i:
                            continue
                        sx = ox + (15 - px if hflip else px)
                        sy = oy + (15 - py if vflip else py)
                        if 0 <= sx < PICTURE_W and 0 <= sy < PICTURE_H:
                            canvas[(sx, sy)] = (pal, i)
    return canvas, places, unset


def convert(dumpbase, from_dump=False, palette_base=0):
    """(tiles, map words, palette words, meta) of the HUD on BG2 for the dump's picture."""
    first, end, slots = hud_entries(dumpbase)
    video = open(dumpbase + ".video", "rb").read()
    entries = [struct.unpack_from("<4H", video, still.SPRITES_AT + 8 * i) for i in range(first, end)]
    vram, colours, drawn = model(dumpbase, from_dump)
    canvas, places, unset_words = lay(entries, vram)

    # The 8 x 8 tiles of BG2's grid, each as 8 rows of entries (None transparent).
    cells = {}
    for (x, y), e in canvas.items():
        cells.setdefault((x // 8, y // 8), [[None] * 8 for _ in range(8)])[y % 8][x % 8] = e
    unset_colours = set()

    def colour(e):
        c = colours[256 + e[0] * 16 + e[1]]
        if c is None:
            unset_colours.add(e)
            return 0
        return c
    need = {k: {e for row in rows for e in row if e} for k, rows in cells.items()}
    bins = [sorted(b) for b in room.fewest(list(need.values()))]
    by_colour = len(room.fewest([{colour(e) for e in s} for s in need.values()]))
    if palette_base + len(bins) > 8:
        raise ValueError(f"the HUD needs {len(bins)} palettes from background palette {palette_base}: past the 8")

    tiles = {bytes(32): 0}
    tilemap = [0] * (MAP_W * MAP_W)
    for (tx, ty), rows in sorted(cells.items()):
        k = next(k for k, b in enumerate(bins) if need[(tx, ty)] <= set(b))
        place = {e: bins[k].index(e) + 1 for e in need[(tx, ty)]}
        t = background.snes_tile([[place[e] if e else 0 for e in row] for row in rows])
        if t not in tiles:
            tiles[t] = len(tiles)
        tilemap[ty * MAP_W + tx] = tiles[t] | (palette_base + k) << 10 | PRIORITY
    if len(tiles) > MAX_TILES:
        raise ValueError(f"the HUD needs {len(tiles)} tiles, more than {MAX_TILES}")
    cgram = [0] * (16 * len(bins))
    for k, b in enumerate(bins):
        for j, e in enumerate(b, 1):
            cgram[k * 16 + j] = background.snes_colour(colour(e))

    meta = {
        "dumpbase": dumpbase, "from_dump": from_dump, "entries": [first, end], "slots": slots,
        "places": places, "hofs": HOFS, "vofs": VOFS,
        "pixels": len(canvas), "map_cells": len(cells), "tiles": len(tiles), "palettes": len(bins),
        "palettes_by_colour": by_colour, "palette_base": palette_base,
        "snes_to_pce": [[f"{256 + p * 16 + i:03X}" for p, i in b] for b in bins],
        "colours": len({e for s in need.values() for e in s}),
        "most_in_a_tile": max((len(s) for s in need.values()), default=0),
        "unset_pattern_words": len(unset_words), "unset_colours": len(unset_colours),
        "hud_model": drawn,
    }
    return b"".join(sorted(tiles, key=tiles.get)), tilemap, cgram, meta


def boxes(dumpbase):
    """The HUD's sprites' boxes on the picture, (x0, y0, x1, y1), and the entries' run."""
    first, end, _ = hud_entries(dumpbase)
    video = open(dumpbase + ".video", "rb").read()
    out = []
    for i in range(first, end):
        y, x, _, attr = struct.unpack_from("<4H", video, still.SPRITES_AT + 8 * i)
        x, y = (x & 0x3FF) - 32, (y & 0x3FF) - 64
        out.append((x, y, x + (32 if attr & 0x100 else 16), y + still.HEIGHT[(attr >> 12) & 3]))
    return out, first, end


def main():
    ap = argparse.ArgumentParser(description="a still frame's HUD on BG2")
    ap.add_argument("dumpbase")
    ap.add_argument("--from-dump", action="store_true")
    ap.add_argument("--palette-base", type=int, default=0)
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    tiles, tilemap, cgram, meta = convert(a.dumpbase, a.from_dump, a.palette_base)
    os.makedirs(a.out, exist_ok=True)
    open(os.path.join(a.out, "hudtiles.bin"), "wb").write(tiles)
    open(os.path.join(a.out, "hudmap.bin"), "wb").write(b"".join(w.to_bytes(2, "little") for w in tilemap))
    open(os.path.join(a.out, "hudpal.bin"), "wb").write(b"".join(w.to_bytes(2, "little") for w in cgram))
    with open(os.path.join(a.out, "hud.json"), "w") as f:
        json.dump(meta, f, indent=1)
        f.write("\n")
    print(summary(meta))


def summary(meta):
    grid = sum(p["on_grid"] for p in meta["places"])
    return (f"hudbg{' (from the dump)' if meta['from_dump'] else ''}: entries {meta['entries'][0]}-{meta['entries'][1] - 1} "
            f"(slots {sorted(set(meta['slots']))}), {grid} of {len(meta['places'])} on the 8-pixel grid; "
            f"{meta['pixels']} pixels, {meta['map_cells']} map cells, {meta['tiles']} tiles (blank included), "
            f"{meta['colours']} colour entries, at most {meta['most_in_a_tile']} in a tile, {meta['palettes']} palettes "
            f"by entry ({meta['palettes_by_colour']} by colour) from palette {meta['palette_base']}; "
            f"unset: {meta['unset_pattern_words']} pattern words, {meta['unset_colours']} colours"
            + ("" if meta["hud_model"] is None else f"; the HUD model: {meta['hud_model']}"))


if __name__ == "__main__":
    main()
