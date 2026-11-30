# PLAN 4c step 1: the lower band's three tables (T4-T6) chosen per game frame, cells loaded one by one ahead of use.
# Each frame picks the table holding most of its cells; its missing cells go into that table's places whose cells
# are needed furthest ahead (Belady); each load is due by its frame and may go up from the vertical blank after
# the place's last display; loads are spread latest-first under a room of ROOM cells a vertical blank.
import sys, collections, bisect, pickle
sys.path.insert(0, 'tools/snes/port')
import sprlayout as S
tl = pickle.load(open('build/snes/port/stage00-sprtime.pkl', 'rb'))
size = lambda u: 4 if u >= 0x1000 else 1
ROOM = 7
LOOP_SRC_END = 5400
FREE_T = 2                      # a part's first frames' table, filled during the W_FREE frames before it
W_FREE = 0                      # off: measured, it made the loop load 558 cells a period (PLAN 4c)
NT = 3                          # the lower band's tables (T4-T6; 4 with T7)
RESERVE = 0                     # places kept free in every table for the dynamic sprites' shared pool (PLAN 4c)
RES_G = 0                       # from this game frame on (a part starting there or later)
W_AHEAD = 30                    # a part's first table kept off the picture this many frames before the part starts
FIRST_F = 8                     # the part's first frames whose cells pick that table             # the loop's periods taken from before the first run's death sequence (from g ~5,426)

def plan(cut=128, end=None, loops=3):
    S.CUTS = [cut]
    nd, drift = S.needs(tl)
    parts = S.parts_of_time(tl)
    st = S.streamed(tl, set(parts))
    loop0 = parts[-1]
    po = lambda g: max(i for i, p in enumerate(parts) if g >= p)
    seq = list(range(loop0))
    src = {g: g for g in seq}
    for it in range(loops):
        for k in range(S.LOOP):
            g = loop0 + it * S.LOOP + k
            seq.append(g)
            src[g] = loop0 + k + S.LOOP * 4          # a steady period's frame (all periods alike in cells)
    fixed = {u for n in nd.values() for u in n[1] if (u & 0xFFF) in st or u in drift}
    top = set().union(*(n[0] for n in nd.values()))
    shared = (top & set().union(*(n[1] for n in nd.values()))) | fixed
    cap_cells = 64 - sum(size(u) for u in shared)
    # each frame's units: a frame no run sampled takes its neighbours'; the loop's phases every period's
    sampled = sorted(nd)
    import bisect as _b
    loopu = collections.defaultdict(set)
    for g, n in nd.items():
        if loop0 <= g < LOOP_SRC_END:
            loopu[(g - loop0) % S.LOOP] |= n[1]

    def units(g):
        if g >= loop0:
            return loopu[(g - loop0) % S.LOOP]
        if g in nd:
            return nd[g][1]
        i = _b.bisect_left(sampled, g)
        out = set()
        for j in (i - 1, i):
            if 0 <= j < len(sampled) and po(sampled[j]) == po(g):
                out |= nd[sampled[j]][1]
        return out
    need = {g: frozenset((u, po(src[g])) for u in units(src[g]) if u not in shared) for g in seq}
    pos = {g: i for i, g in enumerate(seq)}
    uses = collections.defaultdict(list)
    for g in seq:
        for k in need[g]:
            uses[k].append(pos[g])

    def nxt(k, i):
        L = uses[k]; j = bisect.bisect_right(L, i)
        return L[j] if j < len(L) else 1 << 30
    free0 = {(x, y) for x in range(8) for y in range(8)}
    resv = {(x, 7 - y) for y in range(8) for x in range(8) if 8 * y + x < RESERVE}  # the pool: the last rows
    shared_at = {}
    for u in sorted(shared, key=lambda u: -u):               # the shared units' fixed places
        q = u >= 0x1000
        pl = S.positions(free0 - resv, q)[0]
        shared_at[u] = pl
        free0 -= set(S.cover(pl, q))
    cells = [dict() for _ in range(NT)]                        # table -> cell place -> (unit, last display)
    where = [dict() for _ in range(NT)]                        # table -> unit -> place
    loads, pick = [], {}
    import random
    part_first = {}
    for i, g in enumerate(seq):
        pp = po(src[g]) if g < loop0 else len(parts)
        part_first.setdefault(pp, i)
    seeds = {}
    for pp, i0 in part_first.items():
        idx = [i for i in range(len(seq)) if (po(src[seq[i]]) if seq[i] < loop0 else len(parts)) == pp]
        sets = collections.Counter(need[seq[i]] for i in idx)
        order = sorted(sets, key=lambda x: -sets[x])
        tabs = [set() for _ in range(NT)]
        for st_ in order:
            opts = [(sum(size(k[0]) for k in st_ - tabs[t]), t) for t in range(NT)
                    if sum(size(k[0]) for k in tabs[t] | st_) <= cap_cells - (RESERVE if seq[i0] >= RES_G else 0)]
            if opts:
                tabs[min(opts)[1]] |= st_
        if i0 > 0 and W_FREE:
            # after the first part: one table only, the next part's first frames as far as they fit, loaded during
            # the W frames before it into the table those frames leave free (FREE_T); the others fill as needed
            first = set()
            for i in idx:
                if sum(size(k[0]) for k in first | need[seq[i]]) > cap_cells:
                    break
                first |= need[seq[i]]
            tabs = [set(), set(), set()]
            tabs[FREE_T] = first
        seeds[i0] = tabs
    # each part's first table (the seed table with most of its first frames' units): off the picture the W_AHEAD
    # frames before the part, so its seeds can go up then
    ahead = {}
    for i0, tabs in seeds.items():
        if i0 == 0:
            continue
        first = set().union(*(need[seq[i]] for i in range(i0, min(len(seq), i0 + FIRST_F))))
        r = max(range(NT), key=lambda t: (sum(size(k[0]) for k in tabs[t] & first), -t))
        for i in range(max(0, i0 - W_AHEAD), i0):
            ahead[i] = r
    pending = [dict() for _ in range(NT)]                     # table -> seeded unit -> its load (due at first use)
    for i, g in enumerate(seq):
        if i in seeds:                                  # a part's start: its tables seeded (its own load)
            for t in range(NT):
                lastd = {c: v[1] for c, v in cells[t].items()}
                cells[t].clear(); where[t].clear(); pending[t].clear()
                fr = sorted({(x, y) for x in range(8) for y in range(8)} & (free0 - resv if g >= RES_G else free0),
                            key=lambda c: (c[1], c[0]))
                for k in sorted(seeds[i][t], key=lambda k: -size(k[0])):
                    q = k[0] >= 0x1000
                    pl = next((pl for pl in S.positions(set(fr), q)), None)
                    if pl is None:
                        continue
                    aft = max([lastd.get(c, -1) for c in S.cover(pl, q)])
                    for c in S.cover(pl, q):
                        fr.remove(c); cells[t][c] = (k, i - 1)
                    where[t][k] = pl
                    pending[t][k] = {"unit": k, "table": t, "after": aft, "seed": True, "place": pl}
        N = need[seq[i]] if False else need[g]
        nxt_seed = min([i0 for i0 in seeds if i0 > i] or [1 << 30])
        avoid = FREE_T if W_FREE and 0 < nxt_seed - i <= W_FREE else ahead.get(i)  # the next part's table kept off
        t = max([t for t in range(NT) if t != avoid], key=lambda t: (sum(size(k[0]) for k in N if k in where[t]), -t))
        C, W = cells[t], where[t]
        for k in sorted(N - set(W), key=lambda k: -size(k[0])):
            q = k[0] >= 0x1000
            best = None
            for pl in S.positions(free0 - resv if g >= RES_G else free0, q):
                cs = S.cover(pl, q)
                occ = {C[c][0] for c in cs if c in C}
                if occ & N:
                    continue
                lastd = max([C[c][1] for c in cs if c in C] or [-100])
                nu = min([nxt(o, i) for o in occ] or [1 << 31])
                score = (min(i - lastd, 8), nu, -lastd)       # room to go up early first, then Belady
                if best is None or score > best[0]:
                    best = (score, pl)
            if best is None:
                loads.append({"unit": k, "table": t, "by": i, "after": i - 1, "noplace": True})
                continue
            pl = best[1]
            after = max([C[c][1] for c in S.cover(pl, q) if c in C] + [-1])
            for c in S.cover(pl, q):
                if c in C:
                    W.pop(C[c][0], None)
                    pending[t].pop(C[c][0], None)
            loads.append({"unit": k, "table": t, "by": i, "after": after, "place": pl})
            W[k] = pl
            for c in S.cover(pl, q):
                C[c] = (k, i)
        for k in N:
            if k in W:
                if k in pending[t]:                     # a seeded unit's first use: its load due now
                    loads.append(dict(pending[t].pop(k), by=i))
                for c in S.cover(W[k], k[0] >= 0x1000):
                    C[c] = (k, i)
        pick[g] = t
    global LAST
    LAST = {"cells": cells, "shared_at": shared_at, "free0": free0, "src": src, "loop0": loop0, "parts": parts, "nd": nd,
            "drift": drift, "streamed": st}
    return seq, loads, pick


def spread(seq, loads, room=ROOM):
    load = collections.Counter(); late = 0
    for l in sorted(loads, key=lambda l: l["by"]):
        lo = max(l["after"] + 1, l["by"] - 30)
        v = min(range(l["by"], lo - 1, -1), key=lambda v: (load[v] + size(l["unit"][0]) > room, load[v]))
        if load[v] + size(l["unit"][0]) > room:
            late += size(l["unit"][0])
        load[v] += size(l["unit"][0])
    return load, late

if __name__ == "__main__":
    for cut in (120, 128):
        seq, loads, pick = plan(cut)
        loop0 = S.parts_of_time(tl)[-1]
        pre = [l for l in loads if seq[l["by"]] < loop0 and not l.get("seed")]
        lastloop = [l for l in loads if seq[l["by"]] >= loop0 + 2 * S.LOOP]
        load, late = spread(seq, loads)
        npre = sum(1 for g in seq if g < loop0)
        vals = [load[v] for v in range(len(seq))]
        s_ = sorted(vals)
        seedc = sum(size(l["unit"][0]) for l in loads if l.get("seed"))
        print(cut, "seeded %d;" % seedc, "cells before the loop %d (%.2f a frame), in a steady loop period %d; a vertical blank median %d p99 %d "
              "max %d; late cells %d; no place %d; table changes %d" % (
                  sum(size(l["unit"][0]) for l in pre), sum(size(l["unit"][0]) for l in pre) / npre,
                  sum(size(l["unit"][0]) for l in lastloop), s_[len(s_) // 2], s_[int(len(s_) * .99)], s_[-1], late,
                  sum(1 for l in loads if l.get("noplace")), sum(1 for a, b in zip(seq, seq[1:]) if pick[a] != pick[b])))


def windows1(cut=128, loops=3, room=ROOM, maxlen=10 ** 9):
    """One table a window: a window's frames all in one of T4-T6; the next window's table is one not shown now,
    filled during this window (only the cells it lacks); the table kept longest-unshown with the most of the next
    window's cells is chosen. Returns per-window (start, table, cells loaded) and the late count."""
    S.CUTS = [cut]
    nd, drift = S.needs(tl)
    parts = S.parts_of_time(tl)
    st = S.streamed(tl, set(parts))
    loop0 = parts[-1]
    po = lambda g: max(i for i, p in enumerate(parts) if g >= p)
    seq = [g for g in sorted(nd) if g < loop0]
    srcg = {g: g for g in seq}
    for it in range(loops):
        for k in range(S.LOOP):
            g = loop0 + it * S.LOOP + k
            seq.append(g)
            srcg[g] = loop0 + k + S.LOOP * 4
    fixed = {u for n in nd.values() for u in n[1] if (u & 0xFFF) in st or u in drift}
    top = set().union(*(n[0] for n in nd.values()))
    shared = (top & set().union(*(n[1] for n in nd.values()))) | fixed
    cap = 64 - sum(size(u) for u in shared)
    need = [frozenset((u, po(srcg[g])) for u in nd.get(srcg[g], ((), ()))[1] if u not in shared) for g in seq]
    sz = lambda us: sum(size(k[0]) for k in us)
    content = [set(), set(), set()]
    shown, wins, late, per = 0, [], 0, collections.Counter()
    i = 0
    prev_len = 30                                   # the stage's own loading time before its first frame
    while i < len(seq):
        best = None
        for t in range(3):
            if t == shown and i:
                continue
            u, j = set(), i
            while j < len(seq) and j - i < maxlen and sz(u | need[j]) <= cap:
                u |= need[j]
                j += 1
            # what it needs that the table lacks: loaded during the window before
            lack = u - content[t]
            score = (j - i >= 2, -sz(lack) / max(1, j - i), j - i)
            if best is None or score > best[0]:
                best = (score, t, u, j, lack)
        _, t, u, j, lack = best
        n = sz(lack)
        # spread over the window before's vertical blanks
        k = max(1, prev_len)
        for v in range(k):
            m = min(room, n)
            per[i - k + v] += m
            n -= m
        late += n
        wins.append((seq[i], t, sz(lack), j - i))
        # the table keeps what it had (evicting what this window does not need, if full)
        keep = {x for x in content[t] if x in u}
        rest = sorted(content[t] - keep)
        content[t] = set(u) | set(rest[:max(0, cap - sz(u))])
        shown, prev_len, i = t, j - i, j
    return seq, wins, late, per, loop0
if __name__ == "__main__":
    for cut in (120, 128):
        seq, wins, late, per, loop0 = windows1(cut)
        pre = sum(w[2] for w in wins if w[0] < loop0)
        steady = sum(w[2] for w in wins if w[0] >= loop0 + 2 * S.LOOP)
        v = sorted(per[x] for x in range(len(seq)))
        npre = sum(1 for g in seq if g < loop0)
        print(cut, "windows %d (shortest %d); cells before the loop %d (%.2f a frame), a steady loop period %d; a vertical "
              "blank median %d p99 %d max %d; late %d" % (len(wins), min(w[3] for w in wins), pre, pre / npre, steady,
                                                         v[len(v) // 2], v[int(len(v) * .99)], v[-1], late))
