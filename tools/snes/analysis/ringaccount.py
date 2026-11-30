#!/usr/bin/env python3
"""ringaccount.py -- the ring's cost per 64-byte load accounted to the master clock (ANALYSIS-STAGE0.md 3.3), from a
per-instruction trace (snesbox-trace `cputrace NAME N`: each S-CPU instruction's master clock and PC; an instruction's
cost is the clock to the next one, a DMA's falling on the instruction after the STA $420B that starts it): every
instruction of SprRing's loop and of SprLineOk, their clocks summed and split by kind, over the loads moved.

    python3 tools/snes/analysis/ringaccount.py TRACE.ct [ROM] [LBL]
"""
import collections
import struct
import sys

LINE = 1364


def main():
    trace = sys.argv[1]
    rom = open(sys.argv[2] if len(sys.argv) > 2 else "build/snes/native/rondo-native.sfc", "rb").read()
    lbl = {l.split()[2]: int(l.split()[1], 16) for l in open(sys.argv[3] if len(sys.argv) > 3 else
                                                              "build/snes/native/cart.lbl") if len(l.split()) == 3}
    ring, late = lbl[".SprRing"], lbl[".SprLate"]
    lineok = lbl.get(".SprLineOk", late)          # the tight form has no per-load line check
    # the tight form's once-a-vertical-blank part: SprRing's start to its first loop (@n2), the first one after it
    loop0 = min((int(l.split()[1], 16) for l in open(sys.argv[3] if len(sys.argv) > 3 else "build/snes/native/cart.lbl")
                 if len(l.split()) == 3 and l.split()[2] == ".@n2" and ring < int(l.split()[1], 16) < late), default=ring)
    calls = 0
    d = open(trace, "rb").read()
    ins = [struct.unpack_from("<II", d, i) for i in range(0, len(d), 8)]
    by = collections.defaultdict(list)
    for (t, pc), (t2, _) in zip(ins, ins[1:]):
        lo = pc & 0xFFFF
        if ring <= lo < late and (pc >> 16) & 0x7F == 0x40:
            by[lo].append(t2 - t)
            calls += lo == ring
    # the loads: the STA $420B (8D 0B 42) in the loop; the DMA on the instruction after it
    starts = [lo for lo in by if rom[lo] == 0x8D and rom[lo + 1] == 0x0B and rom[lo + 2] == 0x42]
    loads = sum(len(by[lo]) for lo in starts)
    dma = sum(sum(by[lo + 3]) for lo in starts)
    lineck = sum(sum(v) for lo, v in by.items() if lineok <= lo < late)
    loop_lo = min(starts) - 0x40 if starts else ring
    body = sum(sum(v) for lo, v in by.items() if ring <= lo < lineok) - dma
    total = body + dma + lineck
    print("loads traced: %d" % loads)
    print("per load: %.0f clocks (%.3f line): the DMA with its start %.0f, the loop's other instructions %.0f, the line "
          "check (every second load) %.0f" % (total / loads, total / loads / LINE, dma / loads, body / loads,
                                             lineck / loads))
    once = sum(sum(v) for lo, v in by.items() if ring <= lo < loop0)
    if loop0 != ring:
        print("SprRing called %d times; the part before the loops (latch, multiply, divide) %.0f clocks a call; the "
              "loops (both rings, the write-backs and the room counters) %.0f a load" % (calls, once / calls,
                                                                                         (total - once) / loads))
    refresh = sum(sum(x - min(v) for x in v) for v in by.values())
    print("of it DRAM refresh and other stalls beyond each instruction's least: %.0f a load" % (refresh / loads))


if __name__ == "__main__":
    main()
