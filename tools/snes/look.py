#!/usr/bin/env python3
"""look.py -- read what snesbox dumped from the prototype: the SA-1's state in I-RAM, and its frame times.

    python3 tools/snes/look.py DIR NAME        DIR/NAME.iram (and the cart's labels for a trap's place)

Frame times: each entry of the SA-1's log is the H/V counter at the frame interrupt's start and where its
handler returned (sa1.s, Sa1Irq and Sa1FrameEnd). The SA-1's counter runs at the SNES's dot clock: a line is
1364 master clocks, a frame 262 lines (357,368 clocks; the SA-1 runs at 10.74 MHz, half the master clock).
"""
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
FRAME = 262 * 1364


def labels():
    out = []
    path = os.path.join(TOP, "build", "snes", "proto", "cart.lbl")
    if os.path.exists(path):
        for ln in open(path):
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


def times(ir):
    out = []
    for i in range(64):
        sv, sh, ev, eh = struct.unpack_from("<4H", ir, 0x100 + 8 * i)
        if sv == sh == ev == eh == 0:
            continue
        k = ir[0x300 + i]
        t = ((ev * 1364 + eh * 4) - (sv * 1364 + sh * 4)) % FRAME + FRAME * k
        prof = ir[0x340 + 3 * i] | ir[0x341 + 3 * i] << 8 | ir[0x342 + 3 * i] << 16
        out.append((i, sv, sh, ev, eh, t, prof))
    return out


def main():
    d, name = sys.argv[1], sys.argv[2]
    ir = open(os.path.join(d, name + ".iram"), "rb").read()
    w = lambda o: ir[o] | ir[o + 1] << 8
    labs = labels()
    trap = w(0x90)
    where = ir[0x92] | ir[0x93] << 8 | ir[0x94] << 16
    print(f"boot stage {ir[0xA8]}, SA-1 ready {ir[0x06]}, frames taken {w(0x04)}, in frame {ir[0x73]}")
    print(f"trap {trap:#x} at {where:06X} ({near(where, labs)})" if trap else "no trap")
    print("MPR", " ".join("%02X" % b for b in ir[0x12:0x1A]), " ring wp %04X rp %04X" % (w(0), w(2)))
    print("VDC sel %02X status %02X regs " % (ir[0x31], ir[0x32]) + " ".join("%04X" % w(0x34 + 2 * i) for i in range(20)))
    print("helper calls: tam %d far %d callind %d jmpind %d rts-disp %d block %d tst %d" % tuple(w(0xC0 + 2 * i) for i in range(7)))
    lr = ir[0xB2] | ir[0xB3] << 8 | ir[0xB4] << 16
    print("last helper call returns to %06X (%s)" % (lr, near(lr, labs)))
    sp = ir[0xB5] | ir[0xB6] << 8 | ir[0xB7] << 16
    print("SA-1 PC at the last NMI %06X (%s)" % (sp, near(sp, labs)))
    print("irq vec %02X%02X%02X" % (ir[0x6A], ir[0x69], ir[0x68]), near(ir[0x6A] << 16 | ir[0x69] << 8 | ir[0x68], labs))
    for i, sv, sh, ev, eh, t, prof in times(ir):
        print(f"  frame log {i:2}: V{sv:3} H{sh:3} -> V{ev:3} H{eh:3}: {t:7} master clocks = {t / 2:9.0f} SA-1 cycles"
              f" = {100 * t / FRAME:6.2f}% of a frame")


if __name__ == "__main__":
    main()
