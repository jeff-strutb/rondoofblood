#!/usr/bin/env python3
"""chainmodel.py -- the late halves the chained upload form gives (ANALYSIS-STAGE0.md 3.9), each vertical blank given
its own room: from the line the ring starts on in that vertical blank (a cputrace of the same run on the current cart,
the NMI to SprRing's first instruction, which the chained form leaves unchanged) to line 262, less SETUP, at COST a half.
The posts each frame from a trace of the same run (zerolate.py's: INIDISP, RingTail, Ring2Tail); a vertical blank's
frame by the master clock (357,368 a frame), the offset the one with no vertical blank moving more than was posted.

    python3 tools/snes/analysis/chainmodel.py CPUTRACE ZTRACE COST SETUP [SAVED]
SAVED: clocks taken off the work before the ring (the OAM sent as its used entries only, ANALYSIS-STAGE0.md 3.9).
"""
import struct
import sys

LINE = 1364
FRAME = 262 * LINE
sys.path.insert(0, __import__("os").path.dirname(__file__))
import zerolate as Z


def starts(path):
    lbl = {l.split()[2]: int(l.split()[1], 16) for l in open("build/snes/native/cart.lbl") if len(l.split()) == 3}
    nmi, ring = lbl[".Nmi"], lbl[".SprRing"]
    d = open(path, "rb").read()
    t_first = struct.unpack_from("<I", d, 0)[0]
    out, t0 = [], None
    for i in range(0, len(d), 8):
        t, pc = struct.unpack_from("<II", d, i)
        if (pc >> 16) & 0x7F != 0x40:
            continue
        lo = pc & 0xFFFF
        if lo == nmi:
            t0 = t
        elif lo == ring and t0 is not None:
            out.append(((t0 - t_first) // FRAME, 225 + 52 * 4 / LINE + (t - t0) / LINE))
            t0 = None
    return out


def main():
    ct, zt, cost, setup = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
    saved = int(sys.argv[5]) if len(sys.argv) > 5 else 0
    vb = starts(ct)
    fs = {f: (forced, p1, p2) for f, forced, p1, p2 in Z.frames(zt)}
    best = None
    for off in range(-3, 4):
        q1 = q2 = l1 = l2 = 0
        worst = []
        for f, line in vb:
            g = f + off
            if g not in fs:
                continue
            forced, p1, p2 = fs[g]
            q1 += p1
            q2 += p2
            if forced:
                q1 = q2 = 0
                continue
            room = max(0, int(((262 - line) * LINE + saved - setup) // cost))
            m = min(room, q2)
            q2 -= m
            q1 -= min(room - m, q1)
            if q2 or q1:
                worst.append((g, p2 + p1, room, line))
            l1 += q1
            l2 += q2
        if best is None or (l1 + l2) < best[0]:
            best = (l1 + l2, off, l2, l1, worst)
    _, off, l2, l1, worst = best
    print("%s: offset %d; late halves, the dynamic ring %d, the build's ring %d; the late vertical blanks: %s" % (
        zt, off, l2, l1, "; ".join("frame %d posted %d, room %d (start line %.1f)" % w for w in worst[:6])))


if __name__ == "__main__":
    main()
