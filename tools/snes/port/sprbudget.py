#!/usr/bin/env python3
"""sprbudget.py -- stage 0's sprite budget from the game's data (PLAN 4c): every object kind the code can put in the
object table (the enumeration in PLAN 4c, from the decompilation: kinds, sets, frames, slots), each sized from its
frames' cells (cells by number; frame 0 draws nothing), as one shared resident copy (the union of its frames' cells)
or a slot (its largest frame, packed rows of the slot's width), and the fit per phase in the common table T2 and T7.

    python3 tools/snes/port/sprbudget.py
"""
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.dirname(HERE), os.path.join(os.path.dirname(os.path.dirname(HERE)), "rondo")]
import sprlayout as S

R = lambda a, b: list(range(a, b + 1))
# (name, set, frames, objects at once, phases): phases A the carriage before Death, B the Death fight, E the ending,
# C the continue screen; the input-driven kinds (Richter's and Death's) need the table every band sees
KINDS = [
    ("Richter (set 0, resident: the game streams his cells)", 0, R(1, 121), 99, ['A', 'B1', 'B2', 'E', 'C']),
    ("whip, kind 1 slot 3", 1, R(2, 7) + R(9, 14) + R(16, 21) + R(23, 28) + [30, 31] + R(142, 145), 1, ['A', 'B1', 'B2', 'E']),
    ("whip spark, kind $16 slot 4", 1, [125, 126], 1, ['A', 'B1', 'B2', 'E']),
    ("dust, kind 4 slots 1-2", 3, R(37, 42), 2, ['A', 'B1', 'B2', 'E']),
    ("death pieces, kind 1 slots 1-15", 1, R(98, 108), 15, ['A', 'B1', 'B2', 'E', 'C']),
    ("debris $9A slots $30-$3F", 3, [21], 6, ['A', 'B1', 'B2', 'E']),
    ("Death $27 slot $19", 4, R(1, 38), 1, ['B1', 'B2']),
    ("$28 slot $18", 8, R(1, 17) + R(47, 63) + R(106, 110), 1, ['B1', 'B2']),
    ("$29/$2D slot $50 (set 8; $29's set 3 frames 78-101, 12 cells at most, fit the same slot)", 8,
     R(18, 39) + R(64, 90) + R(93, 105), 1, ['B1', 'B2']),
    ("$2A x7 $20-$26 (set 8)", 8, R(40, 46), 7, ['B1']),
    ("$2A x7 $20-$26 (set 3)", 3, R(56, 77), 7, ['B1']),
    ("$2E slot $30", 8, [111], 1, ['B2']),
    ("$2F in $20-$3F", 3, R(78, 101), 32, ['B1', 'B2']),
    ("$30 in $20-$3F", 8, R(64, 75) + R(79, 81) + [91, 92], 32, ['B2']),
    ("continue screen slot 8", 3, [4], 1, ['C']),
]


def cells(sets, st, fr):
    out = set()
    if fr not in sets[st]:
        return out
    for left in (0, 1):
        for dy, dx, cell, big, hf, vf in S.frame_objects(st, fr, left):
            out |= {cell + (k & 1) + 2 * (k >> 1) for k in ((0, 1, 2, 3) if big else (0,))}
    return out


def main():
    sets, _ = S.meta()
    rows = []
    for name, st, frs, n, ph in KINDS:
        per = [cells(sets, st, f) for f in frs]
        union = set().union(*per)
        big = max(len(c) for c in per)
        slot = 8 * math.ceil(big / 8) if big > 4 else 4 * math.ceil(big / 4) if big > 2 else big
        # one resident copy when every object of the kind can share it; a slot when one object of it at a time and
        # its frames' union is larger than a slot
        mode = "slot" if n == 1 and slot < len(union) else "resident"
        if n == 99:
            mode, n = "resident", 1
        need = slot if mode == "slot" else len(union)
        rows.append((name, st, len(frs), len(union), big, n, mode, need, ph))
        print("%-32s set %d  %3d frames  union %3d  largest %2d  at once %2d  -> %-8s %3d cells  phases %s" %
              (name, st, len(frs), len(union), big, n, mode, need, " ".join(ph)))
    for p, pn in (("A", "the carriage before Death"), ("B1", "Death's fight: $29, $2A"), ("B2", "Death's fight: $2D, "
                                                                                          "$30, $2E"),
                  ("E", "the ending"), ("C", "the continue screen")):
        tot = sum(r[7] for r in rows if p in r[8])
        print("phase %-2s (%s): %3d cells that follow input; the table every band sees (T2) holds 64, the lower band's tables "
              "~10 more as shared cells at best (~22 with T7 a fourth lower table)" % (p, pn, tot))


if __name__ == "__main__":
    main()
