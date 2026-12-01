#!/usr/bin/env python3
"""blocks.py -- the background's tile blocks, read from the game's own data.

The game's background is drawn a block at a time (CopyTileBlockToVram, vram_update.c): a
block is 4 by 4 tiles, sixteen tilemap words in rows, 32 bytes, at $C000 + 32 * number in
bank $73, or $74 when the block's bank bit is set: 512 blocks a stage. A tilemap word is a
palette in its top four bits and a tile number in the rest (the tile's VRAM address / 16).
The tilemap is 64 by 64 tiles, so 16 by 16 blocks.

    python3 tools/snes/assets/blocks.py check DUMP STAGE [CHARACTER]

reads the blocks of the stage from the disc (disc.py) and says how many of the 256 block
places of the tilemap in DUMP.video (a `dump` of tools/snes/measure) hold exactly one of them.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disc  # noqa: E402

BANKS = (0x73, 0x74)


def blocks(memory):
    """{(bank bit, number): the block's 16 tilemap words}."""
    out = {}
    for bit, bank in enumerate(BANKS):
        b = memory.bank[bank]
        for n in range(256):
            out[(bit, n)] = tuple(b[n * 32 + 2 * i] | b[n * 32 + 2 * i + 1] << 8 for i in range(16))
    return out


def tilemap_blocks(video):
    """The 16 by 16 block places of a dump's tilemap, each as 16 words."""
    v = [video[2 * i] | video[2 * i + 1] << 8 for i in range(0x1000)]
    return {(bx, by): tuple(v[(by * 4 + r) * 64 + bx * 4 + c] for r in range(4) for c in range(4))
            for by in range(16) for bx in range(16)}


def check(base, stage, character):
    m = disc.Memory()
    m.start()
    m.stage(stage, character)
    known = {}
    for key, words in blocks(m).items():
        known.setdefault(words, key)
    places = tilemap_blocks(open(base + ".video", "rb").read())
    used = {known[w] for w in places.values() if w in known}
    odd = sorted(p for p, w in places.items() if w not in known)
    print(f"{os.path.basename(base)}: {256 - len(odd)} of 256 block places hold one of the stage's blocks "
          f"({len(used)} different blocks)" + (f"; not at {odd[:6]}" if odd else ""))
    return not odd


def main():
    if len(sys.argv) < 4 or sys.argv[1] != "check":
        sys.exit(__doc__)
    check(sys.argv[2], int(sys.argv[3], 16), int(sys.argv[4]) if len(sys.argv) > 4 else 0)


if __name__ == "__main__":
    main()
