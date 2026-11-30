#!/usr/bin/env python3
"""poolposts.py -- the held ring's posts per table on the cart, from a pctrace (vbmodel.py's, --lists form): each
entry's table (its hold byte's sequence), its VRAM word read as band table (T2 words $2000-$2FFF, T4 $4000-$4FFF),
place (8 a row of 16 tiles, two tile rows a place row) and half; and each table's game frame (the hand-over's byte 3,
seen when the table is shown).

    python3 tools/snes/analysis/poolposts.py TRACE
"""
import collections
import struct
import sys


def read(path):
    d = open(path, "rb").read()
    rec = 256 + 2048 + 0x440 + 0x480
    i, tail = 0, None
    posts = collections.defaultdict(list)
    gmap = {}
    while i < len(d):
        t, k = struct.unpack_from("<II", d, i)
        i += 8
        if k == 0:
            i += 258
            continue
        ir, r2, cg = d[i:i + 256], d[i + 256:i + 2304], d[i + 2304 + 0x440:i + 2304 + 0x440 + 0x480]
        i += rec
        shown = ir[0xD1]
        gmap.setdefault(shown, []).append(cg[0x400 + 32 * (shown & 1) + 3])
        t2 = ir[0xDA] | ir[0xDB] << 8
        if tail is None:
            tail = t2
        while tail != t2:
            e = r2[8 * (tail & 0xFF):][:8]
            w = e[4] | e[5] << 8
            src = e[0] | e[1] << 8 | e[2] << 16
            seq = ((e[7] & 0x7F) - 1) & 0x7F if e[7] & 0x80 else None
            tab = {2: "T2", 4: "T4"}.get(w >> 12, "T%d" % (w >> 12))
            tile = (w & 0xFFF) >> 4
            place = (tile // 32) * 8 + (tile % 16) // 2
            posts[seq, len(gmap)].append((tab, place, (tile // 16) & 1, src))
            tail = (tail + 1) & 0xFFFF
    return posts, gmap


if __name__ == "__main__":
    posts, gmap = read(sys.argv[1])
    n = collections.Counter()
    for (seq, _), es in posts.items():
        for tab, place, half, src in es:
            n[tab, "Richter" if 24 <= place <= 33 else "pool"] += 1
    print("entries by table and kind:", dict(n))
    ks = sorted(posts, key=lambda k: k[1])[:12]
    for k in ks:
        print(k, len(posts[k]), sorted({(e[0], e[1]) for e in posts[k]})[:8])
