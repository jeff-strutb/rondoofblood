#!/usr/bin/env python3
"""terraindata.py -- the two tables the port's terrain read (snes/game/terrain.s) reads, made at build time from
the user's disc for Stage 0's section (stage 0, step 0, entry 0, as Richter).

    python3 tools/snes/logic/terraindata.py [RUN]

  terrain_map.bin    the 64 by 64 background table as the original's VDC holds it, 4,096 words low byte first:
                     the room's screens laid as the room converter lays them (tools/snes/assets/room.py and
                     roomcheck.py: the level map's cells of the entry's rectangle, cell (column, row) in quadrant
                     (column & 1, row & 1), each screen's 32 by 32 words from its blocks, maps.py and blocks.py)
  terrain_list.bin   the stage's list buffer ($7D00-$7FFF, 768 bytes): the attribute pages TerrainTileRead reads,
                     made as ExpandStageLists (stage_lists.s) makes it at the section's start from the overlay's
                     record for the step (StageListRecords, $9B98 in bank $6B): zeros, the record's first eight
                     bytes, then runs of a value at the places the record names

What is compared, with RUN (default build/snes/logic/all_run, `trace.py all 6B:967F`): every VRAM word the
original's TerrainTileRead calls read in the window must equal terrain_map.bin's word (exit 1 if not), and
terrain_list.bin must equal the original's RAM at $7D00-$7FFF as the window opened (banks_start.bin, bank $6A;
exit 1 if not). The words of the table no recorded call read are reported (how many differ from the original's
VRAM at the window's first frame is not checked here).
"""
import os
import struct
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
import room  # noqa: E402

GEN = os.path.join(TOP, "build", "snes", "logic", "gen")
STAGE, STEP, ENTRY = 0, 0, 0
LIST_RECORDS = 0x9B98


def make():
    m, s, _, _ = room.background.section_view(STAGE, STEP, 0)
    f = dict(zip(room.FIELDS, room.record(s, ENTRY)))
    level = s.map(STEP)
    screen_of = room.maps.Maps(m)
    block = room.blocks.blocks(m)
    bat = [0] * 4096
    for row in range(f["y_min"], min(f["y_max"], 15) + 1):
        for col in range(f["x_min"], min(f["x_max"], 15) + 1):
            n = level[row * 16 + col] if row * 16 + col < len(level) else 0
            if not n:
                continue
            qx, qy = (col & 1) * 32, (row & 1) * 32
            for r, keys in enumerate(screen_of.screen(n)):
                for c, key in enumerate(keys):
                    for i, word in enumerate(block[key]):
                        bat[(qy + r * 4 + i // 4) * 64 + qx + c * 4 + i % 4] = word
    # ExpandStageLists for the step, from the overlay (bank $6B at $8000-$9FFF) into $7D00-$7FFF
    def rd(a):
        assert 0x8000 <= a < 0xA000
        return m.bank[0x6B][a & 0x1FFF]
    buf = bytearray(0x300)
    p = rd(LIST_RECORDS + 2 * STEP) | rd(LIST_RECORDS + 2 * STEP + 1) << 8
    for i in range(8):
        buf[i] = rd(p + i)
    p += 8
    dest = None
    while True:
        b = rd(p)
        if b == 0:
            dest = rd(p + 1) | rd(p + 2) << 8
            p += 3
        elif b == 0xFF:
            break
        else:
            v = rd(p + 1)
            for k in range(b):
                buf[dest - 0x7D00 + k] = v
            dest += b
            p += 2
    return bat, bytes(buf)


def main():
    run = sys.argv[1] if len(sys.argv) > 1 else os.path.join(TOP, "build", "snes", "logic", "all_run")
    bat, buf = make()
    os.makedirs(GEN, exist_ok=True)
    open(os.path.join(GEN, "terrain_map.bin"), "wb").write(b"".join(struct.pack("<H", w) for w in bat))
    open(os.path.join(GEN, "terrain_list.bin"), "wb").write(buf)
    bad = 0
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import cases as tr
    read = {}
    for c in tr.all_calls(os.path.join(run, "trace", "all.bin")):
        sel, marr = None, [0, 0]
        for phys, v in c["writes"]:
            if phys >> 13 == 0xFF and phys & 0x1FFF == 0:
                sel = v
            elif phys >> 13 == 0xFF and phys & 0x1FFF in (2, 3) and sel == 1:
                marr[(phys & 0x1FFF) - 2] = v
        vals = [v for phys, v in c["reads"] if phys >> 13 == 0xFF and phys & 0x1FFF in (2, 3)]
        read[marr[0] | marr[1] << 8] = vals[0] | vals[1] << 8
    wrong = [a for a, w in read.items() if bat[a] != w]
    print(f"terraindata: {len(read)} words the calls read, {len(wrong)} differ from the table made"
          + (": " + " ".join(f"${a:04X}" for a in sorted(wrong)[:10]) if wrong else ""))
    bad |= bool(wrong)
    start = open(os.path.join(run, "trace", "banks_start.bin"), "rb").read()
    ram = start[(0x6A - 0x68) * 8192 + 0x1D00:(0x6A - 0x68) * 8192 + 0x2000]
    diff = [i for i in range(0x300) if ram[i] != buf[i]]
    print(f"terraindata: list buffer {len(diff)} of 768 bytes differ from the original's RAM"
          + (": " + " ".join(f"${0x7D00 + i:04X}" for i in diff[:10]) if diff else ""))
    bad |= bool(diff)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
