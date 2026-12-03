#!/usr/bin/env python3
"""bgfx_data.py -- the build-time data of the background pattern effects (snes/engine/bgfx_*.s, snes/engine/bgfx_NOTES.txt).

    python3 tools/snes/engine/bgfx_data.py [--out DIR]       (needs build/rondo/disc/track02.bin; about 5 s)

Writes into build/snes/engine/bgfx/ (or DIR):

  water.bin   4,352 bytes   the water of Stage 02: the bytes $8000-$90FF of the bank $14 above the RAM base (DrawWaterTiles051B's source: the moving rows'
                            sixteen pages of eight-word rows 32 bytes apart, then the merged rows' four), read by CopyEightWordsToVram051B and
                            MergeEightWordsToVram051B through zTemp08-09
  wave.bin    1,536 bytes   Stage 05's wave: for each of the 8 source lists CopyWaveColumns093A walks (phase & 7), its 12 runs of 8 pattern words (the first half of
                            a source tile, 16 bytes) as the stage's start has them in video memory
  copy8.bin   1,024 bytes   Stage 07's CopyEightVramRows0BFF: for each of the 8 lists (A & 7) its 8 runs of 8 pattern words

and the stage's dynamic tiles `dynamic_tiles(stage)`: the PC Engine tile numbers whose pixels these routines change; tools/snes/engine/bg_load_build.py
passes them to room.py so that every map word with such a tile gets a tile of its own.
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
sys.path.insert(0, HERE)
import disc  # noqa: E402
import background  # noqa: E402
import bgfx_progread as prog_read  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "engine", "bgfx")

# the tiles each stage's routines write (the pattern addresses of their tables / 16): water $1800-$18EF, wave $1760-$181F, Stage 07's rows $2000-$205F
DYNAMIC = {
    0x02: range(0x180, 0x18F),
    0x05: range(0x176, 0x182),
    0x07: range(0x200, 0x206),
}
WAVE_DEST_TILE = 0x176
COPY8_DEST = (0x200, 0x201, 0x202, 0x0FF, 0x203, 0x204, 0x205, 0x0FF)


def dynamic_tiles(stage):
    return set(DYNAMIC.get(stage, ()))


def water():
    m = disc.Memory()
    m.start()
    m.stage(2, 0)
    return bytes(m.bank[disc.BASE + 0x14][:0x1100])


def runs_from(vram, tiles):
    out = bytearray()
    for t in tiles:
        for k in range(8):
            w = vram[t * 16 + k] or 0
            out += bytes((w & 0xFF, w >> 8))
    return bytes(out)


def wave():
    # CopyWaveColumns093A (program 093B:24C, run B24C): the source list pointers at $B2D5, 12 words each
    _, _, vram, _ = background.section_view(5, 0, 0)
    ptrs = prog_read.words("093B", 0x24C, 0xB24C, 0xB2D5, 8)
    out = b""
    for p in ptrs:
        srcs = prog_read.words("093B", 0x24C, 0xB24C, p, 12)
        assert all(a & 0xF == 0 for a in srcs), srcs
        out += runs_from(vram, [a >> 4 for a in srcs])
    return out


def copy8():
    # CopyEightVramRows0BFF (program 0BFF:4F8, run D4F8): the list pointers at $D579, 8 words each
    _, _, vram, _ = background.section_view(7, 0, 0)
    ptrs = prog_read.words("0BFF", 0x4F8, 0xD4F8, 0xD579, 8)
    out = b""
    for p in ptrs:
        srcs = prog_read.words("0BFF", 0x4F8, 0xD4F8, p, 8)
        assert all(a & 0xF == 0 for a in srcs), srcs
        out += runs_from(vram, [a >> 4 for a in srcs])
    return out


MAX_VARIANTS = 64               # the run time's room for a room's variants (bgfx.inc BGFX_VARS)

# the four effect classes of the water, wave and rows copies: (states, names). A class's table holds, for every state s and every variant of the class in the
# order of their SNES tile numbers (m), the 32 bytes of the tile the effect leaves there (the PC Engine tile after the effect, recoded to the variant's palette).
#   0 water rows  (CopyEightWordsToVram051B): tile $180 + Y, state = the phase 0-15 (zTemp09 - $80): words 0-7 := the phase's page, row (Y & 7) of 32 bytes
#   1 water merge (MergeEightWordsToVram051B): tile $18A + Y, state = phase & 3: the low bytes of words 0-7 := the 8 even bytes of 32 at $1000 + 32 * state
#   2 wave        (CopyWaveColumns093A): tile $176 + d, state = list * 4 + (turn & 3): words 0-7 := the source of run r = (d & $FC) | ((d - turn) & 3) of the list
#   3 rows        (CopyEightVramRows0BFF): tile COPY8_DEST[d], state as the wave's, with 8 runs a list
CLASS_STATES = (16, 4, 32, 32)


def tile_class(stage, tile):
    """(class, index d) of a PC Engine tile the stage's routines write, else None."""
    if stage == 2 and 0x180 <= tile <= 0x189:
        return 0, tile - 0x180
    if stage == 2 and 0x18A <= tile <= 0x18E:
        return 1, tile - 0x18A
    if stage == 5 and WAVE_DEST_TILE <= tile < WAVE_DEST_TILE + 12:
        return 2, tile - WAVE_DEST_TILE
    if stage == 7 and tile in COPY8_DEST and tile != 0xFF:
        return 3, COPY8_DEST.index(tile)
    return None


_src = {}


def sources():
    if not _src:
        _src["water"], _src["wave"], _src["copy8"] = water(), wave(), copy8()
    return _src


def state_words(cls, d, s, init):
    """The 16 pattern words of a class's tile d after the effect in state s (init: the 16 words at the section's start)."""
    w = list(init)
    src = sources()
    if cls == 0:
        off = s * 256 + (d & 7) * 32
        for k in range(8):
            w[k] = src["water"][off + 2 * k] | src["water"][off + 2 * k + 1] << 8
    elif cls == 1:
        off = 0x1000 + s * 32
        for k in range(8):
            w[k] = (w[k] & 0xFF00) | src["water"][off + 2 * k]
    else:
        lst, turn = s >> 2, s & 3
        if cls == 2:
            r, blob, n = (d & 0xFC) | ((d - turn) & 3), src["wave"], 12
        else:
            r, blob, n = (d & 0xFC) | ((d - turn) & 3), src["copy8"], 8
        at = (lst * n + r) * 16
        for k in range(8):
            w[k] = blob[at + 2 * k] | blob[at + 2 * k + 1] << 8
    return w


def variant_tile(words, lut):
    """The SNES tile (32 bytes) of PC Engine pattern words with colour index i drawn at position lut[i] of the variant's palette."""
    rows = background.indices(words)
    return background.snes_tile([[lut[i] if i else 0 for i in row] for row in rows])


def dyn_tables(stage, meta):
    """The room's variants for the run time: (variants, tables, dropped). variants: [(class, m, d, snes tile)] in the order of the SNES tile numbers, tables:
    {class: bytes} each state-major (state, m) 32 bytes, None when the room has no dynamic variant. variants: [(class, m, d, snes tile)]."""
    dyn = meta.get("dynamic")
    if not dyn:
        return None, None, 0
    vs = sorted((d for d in dyn if tile_class(stage, d["pce_tile"])), key=lambda d: d["tile"])
    dropped = max(0, len(vs) - MAX_VARIANTS)
    vs = vs[:MAX_VARIANTS]
    by_class = {}
    for d in vs:
        by_class.setdefault(tile_class(stage, d["pce_tile"])[0], []).append(d)
    out, tables = [], {}
    for cls, items in by_class.items():
        tab = bytearray()
        for s in range(CLASS_STATES[cls]):
            for d in items:
                init = meta["dynamic_tiles"][f"{d['pce_tile']:03X}"]
                tab += variant_tile(state_words(cls, tile_class(stage, d["pce_tile"])[1], s, init), d["lut"])
        tables[cls] = bytes(tab)
    for d in vs:
        cls, di = tile_class(stage, d["pce_tile"])
        out.append((cls, by_class[cls].index(d), di, d["tile"]))
    return out, tables, dropped


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    for name, data in (("water.bin", water()), ("wave.bin", wave()), ("copy8.bin", copy8())):
        open(os.path.join(a.out, name), "wb").write(data)
        print(f"{name}: {len(data)} bytes")


if __name__ == "__main__":
    main()
