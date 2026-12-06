#!/usr/bin/env python3
"""cdexact.py PCE_RUN_DIR TRACK_PCM [MARK] [SECONDS]: whether the original's CD output (pce_audio.c's audio.raw, after the
mark MARK) is the MSU-1 track's samples at half level (the emulator's CD gain 0.5), and where it starts (VERIFICATION)."""
import array, sys
d, pcm = sys.argv[1], sys.argv[2]
mark = sys.argv[3] if len(sys.argv) > 3 else None
secs = float(sys.argv[4]) if len(sys.argv) > 4 else 10
a = array.array("h"); a.frombytes(open(d + "/audio.raw", "rb").read())
marks = [l.split(",") for l in open(d + "/marks.csv").read().split("\n")[1:] if l]
s = int([m for m in marks if (mark is None or m[0] == mark)][-1 if mark is None else 0][2])
p = array.array("h"); p.frombytes(open(pcm, "rb").read()[8:])
n = int(secs * 44100)
A = a[2 * s:2 * (s + n)]
# a stretch of the PCE output that is loud, then every lag within +-3000 samples of the first match
i = next(k for k in range(0, len(A) - 4000, 2) if abs(A[k]) > 400)
probe = A[i + 2000:i + 2000 + 400]       # interleaved L/R
best = None
for lag in range(-6000, 6000, 2):
    q = 2 * ((i + 2000) // 2) + lag
    seg = p[q:q + 400]
    if len(seg) < 400 or q < 0: continue
    e = sum(abs(probe[k] - (seg[k] >> 1)) for k in range(0, 400, 3))
    if best is None or e < best[0]: best = (e, q // 2 - (i + 2000) // 2)
print("pce start offset in samples (pcm index - pce index):", best[1], "residual abs sum on 134 probes", best[0])
off = 2 * best[1]
bad = 0; maxd = 0; total = 0
for k in range(2 * 2000, min(len(A), len(p) - off, 2 * n) - 2, 1):
    j = k + off
    if j < 0 or j >= len(p): continue
    dd = abs(A[k] - (p[j] >> 1)); total += 1
    if dd > maxd: maxd = dd
    if dd > 1: bad += 1
print("compared %d samples: max |pce - pcm/2| = %d, samples differing by more than 1: %d" % (total, maxd, bad))
