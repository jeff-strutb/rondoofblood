#!/usr/bin/env python3
"""poolsim.py -- the dynamic pool's layout simulated against the cart's own tables (ANALYSIS-STAGE0.md 3.10), from a
pctrace with the place table (vbmodel.py's samples plus PlaceUnit, $42:4800, 256 bytes): each table's new units (the
held ring's posts for it, their units read from the place table after them), the units resident after it (the place
table at a vertical blank whose last finished table it is, less the next table's new units), then a layout run again
over that sequence: where each new unit goes, the row runs its uploads make (each run one chained channel pair:
170 + 528 a cell's half), and whether the vertical blank that shows the table has the room (vbmodel's start line, the
lists' savings, 1,020 of set-up, line 262).

    python3 tools/snes/analysis/poolsim.py TRACE LAYOUT [--check]
LAYOUT: cart (first fit, Richter at 24-33: --check compares its places with the cart's), runs (quads aligned from the
top, singles from the bottom, a table's new singles in row runs; Richter's block in rows 6-7).
"""
import collections
import struct
import sys
import os

sys.path.insert(0, os.path.dirname(__file__))
import vbmodel as V

LINE = 1364
REC = 256 + 2048 + 0x440 + 0x480 + 0x100
RUN0, HALF = (290 if "--nomerge" in sys.argv else 280 if "--two" in sys.argv else 218), 528   # a run: its channel pair, its size from the list (costs.txt: three a start 698 + 48; two a start 808); a half 64 bytes
SETUP = 1096 if "--two" in sys.argv else 1020
if "--cart" in sys.argv:                 # the cart's measured costs (ANALYSIS-STAGE0.md 3.16): SprShow's own work
    RUN0, SETUP = 470, 4500              # 4,500 a vertical blank and ~850 a start of two runs beyond the DMAs
if "--tight" in sys.argv:                # the tight form's (3.17): ~231 a start of two runs beyond the DMA, 3,051 a
    RUN0, SETUP = 200, 3050              # vertical blank


def samples(path):
    """(line after the lists' savings, I-RAM, held ring, place table) per vertical blank"""
    d = open(path, "rb").read()
    lines = [l for l, ir, r2 in V.vblanks(path, True)]
    i, k = 0, 0
    while i < len(d):
        t, kk = struct.unpack_from("<II", d, i)
        i += 8
        if kk == 0:
            i += 258
            continue
        ir, r2, pu = d[i:i + 256], d[i + 256:i + 2304], d[i + 2304 + 0x440 + 0x480:i + REC]
        i += REC
        yield lines[k], ir, r2, [pu[2 * j] | pu[2 * j + 1] << 8 for j in range(128)]
        k += 1


def cellsrc():
    bw = open(os.path.join(os.path.dirname(__file__), "../../../build/snes/analysis/kill/k3000.bwram"), "rb").read()
    cs = bw[0x1000:0x1600]
    m = {}
    for c in range(0x200):
        a = cs[3 * c] | cs[3 * c + 1] << 8 | cs[3 * c + 2] << 16
        m.setdefault(a, (c, 0))
        m.setdefault(a + 128, (c, 1))
    return m


def tables(path):
    """per table (unwrapped, in order): new pool units {unit: places}, other halves (Richter's, edits: (table, place,
    half)); the place table seen with each table the last finished; per vertical blank (line, shown table unwrapped,
    forced, build ring halves posted)"""
    src2 = cellsrc()
    posts = collections.defaultdict(list)
    snap = {}
    vbs = []
    tail = t1p = None
    last7 = cur = None
    seqw = {}
    for line, ir, r2, pu in samples(path):
        seq, shown, forced = ir[0xD0], ir[0xD1], ir[0x20] & 0x80
        t2, t1 = ir[0xDA] | ir[0xDB] << 8, ir[0xD2] | ir[0xD3] << 8
        if tail is None:
            tail, t1p, last7, cur = t2, t1, seq, 0
        if seq != last7:
            cur += (seq - last7) & 0xFF
            last7 = seq
        seqw[seq] = cur
        while tail != t2:
            e = r2[8 * (tail & 0xFF):][:8]
            w = e[4] | e[5] << 8
            s7 = e[7] & 0x7F if e[7] & 0x80 else None
            sw = None if s7 is None else cur - ((cur - s7) & 0x7F) + (0 if ((cur - s7) & 0x7F) < 0x40 else 0x80)
            tile = (w & 0xFFF) >> 4
            src = e[0] | e[1] << 8 | e[2] << 16
            tab_, place_ = w >> 12, (tile // 32) * 8 + (tile % 16) // 2
            cs_ = src2.get(src)
            if cs_ is None and tab_ in (2, 4):      # a source not in the dump's CellSrc: the place table's unit
                u_ = pu[place_ + (64 if tab_ == 4 else 0)]
                if u_ not in (0xFFFF, 0xFFFE):
                    c_ = u_ & 0x1FF
                    if u_ & 0x8000:                 # a quad's cell: c + its position in the 2 x 2
                        c_ += (place_ & 1) + 2 * ((place_ >> 3) & 1)
                    cs_ = (c_, (tile // 16) & 1)
            posts[sw].append((tab_, place_, (tile // 16) & 1, cs_))
            tail = (tail + 1) & 0xFFFF
        snap.setdefault(cur, pu)
        vbs.append((line, seqw.get(shown, cur - ((seq - shown) & 0xFF)), forced, (t1 - t1p) & 0xFFFF))
        t1p = t1
    new, other = {}, {}
    nfallback = [0]
    for sw, es in posts.items():
        cells = {}
        oth = []
        for tab, place, half, cs in es:
            if tab in (2, 4) and not 24 <= place <= 33 and cs:
                cells.setdefault((tab, place), cs[0])
            else:
                oth.append((tab, place, half))
        pa = snap.get(sw)
        u2 = {}
        rest = {}
        for (tab, place), c in cells.items():   # the place table's unit there, where its cell is the one uploaded
            u = pa[place + (64 if tab == 4 else 0)] if pa else 0xFFFF
            if u not in (0xFFFF, 0xFFFE):
                base = u & 0x1FF
                off = ((place & 1) + 2 * ((place >> 3) & 1)) if u & 0x8000 else 0
                if base + off == c:
                    u2.setdefault(u, set()).add(place)
                    continue
            rest[tab, place] = c
        seen = set()
        units = {}
        for (tab, place), c in sorted(rest.items()):
            if (tab, place) in seen:
                continue
            q = [(tab, place + d) for d in (1, 8, 9)]
            if place % 2 == 0 and (place // 8) % 2 == 0 and all(rest.get(x) == c + k + 1 for k, x in enumerate(q)):
                key, ps = c | 0x8000, [place, place + 1, place + 8, place + 9]
            else:
                key, ps = c, [place]
            seen |= {(tab, p_) for p_ in ps}
            units.setdefault((key, tuple(ps)), set()).add(tab)
        for (key, ps), tabs in units.items():
            band = (0x1000 if 2 in tabs else 0) | (0x2000 if 4 in tabs else 0)
            u2.setdefault(key | band, set()).update(ps)
        order = {}
        for k_, (tab, place, half, cs) in enumerate(es):
            for u, ps in u2.items():
                if place in ps and u not in order and u & (0x1000 if tab == 2 else 0x2000 if tab == 4 else 0):
                    order[u] = k_
        u2 = {u: tuple(sorted(ps)) for u, ps in sorted(u2.items(), key=lambda kv: order.get(kv[0], 1 << 30))}
        nfallback[0] += len(units)
        new[sw], other[sw] = u2, oth
    tables.fallback = nfallback[0]
    return new, other, snap, vbs


QUADS = [(16 * yy + 2 * xx) for yy in range(4) for xx in range(4)]      # QuadCand's order: top-left places


class Pool:
    """the places of T2 (0-63) and T4 (64-127) as a layout fills them"""

    def __init__(self, layout, reserved):
        self.layout = layout
        quad = {q + d for q in QUADS for d in (0, 1, 8, 9) if all(q + e not in reserved for e in (0, 1, 8, 9))}
        # singles: first the places no free quad can use, then from the bottom row up, right to left
        self.singles = [p for p in range(63, -1, -1) if p not in reserved and p not in quad] + \
            [p for p in range(63, -1, -1) if p in quad]
        self.use = [None] * 128
        for p in reserved:
            self.use[p] = self.use[p + 64] = "R"
        self.where = {}

    def free_in(self, u, ps):
        bands = [b for b, bit in ((0, 0x1000), (64, 0x2000)) if u & bit]
        return all(self.use[p + b] is None for p in ps for b in bands)

    def take(self, u, ps):
        for b, bit in ((0, 0x1000), (64, 0x2000)):
            if u & bit:
                for p in ps:
                    self.use[p + b] = u
        self.where[u] = ps

    def drop(self, u):
        for p in self.where.pop(u):
            for b, bit in ((0, 0x1000), (64, 0x2000)):
                if u & bit and self.use[p + b] == u:
                    self.use[p + b] = None

    def place(self, u, near=None):
        if u in self.where:                     # new again: the cart freed it (its free after an unsampled table)
            self.drop(u)
        if u & 0x8000:
            cands = [(q, q + 1, q + 8, q + 9) for q in QUADS]          # top-down (the cart's order too)
        elif self.layout == "cart":
            cands = [(p,) for p in range(64)]
        else:
            cands = [(p,) for p in self.singles]
            if near is not None:                                       # a table's new singles in a row run
                nxt = [(near + 1,), (near - 1,)] if SPLIT else [(near - 1,), (near + 1,)]
                cands = [c for c in nxt if 0 <= c[0] < 64 and c[0] // 8 == near // 8] + cands
        for ps in cands:
            if self.free_in(u, ps):
                self.take(u, ps)
                return ps
        return None


def drawn_by(new, snap, s):
    """the units drawn by table s (resident after it): the place table seen while s was the last finished, less the
    next table's new units (allocated before it was seen); a table with no sample: None"""
    if s in snap:
        return set(x for x in snap[s] if x not in (0xFFFF, 0xFFFE)) - set(new.get(s + 1, {}))
    return None                         # no sample: nothing freed after it (frees then wait a table: never fewer)


def replay(new, snap, layout, reserved):
    pool = Pool(layout, reserved)
    ks = sorted(k for k in new if k is not None)
    placed, fails, mism, chk = {}, [], 0, 0
    resident = set()
    for s in range(ks[0], ks[-1] + 1):
        near = None
        for u, ps in new.get(s, {}).items():
            got = pool.place(u, near if not u & 0x8000 else None)
            if got is None:
                fails.append((s, u))
                continue
            if not u & 0x8000:
                near = got[0]
            placed[s, u] = got
            if layout == "cart":
                chk += 1
                mism += tuple(got) != tuple(ps)
        after = drawn_by(new, snap, s)
        if after is not None:
            for u in [u for u in pool.where if u not in after]:
                pool.drop(u)
    return placed, fails, mism, chk


def check(new, snap):
    """the cart's allocator per table from the cart's own occupancy (the place table seen with the table before as the
    last finished, less this table's units already in it): its new units' places against the cart's"""
    ks = sorted(k for k in new if k is not None)
    same = differ = 0
    first = []
    for s in ks:
        if s - 1 not in snap or not new[s]:
            continue
        pool = Pool("cart", [])
        mine = set(new[s])
        for p, u in enumerate(snap[s - 1]):
            if u == 0xFFFE:
                pool.use[p] = "R"
            elif u != 0xFFFF and u not in mine:
                pool.use[p] = u
        for u, ps in new[s].items():
            got = pool.place(u)
            if got is not None and tuple(got) == tuple(ps):
                same += 1
            else:
                differ += 1
                if len(first) < 3:
                    first.append((s, "%04X" % u, ps, got))
                if got is None:
                    continue
            pool.use_fix = None
            # keep the cart's place for the rest of the table
            if got is not None and tuple(got) != tuple(ps):
                pool.drop(u)
                pool.take(u, ps)
    return same, differ, first


NOMERGE = "--nomerge" in sys.argv
AHEAD = sys.argv[sys.argv.index("--ahead") + 1] if "--ahead" in sys.argv else None   # the animation trace
STAGE = sys.argv[sys.argv.index("--stage") + 1] if "--stage" in sys.argv else None   # Death staged in both bands
WINDOW = int(sys.argv[sys.argv.index("--window") + 1]) if "--window" in sys.argv else 3
LAZY = "--lazy" in sys.argv
MOVECUT = "--movecut" in sys.argv       # option 1: a band line per table
FREECUT = "--freecut" in sys.argv
R1COST = int(sys.argv[sys.argv.index("--r1cost") + 1]) if "--r1cost" in sys.argv else 1058
EDF = "--edf" in sys.argv
BLANK = (sys.argv[sys.argv.index("--blank") + 1], sys.argv[sys.argv.index("--blank") + 2]) if "--blank" in sys.argv \
    else None                           # (BW-RAM dump, ROM): skip a tile blank in the cell and in its place
DEBUG1 = "--dbg1" in sys.argv
GALLOP = int(sys.argv[sys.argv.index("--gallop") + 1]) if "--gallop" in sys.argv else 0
PLACE_CAP = int(sys.argv[sys.argv.index("--cap") + 1]) if "--cap" in sys.argv else 64       # ... anywhere in 40-200 (the gallop's plan not holding it)             # units kept until their places are wanted (not freed at count 0)
PRELOAD = "--preload" in sys.argv       # Death's next frame loaded ahead (option 1)
PRE_KINDS = {int(k, 16) for k in sys.argv[sys.argv.index("--kinds") + 1].split(",")} if "--kinds" in sys.argv \
    else {0x27}
SPREAD = int(sys.argv[sys.argv.index("--spread") + 1]) if "--spread" in sys.argv else 1
EARLY = 278 if "--early" in sys.argv else 0    # the sprite lists before the background's work: the map moves' clocks
                                               # (seed 1's 90th percentile with the map clean) taken off the start
SPLIT = "--split" in sys.argv          # build-time layout: each 16-cell group's top halves, then its bottom halves


def runs_split(cells):
    """cells: {place: cell}. A run: consecutive places in a place row holding consecutive cells of one 16-cell group
    (their halves consecutive in ROM); two runs each (top and bottom tile rows)"""
    out = []
    rows = collections.defaultdict(list)
    for p, c in cells.items():
        rows[p // 8].append((p % 8, c))
    for row in rows.values():
        row.sort()
        k = 1
        for (a, ca), (b, cb) in zip(row, row[1:]):
            if b == a + 1 and cb == ca + 1 and cb >> 4 == ca >> 4:
                k += 1
            else:
                out += [k, k]
                k = 1
        out += [k, k]
    return out


def runs(places):
    """the row runs of a band table's new places: each place row's consecutive columns, two runs each (the top
    halves' and the bottom halves' tile rows), as (cells) per run"""
    if NOMERGE:
        return [1] * (2 * len(places))
    out = []
    rows = collections.defaultdict(list)
    for p in places:
        rows[p // 8].append(p % 8)
    for cols in rows.values():
        cols.sort()
        k = 1
        for a, b in zip(cols, cols[1:]):
            if b == a + 1:
                k += 1
            else:
                out += [k, k]
                k = 1
        out += [k, k]
    return out


def cost(rs):
    return sum(RUN0 + HALF * k for k in rs)


RICHTER_AT = {8 * y + x: c for c, (x, y) in {388: (0, 3), 389: (1, 3), 390: (0, 4), 391: (1, 4), 386: (2, 3),
                                              387: (3, 3), 416: (4, 3), 418: (5, 3), 422: (6, 3), 423: (7, 3)}.items()}
RICHTER_NEW = {24 + k: 48 + (k % 5) + 8 * (k // 5) for k in range(10)}


def account(path, layout):
    new, other, snap, vbs = tables(path)
    reserved = list(range(24, 34)) if layout == "cart" else sorted(RICHTER_NEW.values())
    placed, fails, mism, chk = replay(new, snap, layout, reserved)
    per = collections.defaultdict(lambda: collections.defaultdict(set))   # table -> band table -> places
    for (s, u), ps in placed.items():
        for t, bit in ((2, 0x1000), (4, 0x2000)):
            if u & bit:
                per[s][t].update(ps)
    for s, es in other.items():
        for tab, place, half in es:
            if tab in (2, 4) and 24 <= place <= 33 and layout != "cart":
                place = RICHTER_NEW[place]
            per[s][tab].add(place)
    tcost = {s: sum(cost(runs(ps)) for ps in d.values()) for s, d in per.items() if s is not None}
    thalves = {s: sum(2 * len(ps) for ps in d.values()) for s, d in per.items() if s is not None}
    late = over = 0
    worst = []
    done = -1
    for line, shown, forced, b1 in vbs:
        due = [s for s in tcost if done < s <= shown]
        need = sum(tcost[s] for s in due) + b1 * (RUN0 + HALF)
        if due:
            done = max(due)
        if forced:
            continue
        room = (262 - line) * LINE - SETUP
        if need > room:
            over += 1
            h = sum(thalves[s] for s in due) + b1
            lh = int((need - room) / (RUN0 + HALF)) + 1
            late += lh
            worst.append((round(need - room), round(line, 1), h))
        else:
            worst.append((round(need - room), round(line, 1), sum(thalves[s] for s in due) + b1))
    worst.sort(reverse=True)
    return len(placed), fails, over, late, worst[:4]


def account2(objt, path, layout):
    """the layout run over the tables' units from the game's state (cunits.py: the failed pieces' demand included)"""
    import cunits as C
    new_, other, snap, vbs = tables(path)
    per_u = C.per_table(objt, path)
    reserved = list(range(24, 34)) if layout == "cart" else sorted(RICHTER_NEW.values())
    pool = Pool(layout, reserved)
    fails, per = [], collections.defaultdict(lambda: collections.defaultdict(set))
    for s in sorted(per_u):
        us = per_u[s]
        near = None
        for u in us:
            if u in pool.where:
                continue
            got = pool.place(u, near if not u & 0x8000 else None)
            if got is None:
                fails.append((s, u))
                continue
            if not u & 0x8000:
                near = got[0]
            for t, bit in ((2, 0x1000), (4, 0x2000)):
                if u & bit:
                    per[s][t].update(got)
        keep = set(us)
        for u in [u for u in pool.where if u not in keep]:
            pool.drop(u)
    for s, es in other.items():
        for tab, place, half in es:
            if tab in (2, 4) and 24 <= place <= 33 and layout != "cart":
                place = RICHTER_NEW[place]
            per[s][tab].add(place)
    tcost = {s: sum(cost(runs(ps)) for ps in d.values()) for s, d in per.items() if s is not None}
    thalves = {s: sum(2 * len(ps) for ps in d.values()) for s, d in per.items() if s is not None}
    late = over = 0
    worst = []
    done = -1
    for line, shown, forced, b1 in vbs:
        due = [s for s in tcost if done < s <= shown]
        need = sum(tcost[s] for s in due) + b1 * (RUN0 + HALF)
        if due:
            done = max(due)
        if forced:
            continue
        room = (262 - line) * LINE - SETUP + EARLY
        h = sum(thalves[s] for s in due) + b1
        if need > room:
            over += 1
            late += int((need - room) / (RUN0 + HALF)) + 1
        worst.append((round(need - room), round(line, 1), h))
    worst.sort(reverse=True)
    return len(per_u), fails, over, late, worst[:4]


def account3(objt, path):
    account3.dbg = []
    """the design: no unit kept for the table before (its places free once the new table is shown, the uploads held
    until then), Richter's cells dynamic units too (no fixed block), quads aligned from the top, singles from the
    bottom in row runs; the tables' units from the game's state"""
    import cunits as C
    C.DYN = {0, 1, 3, 4, 8}
    new_, other, snap, vbs = tables(path)
    per_u = C.per_table(objt, path)
    if MOVECUT:                                  # option 1: each table's band line where it uploads least
        per_p = C.per_table_pieces(objt, path)
        account3.cuts = []
        account3.cutof = {}
    pre_u = C.per_table(objt, path, kinds=PRE_KINDS) if PRELOAD else {}
    ahead_u = C.per_table_ahead(objt, AHEAD, path, WINDOW) if AHEAD else {}
    stage_u = C.per_table_ahead(objt, STAGE, path, WINDOW, kinds_only={0x27}, both=True) if STAGE else {}
    roomof = {}                                  # each table's vertical blank: its room (for staging in slack)
    for line_, shown_, forced_, b1_ in vbs:
        if not forced_:
            roomof.setdefault(shown_, (262 - line_) * LINE - SETUP)
    # the spread preload: Death's units new at a frame change (in the next table, not the one before) shared over
    # the SPREAD tables before it while his frame holds (each table a share, kept resident until the change)
    spread = collections.defaultdict(list)
    if PRELOAD:
        ks = sorted(pre_u)
        for c in ks:
            prev = set(pre_u.get(c - 1, ()))
            newc = [u for u in pre_u[c] if u not in prev]
            if not newc or not prev:
                continue
            hold = [c - k for k in range(1, SPREAD + 1) if set(pre_u.get(c - k, ())) == prev]
            n = len(hold)
            for j, u in enumerate(newc):
                t = hold[j * n // len(newc)] if n else c
                if t != c:
                    for t2 in range(t, c):       # placed at t, kept for the tables up to the change
                        spread[t2].append(u)
    pool = Pool("runs", [])
    lastdrawn = {}
    fails, per = [], collections.defaultdict(lambda: collections.defaultdict(set))
    cellat = collections.defaultdict(lambda: collections.defaultdict(dict))
    tsl = collections.defaultdict(lambda: collections.defaultdict(set))
    content, blank_saved = {}, [0]
    if BLANK:
        import blank as B
        B.load(BLANK[1], BLANK[0])
    peak = [0, 0]
    for s in sorted(per_u):
        us = per_u[s]
        if MOVECUT and s in per_p:
            ps = per_p[s]
            lo, hi = C.cut_range(ps) if not FREECUT else (40, 200)
            cands = {120} if lo > hi else ({lo, hi, 120} & set(range(lo, hi + 1))) | {
                c for y, sz, u, st in ps if u is not None for c in (y - 2, y + sz + 2) if lo <= c <= hi}
            def newhalves(cut):
                n = 0
                for u in C.band_units(ps, cut):
                    if u not in pool.where:
                        n += (8 if u & 0x8000 else 2) * (2 if u & 0x3000 == 0x3000 else 1)
                return n
            def places(cut):                     # the places this table's units take in each band
                t2 = t4 = 0
                for u in C.band_units(ps, cut):
                    n_ = 4 if u & 0x8000 else 1
                    t2 += n_ if u & 0x1000 else 0
                    t4 += n_ if u & 0x2000 else 0
                return max(t2, t4)
            ok = [c for c in cands if places(c) <= PLACE_CAP] or sorted(cands, key=places)[:1]
            best = min(sorted(ok), key=lambda c: (newhalves(c), abs(c - 120)))
            us = C.band_units(ps, best)
            account3.cuts.append(best)
            account3.cutof[s] = best
        # the preload: Death's units of the next table, placed now (uploaded with this table) and kept for it
        pre = spread.get(s, []) if PRELOAD else []
        if AHEAD:                                # the lookahead: what the listed objects will want, best effort
            pre = [u for u in ahead_u.get(s, {}) if u not in us]
        keep = set(us) | set(pre)
        if LAZY:                                 # kept until their places are wanted (least recently drawn first)
            for u in us:
                lastdrawn[u] = s
        else:
            for u in [u for u in pool.where if u not in keep]:
                pool.drop(u)
        near = None
        fresh = set()
        if STAGE:                                # staged units (both bands) cover a piece in either band
            cover = {}
            for v in pool.where:
                if v & 0x3000 == 0x3000:
                    cover[v & 0x81FF] = v
            us = [cover.get(u & 0x81FF, u) if u not in pool.where else u for u in us]
            keep = set(us) | set(pre)
            # this table's own uploads' cost, and the slack its vertical blank leaves for staging Death's next frames
            own = sum((8 if u & 0x8000 else 2) * (2 if u & 0x3000 == 0x3000 else 1) for u in us if u not in pool.where)
            slack = roomof.get(s, 0) - (RUN0 + HALF) * own - 2000
            cand = [u for u in stage_u.get(s, {}) if u not in pool.where and u not in us]
            take, spend = [], 0
            for u in cand:
                c_ = (RUN0 + HALF) * (8 if u & 0x8000 else 2) * 2
                if spend + c_ > slack:
                    break
                take.append(u)
                spend += c_
            pre = pre + take
            keep |= set(take) | {u for u in stage_u.get(s, {}) if u in pool.where}
            for u in [u for u in pool.where if u not in keep]:
                pool.drop(u)
        for u in list(us) + pre:
            if u in pool.where:
                continue
            fresh.add(u)
            got = pool.place(u, near if not u & 0x8000 else None)
            while got is None and LAZY:          # evict the least recently drawn unit this table does not draw
                old_ = [x for x in pool.where if x not in keep]
                if not old_:
                    break
                pool.drop(min(old_, key=lambda x: lastdrawn.get(x, -1)))
                got = pool.place(u, near if not u & 0x8000 else None)
            if got is None:
                if u in us:
                    fails.append((s, u))      # a drawn piece with no place (a preload with none just waits)
                continue
            if not u & 0x8000:
                near = got[0]
            for t, bit in ((2, 0x1000), (4, 0x2000)):
                if u & bit:
                    per[s][t].update(got)
                    for k_, p_ in enumerate(got):
                        cellat[s][t][p_] = (u & 0x1FF) + k_
                        if BLANK:                # the tiles this cell needs sent: not both blank (it and the place's)
                            c_ = (u & 0x1FF) + k_
                            nb = B.tiles(c_)
                            ob = B.tiles(content[t, p_]) if (t, p_) in content else (False,) * 4
                            for ti in range(4):
                                if not (nb[ti] and ob[ti]):
                                    tsl[s][t].add((2 * (p_ // 8) + ti // 2, 2 * (p_ % 8) + ti % 2))
                                else:
                                    blank_saved[0] += 1
                            content[t, p_] = c_
        # units the cart re-uploaded this table (posted but resident: Richter's and edited cells given new graphics,
        # DynReup), into their places here (a cart with Richter dynamic posts them as pool uploads)
        for u in new_.get(s, {}):
            if u in pool.where and u not in fresh:
                for t, bit in ((2, 0x1000), (4, 0x2000)):
                    if u & bit:
                        per[s][t].update(pool.where[u])
                        if BLANK:
                            for p_ in pool.where[u]:
                                for ti in range(4):
                                    tsl[s][t].add((2 * (p_ // 8) + ti // 2, 2 * (p_ % 8) + ti % 2))
                        for k_, p_ in enumerate(pool.where[u]):
                            cellat[s][t][p_] = (u & 0x1FF) + k_
        # Richter's cells given new graphics by the game's cell ops this table (the cart's posts into his old homes):
        # into the places of his units holding them, in those units' bands
        for tab, place, half in other.get(s, ()):
            if tab in (2, 4) and 24 <= place <= 33 and half == 0:
                cell = RICHTER_AT[place]
                bit = 0x1000 if tab == 2 else 0x2000
                for u, ps in pool.where.items():
                    if not u & bit:
                        continue
                    b = u & 0x1FF
                    if u & 0x8000 and b <= cell <= b + 3:
                        p_ = ps[cell - b]
                    elif not u & 0x8000 and b == cell:
                        p_ = ps[0]
                    else:
                        continue
                    per[s][tab].add(p_)
                    cellat[s][tab][p_] = cell
        peak[0] = max(peak[0], sum(1 for x in pool.use[:64] if x is not None))
        peak[1] = max(peak[1], sum(1 for x in pool.use[64:] if x is not None))
    for s, es in other.items():                  # the edits (T3, T5-T7); Richter's homes are gone
        for tab, place, half in es:
            if not (tab in (2, 4) and 24 <= place <= 33):
                per[s][tab].add(place)
    if BLANK:                                    # tile runs: each tile row's consecutive tiles to send one run
        tcost_b = {}
        for s_, d in tsl.items():
            c_ = 0
            for t, sl in d.items():
                rows = collections.defaultdict(list)
                for r_, col in sl:
                    rows[r_].append(col)
                for cols in rows.values():
                    cols.sort()
                    k = 1
                    for a_, b_ in zip(cols, cols[1:]):
                        if b_ == a_ + 1:
                            k += 1
                        else:
                            c_ += RUN0 + 264 * k
                            k = 1
                    c_ += RUN0 + 264 * k
            tcost_b[s_] = c_
    if SPLIT:                                    # a dynamic place's cell known; the edits' places each a run
        tcost = {}
        for s_, d in per.items():
            if s_ is None:
                continue
            c_ = 0
            for t, ps in d.items():
                known = {p_: cellat[s_][t][p_] for p_ in ps if p_ in cellat[s_][t]}
                c_ += cost(runs_split(known)) + cost([1, 1] * (len(ps) - len(known)))
            tcost[s_] = c_
    else:
        tcost = {s: sum(cost(runs(ps)) for ps in d.values()) for s, d in per.items() if s is not None}
    if BLANK:                                    # the dynamic places' cost from their tiles; the edits as before
        for s_ in tcost:
            ed = sum(cost(runs(ps)) for t, ps in per[s_].items() if t not in (2, 4))
            tcost[s_] = tcost_b.get(s_, 0) + ed
    thalves = {s: sum(2 * len(ps) for ps in d.values()) for s, d in per.items() if s is not None}
    account3.thalves = thalves
    account3.blank_saved = blank_saved[0]
    late = over = 0
    worst = []
    done = -1
    r1late = 0
    if GALLOP:                                   # the gallop's loads on GALLOP lower tables (gallop2.py)
        import gallop2
        sched = gallop2.schedule(GALLOP)
        gof = C.per_table.gof
        q1 = []                                  # [halves left, due game frame]
        lastg = None
    for line, shown, forced, b1 in vbs:
        due = [s for s in tcost if done < s <= shown]
        if GALLOP:
            for s_ in due:
                g_ = gof.get(s_)
                if g_ is None:
                    continue
                gs = range(lastg + 1, g_ + 1) if lastg is not None and 0 <= g_ - lastg < 64 else [g_]
                for gg in gs:
                    for sz, ahead in gallop2.at(sched, gg):
                        q1.append([2 * sz, gg + ahead])
                lastg = g_
            b1 = 0
        need = sum(tcost[s] for s in due) + b1 * (RUN0 + HALF)
        if due:
            done = max(due)
        if forced:
            if GALLOP:
                q1 = []
            continue
        room = (262 - line) * LINE - SETUP + EARLY
        h = sum(thalves[s] for s in due) + b1
        if need > room:
            over += 1
            late += int((need - room) / (RUN0 + HALF)) + 1
        worst.append((round(need - room), round(line, 1), h, tuple(due)))
        if GALLOP:                               # the build's ring with the time the list leaves
            left = max(0, room - need)
            if EDF:
                q1.sort(key=lambda x: x[1])
            while q1 and left >= R1COST:
                n_ = min(q1[0][0], left // R1COST)
                q1[0][0] -= n_
                left -= R1COST * n_
                if q1[0][0] == 0:
                    q1.pop(0)
            gnow = gof.get(done)
            if gnow is not None:
                lh = sum(h_ for h_, d_ in q1 if d_ <= gnow)
                r1late += lh
                if lh and DEBUG1 and len(account3.dbg) < 4:
                    account3.dbg.append((round(line, 1), round(room - need), round(left), lh, gnow, [tuple(x) for x in q1[:6]]))
    worst.sort(reverse=True)
    account3.r1late = r1late
    account3.tcost = tcost
    return len(per_u), fails, over, late, worst[:4], peak


def main():
    path, layout = sys.argv[1], sys.argv[2]
    new, other, snap, vbs = tables(path)
    if "--check" in sys.argv:
        same, differ, first = check(new, snap)
        print("%s: the cart's allocator per table: %d units placed as the cart did, %d not %s" % (path, same, differ,
                                                                                              first))
        return
    if layout == "design":
        n, fails, over, late, worst, peak = account3(sys.argv[sys.argv.index("--objects") + 1], path)
        print("%s design: tables %d, no place %d; places in use at most T2 %d, T4 %d (of 64); vertical blanks over %d,"
              " late halves ~%d; the tightest (clocks over the room, start line, halves): %s; the build's ring's late "
              "halves %s" % (path, n, len(fails), peak[0], peak[1], over, late, worst, account3.r1late))
        return
    if "--objects" in sys.argv:
        n, fails, over, late, worst = account2(sys.argv[sys.argv.index("--objects") + 1], path, layout)
    else:
        n, fails, over, late, worst = account(path, layout)
    print("%s %s: tables %d, no place %d; vertical blanks over %d, late halves ~%d; the tightest (clocks over "
          "the room, start line, halves): %s" % (path, layout, n, len(fails), over, late, worst))


if __name__ == "__main__":
    main()
