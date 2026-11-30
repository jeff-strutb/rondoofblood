#!/usr/bin/env python3
"""costs.py -- the SNES costs stage 0's analysis needs, measured on bsnes (ANALYSIS-STAGE0.md section 3): builds the
test cart (costtest.s), runs it in snesbox, reads its results from work RAM and prints them in master clocks.

    python3 tools/snes/analysis/costs.py --core LIB
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
OUT = os.path.join(TOP, "build", "snes", "analysis")
LINE = 1364                                     # master clocks a scanline (NTSC, not the short line)


def run(*a):
    subprocess.run(a, check=True, capture_output=True, text=True)


def clocks(v0, h0, v1, h1):
    """master clocks between two latches: lines of 1,364, dots of 4 (the two long dots at 323 and 327 counted 6)."""
    def at(v, h):
        return v * LINE + 4 * h + (2 if h > 323 else 0) + (2 if h > 327 else 0)
    d = at(v1, h1) - at(v0, h0)
    return d + 262 * LINE if d < 0 else d


def main():
    core = sys.argv[sys.argv.index("--core") + 1]
    os.makedirs(OUT, exist_ok=True)
    run("ca65", "--cpu", "65816", "-o", os.path.join(OUT, "costtest.o"), os.path.join(HERE, "costtest.s"))
    run("ld65", "-C", os.path.join(HERE, "costtest.cfg"), "-o", os.path.join(OUT, "costtest.sfc"),
        os.path.join(OUT, "costtest.o"))
    script = os.path.join(OUT, "costtest.txt")
    open(script, "w").write("wait 40\nwram w\n")
    run(os.path.join(TOP, "build", "snes", "snesbox"), "--core", core, "--rom", os.path.join(OUT, "costtest.sfc"),
        "--script", script, "--out", OUT)
    w = open(os.path.join(OUT, "w.wram"), "rb").read()
    R = 0x1000
    word = lambda a: w[R + a] | w[R + a + 1] << 8
    if w[R + 0x7E] != 1:
        raise SystemExit("costs: the test cart did not finish")
    m = lambda a: clocks(word(a), word(a + 2), word(a + 4), word(a + 6))
    latch = m(0x40)
    big = m(0x00) - latch
    full64, min64, full1 = (m(a) - latch for a in (0x10, 0x20, 0x30))
    print("the latch pair's own cost: %d master clocks" % latch)
    print("one 8,192-byte DMA (with its STA $420B and the latch): %d clocks: %.2f a byte, %.0f bytes a line" %
          (big, big / 8192, LINE * 8192 / big))
    for name, t, n in (("64 x 64 bytes, full set-up", full64, 64), ("64 x 64 bytes, size and start only", min64, 64),
                       ("64 x 1 byte, full set-up", full1, 1)):
        per = t / 64
        print("%-36s %6d clocks: %.0f a start, %.0f beyond the bytes' %d" % (name, t, per, per - 8 * n, 8 * n))
    ring = m(0x70) - latch
    print("%-36s %6d clocks: %.0f a half (%.2f line), %.0f beyond the bytes' 512" % (
        "the tightened ring loop, 64 halves", ring, ring / 64, ring / 64 / LINE, ring / 64 - 512))
    for a, name in ((0x80, "chained, sizes only"), (0x90, "chained, sources from a list")):
        t = m(a) - latch
        print("%-36s %6d clocks: %.0f a half (%.2f line), %.0f beyond the bytes' 512" % (
            name + ", 64 halves", t, t / 64, t / 64 / LINE, t / 64 - 512))
    a66, a34 = m(0xA0) - latch, m(0xB0) - latch
    per = (a66 - a34) / 32
    print("the cart's chained routine: 66 halves %d clocks, 34 halves %d: %.0f a half, %.0f set-up (the list's "
          "header made before the timing)" % (a66, a34, per, a66 - 66 * per))
    b66, b33 = m(0xC0) - latch, m(0xD0) - latch
    per3 = (b66 - b33) / 33
    print("the cart's form, three a start (channels 0-5): 66 halves %d clocks, 33 halves %d: %.0f a half, %.0f set-up"
          % (b66, b33, per3, b66 - 66 * per3))
    c66 = m(0xE0) - latch
    print("the same, the data sizes from the list: 66 halves %d clocks: %.0f a run beyond the form above"
          % (c66, (c66 - b66) / 66))
    d66, d34 = m(0xF0) - latch, m(0x100) - latch
    per2 = (d66 - d34) / 32
    print("two a start (channels 0-3), sizes from the list: 66 halves %d clocks, 34 halves %d: %.0f a half, %.0f "
          "set-up" % (d66, d34, per2, d66 - 66 * per2))
    e66, e34 = m(0x110) - latch, m(0x120) - latch
    per2t = (e66 - e34) / 32
    print("two a start, tightened: 66 halves %d clocks, 34 halves %d: %.0f a half, %.0f set-up" % (
        e66, e34, per2t, e66 - 66 * per2t))
    v0, h0, v1, h1 = word(0x50), word(0x52), word(0x54), word(0x56)
    print("vertical blank: the NMI handler's first latch at line %d dot %d; the vblank flag clear at line %d dot %d;"
          " %d clocks between (%.1f lines)" % (v0, h0, v1, h1, clocks(v0, h0, v1, h1), clocks(v0, h0, v1, h1) / LINE))
    c = [word(0x60 + 2 * i) for i in range(5)]
    base = c[0]
    print("active display loop counts with 0, 1, 2, 4, 8 HDMA channels:", c)
    for n, k in zip((1, 2, 4, 8), c[1:]):
        lost = (base - k) / base * 224 * LINE         # clocks taken over the 224 lines (the loop's share)
        print("  %d channels: %.0f clocks a line taken (%.0f a channel a line)" % (n, lost / 224, lost / 224 / n))


if __name__ == "__main__":
    main()
