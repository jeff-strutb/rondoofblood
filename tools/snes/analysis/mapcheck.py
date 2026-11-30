#!/usr/bin/env python3
"""mapcheck.py -- BG1's SNES map compared between portcheck's two carts, by game frame.

    python3 tools/snes/analysis/mapcheck.py WORK [--frames N] [--region ADDR LEN]

WORK is a portcheck.py directory (its base and step carts built). Each cart runs portcheck's whip input with a trace
of the zero page and MapCol (BG1's map by columns, $41:6000, 8 KB) after every frame; the maps are compared at the
game frames both reach between frames (zGameMode 5, zFrameBusy 0). Reported: the game frames compared, those whose
maps differ, and the first difference's cell (column, row) and entries. --region compares another BW-RAM region
instead (hex SNES address and length; e.g. 400000 200: CgBuf, the colours), its first differing word by offset.
"""
import os
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import portcheck

REGION = (0x416000, 0x2000)


def run(work, cart, frames):
    at, n = REGION
    d = os.path.join(work, "map_%06X_%s" % (at, cart))
    os.makedirs(d, exist_ok=True)
    lines = ["trace map 3000 100 %X %X" % (at, n)]
    lines += ["padgame %d %d Y" % (g, g + 4) for g in range(1715, 1715 + 20 * 400, 20)]
    lines.append("wait %d" % frames)
    sc = os.path.join(d, "script.txt")
    open(sc, "w").write("\n".join(lines) + "\n")
    subprocess.run("perl -e 'alarm 1500; exec @ARGV' %s --core %s --rom %s --script %s --out %s > %s 2>&1" % (
        os.path.join(work, "snesbox"), portcheck.CORE, os.path.join(work, cart, "rondo-native.sfc"), sc, d,
        os.path.join(d, "log.txt")), shell=True, check=True)
    data = open(os.path.join(d, "map.trc"), "rb").read()
    N = 0x100 + n
    out, g, tick = {}, -1, 0
    for f in range(len(data) // N):
        z = data[f * N:f * N + 0x100]
        if z[0x30] != 5:
            g = -1
            continue
        g = 0 if g < 0 else g + ((z[0x32] - tick) & 0xFF)
        tick = z[0x32]
        if z[0x33] == 0:
            out.setdefault(g, data[f * N + 0x100:(f + 1) * N])
    return out


def main():
    work = os.path.abspath(sys.argv[1])
    global REGION
    frames = int(sys.argv[sys.argv.index("--frames") + 1]) if "--frames" in sys.argv else 3000
    if "--region" in sys.argv:
        i = sys.argv.index("--region")
        REGION = (int(sys.argv[i + 1], 16), int(sys.argv[i + 2], 16))
    a, b = run(work, "base", frames), run(work, "step", frames)
    gs = sorted(set(a) & set(b))
    bad = [g for g in gs if a[g] != b[g]]
    print("$%06X+$%X: %d game frames compared; differing: %d" % (REGION[0], REGION[1], len(gs), len(bad)))
    if bad:
        g = bad[0]
        for i in range(0, REGION[1], 2):
            if a[g][i:i + 2] != b[g][i:i + 2]:
                print("  first at g%d: offset $%04X (map: column %d row %d): base $%04X step $%04X" % (
                    g, i, i // 128, (i % 128) // 2, struct.unpack_from("<H", a[g], i)[0],
                    struct.unpack_from("<H", b[g], i)[0]))
                break
    return 0


if __name__ == "__main__":
    sys.exit(main())
