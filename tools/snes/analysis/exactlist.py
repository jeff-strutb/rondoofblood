#!/usr/bin/env python3
"""exactlist.py -- the vertical blanks' upload lists as a cart already holding the allocator would send them
(ANALYSIS-STAGE0.md 3.15): each table's held uploads read from the cart's own ring at each vertical blank (a pctrace
as vbmodel.py's --lists form), merged into runs by their VRAM words (consecutive 64-byte halves, staged), each run
costing RUN0 + 528 a half and SETUP a vertical blank; due at the vertical blank that shows their table (with any
older table not yet shown); the room from that vertical blank's start line less the lists' savings (vbmodel.py).

    python3 tools/snes/analysis/exactlist.py TRACE [RUN0 SETUP]
"""
import collections
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import vbmodel as V

LINE = 1364


def main():
    path = sys.argv[1]
    run0 = int(sys.argv[2]) if len(sys.argv) > 2 else 280
    setup = int(sys.argv[3]) if len(sys.argv) > 3 else 1096
    rec = 256 + 2048 + 0x440 + 0x480 + 0x100
    lines = [l for l, ir, r2 in V.vblanks(path, True)]
    d = open(path, "rb").read()
    i, k, tail = 0, 0, None
    pend = collections.defaultdict(set)          # table (7-bit) -> VRAM words of its halves
    worst, over, late = [], 0, 0
    while i < len(d):
        t, kk = struct.unpack_from("<II", d, i)
        i += 8
        if kk == 0:
            i += 258
            continue
        ir, r2 = d[i:i + 256], d[i + 256:i + 2304]
        i += rec
        line = lines[k]
        k += 1
        t2 = ir[0xDA] | ir[0xDB] << 8
        if tail is None:
            tail = t2
        while tail != t2:
            e = r2[8 * (tail & 0xFF):][:8]
            pend[e[7] & 0x7F if e[7] & 0x80 else -1].add(e[4] | e[5] << 8)
            tail = (tail + 1) & 0xFFFF
        shown, forced = ir[0xD1], ir[0x20] & 0x80
        due = [s for s in pend if s == -1 or ((shown - s) & 0x7F) < 0x40]
        words = set()
        for s in due:
            words |= pend.pop(s)
        if forced or not words:
            continue
        ws = sorted(words)
        runs = []
        for w in ws:
            if runs and w == runs[-1][0] + 32 * runs[-1][1]:
                runs[-1][1] += 1
            else:
                runs.append([w, 1])
        need = setup + sum(run0 + 528 * n for _, n in runs)
        room = (262 - line) * LINE
        if need > room:
            over += 1
            late += int((need - room) / (run0 + 528)) + 1
        worst.append((room - need, round(line, 1), len(ws), len(runs)))
    worst.sort()
    print("%s: vertical blanks over %d, late halves ~%d; the least margin (clocks, start line, halves, runs): %s" % (
        path, over, late, worst[:4]))


if __name__ == "__main__":
    main()
