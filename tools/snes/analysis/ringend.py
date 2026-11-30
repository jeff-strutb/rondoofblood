#!/usr/bin/env python3
"""ringend.py -- where the ring ends in each vertical blank (ANALYSIS-STAGE0.md 3.4), from a per-instruction trace
(snesbox-trace cputrace): the NMI handler's first instruction is line 225 dot 52 (costs.py); the ring's end the clock
at which SprRing returns; display on or forced blank by SprLineOk's INIDISP test (its BMI's next instruction).

    python3 tools/snes/analysis/ringend.py TRACE.ct [LBL]
"""
import struct
import sys

LINE = 1364
START = 225 + 52 * 4 / LINE


def main():
    lbl = {l.split()[2]: int(l.split()[1], 16) for l in open(sys.argv[2] if len(sys.argv) > 2 else
                                                              "build/snes/native/cart.lbl") if len(l.split()) == 3}
    nmi, ring, late = lbl[".Nmi"], lbl[".SprRing"], lbl[".SprLate"]
    rom = open("build/snes/native/rondo-native.sfc", "rb").read()
    lineok = lbl.get(".SprLineOk", late)
    # the INIDISP test: SprLineOk's LDA $3220 / BMI, or in the tight form SprRing's first LDA $3220 / BPL (taken: on)
    if ".SprLineOk" in lbl:
        test, forced_if = lineok + 5, lambda nxt, lo: nxt != lo + 2
    else:
        test = next(lo + 3 for lo in range(ring, late) if rom[lo:lo + 4] == bytes([0xAD, 0x20, 0x32, 0x10]))
        forced_if = lambda nxt, lo: nxt == lo + 2
    starts = {lo for lo in range(ring, late) if rom[lo] == 0x8D and rom[lo + 1] == 0x0B and rom[lo + 2] == 0x42}
    d = open(sys.argv[1], "rb").read()
    ins = [struct.unpack_from("<II", d, i) for i in range(0, len(d), 8)]
    vb = []
    cur = None
    for i, (t, pc) in enumerate(ins):
        lo = pc & 0xFFFF
        if lo == nmi and (pc >> 16) & 0x7F == 0x40:      # the handler in bank $C0 (FastROM), after the vector's JML
            cur = {"t0": t, "end": None, "forced": None, "loads": 0, "dma": None}
            vb.append(cur)
        if cur is None:
            continue
        if ring <= lo < late and (pc >> 16) & 0x7F == 0x40:
            nxt = ins[i + 1] if i + 1 < len(ins) else (t, 0)
            cur["end"] = nxt[0]
            if i >= 1 and (ins[i - 1][1] & 0xFFFF) in starts:   # the instruction after a STA $420B: its DMA ends here
                cur["dma"] = nxt[0]
            if lo == test:                        # the branch on INIDISP's bit 7
                cur["forced"] = forced_if(nxt[1] & 0xFFFF, lo)
    on = [v for v in vb if v["end"] and v["forced"] is False]
    off = [v for v in vb if v["end"] and v["forced"]]
    line = lambda v, k: START + (v[k] - v["t0"]) / LINE
    for name, vs in (("display on", on), ("forced blank", off)):
        if vs:
            ls = sorted(line(v, "end") for v in vs)
            ds = sorted(line(v, "dma") for v in vs if v["dma"])
            print("%s: %d vertical blanks with the ring checked; SprRing returns at line median %.1f, 99th percentile "
                  "%.1f, latest %.1f; its last DMA ends at line median %.1f, 99th percentile %.1f, latest %.1f (262 = "
                  "the next frame's start)" % (name, len(ls), ls[len(ls) // 2], ls[int(.99 * len(ls))], ls[-1],
                                                ds[len(ds) // 2], ds[int(.99 * len(ds))], ds[-1]))


if __name__ == "__main__":
    main()
