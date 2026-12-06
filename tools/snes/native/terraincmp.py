#!/usr/bin/env python3
"""terraincmp.py PCE.video SNES.bwram -- the game's collision map (TerrainMap, $42:4000, 64 x 64 words in the original's form) against the original's own tile map (its video memory
words $0000-$0FFF): where the port's draws asked for different blocks than the original's."""
import struct, sys
v = struct.unpack_from("<4096H", open(sys.argv[1], "rb").read(), 0)
t = struct.unpack_from("<4096H", open(sys.argv[2], "rb").read(), 0x24000)
blank = {0, 0x0110}
n = same = pb = tb = diff = 0
for i in range(4096):
    a, b = v[i], t[i]
    if a in blank and b in blank:
        continue
    n += 1
    if a == b:
        same += 1
    elif a in blank:
        pb += 1
    elif b in blank:
        tb += 1
    else:
        diff += 1
print("cells either side drawn %d: equal %d; original drawn / port blank %d; port drawn / original blank %d; both, different %d" % (n, same, tb, pb, diff))
