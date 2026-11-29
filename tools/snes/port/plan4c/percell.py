# PLAN 4c: the name-select windows with per-cell uploads: each window's new table gets only the cells it does not
# hold at their places (kept units keep their cells); spread over the window before's vertical blanks.
import sys, collections
sys.path.insert(0, 'tools/snes/port/plan4c'); sys.path.insert(0, 'tools/snes/port')
import windows as Wm
S = Wm.S; size = Wm.size; tl = Wm.tl
for cut in (120, 128):
    S.CUTS = [cut]; nd, drift = S.needs(tl); parts = S.parts_of_time(tl); st = S.streamed(tl, set(parts))
    per, cells_tot, late, nwin, frames = [], 0, 0, 0, 0
    for i, g0 in enumerate(parts[:-1]):
        fr = [g for g in range(g0, parts[i + 1]) if g in nd]
        frames += parts[i + 1] - g0
        top = set().union(*(nd[g][0] for g in fr)); bot = set().union(*(nd[g][1] for g in fr))
        fixb = {u for u in bot if (u & 0xFFF) in st or u in drift}; shared = (top & bot) | fixb
        fsets = [nd[g][1] - shared for g in fr]
        w, bad = Wm.windows(fsets, 64 - size(shared), [set(), set()])
        old = {}                                     # the table reused: its placement two windows back
        hist = [{}, {}]
        for k, (a, kept, new) in enumerate(w):
            prev_len = (w[k][0] - w[k - 1][0]) if k else 1
            at, _ = Wm.rows_for(hist[0], new)
            n = sum(4 if u >= 0x1000 else 1 for u, p in at.items() if hist[0].get(u) != p)
            cells_tot += n; nwin += 1
            for v in range(prev_len):
                m = min(7, n); per.append(m); n -= m
            late += n
            hist = [hist[1], at]
    s = sorted(per)
    print(cut, 'cells a vertical blank: average %.2f over %d game frames, median %d, p99 %d, max %d; cells late (over 7) %d; '
          'cells uploaded %d in %d windows' % (cells_tot / frames, frames, s[len(s) // 2], s[int(len(s) * .99)], s[-1], late, cells_tot, nwin))
