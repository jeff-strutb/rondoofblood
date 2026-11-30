#!/usr/bin/env python3
"""sprdyn3.py -- Jeff's "load per projectile type" (PLAN 4c) simulated over a traced run before building it: the kinds
that have several live copies ($30, $2F, $2A, Richter's death pieces, dust, debris) each have all their frames loaded
once, as one shared copy, while any object of the kind is on the picture; single objects (Death, $2D, $28, $29, $2E,
the whip, its spark) copy their whole frame on each change, no lookup. Space in half-rows of T2 (4 cells, two 256-byte
DMAs each; Richter's set 0 fixed in 3 of the 16), uploads at HR half-rows a vertical blank; a single object's old
frame kept until its new one is up; a type's copy loaded when its first object appears (its objects shown from the
table after it is up). Prints the peak space by kind, the upload histogram and the late tables.

    python3 tools/snes/port/sprdyn3.py TRACE [HR]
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

FREE_HR = 13
DYN_SETS = (1, 3, 4, 8)
R = lambda a, b: list(range(a, b + 1))
TYPES = {"$30": (8, R(64, 75) + R(79, 81) + [91, 92]), "$2F": (3, R(78, 101)), "$2A": None, "pieces": (1, R(98, 108)), "dust": (3, R(37, 42)),
         "debris": (3, [21])}


def type_of(kind, slot, st, fr):
    if kind == 0x30: return "$30"
    if kind == 0x2F: return "$2F"
    if kind == 0x2A: return "$2A"
    if kind == 0x01 and 1 <= slot <= 15 and st == 1 and 98 <= fr <= 108: return "pieces"
    if kind == 0x04: return "dust"
    if kind == 0x9A: return "debris"
    return None


def main():
    hr = int(sys.argv[2]) if len(sys.argv) > 2 else 8
    sets, _ = S.meta()

    def cells_of(st, frs):
        u = set()
        for fr in frs:
            if fr in sets[st]:
                for left in (0, 1):
                    for dy, dx, cell, big, hf, vf in S.frame_objects(st, fr, left):
                        u |= {cell + (k & 1) + 2 * (k >> 1) for k in ((0, 1, 2, 3) if big else (0,))}
        return len(u)
    tsize = {}
    for t, v in TYPES.items():
        c = cells_of(8, R(40, 46)) + cells_of(3, R(56, 77)) if t == "$2A" else cells_of(*v)
        tsize[t] = math.ceil(c / 4)
    fsz = {}

    def blocks(sf):
        if sf not in fsz:
            pk = G.pack_frame(sf[0], sf[1], 4)
            fsz[sf] = pk[1] if pk else 0
        return fsz[sf]
    owner, want, ref, alloc, kindof = {}, {}, collections.Counter(), {}, {}
    pending = collections.deque()
    peak, peak_kinds, late_t, seen, nfr, up = (0, 0), {}, 0, set(), 0, collections.Counter()
    typeload = {}
    for g, game, ir, ob in L.frames(sys.argv[1]):
        if g in seen:
            continue
        seen.add(g)
        nfr += 1
        cur, types_now = {}, set()
        for x in range(0x58):
            st, fr, k = ob[0x2A10 - 0x2750 + x], ob[0x2A68 - 0x2750 + x], ob[x]
            if not (fr and st in DYN_SETS and k):
                continue
            t = type_of(k, x, st, fr)
            if t:
                types_now.add(t)
            else:
                cur[x] = (st, fr)
                kindof[x] = k
        # types: loaded when first on the picture, released when none is left
        for t in types_now:
            if t not in typeload:
                key = ("type", t, g)
                typeload[t] = key
                alloc[key] = tsize[t]
                ref[key] += 1
                pending.append([key, tsize[t]])
                kindof[key] = t
        for t in list(typeload):
            if t not in types_now:
                ref[typeload.pop(t)] -= 1
        for x in list(owner):
            if x not in cur:
                ref[owner.pop(x)] -= 1
        for x in list(want):
            if x not in cur:
                ref[want.pop(x)] -= 1
        for x, sf in cur.items():
            if (x in owner and owner[x][:2] == sf) or (x in want and want[x][:2] == sf):
                continue
            k = (sf[0], sf[1], g, x)
            alloc[k] = blocks(sf)
            kindof[k] = "$%02X" % kindof[x]
            pending.append([k, alloc[k]])
            if x in want:
                ref[want[x]] -= 1
            want[x] = k
            ref[k] += 1
        r = hr
        while pending and r:
            m = min(r, pending[0][1])
            pending[0][1] -= m
            r -= m
            if not pending[0][1]:
                pending.popleft()
        up[hr - r] += 1
        busy = {p[0] for p in pending}
        lt = any(typeload[t] in busy for t in typeload) or any(k in busy for k in want.values())
        for x, k in list(want.items()):
            if k not in busy:
                if x in owner:
                    ref[owner[x]] -= 1
                owner[x] = k
                del want[x]
        late_t += lt
        for k in [k for k in alloc if ref[k] <= 0]:
            del alloc[k]
        use = sum(alloc.values())
        su = sum(n for k, n in alloc.items() if k[0] != "type")
        tu = sum(n for k, n in alloc.items() if k[0] == "type")
        speak = max(globals().get("SPEAK", (0, 0)), (su, g)); globals()["SPEAK"] = speak
        tpeak = max(globals().get("TPEAK", (0, 0)), (tu, g)); globals()["TPEAK"] = tpeak
        if use > peak[0]:
            peak = (use, g)
            pk = collections.Counter()
            for k, n in alloc.items():
                pk[kindof.get(k, "?")] += n
            peak_kinds = dict(pk)
    print("game frames %d; half-rows in use: peak %d (g %d), %d cells, against T2's %d half-rows (%d cells)" %
          (nfr, peak[0], peak[1], 4 * peak[0], FREE_HR, 4 * FREE_HR))
    print("  at the peak:", peak_kinds)
    print("  single objects alone: peak %d half-rows (g %d); the types' copies alone: peak %d (g %d)" %
          (SPEAK[0], SPEAK[1], TPEAK[0], TPEAK[1]))
    print("  the types' copies:", {t: 4 * n for t, n in tsize.items()}, "cells")
    print("uploads a vertical blank (half-rows, room %d): %s; tables with something late: %d" %
          (hr, sorted(up.items()), late_t))


if __name__ == "__main__":
    main()
