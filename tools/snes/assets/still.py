#!/usr/bin/env python3
"""still.py -- a still frame's sprites, converted to SNES OBJ, OBJ memory and sprite palettes.

    python3 tools/snes/assets/still.py STAGE STEP DUMPBASE [CHARACTER] [--from-dump] --out DIR

STAGE is hex; DUMPBASE is a `dump` of tools/snes/measure (DUMPBASE.video). The sprite table is
always the one the VDC holds in DUMPBASE.video (byte 131072 on): the picture on screen is drawn
from that table, which is one copy older than the one the game has just written to VRAM $1000
(the one sprites.py makes, for the next frame). The cells' patterns come from the video memory
model and the colours from the palette model, as background.py builds them from the disc (the
stage's loads as CHARACTER, the section's start list and script); with --from-dump both come
from DUMPBASE.video instead.

The disc-only conversion also draws the player's cells, which the game changes frame by frame
(player.py): it reads DUMPBASE.ram for the player's frame (object slot 0) and list channel 7.
If the channel is idle, the frame's list is what VRAM holds, and it is run into the model
before converting. If a list is still waiting there, VRAM holds an earlier frame's list that
the dump does not name: no player list is run, and still.json says the player's cells could
not be told from this dump. Then the HUD's cells and colours are drawn from the game's state
in the same RAM (hud.py); when the HUD is not settled there, nothing of it is drawn and
still.json says why.

The original's sprites (the sprite table, 64 entries of y, x, pattern, attribute):

  - x and y are 10 bits; an entry with both 0 is unused; the sprite's top-left picture pixel
    is (x - 32, y - 64); it is 32 wide if attribute bit 8 is set, else 16, and 16, 32, 64, 64
    high for attribute bits 12-13 = 0 to 3; bit 11 flips it left-right and bit 15 top-bottom,
    cells and all; bits 0-3 are its palette (colour 256 + palette * 16 + index; index 0 is
    transparent); bit 7 puts it in front of the background, else behind every background
    pixel whose index is not 0. A lower entry is in front of a higher one.
  - its first cell is p = (pattern >> 1) & $3FF, with bit 0 cleared when it is 32 wide, bit 1
    when 32 high, bits 1-2 when 64 high; the 16 x 16 cell at column cx, row cy is p + cx + 2cy;
    a cell is the 64 VRAM words from cell * 64: plane k of row r is word k * 16 + r, bit 15
    the leftmost pixel.

Converted, with sprite pixels kept as they are (docs/rondo/SNES_PLAN.md section 10):

  - each cell with any pixel not 0 becomes one 16 x 16 OBJ, in table order, placed where the
    cell shows after the sprite's flips and carrying them; OBJ priority 2 for attribute bit 7,
    else 1 (in Mode 1, in front of and behind background 1's priority-0 tiles); the SNES puts
    the lowest OBJ in front, then that OBJ's priority decides against the layers, as the
    original does. A cell that would not touch the 256 x 224 picture is left out (the SNES's
    8-bit Y would otherwise wrap it onto the screen);
  - cells with the same 64 words share one slot of OBJ memory; slot k is tile number
    (k // 8) * 32 + (k % 8) * 2 and the cell's four 8 x 8 tiles are N, N + 1, N + 16, N + 17
    (background.py's 4bpp layout); at most 128 slots and 128 OBJ;
  - the PC Engine palettes in use (those a drawn pixel names), in ascending number, each go to
    the first of the 8 SNES sprite palettes whose colours already set agree with it at every
    index both use, else to a new one; an SNES palette holds each used index's colour by the
    port's colour rule, the rest 0;
  - OAM: X low byte, Y, tile low byte, then v-flip (bit 7), h-flip (6), priority (5-4), palette
    (3-1) and tile bit 8 (0); then the 32-byte high table, two bits an OBJ: X bit 8 and the
    size bit (set: 16 x 16). An unused OBJ is X 0, Y 240, the rest 0.

Writes into DIR: obj.bin (OBJ memory's 512 tiles, 16,384 bytes, for VRAM word $4000), oam.bin
(544 bytes), objpal.bin (128 words, CGRAM 128-255) and still.json (the counts, which PC Engine
palettes each SNES palette holds, and how many pattern words and colours the model had not set,
which are taken as 0).
"""
import argparse
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import background  # noqa: E402
import hud  # noqa: E402
import player  # noqa: E402
import video as vram_lists  # noqa: E402

HEIGHT = (16, 32, 64, 64)
MAX_SLOTS = 128
MAX_OBJ = 128
SPRITES_AT = 131072             # the VDC's sprite table in a .video dump: 64 entries of 4 words
PICTURE_W, PICTURE_H = 256, 224


def slot_tile(k):
    return (k // 8) * 32 + (k % 8) * 2


def cell_pixels(words):
    """A 16 x 16 cell's 64 pattern words as 16 rows of 16 colour indices."""
    return [[sum(((words[k * 16 + r] >> (15 - x)) & 1) << k for k in range(4)) for x in range(16)] for r in range(16)]


def convert(stage, step, dumpbase, character=0, from_dump=False):
    m, s, vram, colours = background.section_view(stage, step, character)
    player_cells = hud_drawn = None
    if from_dump:
        vram, colours = background.from_dump(dumpbase)
    else:
        ram = open(dumpbase + ".ram", "rb").read()[32 * 8192:33 * 8192]
        if ram[player.CHANNEL_KIND] == 0:
            number = player.Player(m).list_for(ram[player.OBJ_FRAME])
            v = vram_lists.Video(m, 0)
            m.on_call = None
            v.vram = vram               # the model background.py built, drawn into
            vram_lists.run_numbered(v, m, number)
            player_cells = f"list {number:02X} for frame {ram[player.OBJ_FRAME]:02X}"
        else:
            player_cells = (f"not told: list {ram[player.CHANNEL_LIST]:02X} is waiting on channel 7, "
                            "so VRAM holds an earlier frame's list")
        try:
            hud_drawn = hud.Hud(m).apply(vram, colours, ram)
        except ValueError as e:
            hud_drawn = f"not drawn: {e}"
    video = open(dumpbase + ".video", "rb").read()
    table = [struct.unpack_from("<4H", video, SPRITES_AT + 8 * i) for i in range(64)]

    unset_words, unset_colours = set(), set()
    objs = []                   # (x, y, slot, hflip, vflip, priority, PC Engine palette)
    slots = {}                  # 64 words -> slot
    used = {}                   # PC Engine palette -> set of indices drawn
    count, outside = 0, 0
    for entry in table:
        if entry[0] == 0 and entry[1] == 0:
            continue
        y, x, pattern, attr = entry
        count += 1
        x, y = (x & 0x3FF) - 32, (y & 0x3FF) - 64
        w, h = 32 if attr & 0x100 else 16, HEIGHT[(attr >> 12) & 3]
        hflip, vflip, pal = bool(attr & 0x800), bool(attr & 0x8000), attr & 15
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
                        unset_words.add(cell * 64 + i)
                        v = 0
                    words.append(v)
                words = tuple(words)
                pixels = cell_pixels(words)
                drawn = {i for row in pixels for i in row if i}
                if not drawn:
                    continue
                ox = x + 16 * (cols - 1 - cx if hflip else cx)
                oy = y + 16 * (rows - 1 - cy if vflip else cy)
                if not (-16 < ox < PICTURE_W and -16 < oy < PICTURE_H):
                    outside += 1
                    continue
                if words not in slots:
                    slots[words] = len(slots)
                used.setdefault(pal, set()).update(drawn)
                objs.append((ox, oy, slots[words], hflip, vflip, 2 if attr & 0x80 else 1, pal))
    if len(slots) > MAX_SLOTS:
        raise ValueError(f"the frame needs {len(slots)} cells of OBJ memory, more than {MAX_SLOTS}")
    if len(objs) > MAX_OBJ:
        raise ValueError(f"the frame needs {len(objs)} OBJ, more than {MAX_OBJ}")

    # The SNES sprite palettes: {index: nine-bit colour} each, and which PC Engine palettes each holds.
    given, held, members = {}, [], []
    for pal in sorted(used):
        mine = {}
        for i in sorted(used[pal]):
            c = colours[256 + pal * 16 + i]
            if c is None:
                unset_colours.add(256 + pal * 16 + i)
                c = 0
            mine[i] = c
        k = next((k for k, h in enumerate(held) if all(h[i] == c for i, c in mine.items() if i in h)), None)
        if k is None:
            k = len(held)
            held.append({})
            members.append([])
        held[k].update(mine)
        members[k].append(pal)
        given[pal] = k
    if len(held) > 8:
        raise ValueError(f"the frame's sprites need {len(held)} palettes, more than 8")

    obj = bytearray(512 * 32)
    for words, k in slots.items():
        pixels = cell_pixels(words)
        n = slot_tile(k)
        for t, (dx, dy) in zip((n, n + 1, n + 16, n + 17), ((0, 0), (8, 0), (0, 8), (8, 8))):
            obj[t * 32:t * 32 + 32] = background.snes_tile([row[dx:dx + 8] for row in pixels[dy:dy + 8]])
    oam = bytearray(544)
    for j in range(MAX_OBJ):
        if j < len(objs):
            ox, oy, k, hflip, vflip, prio, pal = objs[j]
            n = slot_tile(k)
            oam[4 * j:4 * j + 4] = bytes((ox & 0xFF, oy & 0xFF, n & 0xFF,
                                          vflip << 7 | hflip << 6 | prio << 4 | given[pal] << 1 | (n >> 8) & 1))
            oam[512 + j // 4] |= (((ox >> 8) & 1) | 2) << (2 * (j % 4))
        else:
            oam[4 * j:4 * j + 4] = bytes((0, 240, 0, 0))
    cgram = [0] * 128
    for k, h in enumerate(held):
        for i, c in h.items():
            cgram[k * 16 + i] = background.snes_colour(c)

    meta = {
        "stage": stage, "step": step, "character": character, "from_dump": from_dump,
        "sprites": count, "obj": len(objs), "cells_outside_picture": outside, "slots": len(slots),
        "palettes": len(held), "palette_members": members,
        "unset_pattern_words": len(unset_words), "unset_colours": len(unset_colours),
        "player_cells": player_cells,
        "hud": hud_drawn,
    }
    return bytes(obj), bytes(oam), cgram, meta


def main():
    ap = argparse.ArgumentParser(description="a still frame's sprites as SNES OBJ")
    ap.add_argument("stage")
    ap.add_argument("step", type=int)
    ap.add_argument("dumpbase")
    ap.add_argument("character", type=int, nargs="?", default=0)
    ap.add_argument("--from-dump", action="store_true")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    obj, oam, cgram, meta = convert(int(a.stage, 16), a.step, a.dumpbase, a.character, a.from_dump)
    os.makedirs(a.out, exist_ok=True)
    open(os.path.join(a.out, "obj.bin"), "wb").write(obj)
    open(os.path.join(a.out, "oam.bin"), "wb").write(oam)
    open(os.path.join(a.out, "objpal.bin"), "wb").write(b"".join(w.to_bytes(2, "little") for w in cgram))
    with open(os.path.join(a.out, "still.json"), "w") as f:
        json.dump(meta, f, indent=1)
        f.write("\n")
    print(f"still: stage {meta['stage']:02X} step {meta['step']}{' (from the dump)' if a.from_dump else ''}: "
          f"{meta['sprites']} sprites, {meta['obj']} OBJ, {meta['slots']} cells, {meta['palettes']} palettes "
          f"{meta['palette_members']}; unset: {meta['unset_pattern_words']} pattern words, {meta['unset_colours']} colours"
          + (f"; the player's cells: {meta['player_cells']}" if meta["player_cells"] else ""))


if __name__ == "__main__":
    main()
