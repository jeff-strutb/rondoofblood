#!/usr/bin/env python3
"""newcells.py -- the input-driven cells new each game frame in each band (a piece straddling the band line counted in
both), as a histogram over traced runs (ANALYSIS-STAGE0.md 1.3): what dynamic placement per band has to upload.

    python3 tools/snes/analysis/newcells.py TRACE...
"""
import collections
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import demand as D


def main():
    h = collections.Counter()
    for path in sys.argv[1:]:
        prev = None
        for mode, g, game, ir, ob in D.frames(path):
            try:
                es = D.W.write(game, ir)
            except TypeError:
                prev = None
                continue
            top, low = set(), set()
            for e in es:
                if e.get("bad") or e["set"] in (5, 6):
                    continue
                for dy, dx, cell, big, hf, vf in D.W.snes_objs(e):
                    n = 32 if big else 16
                    if dy + n <= 0 or dy >= 224 or dx + n <= 0 or dx >= 256:
                        continue
                    cs = {cell + i for i in range(4)} if big else {cell}
                    if dy < D.CUT:
                        top |= cs
                    if dy + n > D.CUT:
                        low |= cs
            if prev is not None:
                h[len(top - prev[0]) + len(low - prev[1])] += 1
            prev = (top, low)
    n = sum(h.values())
    print("game frames %d; input-driven cells new a frame (both bands' copies): mean %.2f" %
          (n, sum(k * v for k, v in h.items()) / n))
    for lim in (8, 12, 16, 21, 28):
        print("  frames over %d: %d (%.3f%%)" % (lim, sum(v for k, v in h.items() if k > lim),
                                                100 * sum(v for k, v in h.items() if k > lim) / n))
    print("  histogram:", sorted(h.items()))


if __name__ == "__main__":
    main()
