#!/usr/bin/env python3
"""sprram.py -- game RAM by game frame, one cart against another (PLAN 4c): two snesbox traces of
`trace NAME 402000 C000 3000 800`, the addresses that differ and from which game frame.

    python3 tools/snes/port/sprram.py OLD.trc NEW.trc
"""
import sys, collections
n = 0xC000 + 0x800
def frames(path):
    f = open(path, 'rb'); last = g = tick = None; out = {}
    while True:
        r = f.read(n)
        if len(r) < n: return out
        bw, ir = r[:0xC000], r[0xC000:]
        sa = ir[0x210] | ir[0x211] << 8
        if sa == last or ir[0x207]: continue
        last = sa
        if ir[0x30] != 0x05: g = None; continue
        t = ir[0x32]; g = 0 if g is None else g + ((t - tick) & 0xFF); tick = t
        out[g] = (bytes(ir[:0x200]), bytes(bw))
A = frames(sys.argv[1]); B = frames(sys.argv[2])
common = sorted(set(A) & set(B)); print("game frames: old %d new %d common %d" % (len(A), len(B), len(common)))
diff = collections.Counter(); first = {}
for g in common:
    (ia, ba), (ib, bb) = A[g], B[g]
    for k in range(0x200):
        if ia[k] != ib[k]: a = 0x2000 + k; diff[a] += 1; first.setdefault(a, g)
    if ba != bb:
        for k in range(0xC000):
            if ba[k] != bb[k]: a = 0x2000 + k; diff[a] += 1; first.setdefault(a, g)
print("addresses differing:", len(diff))
runs = []
for a in sorted(diff):
    if runs and a == runs[-1][1] + 1: runs[-1][1] = a; runs[-1][2] = max(runs[-1][2], diff[a]); runs[-1][3] = min(runs[-1][3], first[a])
    else: runs.append([a, a, diff[a], first[a]])
for a, b, c, f in runs: print("$%04X-$%04X frames %d first g %d" % (a, b, c, f))
