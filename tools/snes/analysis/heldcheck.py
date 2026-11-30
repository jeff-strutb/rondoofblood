#!/usr/bin/env python3
"""heldcheck.py -- uploads into Richter's fixed places (T2 and T4) moved before their table is on the picture
(the glitch Jeff saw), over a trace of the held ring (snesbox trace NAME 425000 800 3000 300): an entry moved in the
vertical blank after trace f - 1 whose table sequence ($80 + 7 bits in its last byte) is past the table shown after it
(SprShown at trace f), with the display on (in forced blank nothing is shown and the ring releases every entry).
Also the same for every held entry.

    python3 tools/snes/analysis/heldcheck.py TRACE
"""
import os
import sys

sys.path[:0] = [os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "port"),
                os.path.dirname(os.path.dirname(os.path.abspath(__file__)))]
import sprlayout as S


def main():
    words = set()
    for cell, (x, y) in S.RICHTER.items():
        for b in (0x2000, 0x4000):
            w = b + 16 * (2 * x + 32 * y)
            words |= {w, w + 256}
    d = open(sys.argv[1], "rb").read()
    n = 0x800 + 0x300
    early_r = early_all = moved = 0
    prev = None
    for f in range(len(d) // n):
        ring, ir = d[f * n:f * n + 0x800], d[f * n + 0x800:(f + 1) * n]
        head, shown = ir[0x2DC] | ir[0x2DD] << 8, ir[0x2D1]
        if prev is not None:
            pring, phead = prev
            hh = phead
            while hh != head:
                e = pring[8 * (hh & 0xFF):][:8]
                moved += 1
                if e[7] & 0x80 and 0 < ((e[7] - shown) & 0x7F) < 0x40 and not ir[0x220] & 0x80:   # VInidisp
                    early_all += 1
                    if (e[4] | e[5] << 8) in words:
                        early_r += 1
                hh = (hh + 1) & 0xFFFF
        prev = (ring, head)
    print("held ring: %d entries moved; moved before their table was shown: %d (into Richter's places: %d)" %
          (moved, early_all, early_r))


if __name__ == "__main__":
    main()
