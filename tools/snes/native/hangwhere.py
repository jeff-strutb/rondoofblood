#!/usr/bin/env python3
"""hangwhere.py KEY -- rerun roomverify's script for room KEY (build/rooms_run/verify/KEY/run.txt) with an SA-1 trace of 3 frames at its end and name the routines the SA-1 spends them in."""
import collections, os, re, struct, subprocess, sys, bisect
TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
k = sys.argv[1]
d = os.path.join(TOP, "build", "rooms_run", "verify", k)
s = open(os.path.join(d, "run.txt")).read() + "sa1trace on\nwait 3\nsa1trace hang\n"
open(os.path.join(d, "hang.txt"), "w").write(s)
subprocess.run([os.path.join(TOP, "build/snes/tools/snesbox"), "--core", os.path.join(TOP, "tools/toolchains/bsnes/bsnes_libretro.dylib"), "--rom", "rondo.sfc",
                "--script", "hang.txt", "--out", "."], cwd=d, capture_output=True, timeout=900)
t = open(os.path.join(d, "hang.sa1"), "rb").read()
n = len(t) // 8
pcs = [struct.unpack_from("<I", t, 8 * i)[0] & 0x0FFFFFFF for i in range(n)]
syms = []
for ln in open(os.path.join(TOP, "build/snes/rondo.sym")):
    m = re.match(r"^([0-9A-Fa-f]{2}):([0-9A-Fa-f]{4})\s+(\S+)", ln)
    if m:
        syms.append((int(m.group(1) + m.group(2), 16), m.group(3)))
syms.sort()
keys = [x[0] for x in syms]
def nm(a):
    i = bisect.bisect_right(keys, a) - 1
    return "%s+%x" % (syms[i][1], a - syms[i][0]) if i >= 0 else "?"
c = collections.Counter(nm(p).split("+")[0] for p in pcs)
print(k, n, "instructions; routines:", c.most_common(8))
