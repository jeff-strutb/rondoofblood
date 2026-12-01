#!/usr/bin/env python3
"""maps.py -- the level map: which blocks make each screen, read from the game's own data.

A section of a stage is a map of screens, 16 by 16 bytes in RAM at $3D00 (ScreenMapAt,
layers.c), filled when the section starts. A screen's byte picks its 8 by 8 blocks from two
tables of the stage's overlay in bank $6F (SelectBlockTables, vram_update.c; their addresses
are the routine's own operands):

    second + 64 * byte     the 64 block numbers, in rows
    first  +  8 * byte     a byte a row: bit `column` is the block's bank bit

and each block is 4 by 4 tiles (blocks.py), so a screen is 256 by 256 pixels and the 64 by
64 tilemap holds two by two of them.

    python3 tools/snes/assets/maps.py check DUMP STAGE [CHARACTER]

reads the tables from the disc and the section's map from DUMP.ram (a `dump` of
tools/snes/measure), and says how many of the 256 block places of the tilemap in DUMP.video
hold the block that one of the map's screens has at that place.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import blocks  # noqa: E402
import disc  # noqa: E402

BANK = 0x6F
SELECT = re.compile(rb"\x48\x64\x0d(?:\x0a\x26\x0d){3}\x18\x69(.)\x85\x0c\xa5\x0d\x69(.)\x85\x0d"
                    rb"\x68\x64\x05\xa0\x06\x0a\x26\x05\x88\xd0\xfa\x18\x69(.)\x85\x04\xa5\x05\x69(.)\x85\x05\x60", re.S)
MAP = 0x3D00


class Maps:
    def __init__(self, memory):
        self.m = memory
        found = SELECT.search(bytes(memory.bank[BANK]))
        if not found:
            raise ValueError("no SelectBlockTables in bank $6F")
        b = [g[0] for g in found.groups()]
        self.first, self.second = b[0] | b[1] << 8, b[2] | b[3] << 8

    def byte(self, addr):
        if addr >> 13 != 5:
            raise ValueError(f"the block tables reach ${addr:04X}, outside bank $6F")
        return self.m.bank[BANK][addr & 0x1FFF]

    def screen(self, index):
        """The screen's blocks: 8 rows of 8 (bank bit, number)."""
        return [[((self.byte(self.first + 8 * index + row) >> col) & 1, self.byte(self.second + 64 * index + 8 * row + col))
                 for col in range(8)] for row in range(8)]


def check(base, stage, character):
    m = disc.Memory()
    m.start()
    m.stage(stage, character)
    maps = Maps(m)
    known = blocks.blocks(m)
    ram = open(base + ".ram", "rb").read()[32 * 8192:33 * 8192]
    section = sorted(set(ram[MAP - 0x2000:MAP - 0x2000 + 256]))
    screens = {}
    for s in section:
        try:
            screens[s] = maps.screen(s)
        except ValueError:
            pass
    places = blocks.tilemap_blocks(open(base + ".video", "rb").read())
    ok, used = 0, set()
    for (bx, by), words in places.items():
        hit = [s for s, rows in screens.items() if known[rows[by % 8][bx % 8]] == words]
        if hit:
            ok += 1
            used.update(hit)
    print(f"{os.path.basename(base)}: tables at ${maps.first:04X} and ${maps.second:04X}; the map names {len(section)} screens; "
          f"{ok} of 256 block places hold the block one of them has there ({len(used)} screens seen)")
    return ok


def main():
    if len(sys.argv) < 4 or sys.argv[1] != "check":
        sys.exit(__doc__)
    check(sys.argv[2], int(sys.argv[3], 16), int(sys.argv[4]) if len(sys.argv) > 4 else 0)


if __name__ == "__main__":
    main()
