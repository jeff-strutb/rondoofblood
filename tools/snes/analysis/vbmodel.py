#!/usr/bin/env python3
"""vbmodel.py -- the late halves a vertical blank's upload room gives (ANALYSIS-STAGE0.md 3.9), from the queue as the
cart left it at each vertical blank (snesbox-trace `pctrace NAME N NMI SPRRING 3200 100 425000 800`: the clock at the
NMI handler's first instruction; at SprRing's, the clock, I-RAM $3200-$32FF and the dynamic ring's 256 entries). The
rings are run again in the model: each vertical blank moves ROOM halves (the held ring first, to its first entry held
for a table not yet shown; then the build's), ROOM = (clocks from the ring's start to line 262 + SAVED - SETUP) / COST;
any number in forced blank. Late, as the cart's SprLate counts it when the room runs out: the held ring's entries left
that are not held (their table shown), and the build's ring's left (a bound).

    python3 tools/snes/analysis/vbmodel.py TRACE COST SETUP [SAVED] [--lists]

--lists (a trace with OamBuf $400200 $440 and SprCg/HandOver $421000 $480 sampled too, and at the NMI FrameReady,
VCgDirty and CgBuf): the work before the ring less what sending only the used OAM entries (the most of this table's
and the one before, then the high table), only the changed sprite colour slots and only the changed background
palettes (each run of changed ones one DMA) would save: 8.25 clocks a byte, 350 a DMA start beyond its bytes
(costs.txt). --nosave: the extended trace read, nothing saved (the model checked against the cart).
"""
import struct
import sys

LINE = 1364
START = 225 + 52 * 4 / LINE


BYTE, START_DMA = 8.25, 350
NOSAVE = "--nosave" in sys.argv
NOBG = "--nobg" in sys.argv            # the background colours sent as today (256 bytes when changed)


def vblanks(path, lists=False):
    d = open(path, "rb").read()
    rec = 256 + 2048 + (0x440 + 0x480 + 0x100 if lists else 0)
    i, t0 = 0, None
    cg = bgcg = None
    bgsaved = 0
    mprev = 128
    while i < len(d):
        t, k = struct.unpack_from("<II", d, i)
        i += 8
        if k == 0:
            t0 = t
            bgsaved = 0
            if lists:
                ready, dirty, bg = d[i], d[i + 1], d[i + 2:i + 258]
                if ready and dirty and not NOSAVE and not NOBG:
                    if bgcg is not None:
                        ch = [p_ for p_ in range(8) if bg[32 * p_:32 * p_ + 32] != bgcg[32 * p_:32 * p_ + 32]]
                        runs = sum(1 for j, p_ in enumerate(ch) if j == 0 or ch[j - 1] != p_ - 1)
                        bgsaved = 256 * BYTE + START_DMA - (32 * len(ch) * BYTE + runs * START_DMA)
                    bgcg = bytes(bg)
                elif bgcg is None:
                    bgcg = bytes(bg)
                i += 258
            continue
        ir, r2 = d[i:i + 256], d[i + 256:i + 256 + 2048]
        saved = bgsaved
        if lists and NOSAVE:
            pass
        elif lists:
            oam, cgs = d[i + 2304:i + 2304 + 0x440], d[i + 2304 + 0x440:i + 2304 + 0x440 + 0x480]
            b = ir[0xD1] & 1
            o = oam[0x220 * b:0x220 * b + 0x220]
            n = max([j + 1 for j in range(128) if o[4 * j + 1] != 224] or [0])
            m = max(n, mprev)
            mprev = n
            saved += (512 - 4 * m) * BYTE - START_DMA
            if cgs[0x400 + 32 * b + 1]:
                new = cgs[0x100 * b:0x100 * b + 0x100]
                if cg is not None:
                    ch = [s_ for s_ in range(8) if new[32 * s_:32 * s_ + 32] != cg[32 * s_:32 * s_ + 32]]
                    runs = sum(1 for j, s_ in enumerate(ch) if j == 0 or ch[j - 1] != s_ - 1)
                    saved += 256 * BYTE + START_DMA - (32 * len(ch) * BYTE + runs * START_DMA)
                cg = new
        i += rec
        if t0 is not None:
            yield START + (t - t0) / LINE - saved / LINE, ir, r2


def held(e, shown):
    return e[7] & 0x80 and 0 < ((e[7] & 0x7F) - shown) & 0x7F < 0x40


def run(path, cost, setup, saved=0, lists=False):
    w = lambda ir, a: ir[a] | ir[a + 1] << 8
    h1 = h2 = None
    late1 = late2 = n = over = 0
    worst = []
    for line, ir, r2 in vblanks(path, lists):
        t1, t2, shown, forced = w(ir, 0xD2), w(ir, 0xDA), ir[0xD1], ir[0x20] & 0x80
        if h1 is None:
            h1, h2 = w(ir, 0xD4), w(ir, 0xDC)
        if (t2 - h2) & 0xFFFF > 255:          # the model fell a ring behind: its entries are gone
            raise SystemExit("vbmodel: the dynamic ring overrun at a vertical blank")
        n += 1
        if forced:
            h1, h2 = t1, t2
            continue
        room = max(0, int(((262 - line) * LINE + saved - setup) // cost))
        left = room
        while h2 != t2 and left:
            if held(r2[8 * (h2 & 0xFF):][:8], shown):
                break
            h2 = (h2 + 1) & 0xFFFF
            left -= 1
        while h1 != t1 and left:
            h1 = (h1 + 1) & 0xFFFF
            left -= 1
        if left == 0 and (h1 != t1 or h2 != t2):
            over += 1
            l2 = 0
            h = h2
            while h != t2:
                if not held(r2[8 * (h & 0xFF):][:8], shown):
                    l2 += 1
                h = (h + 1) & 0xFFFF
            l1 = (t1 - h1) & 0xFFFF
            late1 += l1
            late2 += l2
            if l1 + l2:
                worst.append((l1 + l2, room, round(line, 1)))
    return n, over, late2, late1, sorted(worst, reverse=True)[:5]


def main():
    path, cost, setup = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    a = [x for x in sys.argv[4:] if not x.startswith("--")]
    saved = int(a[0]) if a else 0
    n, over, l2, l1, worst = run(path, cost, setup, saved, "--lists" in sys.argv)
    print("%s: %d vertical blanks, %d with the room run out; late halves, the held ring %d, the build's ring %d (bound);"
          " the most at once (late, room, start line): %s" % (path, n, over, l2, l1, worst))


if __name__ == "__main__":
    main()
