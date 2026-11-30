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


def units(game, irf, ordered=False, kinds=None, slots=None):
    """kinds: a set of object kinds: only their units (the preload's); slots: only those objects'"""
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
            if slots is not None and e["slot"] not in slots:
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
        per_table.gof[s] = states[j][0]
        k = j
    return out


per_table.gof = {}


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


# ---- the preload's lookahead (ANALYSIS-STAGE0.md 3.16): each listed object's upcoming frames from its animation
# list, its step and its timer ($3408, $3460: a trace NAME 403408 B0 3000 40 of the same run), units at its place now
LISTS = {0x27: {3: 0xB612, 4: 0xB6A4, 5: 0xB6DA, 6: 0xB6DA, 7: 0xB6DA, 8: 0xB79A, 9: 0xB6DA, 10: 0xB6DA},
         0x2F: {None: 0xC076}, 0x30: {None: 0xC0FC}}
_rd = None


def list_byte(addr):
    global _rd
    if _rd is None:
        sys.path.insert(0, os.path.join(os.path.dirname(HERE)))
        sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(HERE)), "rondo"))
        import codemap
        import native
        disc = codemap.Disc()
        mem = native.stage_memory(codemap.Memories(disc))
        _rd = lambda a: (lambda d: disc.buf[d] if d >= 0 else 0)(mem.at(0x70 if a < 0xC000 else 0x71, a & 0x1FFF))
    return _rd(addr)


def upcoming(kind, state, step, timer, window):
    """[(tables ahead, frame)] of the changes within window game frames (one step a game frame)"""
    lists = LISTS.get(kind)
    if not lists:
        return []
    lst = lists.get(None, lists.get(state))
    if lst is None:
        return []
    out, t, k = [], timer + 1, step
    while t <= window:
        h = list_byte(lst + 2 * k)
        if h == 0:
            k = 0
            h = list_byte(lst)
        f = list_byte(lst + 2 * k + 1)
        out.append((t, f))
        t += h
        k += 1
    return out


def per_table_ahead(objt, animt, pct, window=3, kinds_only=None, both=False):
    """table -> the units the listed objects will want within window tables (their frames ahead, at their places now)"""
    P, A = open(objt, "rb").read(), open(animt, "rb").read()
    NP, NA = 0x930, 0xF0
    states, last = [], None
    g = tick = None
    for f in range(min(len(P) // NP, len(A) // NA)):
        p, a = P[f * NP:(f + 1) * NP], A[f * NA:(f + 1) * NA]
        ob, ir = p[:0x8F0], p[0x8F0:]
        mode, t = ir[0x30], ir[0x32]
        if mode != 5:
            g = None
            tick = t
            continue
        g = 0 if g is None else g + ((t - tick) & 0xFF)
        tick = t
        if g == last:
            continue
        last = g
        states.append((g, ob, t, a))
    gm = gmap(pct)
    out = {}
    k = 0
    for s_ in sorted(gm):
        gl = gm[s_]
        j = k
        while j < len(states) and states[j][0] & 0xFF != gl:
            j += 1
        if j - k > 64 or j >= len(states):
            continue
        k = j
        g_, ob, t, a = states[j]
        want = {}
        for x in range(0x58):
            kind = ob[x]
            if kind not in LISTS or not ob[0x318 + x]:
                continue
            if kinds_only is not None and kind not in kinds_only:
                continue
            for ahead, fr in upcoming(kind, ob[0x58 + x], a[x], a[0x58 + x], window):
                game = bytearray(0xC000)
                game[0x750:0x750 + 0x8F0] = ob
                game[0x750 + 0x318 + x] = fr
                irf = bytearray(0x200)
                irf[0x32] = t
                for u in units(bytes(game), bytes(irf), ordered=True, slots={x}):
                    if both:                     # staged in both bands: whatever band it is drawn in
                        u = (u & 0x81FF) | 0x3000
                    want.setdefault(u, ahead)
        out[s_] = want
    return out


def pieces(game, irf):
    """the table's drawn pieces in OAM order: (y, size, unit without band, set) for the dynamic ones, (y, size, None,
    set) for sets 5 and 6 (their band fixed by the build: 120)"""
    out, n = [], 0
    for e in W.write(game, irf):
        if e.get("bad"):
            continue
        for y, x, cell, big, hf, vf in W.snes_objs(e):
            sz = 32 if big else 16
            if not (y + sz > 0 and y < 224 and x + sz > 0 and x < 256):
                continue
            if e["set"] in (5, 6):
                n += 1
                out.append((y, sz, None, e["set"]))
                continue
            if n >= 128:
                continue
            n += 1
            if e["set"] in DYN:
                out.append((y, sz, (cell & 0x1FF) | (0x8000 if big else 0), e["set"]))
    return out


def band_units(ps, cut):
    """the units of the pieces with the band line at cut (2 lines' margin each side), in order"""
    out = {}
    for y, sz, u, st in ps:
        if u is None:
            continue
        b = 0x1000 if y + sz <= cut - 2 else 0x2000 if y >= cut + 2 else 0x3000
        out.setdefault(u | b, None)
    return list(out)


def cut_range(ps):
    """the lines the band line may take: every set 5 or 6 piece kept in the band the build gave it (line 120)"""
    lo, hi = 40, 200
    for y, sz, u, st in ps:
        if u is not None:
            continue
        if y + sz <= 118:                        # the build's top band: above the line
            lo = max(lo, y + sz + 2)
        elif y >= 122:                           # its lower band: below
            hi = min(hi, y - 2)
    return lo, hi


def per_table_pieces(objt, pct):
    states = []
    last = None
    for mode, g, game, irf, ob in D.frames(objt):
        if mode == 5 and g is not None and g != last:
            states.append((g, game, irf))
            last = g
    gm = gmap(pct)
    out, k = {}, 0
    for s_ in sorted(gm):
        gl = gm[s_]
        j = k
        while j < len(states) and states[j][0] & 0xFF != gl:
            j += 1
        if j - k > 64 or j >= len(states):
            continue
        out[s_] = pieces(states[j][1], states[j][2])
        k = j
    return out
