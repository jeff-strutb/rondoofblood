#!/usr/bin/env python3
"""sprshare.py -- Jeff's "share loaded pieces" (PLAN 4c) simulated over a traced run before building it: the cells of
every shown input-driven object (its frame's pieces for the facing it shows; a 32 x 32 piece an aligned 2 x 2 of cells)
counted per cell; a frame change loads only the cells not already up, a cell freed when its count is 0. The pool:
T2's free cells (64 less Richter's 10) first, then the shared places (a place in every band table: five uploads).
The ring moves ROOM halves a vertical blank (a cell two halves a table); a table is late while a cell it shows waits.
--worst adds all of $2F's cells (frames 78-101) whenever $30 is on the picture (a bound); --hit plays the code's
order instead: once $2D stops starting $30 (its state 2 ends when it is hit: StepListThenSpawnUntilHurt 025C:757), state
3 starts a $2F every eighth frame (SpawnType2FAtWaveMarks' marks 8 apart, 025C:7ED) while $2D is on the picture, each
playing its list ($C076: 24 frames of 2) for its life, both facings counted.

    python3 tools/snes/port/sprshare.py TRACE [--room N] [--shared N] [--worst]
"""
import collections
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import sprlayout as S
import sprlines as L
import sprdyn3 as D3

T2_FREE = 54


def arg(name, d):
    return int(sys.argv[sys.argv.index(name) + 1]) if name in sys.argv else d


def main():
    room, shared, worst = arg("--room", 18), arg("--shared", 24), "--worst" in sys.argv
    sets, _ = S.meta()
    fc = {}

    def frame_units(st, fr, left):
        k = (st, fr, left)
        if k not in fc:
            fc[k] = {cell | (0x1000 if big else 0) for dy, dx, cell, big, hf, vf in S.frame_objects(st, fr, left)}
        return fc[k]
    hit = "--hit" in sys.argv
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(HERE))), "build", "snes", "s4c",
                                    "tools"))
    if hit:
        from vw import alist
        l2f = alist(0xC076)

        def f2f(age):
            a = age - 1
            for h, f in l2f:
                if a < h:
                    return f
                a -= h
            return None
    last30 = None
    starts = []
    worst_units = set()
    for fr in D3.R(78, 101):
        worst_units |= frame_units(3, fr, 0) | frame_units(3, fr, 1)
    size = lambda u: 4 if u >= 0x1000 else 1
    loaded = {}                                    # unit -> "T2" or "shared"
    pending = collections.deque()                  # [unit, halves left]
    seen = set()
    peak, peak_g, up, late, worst_new = 0, 0, collections.Counter(), 0, (0, 0)
    t2use = shuse = 0
    prev30 = 0
    for g, game, ir, ob in L.frames(sys.argv[1]):
        if g in seen:
            continue
        seen.add(g)
        need = set()
        has30 = False
        for x in range(0x58):
            st, fr, k = ob[0x2A10 - 0x2750 + x], ob[0x2A68 - 0x2750 + x], ob[x]
            if fr and st in D3.DYN_SETS and k:
                need |= frame_units(st, fr, ob[0x2AC0 - 0x2750 + x] & 1)
                has30 |= k == 0x30
        if worst and has30:
            need |= worst_units
        if hit:
            n30 = sum(1 for x in range(0x58) if ob[x] == 0x30)
            has2d = any(ob[x] == 0x2D for x in range(0x58))
            if n30 > prev30:
                last30 = g
            prev30 = n30
            if has2d and last30 is not None and g > last30 + 4 and (g - last30) % 8 == 0:
                starts.append(g)
            for st0 in starts:
                f = f2f(g - st0) if g - st0 >= 1 else None
                if f:
                    need |= frame_units(3, f, 0) | frame_units(3, f, 1)
        for u in [u for u in loaded if u not in need]:      # count 0: freed
            if loaded.pop(u) == "T2":
                t2use -= size(u)
            else:
                shuse -= size(u)
        new = 0
        for u in sorted(need - set(loaded), key=lambda u: -u):
            if t2use + size(u) <= T2_FREE:
                loaded[u] = "T2"
                t2use += size(u)
                pending.append([u, 2 * size(u)])
            else:
                loaded[u] = "shared"
                shuse += size(u)
                pending.append([u, 10 * size(u)])
            new += size(u)
        worst_new = max(worst_new, (new, g))
        pool = t2use + shuse
        if pool > peak:
            peak, peak_g = pool, g
        r = room
        while pending and r:
            m = min(r, pending[0][1])
            pending[0][1] -= m
            r -= m
            if not pending[0][1]:
                pending.popleft()
        up[room - r] += 1
        if pending:
            late += 1
    print("game frames %d%s: pool peak %d cells (g %d) against T2's %d + %d shared = %d: %s" %
          (len(seen), " (worst case)" if worst else " ($2F after the hit)" if hit else "", peak, peak_g, T2_FREE, shared, T2_FREE + shared,
           "fits" if peak <= T2_FREE + shared else "short by %d" % (peak - T2_FREE - shared)))
    print("  cells loaded in one table: most %d (g %d); halves moved a vertical blank (room %d): %s" %
          (worst_new[0], worst_new[1], room, sorted(up.items())))
    print("  tables with a cell still waiting (late): %d" % late)


if __name__ == "__main__":
    main()
