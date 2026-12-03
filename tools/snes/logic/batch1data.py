#!/usr/bin/env python3
"""batch1data.py -- the constant tables the first boss's frame routines read (snes/game/enemies_*.s), taken from
the user's disc at build time, and the check of the jump tables those routines are written for.

    python3 tools/snes/logic/batch1data.py

The tables are read from the memory Stage 0 runs with as Richter (tools/snes/assets/disc.py: the kernel's start,
then stage 0's scenes), at the original's addresses under the banks the routines run with ($70 at $A000-$BFFF,
$71 at $C000-$DFFF). Written to build/snes/logic/gen/batch1_data.inc for the assembler: each byte table as
`.byte` under the original's name; each jump table's words as <Name>Words (the two bytes of zero page the
original's jump leaves, and what the handler's address was on the PC Engine).

What is checked here: the handlers snes/game/enemies_l6_tables.s lists (its <Name>Targets, each written as
NAME-1 for the RTS that enters it) are, name by name, the routines of asm/rondo that start at the addresses the
disc's table holds, in the same order and the same number. Exit 1 if not.
"""
import os
import re
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disc  # noqa: E402
import scope  # noqa: E402

GEN = os.path.join(TOP, "build", "snes", "logic", "gen")
BYTES = [                       # name, address, count, what it is
    ("StepVerticalScrollTableWorkEs", 0xB129, 10, "the scroll table's step by OBJ_WORK_F (also OBJ_WORK_E's new value)"),
    ("StepVerticalScrollTableScrollYHiAdds", 0xB133, 10, "the scroll table's step's high byte by OBJ_WORK_F"),
    ("LoadRecordPlaceByKindFrames", 0xB17E, 2, "the frame by OBJ_START_ARG"),
    ("LoadRecordPlaceByKindYLos", 0xB180, 2, "the Y low byte by OBJ_START_ARG"),
    ("LoadRecordThenStepListByKindLists", 0xB1F5, 8, "the animation lists' addresses (words), two a kind, the second pair for slot $10's state below 4"),
    ("LoadRecordSinkThenStepListByKindLists", 0xB250, 4, "the animation lists' addresses (words) by OBJ_START_ARG"),
    ("StartRandomScriptWhenFlaggedValues", 0xB4E9, 4, "the scripts by a random number"),
    ("StartScriptAtTimerMarksLimits", 0xB642, 8, "the marks of OBJ_WORK_E that start a script"),
    ("StartScriptAtTimerMarksValues", 0xB64A, 8, "the script each mark starts"),
    ("DropChanceByRequestF", 0xABC6, 8, "the drop's limit by bits 2 to 4 of OBJ_HIT_REACTION, less one"),
    ("DropItemByLuckF", 0xABCE, 32, "the item by the distance sum's low nibble and the request (two requests have a chance)"),
    ("HitSoundsByRequestA", 0xABEE, 7, "the sound by bits 5 to 7 of OBJ_HIT_REACTION, less one"),
]
JUMP_TABLES = [                 # name, the table's address, how many words, the file's Targets label
    ("JumpByStateTable025B545", 0xB557, 12),
    ("JumpByPhaseTable025C068", 0xB87A, 12),
    ("JumpByPhaseTable025C40D", 0xBC1F, 3),
    ("JumpByStateTable025C51C", 0xBD2E, 3),
]
TABLES_S = os.path.join(TOP, "snes", "game", "enemies_l6_tables.s")


def main():
    m = disc.Memory()
    m.start()
    m.stage(0, 0)

    def rd(a):
        assert 0xA000 <= a < 0xE000
        return m.bank[0x70 if a < 0xC000 else 0x71][a & 0x1FFF]

    def word(a):
        return rd(a) | rd(a + 1) << 8

    bad = 0
    out = ["; Made by tools/snes/logic/batch1data.py from the disc (Stage 0 as Richter, banks $70 and $71). Do not edit.\n"]
    for name, at, n, what in BYTES:
        out.append(f".export {name}\n{name}:                    ; ${at:04X}, {n} bytes: {what}\n"
                   f"    .byte {', '.join(f'${rd(at + i):02X}' for i in range(n))}\n")
    names = {}
    for r in scope.routines():
        if r["bank"] in (0x70, 0x71):
            names.setdefault(r["name"], set()).add(r["run"])
    src = open(TABLES_S).read()
    for name, at, n in JUMP_TABLES:
        words = [word(at + 2 * i) for i in range(n)]
        out.append(f".export {name}Words\n{name}Words:                ; ${at:04X}, {n} words: the handlers' addresses on the PC Engine\n"
                   f"    .byte {', '.join(f'${w & 0xFF:02X}, ${w >> 8:02X}' for w in words)}\n")
        m2 = re.search(rf"^{name}Targets:\n((?:\s+\.addr .*\n)+)", src, re.M)
        if not m2:
            print(f"batch1data: {name}Targets not found in enemies_l6_tables.s")
            bad = 1
            continue
        targets = [t.strip() for ln in m2.group(1).splitlines() for t in ln.split(".addr")[1].split(",")]
        if len(targets) != n:
            print(f"batch1data: {name}Targets has {len(targets)} handlers, the table {n}")
            bad = 1
            continue
        for i, (t, w) in enumerate(zip(targets, words)):
            if not t.endswith("-1") or w not in names.get(t[:-2], ()):
                print(f"batch1data: {name} entry {i} is {t}, the disc's ${w:04X} ({[k for k, v in names.items() if w in v][:4]})")
                bad = 1
    os.makedirs(GEN, exist_ok=True)
    with open(os.path.join(GEN, "batch1_data.inc"), "w") as f:
        f.write("".join(out))
    print(f"batch1data: {len(BYTES)} byte tables, {len(JUMP_TABLES)} jump tables" + ("; FAILED" if bad else ""))
    return bad


if __name__ == "__main__":
    sys.exit(main())
