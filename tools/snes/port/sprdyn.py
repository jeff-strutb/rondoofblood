#!/usr/bin/env python3
"""sprdyn.py -- dynamic sprites (Jeff's ruling, PLAN 4c) simulated over a traced run before building them: each
input-driven object (not Richter's set 0, not the HUD, sets 5 and 6) gets space for its whole frame in T2 when its
frame changes (a cell a 16 x 16 unit, an aligned 2 x 2 for a 32 x 32 one), the frame's cells uploaded through the
ring at ROOM cells a vertical blank; objects that change to the same frame in the same table share that upload; no
lookup of what is already resident; space released when no shown object uses it. An object shows its new frame from
the table after its cells are all up, its old one until then (late).

    python3 tools/snes/port/sprdyn.py TRACE [ROOM]      (TRACE: snesbox trace NAME 402750 8F0 3000 40)
"""
import collections
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.dirname(HERE), os.path.join(os.path.dirname(os.path.dirname(HERE)), "rondo")]
import sprlayout as S
import sprlines as L

FIXED = 10                                         # Richter's cells (set 0) in T2
FREE = 64 - FIXED
DYN_SETS = (1, 3, 4, 8)


def units(sets, st, fr):
    out = set()
    for left in (0, 1):
        for dy, dx, cell, big, hf, vf in S.frame_objects(st, fr, left):
            out.add(cell | (0x1000 if big else 0))
    return out


def main():
    room = int(sys.argv[2]) if len(sys.argv) > 2 else 9
    sets, _ = S.meta()
    shown = {}                                     # object slot -> (set, frame) on the picture
    want = {}                                      # object slot -> (set, frame) wanted, waiting for its cells
    alloc = collections.Counter()                  # (set, frame, table) -> cells, refcount below
    ref = collections.Counter()
    owner = {}                                     # object slot -> allocation key it shows
    pending = collections.deque()                  # [key, cells left]
    peak = (0, 0)
    up = collections.Counter()
    late = collections.Counter()
    late_frames = 0
    big_new = (0, 0)
    nfr = 0
    for g, game, ir, ob in L.frames(sys.argv[1]):
        nfr += 1
        cur = {}
        for x in range(0x58):
            st, fr = ob[0x2A10 - 0x2750 + x], ob[0x2A68 - 0x2750 + x]
            if fr and st in DYN_SETS and ob[x]:
                cur[x] = (st, fr)
        # objects gone: release
        for x in list(owner):
            if x not in cur:
                k = owner.pop(x)
                ref[k] -= 1
                shown.pop(x, None)
                want.pop(x, None)
        # changes: one allocation per (set, frame) changed to in this table
        made = {}
        new_cells = 0
        for x, sf in cur.items():
            if owner.get(x, (None, None))[:2] == sf or want.get(x, (None,))[:2] == sf:
                continue
            k = made.get(sf)
            if k is None:
                k = (sf[0], sf[1], nfr)
                c = sum(4 if u >= 0x1000 else 1 for u in units(sets, *sf))
                alloc[k] = c
                pending.append([k, c])
                made[sf] = k
                new_cells += c
            if x in want:
                ref[want[x]] -= 1
            want[x] = k
            ref[k] += 1
        if new_cells > big_new[0]:
            big_new = (new_cells, g)
        # the vertical blank: the ring moves ROOM cells
        r = room
        while pending and r:
            m = min(r, pending[0][1])
            pending[0][1] -= m
            r -= m
            if pending[0][1] == 0:
                pending.popleft()
        up[room - r] += 1
        done = {p[0] for p in pending}
        lt = 0
        for x, k in list(want.items()):
            if k not in done:
                if x in owner:
                    ref[owner[x]] -= 1
                owner[x] = k
                del want[x]
            else:
                lt += 1
        if lt:
            late_frames += 1
            late[lt] += 1
        for k in [k for k in alloc if ref[k] <= 0]:
            del alloc[k]
            ref.pop(k, None)
        use = sum(alloc.values())
        if use > peak[0]:
            peak = (use, g)
    print("game frames %d; T2 use for dynamic frames: peak %d cells (g %d) of %d free (64 less Richter's %d)" %
          (nfr, peak[0], peak[1], FREE, FIXED))
    print("cells new in one table: most %d (g %d); uploads a vertical blank (room %d): %s" %
          (big_new[0], big_new[1], room, sorted(up.items())))
    print("tables with an object still on its old frame (late): %d; objects late at once: %s" %
          (late_frames, sorted(late.items())))


if __name__ == "__main__":
    main()
