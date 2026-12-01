#!/usr/bin/env python3
"""census.py -- how much of the disc the game can load, by what loads it (plan open item 4).

Reads the game's own load tables from track 02's user data (build/rondo/disc/track02.bin):

  SceneRecords ($74D1)        a scene's disc address and its list of ops; ops 1-$7F read sectors
                              into RAM (LoadSceneScript, SceneReadSectors)
  AdpcmRecords ($7135)        the voice banks AdpcmLoad sends to ADPCM RAM
  AdpcmStreamRecords ($720D)  the speech played from the disc
  and the boot's own reads (HANDBOOK: sectors 0-2, $23, $43, $4D, $59) and AdpcmLoadFixed's.

Addresses in the tables are disc sectors from the disc's start; track 02's user data begins
at sector 3890 ($0F32, the constant SceneReadSectors subtracts). For each kind of load: the
sectors it names, how many are distinct by content, and their bytes. Then what no table names.
"""
import hashlib
import os
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
SECTOR = 2048
TRACK = 3890
KERNEL = 0x43 * SECTOR - 0x4000         # file offset of a kernel address ($4000-$7FFF)


def main():
    d = open(os.path.join(TOP, "build", "rondo", "disc", "track02.bin"), "rb").read()
    nsec = len(d) // SECTOR

    def at(addr, n):
        return d[KERNEL + addr:KERNEL + addr + n]

    def lba(b):
        return (b[0] | b[1] << 8 | b[2] << 16) - TRACK

    kinds = {"program and data": set(), "voice banks": set(), "speech streams": set()}
    kinds["program and data"].update(range(0, 3))
    for first, count in ((0x23, 20), (0x43, 10), (0x4D, 12), (0x59, 8)):
        kinds["program and data"].update(range(first, first + count))

    scenes = 0
    for n in range(0x80):
        rec = at(0x74D1 + 5 * n, 5)
        base, ptr = lba(rec), rec[3] | rec[4] << 8
        if not (0 <= base < nsec and 0x4000 <= ptr < 0x8000):
            break
        scenes += 1
        seen = set()
        while ptr not in seen and 0x4000 <= ptr < 0x8000:
            seen.add(ptr)
            op = at(ptr, 4)
            if op[0] == 0:
                ptr += 4
            elif op[0] < 0x80:
                kinds["program and data"].update(range(base + op[1], base + op[1] + op[2]))
                ptr += 3
            elif op[0] == 0xC0:
                ptr = op[1] | op[2] << 8
            elif op[0] in (0x80, 0x81, 0x82, 0x83):
                ptr += 1
            else:
                break

    banks = 0
    for n in range((0x720D - 0x7135) // 4):
        rec = at(0x7135 + 4 * n, 4)
        s = lba(rec)
        if 0 <= s and s + rec[3] <= nsec and rec[3]:
            kinds["voice banks"].update(range(s, s + rec[3]))
            banks += 1
    kinds["voice banks"].update(range(0x10CB, 0x10CB + 0x20))      # AdpcmLoadFixed

    streams = 0
    for n in range((0x7250 - 0x720D) // 5):
        rec = at(0x720D + 5 * n, 5)
        s, count = lba(rec), rec[3] | rec[4] << 8
        if 0 <= s and count and s + count <= nsec:
            kinds["speech streams"].update(range(s, s + count))
            streams += 1

    def sector(i):
        return d[i * SECTOR:(i + 1) * SECTOR]

    def blank(i):
        s = sector(i)
        return s.count(s[0]) == SECTOR

    print(f"track 02: {nsec} sectors, {nsec * SECTOR:,} bytes; {scenes} scenes, {banks} voice banks, {streams} speech streams")
    named = set()
    for k, secs in kinds.items():
        secs = {i for i in secs if i < nsec}
        distinct = {hashlib.sha1(sector(i)).digest() for i in secs if not blank(i)}
        print(f"  {k:17} {len(secs):5} sectors named, {len(distinct):5} distinct and not blank: {len(distinct) * SECTOR:>10,} bytes")
        named |= secs
    overlap = sum(len(v) for v in kinds.values()) - len(named)
    rest = [i for i in range(nsec) if i not in named]
    live = [i for i in rest if not blank(i)]
    all_named = {hashlib.sha1(sector(i)).digest() for i in named}
    copies = [i for i in live if hashlib.sha1(sector(i)).digest() in all_named]
    print(f"  named by more than one kind: {overlap} sectors")
    print(f"  named by no table: {len(rest)} sectors; {len(rest) - len(live)} blank, {len(copies)} copies of named sectors, "
          f"{len(live) - len(copies)} others ({(len(live) - len(copies)) * SECTOR:,} bytes)")


if __name__ == "__main__":
    main()
