#!/usr/bin/env python3
"""roomsummary.py [--only K,..] -- for every room roomverify.py has run (build/rooms_run/verify/KEY): the port's stage variables against the original's, the collision map
(TerrainMap) against the original's tile map, the background cell by cell (cellcheck.py), and roomverify's picture result. One line a room."""
import os, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cellcheck
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
M = os.path.join(TOP, "build/snes/measure")
V = os.path.join(TOP, "build/rooms_run", os.environ.get("ROOMS_VERIFY", "verify"))
only = sys.argv[sys.argv.index("--only") + 1].split(",") if "--only" in sys.argv else None
tot = [0, 0, 0]
for k in sorted(os.listdir(V)):
    if not re.match(r"^[0-9A-F]{2}_\d_[0-9A-F]{2}$", k) or (only and k not in only):
        continue
    L = "room" if os.path.exists(os.path.join(M, "room_" + k, "room.video")) else "entered"
    try:
        pv = os.path.join(M, "room_" + k, L + ".video")
        sv = os.path.join(V, k, L + ".video")
        sb = open(os.path.join(V, k, L + ".bwram"), "rb").read()
        ir = open(os.path.join(V, k, L + ".iram"), "rb").read()
        ram = open(os.path.join(M, "room_" + k, L + ".ram"), "rb").read()[32 * 8192:33 * 8192]
    except FileNotFoundError:
        print(k, "no run"); continue
    vars_ = "mode %d/%d" % (ir[0x30], ir[0x31]) + ("" if (ram[0x81], ram[0x82], ram[0x83]) == (ir[0x81], ir[0x82], ir[0x83]) else " VARS(%02X.%02X.%02X vs %02X.%02X.%02X)" % (ram[0x81], ram[0x82], ram[0x83], ir[0x81], ir[0x82], ir[0x83]))
    pce = struct.unpack_from("<4096H", open(pv, "rb").read(), 0)
    ter = struct.unpack_from("<4096H", sb, 0x24000)
    blank = (0, 0x110)
    tn = te = 0
    for i in range(4096):
        if pce[i] in blank and ter[i] in blank:
            continue
        tn += 1
        te += pce[i] == ter[i]
    snes, base = cellcheck.snes_cells(sv, 0x3000 if k.startswith("00_") else None)
    n, same, diff = cellcheck.compare(cellcheck.pce_cells(pv), snes)
    pic = open(os.path.join(V, k, "result.txt")).read().strip().split(": ", 1)[1] if os.path.exists(os.path.join(V, k, "result.txt")) else "?"
    print("%s %-22s collision %4d/%4d   cells %4d/%4d   picture: %s" % (k, vars_, te, tn, same, n, pic))
    tot[0] += n; tot[1] += same
