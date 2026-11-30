#!/usr/bin/env python3
"""cunits.py -- each table's dynamic units from the game's state through the C's writer (ANALYSIS-STAGE0.md 3.10):
sprwriter.py's pieces cut into SNES objects, those on the picture and within OAM's 128 (in order), of sets 1, 3, 4
and 8, as objsprites.s's DynPut keys them: cell (9 bits), 32 x 32 ($8000), band (top $1000 if it ends by line 118,
lower $2000 if it starts at 122 or below, both between). Checked against the tables reconstructed from the cart's
uploads and place table (poolsim.py) where the cart placed every piece.

    python3 tools/snes/analysis/cunits.py OBJTRACE PCTRACE
"""
import collections
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "port"))
import demand as D
import sprwriter as W
import poolsim as P

DYN = {1, 3, 4, 8}


def units(game, irf, ordered=False, kinds=None):
    """kinds: a set of object kinds: only their units (the preload's)"""
    out, n = ({} if ordered else set()), 0
    for e in W.write(game, irf):
        if e.get("bad"):
            continue
        for y, x, cell, big, hf, vf in W.snes_objs(e):
            sz = 32 if big else 16
            if not (y + sz > 0 and y < 224 and x + sz > 0 and x < 256):
                continue
            if e["set"] in (5, 6):
                n += 1                                   # (sets 5 and 6 counted; their places the build's)
                continue
            if n >= 128:
                continue
            n += 1
            if e["set"] not in DYN:
                continue
            if kinds is not None and game[0x750 + e["slot"]] not in kinds:
                continue
            band = 0x1000 if y + sz <= 118 else 0x2000 if y >= 122 else 0x3000
            u = (cell & 0x1FF) | (0x8000 if big else 0) | band
            if ordered:
                out.setdefault(u, None)
            else:
                out.add(u)
    return list(out) if ordered else out


def gmap(pct):
    """table (unwrapped) -> the low byte of its game frame, from the hand-over seen while it is shown"""
    d = open(pct, "rb").read()
    i, m, last7, cur = 0, {}, None, 0
    while i < len(d):
        t, k = struct.unpack_from("<II", d, i)
        i += 8
        if k == 0:
            i += 258
            continue
        ir, cg = d[i:i + 256], d[i + 2304 + 0x440:i + 2304 + 0x440 + 0x480]
        i += P.REC
        seq, shown = ir[0xD0], ir[0xD1]
        if last7 is None:
            last7 = seq
        cur += (seq - last7) & 0xFF
        last7 = seq
        sw = cur - ((seq - shown) & 0xFF)
        m.setdefault(sw, cg[0x400 + 32 * (shown & 1) + 3])
    return m


def per_table(objt, pct, off=None, kinds=None):
    """table (unwrapped) -> its units in the cart's order, from the game's state: the tables in order matched to the
    object trace's game frames in order (the next one whose low byte is the table's), so a restart's new count of
    game frames is followed (kinds: only those kinds')"""
    states = []
    last = None
    for mode, g, game, irf, ob in D.frames(objt):
        if mode == 5 and g is not None and g != last:
            states.append((g, game, irf))
            last = g
    gm = gmap(pct)
    out = {}
    k = 0
    for s in sorted(gm):
        gl = gm[s]
        j = k
        while j < len(states) and states[j][0] & 0xFF != gl:
            j += 1
        if j - k > 64 or j >= len(states):      # not within reach: the table's state not in the trace
            continue
        out[s] = units(states[j][1], states[j][2], ordered=True, kinds=kinds)
        k = j
    return out


def main():
    objt, pct = sys.argv[1], sys.argv[2]
    states = {}
    for mode, g, game, irf, ob in D.frames(objt):
        if mode == 5 and g is not None:
            states.setdefault(g, (game, irf))
    new, other, snap, vbs = P.tables(pct)
    gm = gmap(pct)
    tabs = sorted(s for s in gm if P.drawn_by(new, snap, s) is not None)
    best = None
    for off in range(-300, 301):
        ok = n = 0
        for s in tabs[200:260]:
            gl = gm[s]
            cands = [g for g in states if g & 0xFF == gl and abs(g - (s + off)) < 128]
            if not cands:
                continue
            n += 1
            ok += units(*states[cands[0]]) == P.drawn_by(new, snap, s)
        if n and (best is None or ok > best[0]):
            best = (ok, n, off)
    print("offset", best)
    ok, n, off = best
    same = diff = 0
    ex = []
    for s in tabs:
        cands = [g for g in states if g & 0xFF == gm[s] and abs(g - (s + off)) < 128]
        if not cands:
            continue
        a, b = units(*states[cands[0]]), P.drawn_by(new, snap, s)
        if a == b:
            same += 1
        else:
            diff += 1
            if len(ex) < 4:
                ex.append((s, cands[0], sorted("%04X" % u for u in a - b), sorted("%04X" % u for u in b - a)))
    print("%s: tables %d as the cart drew them, %d not; %s" % (pct, same, diff, ex))


if __name__ == "__main__":
    main()
