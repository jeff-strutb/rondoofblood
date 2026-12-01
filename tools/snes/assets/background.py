#!/usr/bin/env python3
"""background.py -- a section's starting background, converted to SNES tiles, tilemap and palettes.

    python3 tools/snes/assets/background.py STAGE STEP [CHARACTER] [--from-dump DUMPBASE] --out DIR

STAGE is hex. From the disc alone (disc.py): the stage's loads and the section's start list
give video memory (video.py), the script the section starts gives the 512 colours
(palettes.py), the section's level map gives the screens (sections.py, maps.py, blocks.py),
and entry record 0 gives the camera (the record a stage's start uses). With --from-dump the
video memory words and the 512 colours are DUMPBASE.video's instead (a `dump` of
tools/snes/measure), everything else still the disc's: that proves the conversion apart from
whether the models are complete.

The conversion:

  - the screens the 256 x 224 view touches are laid into a 64 x 64 tilemap as the original
    lays them: screen (sx, sy) of the level map in quadrant (sx & 1, sy & 1);
  - each distinct PC Engine tilemap word (palette, tile) used is decoded to 8 x 8 colour
    indices (word r of the tile: planes 0 and 1 of row r in its low and high byte; word 8 + r:
    planes 2 and 3; bit 7 leftmost); its colour set is the nine-bit colours of its non-zero
    indices (index 0 shows the backdrop, colour entry 0, in every palette);
  - the sets are packed into at most 8 palettes of 15 (pack.py); a palette's colours are in
    ascending nine-bit order at positions 1 to 15, position 0 is transparent and shows the
    backdrop; each tile goes to the first palette holding its set and is re-drawn with it;
  - tiles are SNES 4bpp (row r: plane 0 in byte 2r, plane 1 in 2r+1, planes 2 and 3 in 16+2r
    and 17+2r; bit 7 leftmost), identical tiles share a number, number 0 is blank, at most 1024;
  - a SNES tilemap word is tile | palette << 10; the 64 x 64 map is four 32 x 32 screens in the
    order top-left, top-right, bottom-left, bottom-right;
  - a nine-bit colour (green bits 6-8, red 3-5, blue 0-2) becomes the SNES word with red in
    bits 0-4, green 5-9, blue 10-14, each level L as L << 2 | L >> 1;
  - the scroll: HOFS = X mod 512; VOFS = (Y - 1) mod 512, since the SNES's first visible line
    shows background row VOFS + 1.

Writes into DIR: tiles.bin (32 bytes a tile from tile 0), map.bin (4096 words, low byte first),
palette.bin (128 words: entry 0 the backdrop, entry k * 16 + j colour j of palette k, the rest
0) and meta.json (the scroll, the camera, the counts, and how many pattern words and colours the
conversion used that the model had not set, which it takes as 0).
"""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import blocks  # noqa: E402
import disc  # noqa: E402
import maps  # noqa: E402
import pack  # noqa: E402
import palettes  # noqa: E402
import sections  # noqa: E402
import video  # noqa: E402

VIEW_W, VIEW_H = 256, 224
MAX_TILES = 1024
PALETTE_AT = 131584             # the 512 colours in a .video dump, after VRAM and the sprite table


def snes_colour(c):
    """A nine-bit PC Engine colour as the SNES's 15-bit colour word."""
    def level(v):
        return v << 2 | v >> 1
    return level((c >> 3) & 7) | level((c >> 6) & 7) << 5 | level(c & 7) << 10


def indices(pattern):
    """A PC Engine tile's 16 pattern words as 8 rows of 8 colour indices."""
    rows = []
    for r in range(8):
        a, b = pattern[r], pattern[8 + r]
        rows.append([((a >> bit) & 1) | ((a >> (8 + bit)) & 1) << 1 | ((b >> bit) & 1) << 2 | ((b >> (8 + bit)) & 1) << 3
                     for bit in range(7, -1, -1)])
    return rows


def snes_tile(rows):
    """8 rows of 8 colour positions (0-15) as a SNES 4bpp tile, 32 bytes."""
    out = bytearray(32)
    for r, row in enumerate(rows):
        for x, v in enumerate(row):
            bit = 0x80 >> x
            for plane in range(4):
                if v >> plane & 1:
                    out[(16 if plane >= 2 else 0) + 2 * r + (plane & 1)] |= bit
    return bytes(out)


def section_view(stage, step, character):
    """The disc's part: memory, the section's sections table, the VRAM and palette models."""
    m = disc.Memory()
    v = video.Video(m, 0)
    m.start()
    m.stage(stage, character)
    s = sections.Sections(m)
    m.on_call = None
    video.run_numbered(v, m, s.start_list(step))
    colours = palettes.Palettes(m).played(s.start_script(step, character))
    return m, s, v.vram, colours


def from_dump(base):
    d = open(base + ".video", "rb").read()
    vram = [d[2 * i] | d[2 * i + 1] << 8 for i in range(0x8000)]
    colours = [(d[PALETTE_AT + 2 * i] | d[PALETTE_AT + 2 * i + 1] << 8) & 0x1FF for i in range(512)]
    return vram, colours


def convert(stage, step, character, dump=None):
    m, s, vram, colours = section_view(stage, step, character)
    if dump:
        vram, colours = from_dump(dump)
    level = s.map(step)
    e = s.entry(0)
    cam_x = e["x_screen"] * 256 + e["x_lo"]
    cam_y = e["y_screen"] * 256 + e["y_lo"]
    screen_of = maps.Maps(m)
    block = blocks.blocks(m)

    # The PC Engine tilemap the view needs, {(tx, ty): word}.
    pce_map = {}
    laid = []
    for sy in sorted({cam_y >> 8, (cam_y + VIEW_H - 1) >> 8}):
        for sx in sorted({cam_x >> 8, (cam_x + VIEW_W - 1) >> 8}):
            if sx > 15 or sy > 15 or sy * 16 + sx >= len(level) or level[sy * 16 + sx] == 0:
                continue
            laid.append((sx, sy, level[sy * 16 + sx]))
            for row, cols in enumerate(screen_of.screen(level[sy * 16 + sx])):
                for col, key in enumerate(cols):
                    for i, word in enumerate(block[key]):
                        pce_map[((sx & 1) * 32 + col * 4 + i % 4, (sy & 1) * 32 + row * 4 + i // 4)] = word

    # Each (palette, tile) decoded, with its colour set.
    unset_words, unset_colours = set(), set()
    decoded = {}
    for word in sorted(set(pce_map.values())):
        pal, tile = word >> 12, word & 0xFFF
        if tile * 16 + 15 >= len(vram):
            raise ValueError(f"tilemap word ${word:04X} names tile ${tile:03X}, past video memory")
        pattern = []
        for k in range(16):
            w = vram[tile * 16 + k]
            if w is None:
                unset_words.add(tile * 16 + k)
                w = 0
            pattern.append(w)
        rows = indices(pattern)
        nine = {}
        for i in {i for row in rows for i in row if i}:
            c = colours[pal * 16 + i]
            if c is None:
                unset_colours.add(pal * 16 + i)
                c = 0
            nine[i] = c
        decoded[word] = (rows, nine)
    backdrop = colours[0]
    if backdrop is None:
        unset_colours.add(0)
        backdrop = 0

    bins = [sorted(b) for b in pack.pack([set(n.values()) for _, n in decoded.values()])]
    tiles = {bytes(32): 0}
    snes_word = {}
    for word, (rows, nine) in decoded.items():
        need = set(nine.values())
        k = next((k for k, b in enumerate(bins) if need <= set(b)), 0)
        place = {i: bins[k].index(c) + 1 for i, c in nine.items()}
        t = snes_tile([[place.get(i, 0) for i in row] for row in rows])
        if t not in tiles:
            tiles[t] = len(tiles)
        snes_word[word] = tiles[t] | k << 10
    if len(tiles) > MAX_TILES:
        raise ValueError(f"the view needs {len(tiles)} tiles, more than {MAX_TILES}")

    tilemap = [0] * 4096
    for (tx, ty), word in pce_map.items():
        tilemap[((ty >> 5) * 2 + (tx >> 5)) * 0x400 + (ty & 31) * 32 + (tx & 31)] = snes_word[word]
    cgram = [0] * 128
    cgram[0] = snes_colour(backdrop)
    for k, b in enumerate(bins):
        for j, c in enumerate(b):
            cgram[k * 16 + 1 + j] = snes_colour(c)

    meta = {
        "stage": stage, "step": step, "character": character, "from_dump": bool(dump),
        "camera_x": cam_x, "camera_y": cam_y,
        "hofs": cam_x % 512, "vofs": (cam_y - 1) % 512,
        "screens": [{"x": sx, "y": sy, "screen": n} for sx, sy, n in laid],
        "tiles": len(tiles), "palettes": len(bins), "pairs": len(decoded),
        "unset_pattern_words": len(unset_words), "unset_colours": len(unset_colours),
    }
    return b"".join(sorted(tiles, key=tiles.get)), tilemap, cgram, meta


def main():
    ap = argparse.ArgumentParser(description="a section's starting background as SNES data")
    ap.add_argument("stage")
    ap.add_argument("step", type=int)
    ap.add_argument("character", type=int, nargs="?", default=0)
    ap.add_argument("--from-dump")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    tiles, tilemap, cgram, meta = convert(int(a.stage, 16), a.step, a.character, a.from_dump)
    os.makedirs(a.out, exist_ok=True)
    open(os.path.join(a.out, "tiles.bin"), "wb").write(tiles)
    open(os.path.join(a.out, "map.bin"), "wb").write(b"".join(w.to_bytes(2, "little") for w in tilemap))
    open(os.path.join(a.out, "palette.bin"), "wb").write(b"".join(w.to_bytes(2, "little") for w in cgram))
    with open(os.path.join(a.out, "meta.json"), "w") as f:
        json.dump(meta, f, indent=1)
        f.write("\n")
    print(f"background: stage {meta['stage']:02X} step {meta['step']}{' (from the dump)' if a.from_dump else ''}: "
          f"camera ({meta['camera_x']}, {meta['camera_y']}), {meta['pairs']} tilemap words, {meta['tiles']} tiles, "
          f"{meta['palettes']} palettes; unset: {meta['unset_pattern_words']} pattern words, {meta['unset_colours']} colours")


if __name__ == "__main__":
    main()
