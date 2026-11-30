#!/usr/bin/env python3
"""zerolate.py -- the halves a vertical blank must move for no late upload (ANALYSIS-STAGE0.md 3.9), from the posts
each frame made into the two rings, display on only (snesbox trace NAME 3220 1 32D0 10: INIDISP's shadow, RingTail
$2D2, Ring2Tail $2DA): the dynamic ring's posts are due by the next vertical blank; the build's ring's are counted
due at once (a bound). In forced blank every entry moves. Prints the least room with none late and the worst frames.

    python3 tools/snes/analysis/zerolate.py TRACE...
"""
import sys


def frames(path):
    d = open(path, "rb").read()
    n, prev = 17, None
    for f in range(len(d) // n):
        r = d[f * n:f * n + n]
        ini, t1, t2 = r[0], r[3] | r[4] << 8, r[11] | r[12] << 8
        if prev is not None:
            yield f, bool(ini & 0x80), (t1 - prev[0]) & 0xFFFF, (t2 - prev[1]) & 0xFFFF
        prev = (t1, t2)


def late(fs, room):
    q1 = q2 = l1 = l2 = 0
    for f, forced, p1, p2 in fs:
        q1 += p1
        q2 += p2
        if forced:
            q1 = q2 = 0
            continue
        m = min(room, q2)
        q2 -= m
        q1 -= min(room - m, q1)
        l1 += q1
        l2 += q2
    return l1, l2


def main():
    for path in sys.argv[1:]:
        fs = list(frames(path))
        on = [x for x in fs if not x[1]]
        room = next(r for r in range(1, 200) if late(fs, r) == (0, 0))
        worst = sorted(on, key=lambda x: -(x[2] + x[3]))[:5]
        print("%s: %d frames, %d display on; no late at %d halves a vertical blank (the dynamic ring alone %d); "
              "the most posted in a frame shown: %s" % (path, len(fs), len(on), room,
                                                       next(r for r in range(1, 200) if late(fs, r)[1] == 0),
                                                       ", ".join("frame %d %d+%d" % (f, p2, p1) for f, _, p1, p2 in worst)))


if __name__ == "__main__":
    main()
