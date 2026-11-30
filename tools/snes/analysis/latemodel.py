#!/usr/bin/env python3
"""latemodel.py -- the late halves the vertical blank's room gives (ANALYSIS-STAGE0.md 4.2), from the posts each frame
made into the two rings on the cart (snesbox trace NAME 3000 40 32D0 10: RingTail $2D2, Ring2Tail $2DA): each vertical
blank moves ROOM 64-byte halves, the dynamic ring first (its entries due by the vertical blank right after their table),
then the build's ring (counted due at once: a bound; its loads are posted up to 60 frames ahead). Late: entries due and
still queued after a vertical blank, summed over the vertical blanks (as the cart's counter +18 counts them).

    python3 tools/snes/analysis/latemodel.py TRACE ROOM...
"""
import collections
import sys


def run(path, room):
    d = open(path, "rb").read()
    n = 0x50
    q1 = q2 = 0
    late1 = late2 = 0
    prev = None
    for f in range(len(d) // n):
        r = d[f * n + 0x40:f * n + 0x50]
        t1, t2 = r[2] | r[3] << 8, r[10] | r[11] << 8
        if prev is not None:
            q1 += (t1 - prev[0]) & 0xFFFF
            q2 += (t2 - prev[1]) & 0xFFFF
            m = min(room, q2)
            q2 -= m
            m1 = min(room - m, q1)
            q1 -= m1
            late2 += q2
            late1 += q1
        prev = (t1, t2)
    return late1, late2


def main():
    path = sys.argv[1]
    for room in map(int, sys.argv[2:]):
        l1, l2 = run(path, room)
        print("%s room %d halves: late, the dynamic ring %d, the build's ring (bound) %d" % (path, room, l2, l1))


if __name__ == "__main__":
    main()
