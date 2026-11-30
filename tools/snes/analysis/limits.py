#!/usr/bin/env python3
"""limits.py -- the two hardware limits the port reproduces exactly (ANALYSIS-STAGE0.md section 6), over traced runs:
(1) the OAM count: SNES objects a frame (each PC Engine sprite cut into 16 x 16 and 32 x 32), the frames over 128, and
how many remain when side-by-side 16-wide sprites of the same height and line are paired into 32-wide objects;
(2) the PC Engine's line limit: 16 cells a line (a 32-wide sprite two), in SAT order, the rest of that line not shown:
the frames and lines where it drops something, and the SNES objects that then show on some of their lines but not all.

    python3 tools/snes/analysis/limits.py TRACE...
"""
import collections
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import demand as D

W = D.W


def shape(e):
    hi = e["hi"]
    w = 32 if hi & 1 else 16
    h = {0: 16, 1: 32, 2: 64, 3: 64}[(hi >> 4) & 3]
    return w, h


def main():
    over = []
    oam_hist = collections.Counter()
    drop_frames = drop_lines = 0
    clip_max = (0, None)
    clipped_total = 0
    nfr = 0
    for path in sys.argv[1:]:
        for mode, g, game, ir, ob in D.frames(path):
            try:
                es = [e for e in W.write(game, ir) if not e.get("bad")]
            except TypeError:
                continue
            nfr += 1
            # (1) OAM: the SNES objects on the picture with the 16 x 16 / 32 x 32 pair, and with 16 x 32 / 32 x 32
            # (OBSEL size 7: a 16 x 64 sprite two small objects, a 16 x 32 one, a 16 x 16 a small one over blank tiles)
            def on(o):
                n = 32 if o[3] else 16
                return not (o[0] + n <= 0 or o[0] >= 224 or o[1] + n <= 0 or o[1] >= 256)
            objs = sum(sum(1 for o in W.snes_objs(e) if on(o)) for e in es)
            objs7 = 0
            for e in es:
                w, h = shape(e)
                y0, x0 = e["y"] - 0x40, e["x"] - 0x20
                for r in range(0, h, 32):           # a 32-tall slice: one object (small 16 x 32 or large 32 x 32)
                    hh = min(32, h - r)
                    if not (y0 + r + hh <= 0 or y0 + r >= 224 or x0 + w <= 0 or x0 >= 256):
                        objs7 += 1
            oam_hist[objs // 8 * 8] += 1
            if objs > 128:
                over.append((os.path.basename(os.path.dirname(path)), g, len(es), objs, objs7))
            # (2) the PC Engine's line limit: 16 cells a line in SAT order
            count = [0] * 224
            dropped = collections.defaultdict(set)          # entry index -> lines dropped
            for idx, e in enumerate(es):
                w, h = shape(e)
                y0 = e["y"] - 0x40
                for y in range(max(0, y0), min(224, y0 + h)):
                    cells = w // 16
                    if count[y] + cells > 16:
                        dropped[idx].add(y)
                    count[y] += cells
            if dropped:
                drop_frames += 1
                drop_lines += len(set().union(*dropped.values()))
                # SNES objects shown on some of their lines but not all
                clip = 0
                for idx, lines in dropped.items():
                    e = es[idx]
                    for dy, dx, cell, big, hf, vf in W.snes_objs(e):
                        n = 32 if big else 16
                        ls = {y for y in range(max(0, dy), min(224, dy + n))}
                        if ls & lines and ls - lines:
                            clip += 1
                clipped_total += clip
                if clip > clip_max[0]:
                    clip_max = (clip, (os.path.basename(os.path.dirname(path)), g))
    print("game frames: %d" % nfr)
    print("(1) frames over 128 SNES objects: %d" % len(over))
    for o in over[:12]:
        print("    %s g %s: %d PC Engine sprites -> %d SNES objects on the picture (16x16/32x32); %d with the 16x32/32x32 pair" % o)
    if over:
        print("    most with 16x32/32x32 in those frames: %d" % max(o[4] for o in over))
    print("(2) the PC Engine's 16 cells a line: frames dropping something %d (%.2f%%), lines %d; SNES objects shown on "
          "some of their lines only: %d in all, at most %d in a frame (%s)" % (
              drop_frames, 100 * drop_frames / max(1, nfr), drop_lines, clipped_total, clip_max[0], clip_max[1]))


if __name__ == "__main__":
    main()
