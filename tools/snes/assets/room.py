#!/usr/bin/env python3
"""room.py -- a whole room's background, converted to SNES tiles, screens and palettes.

    python3 tools/snes/assets/room.py STAGE STEP ENTRY [CHARACTER] [--from-dump DUMPBASE [--bat]] --out DIR

STAGE and ENTRY are hex. A room is one entry record of one section step (docs/rondo/SNES_PLAN.md
section 18): STEP picks the level map (zField82), ENTRY the 14-byte record (zField83) read by
LoadStageEntry (stage_entry.s): byte 0 the X screen, 1 the Y screen, 2 X within it, 3 Y within it,
4 the camera mode, 5 the column blocks, 6 and 7 X min and max in screens, 8 and 9 Y min and max in
screens, 10 and 11 the player, 12 the raster effect, 13 the facing.

The room's screens are the cells of STEP's level map (sections.py) whose column is in
[X min, X max] and row in [Y min, Y max] of the record, cells holding 0 left out: the camera's
rectangle by the record alone. For camera modes $07, $1A, $17 and the band modes $03, $08, $09,
$0A, $0C, $0E, $12, $13 and $19 the record alone does not give what the view shows; meta.json
says so ("beyond_record": true) and the conversion is still the rectangle's.

From the disc alone the video memory words and the 512 colours are background.section_view's
for (STAGE, STEP); with --from-dump they are DUMPBASE.video's (background.from_dump), everything
else still the disc's.

The conversion:

  - every distinct PC Engine tilemap word (palette, tile) of the room's screens (maps.py,
    blocks.py) is decoded as background.py decodes it; a tile numbered $800 or more (past video
    memory) is the blank tile, all indices 0;
  - a tile's set is the set of palette entries (palette, index) of its non-zero indices, not
    their colours, so that a later write to one entry can be carried to the SNES entries that
    hold it;
  - the sets are packed into the fewest bins of 15 entries that pack.py's method finds: pack.pack
    with its limit raised from the lower bound (distinct entries / 15, rounded up) until it fits.
    No limit is enforced; a count over 7 is printed, not an error. A palette's entries are in
    ascending (palette, index) order at positions 1 to 15; each tile goes to the first palette
    holding its set and is re-drawn with that palette's positions;
  - tiles are SNES 4bpp as background.py writes them, identical tiles share a number, number 0
    is blank; more than 1024 is an error (a map word has 10 bits of tile);
  - the colours are background.snes_colour's; position 0 of every palette is the backdrop,
    colour entry 0.

For comparison only, the same tiles' colour sets (the colours of their entries, as background.py
packs) are packed the same way and that count is written as "palettes_by_colour".

With --pack mixed, only the entries something can write while the stage is played (writers.py,
by stage and character) are packed by entry; every other entry is packed by its colour, so that
two such entries of one colour take one SNES position. A tile's set is then those entries and
those colours; a palette holds the entries kept apart in ascending (palette, index) order after
the colours in ascending order. "palettes" is the mixed count; meta.json adds "pack": "mixed",
"palettes_by_entry", "changing" (the stage's entries kept apart), "changing_used" (those the
room's tiles use), "kept_unset_colour" (entries the tiles use whose colour the model does not
set: they have no colour to merge on and are kept apart too), "merged_by_colour" (the room's
other entries), "writers" (each writer of
background colour found, where, and its entries), and "snes_to_pce" gives at each position the
list of PC Engine entries it holds. Without --pack (or with --pack entry) nothing changes.

Writes into DIR:

  tiles.bin     32 bytes a tile from tile 0 (blank)
  screens.bin   for each screen number of the room in ascending order, 1024 SNES map words
                (32 by 32, row by row), word = tile | palette << 10, low byte first. A palette
                number of 8 or more (a room over the SNES's 8) reaches bits 13 up, which a SNES
                map word uses for priority and flips: such a room cannot be shown as it stands
  palette.bin   16 words a palette, at least 8 palettes (128 words): word 0 the backdrop,
                palette k position j at k * 16 + j, the rest 0
  meta.json     stage, step, entry, character, from_dump; "record" (the 14 bytes and their
                fields); "rectangle"; "screens" (each screen number with its map cells
                [column, row]); counts of tilemap words, tiles, palettes and palettes_by_colour;
                "snes_to_pce" (for each SNES palette, 16 positions, each the PC Engine
                [palette, index] it holds, null at 0 and where unused); "pce_to_snes" (for each
                PC Engine entry "palette,index" used, the SNES [palette, position] pairs that
                hold it); the pattern words and colours the conversion used that the model had
                not set (taken as 0); the tilemap words past video memory; beyond_record.

With --bat (and --from-dump), every word of DUMPBASE's 64 by 64 background table is converted too:
the table's distinct words are decoded and packed with the room's own (so the tiles and palettes
are those of the room and the table together), meta.json's "extra_words" gives each table word
(hex) its SNES word, and DIR gets bat.bin: the table as the SNES's 64 by 64 map (four 32 by 32
screens, top-left, top-right, bottom-left, bottom-right, each row by row), 4096 words. A dump whose
MWR is not 64 by 64 is refused. Without --bat nothing above changes.
"""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import background  # noqa: E402
import blocks  # noqa: E402
import maps  # noqa: E402
import pack  # noqa: E402
import room2_regions  # noqa: E402
import writers  # noqa: E402

FIELDS = ("x_screen", "y_screen", "x_lo", "y_lo", "camera_mode", "column_blocks",
          "x_min", "x_max", "y_min", "y_max", "player_0", "player_1", "raster_effect", "facing")
BEYOND_RECORD = {0x07, 0x1A, 0x17, 0x03, 0x08, 0x09, 0x0A, 0x0C, 0x0E, 0x12, 0x13, 0x19}
PAST_VRAM = 0x800
BIN = 15
MAX_TILES = 1024
REGISTERS_AT = 132608           # the VDC's registers in a .video dump, 4 bytes each; 6 is MWR


def record(s, n):
    """Entry record n's 14 bytes, read where Sections.entry reads its first four."""
    at = s.byte(s.entries_at + 2 * n) | s.byte(s.entries_at + 2 * n + 1) << 8
    return [s.byte(at + i) for i in range(14)]


def fewest(sets):
    """pack.pack with the smallest limit it meets, from the lower bound up: the fewest bins its
    method (best fit decreasing, then its 300 shaken orders) finds."""
    items = set().union(*sets) if sets else set()
    limit = max(1, -(-len(items) // BIN))
    while True:
        try:
            return pack.pack(sets, limit=limit, size=BIN)
        except ValueError:
            limit += 1


def convert(stage, step, entry, character=0, dump=None, extra=None, packing="entry", keep=None, soft=None, dynamic=None,
            anim=None, pack_soft=False, budget=None, margin=None):
    """The room's conversion; with `extra` (PC Engine tilemap words), those words are decoded and
    packed with the room's own and meta["extra_words"] gives each one's SNES word. With packing
    "mixed", the entries in `keep` (a set of (palette, index); by default writers.py's for the
    stage and character) are packed by entry and the rest by colour.

    `soft` (PC Engine words the stage's scripts and objects draw outside the room's screens, snes/engine/bgfx_NOTES.txt):
    packed after the room's own, never adding a palette: a word whose colour entries are already in a palette, or fit
    into the free positions of one, gets its SNES word (meta["soft_words"]); the others stay blank, as without `soft`
    (meta["soft_left"] counts them). `dynamic` (a set of PC Engine tile numbers): every word of the room whose tile is
    in it gets a tile of its own that nothing shares (the pixels of such a tile are changed in play: bgfx_*.s);
    meta["dynamic"] lists them: the PC Engine word, its SNES tile and palette, the 16 positions that colour index 0-15
    takes in that palette, and meta["dynamic_tiles"] each such PC Engine tile's 16 pattern words at the section's start.

    Second pass (snes/engine/room2_NOTES.txt):
    `anim` {PC Engine tile: set of colour indices its animation frames use}: every word of such a tile also needs those indices of its palette, so no
    frame shows a missing colour. `pack_soft`: the `soft` words are packed like the room's own words (their colours are in the packing, a palette is added
    when they need one) instead of being fitted into free positions; they can be drawn anywhere, so they count as present in every window.
    `budget`: the BG palettes the room may use (8 minus the HUD's); when the plain packing needs more, the words are packed by camera region
    (room2_regions.py) and the palettes are SLOTS shared over the camera's places: meta["region"] holds the windows and their palette maps and
    meta["fits"] says whether the room fits `budget` slots after both. `margin`: windows' margin (default 1 for a beyond-record camera mode or a raster
    effect, else 0)."""
    m, s, vram, colours = background.section_view(stage, step, character)
    if dump:
        vram, colours = background.from_dump(dump)
    rec = record(s, entry)
    f = dict(zip(FIELDS, rec))
    level = s.map(step)
    screen_of = maps.Maps(m)
    block = blocks.blocks(m)

    cells = {}
    for row in range(f["y_min"], min(f["y_max"], 15) + 1):
        for col in range(f["x_min"], min(f["x_max"], 15) + 1):
            n = level[row * 16 + col] if row * 16 + col < len(level) else 0
            if n:
                cells.setdefault(n, []).append([col, row])

    # Each screen's 32 x 32 PC Engine tilemap words.
    pce = {}
    for n in sorted(cells):
        words = [0] * 1024
        for row, keys in enumerate(screen_of.screen(n)):
            for col, key in enumerate(keys):
                for i, word in enumerate(block[key]):
                    words[(row * 4 + i // 4) * 32 + col * 4 + i % 4] = word
        pce[n] = words

    unset_words, unset_colours, past = set(), set(), set()
    decoded = {}
    soft_decoded = {}
    screen_words = {w for words in pce.values() for w in words}
    hard_words = sorted(screen_words | set(extra or ()))
    soft_words = sorted(set(soft or ()) - set(hard_words))
    packed_soft = set()
    if pack_soft:
        packed_soft = set(soft_words)
        hard_words = sorted(set(hard_words) | packed_soft)
        soft_words = []
    colour_of = {}

    def decode(word, into):
        pal, tile = word >> 12, word & 0xFFF
        if tile >= PAST_VRAM or tile * 16 + 15 >= len(vram):
            past.add(word)
            into[word] = ([[0] * 8 for _ in range(8)], set())
            return
        pattern = []
        for k in range(16):
            w = vram[tile * 16 + k]
            if w is None:
                unset_words.add(tile * 16 + k)
                w = 0
            pattern.append(w)
        rows = background.indices(pattern)
        into[word] = (rows, {(pal, i) for row in rows for i in row if i})

    for word in hard_words:
        decode(word, decoded)
    for word in soft_words:
        decode(word, soft_decoded)
    if anim:
        # the colours an animation's frames use: every index they draw, at the palette of each word of the tile
        for word, (rows, need) in list(decoded.items()):
            more = anim.get(word & 0xFFF)
            if more and (word & 0xFFF) < PAST_VRAM and word not in past:
                decoded[word] = (rows, set(need) | {(word >> 12, i) for i in more if i})

    def colour(e):
        c = colours[e]
        if c is None:
            unset_colours.add(e)
            return 0
        return c

    class Nine(dict):
        def __missing__(self, e):
            self[e] = colour(e[0] * 16 + e[1])
            return self[e]

    used = sorted(set().union(*(need for _, need in decoded.values())))
    nine = Nine()
    for e in used:
        nine[e]
    backdrop = colour(0)

    writers_found = None
    unknown = set()
    if packing == "mixed":
        if keep is None:
            writers_found, keep = writers.writers(stage, character)
        keep = set(keep)
        # An entry whose colour the model does not set (taken as 0 above) has no colour to be
        # merged on: it is kept apart as well.
        unknown = {e for e in used if colours[e[0] * 16 + e[1]] is None}

        def token(e):
            return ("e",) + e if e in keep or e in unknown or colours[e[0] * 16 + e[1]] is None else ("c", nine[e])
    elif packing == "entry":
        def token(e):
            return e
    else:
        raise ValueError(f"packing {packing!r}")

    bins = [sorted(b) for b in fewest([{token(e) for e in need} for _, need in decoded.values()])]
    by_colour = len(fewest([{nine[e] for e in need} for _, need in decoded.values()]))

    # by camera region (room2_regions.py): the plain packing needs more palettes than the room may use
    plain_bins = len(bins)
    word_bin, slot_of_bin, region_plan, region_margin = None, None, None, 0
    if budget and plain_bins > budget and pack_soft and cells:
        region_margin = margin if margin is not None else (256 if f["raster_effect"] else 0)
        foot = {}
        for n in cells:
            for i, w in enumerate(pce[n]):
                if w in screen_words:
                    for col, row in cells[n]:
                        foot.setdefault(w, set()).add(((col * 32 + i % 32) // 8, (row * 32 + i // 32) // 8))
        wtoks, wfoot = {}, {}
        for w, (_, need) in decoded.items():
            wtoks[w] = frozenset(token(e) for e in need)
            wfoot[w] = foot.get(w) if w in screen_words else None
        allcells = sorted({tuple(c) for n in cells for c in cells[n]})
        region_plan = room2_regions.plan(sorted(decoded), wtoks, wfoot, allcells, region_margin, budget, seed_bins=bins)
        bins = region_plan["bins"]
        word_bin = region_plan["word_bin"]
        slot_of_bin = [c % budget for c in region_plan["slot_of_bin"]]

    # the soft words: into the palettes as they are, never a new one
    soft_placed, soft_left, soft_override, soft_approx = {}, [], {}, []
    for word in soft_words:
        rows, need = soft_decoded[word]
        toks = {token(e) for e in need}
        k = next((k for k, b in enumerate(bins) if toks <= set(b)), None)
        if k is None:
            k = next((k for k, b in enumerate(bins) if len(set(b) | toks) <= BIN), None)
            if k is not None:
                bins[k] = sorted(set(bins[k]) | toks)
        if k is None:
            # no palette has room for its colours: the palette nearest in colour takes it, each entry the position of the nearest colour in it
            def dist(a, b):
                return sum((x - y) ** 2 for x, y in zip(((a >> 3) & 7, (a >> 6) & 7, a & 7), ((b >> 3) & 7, (b >> 6) & 7, b & 7)))

            def tcolour(t):
                return t[1] if t[0] == "c" else nine[t[1:]] if t[0] == "e" else nine[t]
            best = None
            for kk, b in enumerate(bins):
                if not b:
                    continue
                place, err = {}, 0
                for e in need:
                    t = token(e)
                    if t in b:
                        place[e] = b.index(t) + 1
                        continue
                    c = nine[e]
                    j = min(range(len(b)), key=lambda j: dist(c, tcolour(b[j])))
                    place[e] = j + 1
                    err += dist(c, tcolour(b[j]))
                if best is None or err < best[0]:
                    best = (err, kk, place)
            if best is None:
                soft_left.append(word)
                continue
            soft_override[word] = (best[1], best[2])
            soft_approx.append(word)
            soft_placed[word] = (rows, need)
        else:
            soft_placed[word] = (rows, need)
    for word, item in soft_placed.items():
        decoded[word] = item
    used = sorted(set().union(*(need for w, (_, need) in decoded.items() if w not in soft_override)))
    for e in used:
        nine[e]
    if packing == "mixed":
        unknown = {e for e in used if colours[e[0] * 16 + e[1]] is None}

    dyn_tiles = set(dynamic or ())
    tiles = {bytes(32): 0}
    snes_word = {}
    dyn_made = []
    later = []
    for word, (rows, need) in decoded.items():
        if (word & 0xFFF) in dyn_tiles and word & 0xFFF < PAST_VRAM and word not in past:
            later.append(word)
            continue
        need_tokens = {token(e) for e in need}
        k = word_bin[word] if word_bin else next((k for k, b in enumerate(bins) if need_tokens <= set(b)), 0)
        place = {e: bins[k].index(token(e)) + 1 for e in need if token(e) in bins[k]} if need else {}
        if word in soft_override:
            k, place = soft_override[word]
        t = background.snes_tile([[place.get((word >> 12, i), 0) if i else 0 for i in row] for row in rows])
        if t not in tiles:
            if len(tiles) >= MAX_TILES and (word in soft_placed or word in packed_soft):
                soft_left.append(word)
                soft_placed.pop(word, None)
                packed_soft.discard(word)
                continue
            tiles[t] = len(tiles)
        snes_word[word] = tiles[t] | (slot_of_bin[k] if slot_of_bin else k) << 10
    ndyn_base = len(tiles)
    dyn_list = []
    for word in sorted(later):
        rows, need = decoded[word]
        need_tokens = {token(e) for e in need}
        k = word_bin[word] if word_bin else next((k for k, b in enumerate(bins) if need_tokens <= set(b)), 0)
        place = {e: bins[k].index(token(e)) + 1 for e in need if token(e) in bins[k]} if need else {}
        if word in soft_override:
            k, place = soft_override[word]
        t = background.snes_tile([[place.get((word >> 12, i), 0) if i else 0 for i in row] for row in rows])
        number = ndyn_base + len(dyn_list)
        dyn_list.append((word, t, k))
        snes_word[word] = number | (slot_of_bin[k] if slot_of_bin else k) << 10
    if len(tiles) + len(dyn_list) > MAX_TILES:
        raise ValueError(f"the room needs {len(tiles) + len(dyn_list)} tiles, more than {MAX_TILES}")
    tile_data = b"".join(sorted(tiles, key=tiles.get)) + b"".join(t for _, t, _ in dyn_list)

    nslots = (max(1, min(budget, region_plan["slots_used"])) if region_plan else len(bins))
    cgram = [0] * (16 * max(8, nslots))
    cgram[0] = background.snes_colour(backdrop)

    def bin_colour(k, j):
        t = bins[k][j - 1]
        if packing == "mixed":
            return background.snes_colour(t[1] if t[0] == "c" else nine[t[1:]])
        return background.snes_colour(nine[t])

    held = {}
    if packing == "mixed":
        for e in used:
            held.setdefault(token(e), []).append(e)
    else:
        for e in used:
            held.setdefault(e, []).append(e)
    bin_entries = []                # per bin: {"p,e": position}
    bin_positions = []              # per bin: 16 positions, each the list of PC Engine entries it holds
    for k, b in enumerate(bins):
        pos = [None] * 16
        ent = {}
        for j, t in enumerate(b, 1):
            pos[j] = [list(e) for e in held.get(t, [])]
            for e in held.get(t, []):
                ent[f"{e[0]},{e[1]}"] = j
        bin_entries.append(ent)
        bin_positions.append(pos)
    start_key = None
    if region_plan:
        keys = region_plan["keys"]
        c0, r0, nc, nr = room2_regions.key_range(allcells, region_margin)
        sk = (min(max((f["x_screen"] * 256 + f["x_lo"]) // 64, c0), c0 + nc - 1), min(max((f["y_screen"] * 256 + f["y_lo"]) // 64, r0), r0 + nr - 1))
        start_key = sk
        resident = region_plan["resident"][sk] if region_plan["slots_used"] <= budget else range(len(bins))     # a room that does not fit: one map, every bin folded onto the slots
    else:
        resident = range(len(bins))
    snes_to_pce = [[None] * 16 for _ in range(max(nslots, 1))]
    pce_to_snes = {}
    for k in resident:
        sl = slot_of_bin[k] if slot_of_bin else k
        if sl >= len(snes_to_pce):
            continue
        for j in range(1, len(bins[k]) + 1):
            cgram[sl * 16 + j] = bin_colour(k, j)
            snes_to_pce[sl][j] = bin_positions[k][j] if packing == "mixed" else (list(bins[k][j - 1]))
        for key, j in bin_entries[k].items():
            pce_to_snes.setdefault(key, []).append([sl, j])
    if packing == "entry":
        for k in resident:
            sl = slot_of_bin[k] if slot_of_bin else k
            for j, e in enumerate(bins[k], 1):
                pce_to_snes.setdefault(f"{e[0]},{e[1]}", [])
                if [sl, j] not in pce_to_snes[f"{e[0]},{e[1]}"]:
                    pce_to_snes[f"{e[0]},{e[1]}"].append([sl, j])

    screens = [[snes_word[w] for w in pce[n]] for n in sorted(pce)]
    meta = {
        "stage": stage, "step": step, "entry": entry, "character": character, "from_dump": bool(dump),
        "record": dict(f, bytes=rec),
        "rectangle": {"x_min": f["x_min"], "x_max": f["x_max"], "y_min": f["y_min"], "y_max": f["y_max"]},
        "camera_mode": f["camera_mode"], "raster_effect": f["raster_effect"],
        "beyond_record": f["camera_mode"] in BEYOND_RECORD,
        "screens": [{"screen": n, "cells": cells[n]} for n in sorted(cells)],
        "pairs": len(decoded), "tiles": len(tiles) + len(dyn_list), "palettes": nslots, "bins": len(bins), "plain_palettes": plain_bins, "palettes_by_colour": by_colour,
        "snes_to_pce": snes_to_pce, "pce_to_snes": pce_to_snes,
        "unset_pattern_words": len(unset_words), "unset_colours": len(unset_colours),
        "past_video_memory": len(past),
    }
    if packing == "mixed":
        changing = sorted(e for e in used if e in keep)
        meta.update({
            "pack": "mixed", "palettes_by_entry": len(fewest([need for _, need in decoded.values()])),
            "changing": [list(e) for e in sorted(keep)], "changing_used": [list(e) for e in changing],
            "kept_unset_colour": [list(e) for e in sorted(unknown - keep)],
            "merged_by_colour": len(used) - len(changing) - len(unknown - keep),
        })
        if writers_found is not None:
            meta["writers"] = [{"where": w, "kind": kind, "script": n, "entries": [list(e) for e in bg], "note": note}
                               for w, kind, n, bg, note in writers_found if bg]
    meta["fits"] = (budget is None) or (nslots <= budget and (not region_plan or region_plan["slots_used"] <= budget))
    if region_plan:
        meta["region"] = {
            "margin": region_margin, "packer": region_plan["packer"], "slots_used": region_plan["slots_used"],
            "max_resident": region_plan["max_resident"], "floor": region_plan["floor"], "start": list(start_key), "bins": len(bins),
            "window": [c0, r0, nc, nr],
            "slot_of_bin": slot_of_bin, "bin_entries": bin_entries, "bin_positions": bin_positions,
            "resident": {f"{k[0]},{k[1]}": v for k, v in region_plan["resident"].items()},
        }
    if packed_soft or (pack_soft and soft is not None):
        meta["soft_words"] = {f"{w:04X}": snes_word[w] for w in sorted(set(soft or ())) if w in snes_word and w not in screen_words}
        meta["soft_left"] = len(soft_left)
        meta["soft_approximated"] = 0
    if extra is not None:
        meta["extra_words"] = {f"{w:04X}": snes_word[w] for w in sorted(set(extra))}
    if soft is not None and not pack_soft:
        meta["soft_words"] = {f"{w:04X}": snes_word[w] for w in sorted(soft_placed)}
        meta["soft_left"] = len(soft_left)
        meta["soft_approximated"] = len(soft_approx)
    if dyn_list:
        # the 16 positions colour index i takes in the palette a dynamic word uses: its own entry's position, else (a colour the room's
        # tiles never held at that index) the nearest colour of that palette; index 0 stays 0
        def near(pal, i, k):
            c = colours[pal * 16 + i] or 0
            best, bd = 0, None
            for j in range(1, 16):
                if j > len(bins[k]):
                    continue
                v = bin_colour(k, j)
                r = lambda w: ((w & 31), (w >> 5) & 31, (w >> 10) & 31)
                d = sum((a - b) ** 2 for a, b in zip(r(v), r(background.snes_colour(c))))
                if bd is None or d < bd:
                    best, bd = j, d
            return best
        dyn_meta = []
        for word, t, k in dyn_list:
            pal = word >> 12
            lut = [0] * 16
            for i in range(1, 16):
                tok = token((pal, i))
                lut[i] = bins[k].index(tok) + 1 if tok in bins[k] else near(pal, i, k)
            dyn_meta.append({"word": word, "tile": snes_word[word] & 0x3FF, "palette": (slot_of_bin[k] if slot_of_bin else k), "lut": lut, "pce_tile": word & 0xFFF})
        meta["dynamic"] = dyn_meta
        meta["dynamic_tiles"] = {f"{t:03X}": [(vram[t * 16 + k] or 0) for k in range(16)] for t in sorted({d["pce_tile"] for d in dyn_meta})}
    return tile_data, screens, cgram, meta


def dump_bat(base):
    """DUMPBASE.video's background table: the VDC's 64 x 64 words at VRAM 0, row by row (the
    dump's MWR must say 64 by 64: bits 4-5 = 1, bit 6 set)."""
    d = open(base + ".video", "rb").read()
    mwr = d[REGISTERS_AT + 4 * 6]
    if (mwr >> 4) & 7 != 5:
        raise ValueError(f"{base}: MWR ${mwr:02X} is not a 64 by 64 background table")
    return [d[2 * i] | d[2 * i + 1] << 8 for i in range(64 * 64)]


def snes_bat(bat):
    """The 64 x 64 PC Engine table (row by row) in the SNES's 64 x 64 order: four 32 x 32 screens,
    top-left, top-right, bottom-left, bottom-right, each row by row."""
    return [bat[((q >> 1) * 32 + r) * 64 + (q & 1) * 32 + c] for q in range(4) for r in range(32) for c in range(32)]


def main():
    ap = argparse.ArgumentParser(description="a room's background as SNES data")
    ap.add_argument("stage")
    ap.add_argument("step", type=int)
    ap.add_argument("entry")
    ap.add_argument("character", type=int, nargs="?", default=0)
    ap.add_argument("--from-dump")
    ap.add_argument("--out", required=True)
    ap.add_argument("--bat", action="store_true")
    ap.add_argument("--pack", choices=("entry", "mixed"), default="entry")
    a = ap.parse_args()
    bat = None
    if a.bat:
        if not a.from_dump:
            ap.error("--bat needs --from-dump")
        bat = dump_bat(a.from_dump)
    tiles, screens, cgram, meta = convert(int(a.stage, 16), a.step, int(a.entry, 16), a.character, a.from_dump, bat,
                                          packing=a.pack)
    os.makedirs(a.out, exist_ok=True)
    open(os.path.join(a.out, "tiles.bin"), "wb").write(tiles)
    open(os.path.join(a.out, "screens.bin"), "wb").write(b"".join(w.to_bytes(2, "little") for s in screens for w in s))
    open(os.path.join(a.out, "palette.bin"), "wb").write(b"".join(w.to_bytes(2, "little") for w in cgram))
    if bat is not None:
        open(os.path.join(a.out, "bat.bin"), "wb").write(
            b"".join(meta["extra_words"][f"{w:04X}"].to_bytes(2, "little") for w in snes_bat(bat)))
    with open(os.path.join(a.out, "meta.json"), "w") as f:
        json.dump(meta, f, indent=1)
        f.write("\n")
    r = meta["rectangle"]
    print(f"room: stage {meta['stage']:02X} step {meta['step']} entry {meta['entry']:02X}"
          f"{' (from the dump)' if a.from_dump else ''}: camera mode ${meta['camera_mode']:02X}"
          f"{' (beyond the record)' if meta['beyond_record'] else ''}, raster effect {meta['raster_effect']}, "
          f"columns {r['x_min']}-{r['x_max']}, rows {r['y_min']}-{r['y_max']}: {len(screens)} screens, "
          f"{meta['pairs']} tilemap words, {meta['tiles']} tiles, "
          + (f"{meta['palettes']} palettes by entry " if a.pack == "entry" else
             f"{meta['palettes']} palettes mixed ({len(meta['changing_used'])} entries written in play and "
             f"{len(meta['kept_unset_colour'])} of unset colour kept apart, "
             f"{meta['merged_by_colour']} merged by colour; {meta['palettes_by_entry']} by entry) ")
          + f"({meta['palettes_by_colour']} by colour){' -- OVER 7' if meta['palettes'] > 7 else ''}; "
          f"unset: {meta['unset_pattern_words']} pattern words, {meta['unset_colours']} colours; "
          f"{meta['past_video_memory']} words past video memory")


if __name__ == "__main__":
    main()
