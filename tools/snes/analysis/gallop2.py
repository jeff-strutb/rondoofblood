#!/usr/bin/env python3
"""gallop2.py -- the gallop's cell loads with its lower band on N tables (ANALYSIS-STAGE0.md 3.18): tables.plan as
sprgen.py runs it, posted as sprgen.py posts them (each at a vertical blank from 60 frames before its due frame, at
most 7 cells a vertical blank), as the cart reads them (SdLoads by game frame before SdNAbs, SdLoadsPh by the loop's
phase after). schedule(nt) -> (loads by game frame: [(cells, frames ahead)]), n_abs, loop0, period."""
import collections
import os
import pickle
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "port"))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "port", "plan4c"))
import sprlayout as S
import tables as T


def schedule(nt):
    tl = pickle.load(open(os.path.join(S.OUT, "stage00-sprtime.pkl"), "rb"))
    T.tl = tl
    T.NT, T.RESERVE, T.RES_G = nt, 0, S.parts_of_time(tl)[-1]
    seq, loads, pick = T.plan(120)
    L = T.LAST
    loop0 = L["loop0"]
    room = 7
    loadv = collections.Counter()
    posted = []
    for l in sorted(loads, key=lambda l: l["by"]):
        sz = 4 if l["unit"][0] >= 0x1000 else 1
        lo = max(l["after"] + 1, l["by"] - 60)
        vb = min(range(l["by"], lo - 1, -1), key=lambda x: (loadv[x] + sz > room, loadv[x]))
        loadv[vb] += sz
        gv = seq[vb] if vb < len(seq) else seq[-1]
        ahead = max(0, min(255, seq[l["by"]] - gv))
        posted.append((gv, sz, ahead))
    n_abs = loop0 + 2 * S.LOOP          # sprgen: the absolute list through two loop periods, the third by phase
    absl, ph = collections.defaultdict(list), collections.defaultdict(list)
    for gv, sz, ahead in posted:
        if gv >= loop0 + 3 * S.LOOP:
            continue
        if gv < n_abs:
            absl[gv].append((sz, ahead))
        else:
            ph[(gv - loop0) % S.LOOP].append((sz, ahead))
    return absl, ph, n_abs, loop0, S.LOOP


def at(sched, g):
    absl, ph, n_abs, loop0, period = sched
    if g < n_abs:
        return absl.get(g, [])
    return ph.get((g - loop0) % period, [])


if __name__ == "__main__":
    for nt in (3, 2):
        s = schedule(nt)
        per = sum(sz for g in range(s[2], s[2] + s[4]) for sz, a in at(s, g))
        print("NT %d: cells a loop period %d; most cells posted at one game frame %d" % (
            nt, per, max(sum(sz for sz, a in v) for v in list(s[0].values()) + list(s[1].values()))))
