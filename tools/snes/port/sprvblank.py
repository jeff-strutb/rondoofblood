#!/usr/bin/env python3
"""sprvblank.py -- the S-CPU vertical blank step by step (PLAN 4c), from a `ncart.py --diag` cart traced with snesbox
`trace nl 7F0000 400 3000 20` (NmiLines: V and H at each VMark). Lines of 1,364 master clocks from line 225; each step
includes one VMark (~0.77 line, the "VMark itself" row).

    python3 tools/snes/port/sprvblank.py TRACE
"""
import sys, collections
d = open(sys.argv[1], 'rb').read(); n = 0x420
def t(blk, s):
    v = blk[s] | blk[s + 1] << 8; h = blk[32 + s] | blk[33 + s] << 8
    return (v - 225 if v >= 200 else v + 262 - 225) + h / 341.0
seen = set(); dur = collections.defaultdict(list); cnt = collections.Counter(); blocks = 0
for f in range(len(d) // n):
    r = d[f * n:f * n + 0x400]
    for b in range(16):
        blk = bytes(r[64 * b:64 * b + 64])
        if blk in seen: continue
        seen.add(blk); blocks += 1
        T = {s: t(blk, s) for s in range(0, 32, 2)}
        dur['entry (line 225 = 0)'].append(T[0]); dur['VMark itself'].append(T[16] - T[0])
        if T[16] <= T[18] <= T[20] <= T[22] <= T[2]:
            cnt['new table'] += 1
            dur['OAM 544 B'].append(T[18] - T[16]); dur['sprite colours'].append(T[20] - T[18])
            dur['slots'].append(T[22] - T[20]); dur['hand-over rest'].append(T[2] - T[22])
        else:
            dur['no new table'].append(T[2] - T[16])
        if T[2] <= T[24] <= T[14] <= T[4] <= T[6]:
            cnt['frame ready'] += 1
            dur['background colours'].append(T[24] - T[2]); dur['map'].append(T[14] - T[24])
            dur['raster (HDMA tables)'].append(T[4] - T[14]); dur['registers'].append(T[6] - T[4])
        dur['ring'].append(T[10] - T[6]); dur['background uploads'].append(T[12] - T[10])
        dur['left to line 262'].append(37 - T[12])
print("vertical blanks", blocks, dict(cnt))
for k, v in dur.items():
    v = sorted(v); print("%-22s median %5.2f  p90 %5.2f  max %5.2f lines  (%d)" % (k, v[len(v) // 2], v[int(.9 * len(v))], v[-1], len(v)))
