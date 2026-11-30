#!/usr/bin/env python3
"""sprdyn2.py -- dynamic sprites in half-row blocks (PLAN 4c), simulated over a traced run: T2's 16 half-rows (4 cells,
two DMAs of 256 B each), Richter's set 0 fixed in 3; an input-driven object's new frame (packed 4 cells wide) takes
ceil(cells / 4) half-rows when its frame changes (objects changing to the same frame in the same table share them),
uploaded at HR half-rows a vertical blank (one table a game frame); the old frame's half-rows kept until the new one
is up; released when no shown object uses them.

    python3 tools/snes/port/sprdyn2.py TRACE [HR]
"""
import collections
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.dirname(HERE), os.path.join(os.path.dirname(os.path.dirname(HERE)), "rondo")]
import sprlayout as S
import sprlines as L
import sprgen as G

FREE_HR = 16 - 3
DYN_SETS = (1, 3, 4, 8)


def main():
    hr = int(sys.argv[2]) if len(sys.argv) > 2 else 8
    share = "--share" in sys.argv          # a frame already up is used again (a lookup by set and frame)
    need = {}
    def blocks(sf):
        if sf not in need:
            pk = G.pack_frame(sf[0], sf[1], 4)
            need[sf] = pk[1] if pk else 99                # a packed row of 4 cells: one half-row
        return need[sf]
    sets, _ = S.meta()
    owner, want, ref, alloc = {}, {}, collections.Counter(), {}
    pending = collections.deque()
    peak, late_t, late_obj, worst_new, seen, nfr, up = (0, 0), 0, collections.Counter(), (0, 0), set(), 0, collections.Counter()
    for g, game, ir, ob in L.frames(sys.argv[1]):
        if g in seen:
            continue
        seen.add(g)
        nfr += 1
        cur = {}
        for x in range(0x58):
            st, fr = ob[0x2A10 - 0x2750 + x], ob[0x2A68 - 0x2750 + x]
            if fr and st in DYN_SETS and ob[x]:
                cur[x] = (st, fr)
        for x in list(owner):
            if x not in cur:
                ref[owner.pop(x)] -= 1
        for x in list(want):
            if x not in cur:
                ref[want.pop(x)] -= 1
        made, new = {}, 0
        for x, sf in cur.items():
            if (x in owner and owner[x][:2] == sf) or (x in want and want[x][:2] == sf):
                continue
            k = made.get(sf)
            if k is None and share:
                k = next((a for a in alloc if a[:2] == sf), None)
            if k is None:
                k = (sf[0], sf[1], g)
                alloc[k] = blocks(sf)
                pending.append([k, alloc[k]])
                made[sf] = k
                new += alloc[k]
            if x in want:
                ref[want[x]] -= 1
            want[x] = k
            ref[k] += 1
        worst_new = max(worst_new, (new, g))
        r = hr
        while pending and r:
            m = min(r, pending[0][1])
            pending[0][1] -= m
            r -= m
            if not pending[0][1]:
                pending.popleft()
        up[hr - r] += 1
        busy = {p[0] for p in pending}
        lt = 0
        for x, k in list(want.items()):
            if k in busy:
                lt += 1
                continue
            if x in owner:
                ref[owner[x]] -= 1
            owner[x] = k
            del want[x]
        if lt:
            late_t += 1
            late_obj[lt] += 1
        for k in [k for k in alloc if ref[k] <= 0]:
            del alloc[k]
        use = sum(alloc.values())
        if use > peak[0]:
            peak = (use, g)
            bykind = collections.Counter()
            for a, n in alloc.items():
                bykind[next((ob[x] for x, k in list(owner.items()) + list(want.items()) if k == a), 0)] += n
            peak_kinds = dict(bykind)
    print("game frames %d; dynamic half-rows in use: peak %d (g %d) of %d free (%d cells of %d)" %
          (nfr, peak[0], peak[1], FREE_HR, 4 * peak[0], 4 * FREE_HR))
    print("  at the peak, half-rows by kind:", {"$%02X" % k: v for k, v in sorted(peak_kinds.items())})
    print("half-rows new in one table: most %d (g %d); uploaded a vertical blank (room %d): %s" %
          (worst_new[0], worst_new[1], hr, sorted(up.items())))
    print("tables with an object late (old frame shown): %d; objects late at once: %s" % (late_t, sorted(late_obj.items())))


if __name__ == "__main__":
    main()
