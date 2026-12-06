#!/usr/bin/env python3
"""obj_prof.py -- the SA-1 cycles of the sprite pass by routine, from a snesbox `sa1trace` (tools/snes/snesbox/snesbox.c).

    python3 tools/snes/engine/obj_prof.py TRACE.sa1 SYM [--root Sa1GameFrame] [--frames N] [--top 40] [--group PREFIX,...]

TRACE is the 8-byte records snesbox writes (u32 program counter with flags in bits 29-31, u32 SA-1 clocks counted before the instruction).
SYM is build/snes/rondo.sym ("bank:address name"). A frame runs from one visit of the root label to the next. Each instruction's clocks (the next
record's count less its own) go to the nearest label at or below its address in its bank (a routine's local labels are not in the symbol file, so
a routine's cost is the cost of the label it sits under); `calls` counts visits to the label's own address. --group lists name prefixes whose
costs are also summed under one name (the sprite pass's file groups).
"""
import argparse
import bisect
import struct
import sys
from collections import defaultdict


def load_sym(path):
    items = []
    for ln in open(path):
        if ln.startswith(";") or not ln.strip():
            continue
        a, n = ln.split()[:2]
        b, o = a.split(":")
        items.append((int(b, 16), int(o, 16), n))
    return items


IDLE_PCS = set(range(0x81D0, 0x81DA))      # the SA-1's main loop waits here between game frames (kernel_sa1_start.s)
ALIASES = [("ObjLR_", "ObjLineRule*"), ("ObjBO_", "ObjBuildOam*"), ("ObjPalW", "ObjPalWrite*")]


def alias(nm):
    for pre, to in ALIASES:
        if nm.startswith(pre):
            return to
    return nm


def norm(bank, off):
    """The SA-1 sees ROM at $00-$3F:8000-FFFF and the mirrors $80-$BF, $C0-$FF; the symbol file is in one of them: compare by (bank & $3F, off) for
    the 8000-FFFF windows, and as is below."""
    if off >= 0x8000:
        return ((bank & 0x3F) << 16) | off
    return (bank << 16) | off


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("trace")
    ap.add_argument("sym")
    ap.add_argument("--root", default="Sa1GameFrame")
    ap.add_argument("--frames", type=int, default=0)
    ap.add_argument("--top", type=int, default=40)
    ap.add_argument("--group", default="")
    ap.add_argument("--perframe", action="store_true")
    a = ap.parse_args()
    syms = load_sym(a.sym)
    keys = sorted(((norm(b, o), n) for b, o, n in syms), key=lambda t: t[0])
    ks = [k for k, _ in keys]
    names = [n for _, n in keys]
    root = [k for k, n in keys if n == a.root]
    if not root:
        sys.exit("no root label " + a.root)
    root = root[0]
    data = open(a.trace, "rb").read()
    n = len(data) // 8
    recs = struct.unpack("<%dI" % (2 * n), data[:n * 8])
    pcs = recs[0::2]
    clk = recs[1::2]
    groups = [g for g in a.group.split(",") if g]
    # frames
    starts = []
    for i in range(n):
        if (pcs[i] & 0x00FFFFFF) != 0 and norm((pcs[i] >> 16) & 0xFF, pcs[i] & 0xFFFF) == root and not (pcs[i] & 0xE0000000):
            starts.append(i)
    if len(starts) < 2:
        sys.exit("fewer than two frames in the trace (%d records, %d root visits)" % (n, len(starts)))
    frames = list(zip(starts, starts[1:]))
    if a.frames:
        frames = frames[:a.frames]
    cache = {}

    def sym_of(pc):
        k = norm((pc >> 16) & 0xFF, pc & 0xFFFF)
        r = cache.get(k)
        if r is None:
            j = bisect.bisect_right(ks, k) - 1
            r = j if j >= 0 and (ks[j] >> 16) == (k >> 16) else -1
            cache[k] = r
        return r

    tot = defaultdict(int)
    calls = defaultdict(int)
    perframe = []
    for f0, f1 in frames:
        ft = 0
        for i in range(f0, f1):
            if pcs[i] & 0xE0000000:
                continue
            d = (clk[i + 1] - clk[i]) & 0xFFFFFFFF if i + 1 < n else 0
            j = sym_of(pcs[i])
            nm = names[j] if j >= 0 else "?"
            if (pcs[i] & 0xFFFF) in IDLE_PCS:
                tot["IDLE (SA-1 waits for the next frame)"] += d
                continue
            nm = alias(nm)
            tot[nm] += d
            ft += d
            if j >= 0 and norm((pcs[i] >> 16) & 0xFF, pcs[i] & 0xFFFF) == ks[j]:
                calls[nm] += 1
        perframe.append(ft)
    nf = len(frames)
    print("frames %d; clocks per frame: mean %.0f min %d max %d" % (nf, sum(perframe) / nf, min(perframe), max(perframe)))
    if a.perframe:
        print("per frame:", perframe)
    rows = sorted(tot.items(), key=lambda t: -t[1])[:a.top]
    print("%-34s %10s %8s" % ("routine (label)", "clk/frame", "calls/f"))
    for nm, t in rows:
        print("%-34s %10.0f %8.2f" % (nm, t / nf, calls[nm] / nf))
    for g in groups:
        t = sum(v for k, v in tot.items() if k.startswith(g))
        c = sum(v for k, v in calls.items() if k.startswith(g))
        print("GROUP %-28s %10.0f %8.2f" % (g, t / nf, c / nf))


if __name__ == "__main__":
    main()
