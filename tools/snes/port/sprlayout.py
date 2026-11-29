#!/usr/bin/env python3
"""sprlayout.py -- stage 0's sprite VRAM laid out at build time (PLAN.md 4c; Jeff's rulings: residency by stage part
for the deterministic objects, fixed per-object slots for the ones that follow input, everything placed at build
time, no run-time tile cache; headroom and a stress test for what is not proven).

    python3 tools/snes/port/sprlayout.py measure OBJTRACE... --cs CSTRACE    the measured timeline (once)
    python3 tools/snes/port/sprlayout.py [--report]                          the layout, the schedule, the data

The VRAM (measured: the backgrounds use T0, BG1's 64 x 64 map at word $0000, and T1, its tiles at $1000; the 8 KB
tables T2-T7 are free). OBSEL can make one table common to every band: T2 (word $2000, tiles 0-255), the base; the
second table (tiles 256-511) is chosen per band by an HDMA write of OBSEL at the band line: T3 (word $3000) above
SPLIT, T4 ($4000) below. T5-T7 stay free (one table a band holds a frame's cells with the schedule below: measured).

T2 (8 cell rows of 8 16 x 16 cells, full-width strips of 16 tiles):
  rows 0-2      Death's slot (slot $19, set 4): frames 0-38 (the code: BossFrameRoutines and what it reaches; the
                largest 23 cells, 3 rows packed), one DMA a frame change
  rows 3-4      Richter's cells (set 0 draws from 10 cells: $182-$187, the game's streamed cells, and $1A0, $1A2,
                $1A6, $1A7), each at a fixed place; the lists that write them become DMAs to those places
  row 4 c2-5    the companions (slots 1, 2: set 3, animation $1B, 1 cell each)
  rows 5-6 c0-3 kind $28 (slot $18, set 8: 6 cells, 2 rows of 4)
  row 5 c4-7    the whip (slot 3, set 1: frames 32-39, 125, 126, 3 cells)
  rows 6-7 c4-7 kind $29 (slot $50, set 8, states 0-3: 3 cells; 8 cells of headroom)
T3 and T4: sets 5 and 6 (deterministic: the same in every measured run, by game frame g). The cells the game
streams or edits in place (the lists' $180-$1BF, the in-place edits' cells) at fixed places; the rest by stage part,
each cell at one place for its part (so the metasprites' tiles are fixed per part), several cells sharing a place
over the part, each upload scheduled at build time into a vertical blank before its first use and after the last
use of the cell before it.

Out: build/snes/port/sprlayout.json (the report and the numbers), sprdata/*.bin and sprdata.json (ncart.py places
them and writes sprdata.inc).
"""
import collections
import json
import os
import pickle
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SNES = os.path.dirname(HERE)
TOP = os.path.dirname(os.path.dirname(SNES))
sys.path.insert(0, HERE)
sys.path.insert(0, SNES)
sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
OUT = os.path.join(TOP, "build", "snes", "port")

SPLIT = 128                             # the band line (OBSEL's second table T3 above, T4 from here down)
MARGIN = 2                              # a piece within this many lines of the band line is in both bands
T2, T3, T4 = 0x2000, 0x3000, 0x4000     # VRAM word addresses
OBSEL_TOP, OBSEL_BOTTOM = 0x61, 0x69    # size 3 (16 x 16, 32 x 32); base T2; second T3 / T4
ROOM = 40                               # cells a vertical blank carries (measured room with full-strip DMA)
SLOT_SETS = (1, 3, 4, 8)
RESIDENT_SETS = (5, 6)

# T2's slots: object slot -> (first cell column, first cell row, width in cells, rows), the sets they draw
SLOTS = {0x19: (0, 0, 8, 3), 0x01: (2, 4, 2, 1), 0x02: (4, 4, 2, 1), 0x18: (0, 5, 4, 2), 0x03: (4, 5, 4, 1),
         0x50: (4, 6, 4, 2)}
# Richter's cells (set 0): cell -> (column, row) in T2; the quad $184 whole (set 0 draws it 32 x 32)
RICHTER = {0x184: (0, 3), 0x185: (1, 3), 0x186: (0, 4), 0x187: (1, 4), 0x182: (2, 3), 0x183: (3, 3),
           0x1A0: (4, 3), 0x1A2: (5, 3), 0x1A6: (6, 3), 0x1A7: (7, 3)}


# ---------------------------------------------------------------- the measured timeline
OBJREC = 0x630 + 0x220
CSREC = 0x600 + 0x220


def trace_frames(path, rec, body):
    """(g, body bytes, I-RAM) for each game frame of stage 0 in a snesbox trace: a sample whose SaFrames moved and
    whose SA-1 is idle (InFrame 0), g counted from the first frame in game mode $05 (zFrameTick unwrapped)."""
    f = open(path, "rb")
    last = g = tick = None
    while True:
        r = f.read(rec)
        if len(r) < rec:
            return
        b, ir = r[:body], r[body:]
        sa = ir[0x210] | ir[0x211] << 8
        if sa == last or ir[0x207]:
            continue
        last = sa
        if ir[0x30] != 0x05:
            g = None
            continue
        t = ir[0x32]
        g = 0 if g is None else g + ((t - tick) & 0xFF)
        tick = t
        yield g, b, ir


def measure(objs, cs):
    """The timeline sets 5 and 6 and the cells' graphics follow, from traces of the cart (they are the same in every
    run: checked here, run against run)."""
    import metasprite as M
    v = M.view("stage00-R")
    per, drift, diverge = {}, set(), 1 << 30
    for path in objs:
        for g, ob, ir in trace_frames(path, OBJREC, 0x630):
            at = lambda a, x: ob[a - 0x2A10 + x]
            objs_g = []
            for x in range(0x58):
                st = at(0x2A10, x)
                if st not in RESIDENT_SETS or not at(0x2A68, x):
                    continue
                if at(0x2B18, x) & 0x10 and not ((x ^ ir[0x32]) & 1):
                    continue
                xs = at(0x2BC8, x) | at(0x2B70, x) << 8
                ys = at(0x2CD0, x) | at(0x2C78, x) << 8
                objs_g.append((x, st, at(0x2A68, x), at(0x2AC0, x), xs, ys))
            objs_g.sort()
            if g in per and per[g] != objs_g:
                # the same objects and frames, placed differently: their cells go where every band sees them
                if [o[:4] for o in per[g]] != [o[:4] for o in objs_g]:
                    diverge = min(diverge, g)     # the runs' sets 5 and 6 part from here: the first run's are kept
                    continue
                drift |= {a[0] for a, b in zip(per[g], objs_g) if a != b}
            per[g] = objs_g
    events, prev = [], None
    for g, b, ir in trace_frames(cs, CSREC, 0x600):
        cur = [b[3 * c] | b[3 * c + 1] << 8 | b[3 * c + 2] << 16 for c in range(512)]
        if prev is None:
            events.append((g, None, cur))
        else:
            for c in range(512):
                if cur[c] != prev[c] and not 0x182 <= c <= 0x187:
                    events.append((g, c, cur[c]))
        prev = cur
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, "stage00-sprtime.pkl"), "wb") as f:
        pickle.dump({"objects": per, "cells": events, "drift": sorted(drift), "diverge": diverge}, f)
    print("sprlayout measure: %d game frames of sets 5 and 6 (g %d-%d), %d cell graphics changes; placed differently "
          "between runs: slots %s; the runs' frames part at g %d" % (len(per), min(per), max(per), len(events) - 1,
                                                          sorted(drift), diverge))
    return 0


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "measure":
        a = sys.argv[2:]
        cs = a[a.index("--cs") + 1]
        sys.exit(measure([p for i, p in enumerate(a) if p != "--cs" and (i == 0 or a[i - 1] != "--cs")], cs))


# ---------------------------------------------------------------- sets 5 and 6: pieces by game frame
_meta = None


def meta():
    """Every set's frames as parts: (desc, [part: (hi, dy, xo, plo, phi), its SNES objects right, left])."""
    global _meta
    if _meta is None:
        import metasprite as M
        import spritedefs as sd
        v = M.view("stage00-R")
        mirror = (v.byte(M.MIRROR), v.byte(M.MIRROR + 1))
        sets = {}
        for st in range(sd.SET_COUNT):
            p = v.word(sd.SPRITE_SETS + 2 * st)
            if not p or p >= 0xC000:
                continue
            frames = {}
            for i, f in enumerate(sd.table(v, p, 256)[1:], 1):
                if not 0x6000 <= f < 0xC000 or v.byte(f) is None or v.byte(f) > sd.SPRITE_BUDGET:
                    continue
                parts = M.parts_of(v, f)
                if any(None in pt or pt[0] & 0x46 for pt in parts):
                    continue
                frames[i] = (f, [(pt, [M.objects(pt, left, mirror) for left in (False, True)]) for pt in parts])
            sets[st] = frames
        _meta = (sets, mirror)
    return _meta


def frame_objects(st, fr, left):
    """[(dy, dx, cell, big, hf, vf)] relative to the object's place, every part's."""
    sets, _ = meta()
    F = sets.get(st, {}).get(fr)
    if not F:
        return []
    return [o for pt, objs in F[1] for o in objs[1 if left else 0]]


def parts_of_time(tl):
    """The stage parts: where the cells' graphics change in a large load (8 cells or more in a game frame)."""
    n = collections.Counter(g for g, c, s in tl["cells"] if c is not None)
    return sorted({0} | {g for g, k in n.items() if k >= 8})


CUTS = [128, 168]                       # the band lines: band 0 above the first, ... (OBSEL's second table T3, T4, T5)


def bands_of(y, size):
    edges = [-1000] + CUTS + [1000]
    return [b for b in range(len(CUTS) + 1) if y < edges[b + 1] + MARGIN and y + size - 1 >= edges[b] - MARGIN]


def needs(tl):
    """{g: {band: set of units}} for sets 5 and 6, a unit a cell or a quad (first cell | $1000) drawn 32 x 32; the
    drifting objects' cells apart ({cell: bands})."""
    out = collections.defaultdict(lambda: tuple(set() for _ in range(len(CUTS) + 1)))
    drift = collections.defaultdict(set)
    for g, objs in tl["objects"].items():
        for (slot, st, fr, left, xs, ys) in objs:
            xs = xs - 0x10000 if xs >= 0x8000 else xs
            ys = ys - 0x10000 if ys >= 0x8000 else ys
            for dy, dx, cell, big, hf, vf in frame_objects(st, fr, left):
                y, x, n = ys + dy, xs + dx, 32 if big else 16
                if y + n <= 0 or y >= 224 or x + n <= 0 or x >= 256:
                    continue
                # an object placed differently between runs: the bands 16 lines either side of its place
                for b in (bands_of(y - 16, n + 32) if slot in tl["drift"] else bands_of(y, n)):
                    out[g][b].add(cell | (0x1000 if big else 0))
    return out, drift


def streamed(tl, parts):
    """The cells whose graphics change outside the large loads (the lists' streamed cells) or that the game edits in
    place (their graphics in BW-RAM, CellPool): {cell}."""
    out = set()
    for g, c, s in tl["cells"]:
        if c is None:
            out |= {k for k in range(512) if s[k] >> 16 == 0x41}
        elif g not in parts or s >> 16 == 0x41:
            out.add(c)
    return out


def positions(free, quad):
    """The places a unit may take in a table: a cell (column, row) or a quad's top left (even, even)."""
    if quad:
        return [(x, y) for y in range(0, 8, 2) for x in range(0, 8, 2)
                if all((x + i, y + j) in free for i in (0, 1) for j in (0, 1))]
    return sorted(free, key=lambda p: (p[1], p[0]))


def cover(pos, quad):
    x, y = pos
    return [(x + i, y + j) for j in (0, 1) for i in (0, 1)] if quad else [pos]


def assign(uses, free, prev=None):
    """Each unit a place (a cell, or a quad's top left) for the epoch, the same in every band table it is drawn in;
    units sharing a place never needed in the same band in the same game frame. uses: {unit: {(game frame, band)}};
    free: the places no fixed unit holds; prev: {unit: place} the epoch before (kept where it can be: no upload).
    DSatur's order (quads first, then the unit with the most places ruled out, ties by most clashes). Returns
    ({unit: place}, None) or (None, the unit that found no place)."""
    prev = prev or {}
    sets = {u: set(v) for u, v in uses.items()}
    clash = {u: {v for v in sets if v != u and sets[u] & sets[v]} for u in sets}
    at, occ = {}, collections.defaultdict(list)
    left = set(sets)
    bands_u = {u: {b for g, b in sets[u]} for u in sets}
    cand = {u: [p for p in positions(set().union(*free.values()), u >= 0x1000)
                if all(c in free[b] for b in bands_u[u] for c in cover(p, u >= 0x1000))] for u in sets}
    while left:
        def blocked(u):
            q = u >= 0x1000
            return sum(1 for p in cand[u] if any(v in clash[u] for c in cover(p, q) for v in occ[c]))
        u = max(left, key=lambda u: (u >= 0x1000, blocked(u), len(clash[u]), -u))
        q = u >= 0x1000
        best = None
        for p in cand[u]:
            others = {v for c in cover(p, q) for v in occ[c]}
            if others & clash[u]:
                continue
            waste = sum(1 for b in free if b not in bands_u[u] and all(c in free[b] for c in cover(p, q)))
            cost = (0 if prev.get(u) == p else 1, waste,
                    sum(1 for c in cover(p, q) for v, pv in prev.items() if v in sets and v != u and
                        c in cover(pv, v >= 0x1000)), len(others))
            if best is None or cost < best[0]:
                best = (cost, p)
        if best is None:
            return None, u
        at[u] = best[1]
        for c in cover(best[1], q):
            occ[c].append(u)
        left.discard(u)
    return at, None


LOOP = 130                              # sets 5 and 6 repeat every 130 game frames from the last part on (measured)
ALIVE_END = 9690                        # the longest run's frames before Richter's death sequence (sub-mode 4)


EPOCH = 26                              # game frames an epoch (the loop's 130: five); a part's places are an epoch's


def residency(tl):
    """Sets 5 and 6: the fixed places, then by epoch each unit's place (global over the band tables), and the
    uploads, each in a vertical blank after the last use of what its place held and by its first use."""
    parts = parts_of_time(tl)
    nd, drift = needs(tl)
    st = streamed(tl, set(parts))
    NB = len(CUTS) + 1
    used = set().union(*(set().union(*n) for n in nd.values()))
    fixed = sorted({u for u in used if (u & 0xFFF) in st} | set(drift), key=lambda u: -u)
    fbands = {u: set(drift.get(u, ())) | {b for n in nd.values() for b in range(NB) if u in n[b]} for u in fixed}
    free = {b: {(x, y) for x in range(8) for y in range(8)} for b in range(NB)}
    fixed_at = {}
    for u in fixed:                                 # quads first; a place each in the bands it is drawn in
        q = u >= 0x1000
        p = next(p for p in positions(set().union(*free.values()), q)
                 if all(c in free[b] for b in fbands[u] for c in cover(p, q)))
        fixed_at[u] = p
        for b in fbands[u]:
            free[b] -= set(cover(p, q))
    loop0 = parts[-1]
    # the epochs: (first g, after the last, phase base or None); the loop's twice (entered, then steady)
    epochs = []
    for i, g0 in enumerate(parts[:-1]):
        for a in range(g0, parts[i + 1], EPOCH):
            epochs.append((a, min(a + EPOCH, parts[i + 1]), None))
    for it in range(2):
        for a in range(0, LOOP, EPOCH):
            epochs.append((loop0 + it * LOOP + a, loop0 + it * LOOP + min(a + EPOCH, LOOP), a))
    part_of = lambda g: max(i for i, p in enumerate(parts) if g >= p)
    out = {"fixed": fixed_at, "free": {b: len(f) for b, f in free.items()}, "epochs": [], "parts": parts, "loop": LOOP, "loop0": loop0}
    prev = {}
    for e0, e1, ph in epochs:
        uses = collections.defaultdict(set)
        if ph is None:
            for g in range(e0, e1):
                for b, us in enumerate(nd.get(g, ()) or ()):
                    for u in us:
                        if u not in fixed_at:
                            uses[u].add((g, b))
        else:
            for g, nb in nd.items():
                if loop0 <= g < ALIVE_END and ph <= (g - loop0) % LOOP < ph + (e1 - e0):
                    k = e0 + (g - loop0) % LOOP - ph
                    for b, us in enumerate(nb):
                        for u in us:
                            if u not in fixed_at:
                                uses[u].add((k, b))
        at, bad = assign(uses, free, prev)
        out["epochs"].append({"from": e0, "to": e1, "phase": ph, "at": at, "bad": bad, "uses": dict(uses)})
        if at is None:
            return out
        prev = at
    # the uploads: each band table's places followed through the epochs, by game frame; content: (unit, part)
    content, last = {}, {}
    ups = []
    for ep in out["epochs"]:
        by_g = collections.defaultdict(list)
        for u, us in ep["uses"].items():
            for g, b in us:
                by_g[g].append((u, b))
        for g in sorted(by_g):
            for u, b in by_g[g]:
                p = ep["at"][u]
                key = (u, part_of(g))
                cells = [(b, c) for c in cover(p, u >= 0x1000)]
                if any(content.get(c) != key for c in cells):
                    after = max([last.get(c, -1) for c in cells])
                    ups.append({"unit": u, "band": b, "place": p, "part": part_of(g), "after": after, "by": g})
                    for c in cells:
                        content[c] = key
                for c in cells:
                    last[c] = g
    out["uploads"] = ups
    return out


def smooth(ups, room):
    """Each upload into a vertical blank in (after, by]: the one with the least load so far, latest first (in order
    of deadline). Returns ({vblank g: [uploads]}, uploads late)."""
    load = collections.Counter()
    at = collections.defaultdict(list)
    late = 0
    cells = lambda u: 4 if u["unit"] >= 0x1000 else 1
    for u in sorted(ups, key=lambda u: (u["by"], u["after"])):
        lo = max(u["after"] + 1, u["by"] - 60)
        best = min(range(u["by"], lo - 1, -1), key=lambda v: (load[v] + cells(u) > room, load[v]))
        if load[best] + cells(u) > room:
            late += 1
        load[best] += cells(u)
        at[best].append(u)
    return at, late


# ---------------------------------------------------------------- the strip planner (full-row uploads, prefetched)
def strip_plan(tl, cuts, E, loop_iters=6):
    """Sets 5 and 6 by epoch of E game frames: every unit an epoch's bands draw is resident for the whole epoch, at
    one place (cell, the same in every band table it is drawn in); a unit kept from the epoch before keeps its place;
    new units go into cells no unit of the epoch before uses in those bands, packed into as few rows as can be, and
    each band table's rows so changed are written whole (8 cells, 1 KB a row; adjacent rows one DMA) in the vertical
    blanks of the epoch before. Fixed units (streamed, edited, drifting) at fixed places. Returns the epochs, each
    with its places and its row writes, or the epoch that found no room."""
    global CUTS
    CUTS = cuts
    parts = parts_of_time(tl)
    nd, drift = needs(tl)
    st = streamed(tl, set(parts))
    NB = len(cuts) + 1
    used = set().union(*(set().union(*n) for n in nd.values()))
    fixed = sorted({u for u in used if (u & 0xFFF) in st} | set(drift), key=lambda u: -u)
    fband = {u: {b for n in nd.values() for b in range(NB) if u in n[b]} | ({b for b in range(NB)} if u in drift
                                                                             else set()) for u in fixed}
    taken = {b: set() for b in range(NB)}         # cells the fixed units hold, by band table
    fixed_at = {}
    for u in fixed:
        q = u >= 0x1000
        p = next(p for p in positions({(x, y) for x in range(8) for y in range(8)}, q)
                 if all(c not in taken[b] for b in fband[u] for c in cover(p, q)))
        fixed_at[u] = p
        for b in fband[u]:
            taken[b] |= set(cover(p, q))
    loop0 = parts[-1]
    part_of = lambda g: max(i for i, p in enumerate(parts) if g >= p)
    # the epochs: (from, to) in game frames; the loop's (phase) iterated until its places repeat
    spans = []
    for i, g0 in enumerate(parts[:-1]):
        for a in range(g0, parts[i + 1], E):
            spans.append((a, min(a + E, parts[i + 1]), None))
    def epoch_uses(a, b_, ph):
        uses = collections.defaultdict(set)
        if ph is None:
            for g in range(a, b_):
                for b, us in enumerate(nd.get(g, ()) or ()):
                    for u in us:
                        if u not in fixed_at:
                            uses[u].add(b)
        else:
            for g, n in nd.items():
                if loop0 <= g < ALIVE_END and ph <= (g - loop0) % LOOP < ph + (b_ - a):
                    for b, us in enumerate(n):
                        for u in us:
                            if u not in fixed_at:
                                uses[u].add(b)
        return uses
    epochs = []
    prev_at, prev_uses = {}, {}
    def place_epoch(a, b_, ph, uses):
        nonlocal prev_at, prev_uses
        key = lambda u: (u, part_of(a))
        at = {}
        busy = {b: set(taken[b]) for b in range(NB)}        # cells this epoch's units hold
        prevbusy = {b: set(taken[b]) for b in range(NB)}    # cells the epoch before shows
        for u, bs in prev_uses.items():
            for b in bs:
                prevbusy[b] |= set(cover(prev_at[u[0]], u[0] >= 0x1000))
        new = []
        for u, bs in uses.items():
            if (u, part_of(a)) in prev_uses and prev_uses[(u, part_of(a))] >= bs:
                at[u] = prev_at[u]
                for b in bs:
                    busy[b] |= set(cover(at[u], u >= 0x1000))
            else:
                new.append(u)
        writes = collections.defaultdict(set)              # band -> rows written
        # new units: quads first, then by band set; into cells free now and before, rows already written first
        for u in sorted(new, key=lambda u: (u < 0x1000, -len(uses[u]), u)):
            q, bs = u >= 0x1000, uses[u]
            cand = [p for p in positions({(x, y) for x in range(8) for y in range(8)}, q)
                    if all(c not in busy[b] and c not in prevbusy[b] for b in bs for c in cover(p, q))]
            if not cand:
                return None, u
            p = min(cand, key=lambda p: (-sum(1 for b in bs for c in cover(p, q) if c[1] in writes[b]),
                                          p[1], p[0]))
            at[u] = p
            for b in bs:
                busy[b] |= set(cover(p, q))
                writes[b] |= {c[1] for c in cover(p, q)}
        prev_at = at
        prev_uses = {(u, part_of(a)): bs for u, bs in uses.items()}
        return {"from": a, "to": b_, "phase": ph, "at": at, "uses": dict(uses), "writes": dict(writes)}, None
    for a, b_, ph in spans:
        ep, bad = place_epoch(a, b_, ph, epoch_uses(a, b_, ph))
        if ep is None:
            return {"failed": (a, bad)}
        epochs.append(ep)
    loopeps = []
    for it in range(loop_iters):
        this = []
        for a in range(0, LOOP, E):
            ep, bad = place_epoch(loop0 + it * LOOP + a, loop0 + it * LOOP + min(a + E, LOOP), a,
                                  epoch_uses(0, min(a + E, LOOP) - a, a))
            if ep is None:
                return {"failed": (loop0 + it * LOOP + a, bad)}
            this.append(ep)
        loopeps.append(this)
        if it and [e["at"] for e in this] == [e["at"] for e in loopeps[-2]]:
            break
    return {"epochs": epochs, "loop": loopeps, "fixed": fixed_at, "taken": {b: len(t) for b, t in taken.items()},
            "converged": len(loopeps) > 1 and [e["at"] for e in loopeps[-1]] == [e["at"] for e in loopeps[-2]]}


def strip_costs(plan, E, rows_per_vblank):
    """Each epoch's row writes spread over the vertical blanks of the epoch before (adjacent rows of a band table one
    DMA): per vertical blank the rows written, and the rows that did not fit (late)."""
    seq = plan["epochs"] + plan["loop"][0] + plan["loop"][-1]
    per, late, dmas, total = [], 0, 0, 0
    for ep in seq:
        n = sum(len(r) for r in ep["writes"].values())
        total += n
        for b, rows in ep["writes"].items():
            rs = sorted(rows)
            dmas += sum(1 for i, r in enumerate(rs) if i == 0 or rs[i - 1] != r - 1)
        # the rows go up in the E vertical blanks before the epoch
        k = max(1, ep["to"] - ep["from"])
        left = n
        for v in range(k):
            m = min(rows_per_vblank, left)
            per.append(m)
            left -= m
        late += left
    return {"row writes": total, "DMAs": dmas, "late rows": late,
            "rows a vblank: max": max(per), "median": sorted(per)[len(per) // 2]}


def row_plan(tl, cuts, ahead=6, loop_iters=8, budget=4):
    """Sets 5 and 6 placed as they come (the build-time plan of what a run does): each band table 8 rows of 8 cells;
    a unit (a cell, a quad) at one place at a time, the same in every band table it is drawn in, loaded there when a
    band first draws it; places for the cells due in a vertical blank chosen to share rows; every band table row so
    changed is written whole (1 KB, adjacent rows one DMA) in that vertical blank. A cell not needed now nor in the
    next `ahead` frames gives its place up, the one needed furthest ahead first. Returns the writes by game frame,
    the places' changes (each one a new version of the frames that draw the unit), and the loop's convergence."""
    global CUTS
    CUTS = cuts
    parts = parts_of_time(tl)
    nd, drift = needs(tl)
    st = streamed(tl, set(parts))
    NB = len(cuts) + 1
    po = lambda g: max(i for i, p in enumerate(parts) if g >= p)
    loop0 = parts[-1]
    fixed = {u for n in nd.values() for us in n for u in us if (u & 0xFFF) in st or u in drift}
    # fixed units: the same place for the whole stage, in every band table
    occ = {b: {} for b in range(NB)}                   # band -> cell -> unit key
    place = {}
    free_all = {(x, y) for x in range(8) for y in range(8)}
    fband = {u: {b for n in nd.values() for b in range(NB) if u in n[b]} for u in fixed}
    for u in sorted(fixed, key=lambda u: -u):
        q = u >= 0x1000
        p = next(p for p in positions(free_all, q) if all(occ[b].get(c) is None for b in fband[u] for c in cover(p, q)))
        place[("F", u)] = p
        for b in fband[u]:
            for c in cover(p, q):
                occ[b][c] = ("F", u)
    gs = sorted(g for g in nd if g < loop0)
    seq = [(g, g) for g in gs]                         # (game frame, the frame of nd it draws)
    for it in range(loop_iters):
        seq += [(loop0 + it * LOOP + k, loop0 + k) for k in range(LOOP)]
    need = {}
    loopsrc = collections.defaultdict(set)             # the loop's phases: every alive period's units
    for g, n in nd.items():
        if loop0 <= g < ALIVE_END:
            for b in range(NB):
                loopsrc[(g - loop0) % LOOP, b] |= n[b]
    for g, src in seq:
        for b in range(NB):
            us = loopsrc[(src - loop0) % LOOP, b] if src >= loop0 else (nd[src][b] if src in nd else set())
            need[g, b] = {(u, po(src)) for u in us if u not in fixed}
    order = [g for g, s in seq]
    pos_of = {g: i for i, g in enumerate(order)}
    uses = collections.defaultdict(list)
    for g in order:
        for b in range(NB):
            for k in need[g, b]:
                uses[k, b].append(pos_of[g])
    import bisect

    def nxt(k, b, i):
        L = uses[k, b]
        j = bisect.bisect_left(L, i)
        return L[j] if j < len(L) else 1 << 30
    writes, moves, late_units = {}, [], 0
    for i, g in enumerate(order):
        touched = collections.defaultdict(set)
        now = {b: need[g, b] for b in range(NB)}
        units = collections.defaultdict(set)
        for b in range(NB):
            for k in now[b]:
                units[k].add(b)
        # due now, then the next frames' units while this vertical blank has rows to spare (into cells nothing
        # needs before them)
        todo = [(k, B, 0) for k, B in sorted(units.items(), key=lambda kv: (kv[0][0] < 0x1000, -len(kv[1]), kv[0]))]
        for j in range(1, ahead + 1):
            if i + j >= len(order):
                break
            fut = collections.defaultdict(set)
            for b in range(NB):
                for k in need[order[i + j], b]:
                    fut[k].add(b)
            todo += [(k, B, j) for k, B in sorted(fut.items(), key=lambda kv: (kv[0][0] < 0x1000, kv[0]))]
        busy = {b: set(now[b]) for b in range(NB)}
        for k, B, j in todo:
            q = k[0] >= 0x1000
            if j:
                rows_now = sum(len(r) for r in touched.values())
                if rows_now >= budget:
                    break
                for jj in range(j):                    # nothing needed before frame i + j may be displaced
                    for b in range(NB):
                        busy[b] |= need.get((order[i + jj], b), set()) if i + jj < len(order) else set()
            p = place.get(k)
            if p is not None and all(occ[b].get(c) == k for b in B for c in cover(p, q)):
                continue

            def freeable(bb, c):
                o = occ[bb].get(c)
                return o is None or o == k or (o[0] != "F" and o not in busy[bb])
            cand = []
            for pp in positions({(x, y) for x in range(8) for y in range(8)}, q):
                if all(freeable(bb, c) for bb in B for c in cover(pp, q)):
                    loads = [(bb, c) for bb in B for c in cover(pp, q) if occ[bb].get(c) != k]
                    score = (len(loads) > 0 and pp != p, -sum(1 for bb, c in loads if c[1] in touched[bb]),
                             len({(bb, c[1]) for bb, c in loads}),
                             -min([nxt(occ[bb][c], bb, i) for bb, c in loads if occ[bb].get(c)] or [1 << 31]))
                    cand.append((score, pp))
            if not cand:
                late_units += 0 if j else 1
                continue
            pp = min(cand)[1]
            if j and min(cand)[0][2] > 0 and not any(c[1] in touched[bb] for bb in B for c in cover(pp, q)) and \
                    sum(len(r) for r in touched.values()) + 1 > budget:
                continue
            if pp != p:
                if p is not None:
                    for bb in range(NB):
                        for c in cover(p, q):
                            if occ[bb].get(c) == k:
                                del occ[bb][c]
                place[k] = pp
                moves.append((g, k))
            for bb in B:
                for c in cover(pp, q):
                    o = occ[bb].get(c)
                    if o == k:
                        continue
                    if o:
                        for c2 in cover(place[o], o[0] >= 0x1000):
                            if occ[bb].get(c2) == o:
                                del occ[bb][c2]
                    occ[bb][c] = k
                    touched[bb].add(c[1])
        writes[g] = {b: sorted(r) for b, r in touched.items() if r}
    return {"writes": writes, "moves": moves, "late": late_units, "order": order, "loop0": loop0}


# ---------------------------------------------------------------- tables chosen per frame (OBSEL's name select)
def table_plan(tl, cut=128, tables=3, tries=40):
    """Sets 5 and 6 with no uploads in a part: the top band (above `cut`) on T3; the bands below on one of `tables`
    tables (T4-T6), chosen per game frame (OBSEL's name select by HDMA), each table holding a fixed set of cells for
    the part, so that every frame's cells below the line are all in the table it picks. Cells drawn on both sides of
    the line at the same index in T3 and every lower table; the streamed and edited cells fixed in T3, the drifting
    ones fixed in every table they reach. Returns, per part (the loop's: per phase), the tables' cells and each
    frame's table, or the part and frame that could not be covered."""
    import random
    global CUTS
    CUTS = [cut]
    parts = parts_of_time(tl)
    nd, drift = needs(tl)
    st = streamed(tl, set(parts))
    loop0 = parts[-1]
    size = lambda us: sum(4 if u >= 0x1000 else 1 for u in us)
    out = {"parts": []}
    for i, g0 in enumerate(parts):
        g1 = parts[i + 1] if i + 1 < len(parts) else None
        frames = {}
        if g1 is not None:
            for g in range(g0, g1):
                if g in nd:
                    frames[g] = nd[g]
        else:
            for g, n in nd.items():
                if loop0 <= g < ALIVE_END:
                    k = (g - loop0) % LOOP
                    f = frames.setdefault(k, (set(), set()))
                    f[0].update(n[0])
                    f[1].update(n[1])
        top = set().union(*(f[0] for f in frames.values())) if frames else set()
        bot_all = set().union(*(f[1] for f in frames.values())) if frames else set()
        cross = top & bot_all
        fixed_top = {u for u in top if (u & 0xFFF) in st or u in drift}
        fixed_bot = {u for u in bot_all if (u & 0xFFF) in st or u in drift}
        top_cells = size(top | fixed_bot)                  # T3: the top band's cells (indices shared below too)
        shared = cross | fixed_bot                          # in every lower table at its T3 index
        cap = 64 - size(shared)                             # a lower table's own room
        need = {g: f[1] - shared for g, f in frames.items()}
        best = None
        rnd = random.Random(1)
        keys = sorted(need, key=lambda g: -size(need[g]))
        for t in range(tries):
            if t:
                rnd.shuffle(keys)
            tabs = [set() for _ in range(tables)]
            pick, ok = {}, True
            for g in keys:
                opts = [(size(tabs[j] | need[g]) - size(tabs[j]), j) for j in range(tables)
                        if size(tabs[j] | need[g]) <= cap]
                if not opts:
                    ok = False
                    bad = g
                    break
                d, j = min(opts)
                tabs[j] |= need[g]
                pick[g] = j
            if ok:
                score = sum(size(x) for x in tabs)
                if best is None or score < best[0]:
                    best = (score, tabs, pick)
        part = {"from": g0, "top cells": top_cells, "shared": size(shared), "room a lower table": cap,
                "most a frame": max([size(n) for n in need.values()] or [0]),
                "distinct below": size(bot_all - shared)}
        if best is None:
            part["failed at"] = bad
        else:
            part["tables"] = [size(x) for x in best[1]]
            part["duplicated"] = sum(size(x) for x in best[1]) - size(set().union(*best[1]))
            part["pick"] = best[2]
            part["cells"] = best[1]
        out["parts"].append(part)
    return out
