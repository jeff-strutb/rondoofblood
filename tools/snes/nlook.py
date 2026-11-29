#!/usr/bin/env python3
"""nlook.py -- what snesbox dumped from the native cart: where the SA-1 stopped, and its frame times.

    python3 tools/snes/nlook.py DIR NAME       DIR/NAME.iram, DIR/NAME.bwram (snesbox: iram, bwram)

A stop: TrapCode below $8000 is a site native.py could not resolve (game.json traps[n-1]); $8000 + n a native
routine not written yet (game.json natives_missing[n]). Frame times: the SA-1's H/V counters at the frame
interrupt's start and end (sa1.s); a line is 1364 master clocks, a frame 262 lines.
"""
import json
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(TOP, "build", "snes", "native")
FRAME = 262 * 1364


def labels():
    out = []
    for ln in open(os.path.join(OUT, "cart.lbl")):
        p = ln.split()
        if len(p) >= 3:
            out.append((int(p[1], 16), p[2].lstrip(".")))
    return sorted(out)


def near(addr, labs):
    best = None
    for a, n in labs:
        if a <= addr and (best is None or a > best[0]):
            best = (a, n)
    return "%s+$%X" % (best[1], addr - best[0]) if best else "?"


def main():
    d, name = sys.argv[1], sys.argv[2]
    ir = open(os.path.join(d, name + ".iram"), "rb").read()
    info = json.load(open(os.path.join(OUT, "game.json")))
    code, = struct.unpack_from("<H", ir, 0x200)
    where = ir[0x202] | ir[0x203] << 8 | ir[0x204] << 16
    frames, = struct.unpack_from("<H", ir, 0x210)
    print("SA-1 frames finished: %d; interrupts taken: %d; ready %d" % (frames, ir[0x208], ir[0x205]))
    if code:
        labs = labels()
        if code == 0xFFEB:
            print("stopped: a native entered with 16-bit registers, called from %s" % near(0xC10000 | ((where + 1) & 0xFFFF), labs))
        elif code == 0xFFEC:
            print("stopped: BRK or COP at $%06X (the SA-1 ran into something not code; sa1.s Sa1Brk)" % where)
        elif code in (0xFFED, 0xFFEE):
            print("stopped: a frame's return (%s) out of the code (sa1.s, frame.s)" % ("RTL", "RTI")[code - 0xFFED])
        elif code == 0xFFEF:
            print("stopped: a frame interrupt's handler returned with the stack moved (sa1.s)")
        elif 0xFFE0 < code < 0xFFEF:
            print("stopped: the frame's call %d returned with the stack moved (frame.s, CHKS)" % (code - 0xFFE0))
        elif code == 0xFFF0:
            print("stopped: the stack ran down to $0140; the frame interrupt came in at %s ($%06X)" % (
                near(where, labs), where))
        elif code & 0x8000 and code < 0xFFF0 and code not in (0xFFF7, 0xFFF8, 0xFFF9, 0xFFFA, 0xFFFB, 0xFFFC,
                                                                0xFFFD, 0xFFFE, 0xFFFF):
            miss = sorted(set(info["natives_used"]) - set()) if False else None
            missing = info["natives_missing"]
            n = code & 0x7FFF
            print("stopped: native routine not written: %s (called from %s)" % (
                missing[n] if n < len(missing) else n, near(where - 3, labs)))
        else:
            t = [x for x in info["traps"] if x[0] == code]
            print("stopped: trap %d %s at %s" % (code, t[0][1:] if t else "", near(where - 3, labs)))
    bw = os.path.join(d, name + ".bwram")
    if os.path.exists(bw) and "--pcs" in sys.argv:
        b = open(bw, "rb").read()
        labs = labels()
        n = ir[0x208]
        print("where the last interrupts came in (IRQ count before it, PB:PC, data bank, S, nesting):")
        for i in range(16, 0, -1):
            k = (n - i) & 0x3F
            pc, pb, db, sp, lvl = struct.unpack_from("<HBBHB", b, 0xC00 + 8 * k)
            print("  %3d  %02X:%04X %s  B %02X S %04X level %d" % (
                (n - i) & 0xFF, pb, pc, near(pb << 16 | pc, labs) if pb == 0xC1 else "", db, sp, lvl))
    if os.path.exists(bw):
        b = open(bw, "rb").read()
        idx, = struct.unpack_from("<H", ir, 0x20A)
        rows = []
        for i in range(64):
            h0, v0, h1, v1 = struct.unpack_from("<4H", b, 0x800 + 8 * i)
            k = b[0xA00 + i]
            if h0 == v0 == h1 == v1 == 0:
                continue
            clocks = (v1 - v0) * 1364 + ((h1 & 0x7FF) - (h0 & 0x7FF)) * 4
            if clocks < 0:
                clocks += FRAME
            rows.append((i, clocks + k * FRAME, k))   # the start is at the frame interrupt: k vblanks past, k frames more
        if rows:
            ts = sorted(r[1] / FRAME for r in rows)
            print("frame times (share of one frame, %d logged): min %.1f%%, median %.1f%%, max %.1f%%" % (
                len(ts), 100 * ts[0], 100 * ts[len(ts) // 2], 100 * ts[-1]))
            print("  vertical blanks the frames ran past:", sorted(set(r[2] for r in rows)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
