#!/usr/bin/env python3
"""sections.py -- a stage's sections, read from the stage's own data in bank $6B.

Two numbers place the player in a stage (zField82 and zField83, $2082 and $2083). The first
picks the level map: a list of runs, expanded into the 255 bytes at $3D00 that maps.py reads
as 16 rows of 16 screens (ExpandStageVramRuns, stage_vram_runs.c):

    index, bytes...     the bytes go to the map from `index` on, each with bit 7 dropped;
                        bit 7 marks a run's last byte; an $FF where a byte is expected ends

The second picks the entry record (LoadStageEntry, stage_entry.s): where the scroll and the
player start, the camera's mode and limits, the raster effect. `entry(n)` gives the first four
bytes of record n: the scroll's X and Y screens, then its X and Y within them.

A section's start (StartStageLists, stage_start.s) also runs one VRAM list, by the first
number, and starts one script, by the first number and the character. Every table's address
is an operand of the routine that reads it, so each is found in the stage's own overlay.

    python3 tools/snes/assets/sections.py check DUMP STAGE [CHARACTER]

expands the map the dump's zField82 names, from the disc, and compares it with the dump's
$3D00 (DUMP.ram of tools/snes/measure).

    python3 tools/snes/assets/sections.py survey

lists every stage's maps: how many, and the screens each uses.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disc  # noqa: E402

BANK = 0x6B
MAP_TABLE = re.compile(rb"\xa5\x82\x0a\xa8\xb9(..)\x85\x00\xb9..\x85\x01", re.S)
ENTRY_TABLE = re.compile(rb"\x64\x9e\xa5\x83\x0a\xa8\xb9(..)\x85\x00\xb9..\x85\x01", re.S)
# StartStageLists: ldx zField82 / lda LIST,x / jsr / jsr / lda zField82 / asl / clc / adc zCharacter / tax / lda SCRIPT,x
START_LISTS = re.compile(rb"\xa6\x82\xbd(..)\x20..\x20..\xa5\x82\x0a\x18\x65\x9f\xaa\xbd(..)\xa2\x06", re.S)


class Sections:
    def __init__(self, memory):
        self.m = memory
        code = bytes(memory.bank[BANK])
        a, b = MAP_TABLE.search(code), ENTRY_TABLE.search(code)
        if not a or not b:
            raise ValueError("the stage overlay in bank $6B has no ExpandStageVramRuns or LoadStageEntry")
        self.maps_at = a.group(1)[0] | a.group(1)[1] << 8
        self.entries_at = b.group(1)[0] | b.group(1)[1] << 8
        c = START_LISTS.search(code)
        if not c:
            raise ValueError("the stage overlay in bank $6B has no StartStageLists")
        self.lists_at = c.group(1)[0] | c.group(1)[1] << 8
        self.scripts_at = c.group(2)[0] | c.group(2)[1] << 8

    def byte(self, addr):
        if addr >> 13 != 4:
            raise ValueError(f"the stage's tables reach ${addr:04X}, outside bank $6B")
        return self.m.bank[BANK][addr & 0x1FFF]

    def map(self, n):
        """The level map of map number n: 255 bytes (16 rows of 16 screens, the last byte not there)."""
        at = self.byte(self.maps_at + 2 * n) | self.byte(self.maps_at + 2 * n + 1) << 8
        out = [0] * 256
        while True:
            x = self.byte(at)
            at += 1
            while True:
                v = self.byte(at)
                at += 1
                if v == 0xFF:
                    return out[:255]
                out[x & 0xFF] = v & 0x7F
                x += 1
                if v & 0x80:
                    break

    def entry(self, n):
        """Entry record n's first four bytes (LoadStageEntry): the scroll's X and Y screens and
        its X and Y within them. The camera is X = x_screen * 256 + x_lo, Y = y_screen * 256 + y_lo."""
        at = self.byte(self.entries_at + 2 * n) | self.byte(self.entries_at + 2 * n + 1) << 8
        return dict(zip(("x_screen", "y_screen", "x_lo", "y_lo"), (self.byte(at + i) for i in range(4))))

    def start_list(self, step):
        """The VRAM list a section's start runs (StartStageLists: list channel 0, once)."""
        return self.byte(self.lists_at + step)

    def start_script(self, step, character):
        """The script a section's start puts in script slot 6."""
        return self.byte(self.scripts_at + 2 * step + character)

    def maps(self):
        """Every map of the stage, {number: map}. The lists follow their table of pointers at once,
        so the table ends where the first list begins."""
        first = self.byte(self.maps_at) | self.byte(self.maps_at + 1) << 8
        count = (first - self.maps_at) // 2
        if not 0 < count <= 64:
            raise ValueError(f"the map table at ${self.maps_at:04X} does not lead into its lists")
        return {n: self.map(n) for n in range(count)}


def check(base, stage, character):
    m = disc.Memory()
    m.start()
    m.stage(stage, character)
    ram = open(base + ".ram", "rb").read()[32 * 8192:33 * 8192]
    s = Sections(m)
    n = ram[0x82]
    made = s.map(n)
    got = list(ram[0x1D00:0x1DFF])
    bad = [i for i in range(255) if made[i] != got[i]]
    print(f"{os.path.basename(base)}: map {n} (entry {ram[0x83]}), tables at ${s.maps_at:04X} and ${s.entries_at:04X}: "
          + ("the map is the original's, byte for byte" if not bad else f"{len(bad)} bytes differ, the first at {bad[0]}"))
    return not bad


def survey():
    for stage in (0x00, 0x02, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0E, 0x10):
        m = disc.Memory()
        m.start()
        m.stage(stage, 0)
        try:
            s = Sections(m)
        except ValueError as e:
            print(f"stage {stage:02X}: {e}")
            continue
        maps = s.maps()
        used = sorted(set(b for mp in maps.values() for b in mp))
        print(f"stage {stage:02X}: {len(maps)} maps; screens used {len(used)} (highest {max(used)}); "
              + " ".join(f"{n}:{len(set(mp)) - (0 in mp)}" for n, mp in maps.items()))


def main():
    if len(sys.argv) >= 2 and sys.argv[1] == "survey":
        survey()
        return
    if len(sys.argv) < 4 or sys.argv[1] != "check":
        sys.exit(__doc__)
    check(sys.argv[2], int(sys.argv[3], 16), int(sys.argv[4]) if len(sys.argv) > 4 else 0)


if __name__ == "__main__":
    main()
