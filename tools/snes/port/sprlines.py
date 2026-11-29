#!/usr/bin/env python3
"""sprlines.py -- the distinct 16 x 16 cells each screen line needs, frame by frame (PLAN 4c): over a snesbox trace of
the object table (`trace NAME 402750 8F0 3000 40`), every piece the C draws (sprwriter.py, its 64-sprite budget),
its cells on the lines it covers. A line can name 128 cells (T2 and its band's second table). Prints the peak line
need over the run and by window, by kind the lines each covers and the most of each at once below a line.

    python3 tools/snes/port/sprlines.py TRACE [GFROM GTO ...]
"""
import collections
import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sprwriter as W

N = 0x8F0 + 0x40
GALLOP = {0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x31, 0x00}       # sets 5 and 6, the HUD (kind 0): the scheduled ones


def frames(path):
    f = open(path, "rb")
    g = tick = None
    while True:
        r = f.read(N)
        if len(r) < N:
            return
        ob, ir = r[:0x8F0], r[0x8F0:]
        if ir[0x30] != 5:
            g = None
            continue
        t = ir[0x32]
        g = 0 if g is None else g + ((t - tick) & 0xFF)
        tick = t
        game = bytearray(0xC000)
        game[0x750:0x750 + 0x8F0] = ob
        irf = bytearray(0x200)
        irf[0x32] = t
        yield g, bytes(game), bytes(irf), ob


def main():
    wins = [(int(a), int(b)) for a, b in zip(sys.argv[2::2], sys.argv[3::2])]
    peak = (0, None)
    wpeak = {w: (0, None) for w in wins}
    yr = collections.defaultdict(lambda: [999, -999])
    below = collections.Counter()
    seen = set()
    for g, game, ir, ob in frames(sys.argv[1]):
        if g in seen:
            continue
        seen.add(g)
        lines = [set() for _ in range(224)]
        kinds_low = collections.Counter()
        for e in W.write(game, ir):
            if e.get("bad"):
                continue
            k = ob[e["slot"]]
            for dy, dx, cell, big, hf, vf in W.snes_objs(e):
                n = 32 if big else 16
                cs = [cell + (i & 1) + 2 * (i >> 1) for i in range(4)] if big else [cell]
                for y in range(max(0, dy), min(224, dy + n)):
                    for i, c in enumerate(cs):
                        if not big or (y - dy >= 16) == (i >= 2):
                            lines[y].add(c)
                if dy + n > 0 and dy < 224:
                    yr[k][0] = min(yr[k][0], max(0, dy))
                    yr[k][1] = max(yr[k][1], min(223, dy + n - 1))
        for e in {(e["slot"]) for e in W.write(game, ir) if not e.get("bad")}:
            pass
        m = max(range(224), key=lambda y: len(lines[y]))
        v = (len(lines[m]), (g, m))
        peak = max(peak, v, key=lambda x: x[0])
        for w in wins:
            if w[0] <= g <= w[1]:
                wpeak[w] = max(wpeak[w], v, key=lambda x: x[0])
    print("game frames %d; the most cells a line needs: %d (g %d, line %d)" % (len(seen), peak[0], *peak[1]))
    for w, v in wpeak.items():
        print("  g %d-%d: %d%s" % (w[0], w[1], v[0], " (g %d, line %d)" % v[1] if v[1] else ""))
    print("lines each kind covers (drawn pieces):")
    for k in sorted(yr):
        print("  kind $%02X lines %d-%d" % (k, yr[k][0], yr[k][1]))


if __name__ == "__main__":
    main()
