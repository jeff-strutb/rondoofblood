#!/usr/bin/env python3
"""sprdyn4.py -- the layout levers on "load per projectile type" (PLAN 4c), over a traced run: single objects replace
their frame in place (an object's space its current frame's half-rows, taken or given back as it changes; upload and OAM in
one vertical blank); the types' copies (all their frames, while any of the kind is on the picture); one pool of T2's
13 free half-rows and the shared places' half-rows. --worst: $2F's copy held whenever $30's is ($2D starts both).

    python3 tools/snes/port/sprdyn4.py TRACE [--worst]
"""
import collections
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import sprdyn3 as D3
import sprlines as L
import sprgen as G


def main():
    worst = "--worst" in sys.argv
    sets, _ = D3.S.meta()
    tsize = {}
    for t, v in D3.TYPES.items():
        if t == "$2A":
            tsize[t] = -(-(len(cells(sets, 8, D3.R(40, 46)) | set()) + len(cells(sets, 3, D3.R(56, 77)))) // 4)
        else:
            tsize[t] = -(-len(cells(sets, *v)) // 4)
    fsz = {}
    space = {}                                   # single object slot -> half-rows it holds
    seen, peak, both, peak_at = set(), 0, collections.Counter(), {}
    for g, game, ir, ob in L.frames(sys.argv[1]):
        if g in seen:
            continue
        seen.add(g)
        types, singles = set(), {}
        for x in range(0x58):
            st, fr, k = ob[0x2A10 - 0x2750 + x], ob[0x2A68 - 0x2750 + x], ob[x]
            if not (fr and st in D3.DYN_SETS and k):
                continue
            t = D3.type_of(k, x, st, fr)
            if t:
                types.add(t)
            else:
                singles[x] = (k, st, fr)
        if worst and "$30" in types:
            types.add("$2F")
        for x in list(space):
            if x not in singles:
                del space[x]
        for x, (k, st, fr) in singles.items():
            if (st, fr) not in fsz:
                pk = G.pack_frame(st, fr, 4)
                fsz[st, fr] = pk[1] if pk else 0
            space[x] = fsz[st, fr]                # its current frame: extra half-rows taken, spare ones given back
        use = sum(space.values()) + sum(tsize[t] for t in types)
        if use > peak:
            peak = use
            peak_at = {"g": g, "singles": {"$%02X" % singles[x][0]: n for x, n in space.items()},
                       "types": {t: tsize[t] for t in types}}
    print("peak %d half-rows, %d cells%s: %s" % (peak, 4 * peak, " (worst case)" if worst else "", peak_at))
    for res in (16, 24, 28):
        print("  the pool with %d shared places: %d half-rows (%d cells); %s by %d half-rows" %
              (res, 13 + res // 4, 4 * (13 + res // 4), "fits" if peak <= 13 + res // 4 else "short",
               abs(peak - 13 - res // 4)))


def cells(sets, st, frs):
    u = set()
    for fr in frs:
        if fr in sets[st]:
            for left in (0, 1):
                for dy, dx, cell, big, hf, vf in D3.S.frame_objects(st, fr, left):
                    u |= {cell + (k & 1) + 2 * (k >> 1) for k in ((0, 1, 2, 3) if big else (0,))}
    return u


if __name__ == "__main__":
    main()
