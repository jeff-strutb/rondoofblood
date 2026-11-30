#!/usr/bin/env python3
"""bgdemand.py -- stage 0's background demand measured over a run (ANALYSIS-STAGE0.md section 1.4): per SNES frame the
BG1 map entries that changed (MapBuf), the BG tiles that changed (TileShadow: the PC Engine's tiles $100-$1FF in the
SNES's form), the colours that changed (CgBuf: BG 0-255 bytes, sprites 256-511), raster tables in use (VRaster); over
the run the distinct tiles and palettes the map uses.

    python3 tools/snes/analysis/bgdemand.py A.trc B.trc   (A: trace 410000 2000 3000 2E0; B: trace 426000 2000 400000 200)
"""
import collections
import sys


def main():
    a, b = open(sys.argv[1], "rb"), open(sys.argv[2], "rb")
    na, nb = 0x2000 + 0x2E0, 0x2000 + 0x200
    prev_m = prev_t = prev_c = None
    hist = {k: collections.Counter() for k in ("map", "tiles", "bgcol", "sprcol")}
    tiles_used, pals_used = set(), set()
    raster = frames = 0
    worst = collections.defaultdict(lambda: (0, 0))
    while True:
        ra, rb = a.read(na), b.read(nb)
        if len(ra) < na or len(rb) < nb:
            break
        m, ir = ra[:0x2000], ra[0x2000:]
        t, c = rb[:0x2000], rb[0x2000:]
        frames += 1
        if ir[0x30] != 5:
            prev_m = prev_t = prev_c = None
            continue
        raster += 1 if ir[0x2B4] else 0
        for i in range(0, 0x2000, 2):
            e = m[i] | m[i + 1] << 8
            tiles_used.add(e & 0x3FF)
            pals_used.add(e >> 10 & 7)
        if prev_m is not None:
            dm = sum(1 for i in range(0, 0x2000, 2) if m[i:i + 2] != prev_m[i:i + 2])
            dt = sum(1 for i in range(0, 0x2000, 32) if t[i:i + 32] != prev_t[i:i + 32])
            dbg = sum(1 for i in range(0, 0x100, 2) if c[i:i + 2] != prev_c[i:i + 2])
            dsp = sum(1 for i in range(0x100, 0x200, 2) if c[i:i + 2] != prev_c[i:i + 2])
            for k, v in (("map", dm), ("tiles", dt), ("bgcol", dbg), ("sprcol", dsp)):
                hist[k][v] += 1
                if v > worst[k][0]:
                    worst[k] = (v, frames)
        prev_m, prev_t, prev_c = m, t, c
    n = sum(hist["map"].values())
    print("frames in the stage's mode compared: %d; raster table in use in %d" % (n, raster))
    for k, name, unit in (("map", "BG1 map entries changed", "entries"), ("tiles", "BG tiles changed", "tiles"),
                          ("bgcol", "BG colours changed", "colours"), ("sprcol", "sprite colours changed", "colours")):
        h = hist[k]
        nz = sum(v for x, v in h.items() if x)
        mean = sum(x * v for x, v in h.items()) / max(1, n)
        print("%s: in %d frames (%.1f%%), a frame mean %.2f %s, most %d (frame %d)" % (
            name, nz, 100 * nz / max(1, n), mean, unit, worst[k][0], worst[k][1]))
    print("BG tiles the map names over the run: %d distinct (of 1,024 names); palettes: %s" % (len(tiles_used),
                                                                                           sorted(pals_used)))


if __name__ == "__main__":
    main()
