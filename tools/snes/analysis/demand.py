#!/usr/bin/env python3
"""demand.py -- stage 0's sprite demand measured over traced runs (ANALYSIS-STAGE0.md section 1.3), by phase: every
piece the C's writer draws (sprwriter.py: the 64-sprite budget, the object list's order) cut into SNES objects (16 x 16
and 32 x 32), and per game frame and per line: distinct 16 x 16 cells, SNES objects, 8-pixel slivers; per frame the
cells above and below the band line (120), all cells, OAM entries; and the cells new from one game frame to the next
(what has to be uploaded if nothing is kept beyond the frame before), split into input-driven and the rest.
Phases from the kinds drawn: S before Death, D1 Death's fight ($29/$2A), D2 ($2D/$2E/$2F/$30), R Richter's death (his
pieces, set 1 98-108), E the ending ($31), C not the stage's mode (continue screen and the rest).

    python3 tools/snes/analysis/demand.py TRACE... (snesbox trace NAME 402750 8F0 3000 40)
"""
import collections
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "port"))
import sprwriter as W

N = 0x8F0 + 0x40
CUT = 120
GALLOP = {0x00, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x31}


def frames(path):
    f = open(path, "rb")
    last = None
    g = tick = None
    k = 0
    while True:
        r = f.read(N)
        if len(r) < N:
            return
        ob, ir = r[:0x8F0], r[0x8F0:]
        mode, t = ir[0x30], ir[0x32]
        if mode != 5:
            g = None
        else:
            g = 0 if g is None else g + ((t - tick) & 0xFF)
        tick = t
        key = (mode, g if g is not None else ("frame", k))
        k += 1
        if key == last:
            continue
        last = key
        game = bytearray(0xC000)
        game[0x750:0x750 + 0x8F0] = ob
        irf = bytearray(0x200)
        irf[0x32] = t
        yield mode, g, bytes(game), bytes(irf), ob


def phase(mode, ob):
    """the phase of a game frame from the objects drawn (a kind counts when its frame is not 0)"""
    if mode != 5:
        return "C"
    drawn = {(ob[x], ob[0x2A10 - 0x2750 + x], ob[0x2A68 - 0x2750 + x], x) for x in range(0x58)
             if ob[x] and ob[0x2A68 - 0x2750 + x]}
    kinds = {d[0] for d in drawn}
    if 0x31 in kinds:
        return "E"
    if any(k == 1 and st == 1 and 98 <= fr <= 108 and 1 <= x <= 15 for k, st, fr, x in drawn):
        return "R"
    if kinds & {0x2D, 0x2E, 0x30, 0x2F}:
        return "D2"
    if 0x27 in kinds:
        return "D1"
    return "S"


def measure(paths):
    worst = collections.defaultdict(lambda: collections.defaultdict(lambda: (0, None)))
    count = collections.Counter()
    for path in paths:
        prev = {}
        for mode, g, game, ir, ob in frames(path):
            ph = phase(mode, ob)
            count[ph] += 1
            cells_l = [set() for _ in range(224)]
            objs_l = [0] * 224
            sliv_l = [0] * 224
            top, low, allc, inp, oam = set(), set(), set(), set(), 0
            itop, ilow, gtop, glow = set(), set(), set(), set()
            try:
                es = W.write(game, ir)
            except TypeError:                  # a set outside the stage's memory (title, menus): not counted
                count["outside the stage's memory"] += 1
                count[ph] -= 1
                continue
            for e in es:
                if e.get("bad"):
                    continue
                k = ob[e["slot"]]
                for dy, dx, cell, big, hf, vf in W.snes_objs(e):
                    n = 32 if big else 16
                    if dy + n <= 0 or dy >= 224 or dx + n <= 0 or dx >= 256:
                        continue
                    oam += 1
                    cs = [cell + (i & 1) + 2 * (i >> 1) for i in range(4)] if big else [cell]
                    for y in range(max(0, dy), min(224, dy + n)):
                        objs_l[y] += 1
                        sliv_l[y] += n // 8
                        for i, c in enumerate(cs):
                            if not big or (y - dy >= 16) == (i >= 2):
                                cells_l[y].add(c)
                    allc |= set(cs)
                    if dy < CUT:
                        top |= set(cs)
                    if dy + n > CUT:
                        low |= set(cs)
                    if e["set"] not in (5, 6):          # sets 5, 6: the deterministic ones (the HUD, the gallop)
                        inp |= set(cs)
                        if dy < CUT:
                            itop |= set(cs)
                        if dy + n > CUT:
                            ilow |= set(cs)
                    else:
                        if dy < CUT:
                            gtop |= set(cs)
                        if dy + n > CUT:
                            glow |= set(cs)
            new_in = len(inp - prev.get("inp", set()))
            new_all = len(allc - prev.get("all", set()))
            new_band = len(itop - prev.get("itop", set())) + len(ilow - prev.get("ilow", set()))
            prev = {"inp": inp, "all": allc, "itop": itop, "ilow": ilow}
            vals = {"cells a line": max(len(c) for c in cells_l), "SNES objects a line": max(objs_l),
                    "slivers a line": max(sliv_l), "cells a frame, top band": len(top),
                    "cells a frame, lower band": len(low), "cells a frame": len(allc),
                    "input-driven cells a frame": len(inp), "OAM entries": oam,
                    "cells new from the frame before": new_all, "input-driven cells new": new_in,
                    "input-driven cells, top band": len(itop), "input-driven cells, lower band": len(ilow),
                    "input-driven new, both bands' copies": new_band,
                    "deterministic cells, top band": len(gtop), "deterministic cells, lower band": len(glow)}
            for name, v in vals.items():
                if v > worst[ph][name][0]:
                    worst[ph][name] = (v, (os.path.basename(os.path.dirname(path)), g))
    return worst, count


def main():
    worst, count = measure(sys.argv[1:])
    names = ["cells a line", "SNES objects a line", "slivers a line", "cells a frame, top band",
             "cells a frame, lower band", "cells a frame", "input-driven cells a frame", "OAM entries",
             "cells new from the frame before", "input-driven cells new", "input-driven cells, top band",
             "input-driven cells, lower band", "input-driven new, both bands' copies", "deterministic cells, top band",
             "deterministic cells, lower band"]
    phs = [p for p in ("S", "D1", "D2", "R", "E", "C") if count[p]]
    print("frames outside the stage's memory (not counted): %d" % count["outside the stage's memory"])
    print("| measure | " + " | ".join("%s (%d frames)" % (p, count[p]) for p in phs) + " |")
    print("|---|" + "---|" * len(phs))
    for n in names:
        print("| %s | " % n + " | ".join("%d (%s g %s)" % (worst[p][n][0], worst[p][n][1][0], worst[p][n][1][1])
                                         if worst[p][n][1] else "0" for p in phs) + " |")


if __name__ == "__main__":
    main()
