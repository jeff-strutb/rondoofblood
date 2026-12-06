#!/usr/bin/env python3
"""cdloop.py NAME TRACKS...: each game CD track played repeating (CdPlayRepeat) on the original for its whole length and a few
seconds past it; the period of the repeat measured and set against the MSU-1 track's length (VERIFICATION)."""
import array, math, os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import sndcmp as S
name = sys.argv[1]
tracks = [int(x) for x in sys.argv[2:]] or list(range(20))
S.build_tools()
d = os.path.join(S.RUNS, name)
os.makedirs(d, exist_ok=True)
lines = []
lens = {}
for t in tracks:
    size = os.path.getsize(os.path.join(S.TOP, "build", "snes", "rondo-%d.pcm" % (t + 1)))
    lens[t] = (size - 8) / 4 / 44100.0
    lines += ["load %s" % S.PCE_STATE, "wait 5", "call E018", "call 4393 FF", "wait 20", "mark t%02d" % t, "call 6F4D %02X" % t,
              "wait %d" % int((lens[t] + 6) * S.PCE_FPS + 1)]
open(os.path.join(d, "pce.txt"), "w").write("\n".join(lines) + "\n")
S.pce(os.path.join(d, "pce.txt"), os.path.join(d, "pce"), timeout=3600)
a = array.array("h"); a.frombytes(open(os.path.join(d, "pce", "audio.raw"), "rb").read())
marks = {l.split(",")[0]: int(l.split(",")[2]) for l in open(os.path.join(d, "pce", "marks.csv")).read().split("\n")[1:] if l}
def env(start, n, hop=441):   # 10 ms RMS of the left channel
    out = []
    for i in range(n):
        seg = a[2 * (start + i * hop):2 * (start + (i + 1) * hop):2]
        out.append(math.sqrt(sum(x * x for x in seg) / max(1, len(seg))))
    return out
for t in tracks:
    s = marks["t%02d" % t]
    L = lens[t]
    # the play starts a short time after the mark: the first 10 ms window above 50 rms
    e0 = env(s, 300)
    first = next(i for i, v in enumerate(e0) if v > 50)
    start = s + first * 441
    ref = env(start, 500)                     # 5 s from the first sound
    best = None
    n_lo, n_hi = int((L - 2.5) * 100), int((L + 2.5) * 100)
    cand = env(start + n_lo * 441, n_hi - n_lo + 500)
    for lag in range(0, n_hi - n_lo):
        c = sum((ref[k] - cand[lag + k]) ** 2 for k in range(0, 500, 2))
        if best is None or c < best[0]: best = (c, lag)
    period = (n_lo + best[1]) / 100.0
    print("t%02d  MSU-1 track %.3f s   repeat period of the original (10 ms): %.2f s   difference %+.2f s" % (t, L, period, period - L))
