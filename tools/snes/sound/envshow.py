#!/usr/bin/env python3
"""envshow.py RUN ITEM [WIN_MS] [FROM_S] [TO_S]: the two recordings' RMS in dBFS by window, side by side (VERIFICATION).
RUN is a directory under build/snes/sndruns (written by sndcmp.py); ITEM its items.csv name."""
import array, math, os, sys
TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
run, item = sys.argv[1], sys.argv[2]
win = float(sys.argv[3]) / 1000 if len(sys.argv) > 3 else 0.05
t0 = float(sys.argv[4]) if len(sys.argv) > 4 else 0
t1 = float(sys.argv[5]) if len(sys.argv) > 5 else 99
d = os.path.join(TOP, "build", "snes", "sndruns", run)
row = [l.split(",") for l in open(os.path.join(d, "items.csv")).read().split() if l.startswith(item + ",")][0]
sa, sb, secs = int(row[1]), int(row[2]), min(float(row[3]), t1)
def load(p, rate, start):
    f = open(p, "rb"); f.seek(start * 4); n = int((secs + 0.1) * rate)
    a = array.array("h"); a.frombytes(f.read(n * 4)); return a
A = load(os.path.join(d, "pce", "audio.raw"), 44100, sa); B = load(os.path.join(d, "snes", "audio.raw"), 48000, sb)
def rms(a, rate, t):
    i = int(t * rate); n = int(win * rate); seg = a[2 * i:2 * (i + n):2]
    if not seg: return -99
    r = math.sqrt(sum(x * x for x in seg) / len(seg)) / 32768
    return 20 * math.log10(r) if r > 1e-5 else -99
t = t0
while t < secs:
    print("%6.3f %7.1f %7.1f" % (t, rms(A, 44100, t), rms(B, 48000, t)))
    t += win
