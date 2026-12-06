#!/usr/bin/env python3
"""cgcheck.py KEY -- for one roomverify.py room: each original background entry the stage uses (rooms.stage_cgram), the original's colour in its dump and the port's CGRAM
entry's colour (SNES form by the port's colour rule), listing the entries that differ."""
import os, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(TOP, "tools", "snes"))
import rooms
import cellcheck
k = sys.argv[1]
st = int(k[:2], 16)
ch = 0
cg = rooms.stage_cgram(st, ch)
p = open(os.path.join(TOP, "build/snes/measure/room_" + k, "room.video"), "rb").read()
q = open(os.path.join(TOP, "build/rooms_run", os.environ.get("ROOMS_VERIFY", "verify"), k, "room.video"), "rb").read()
vce = lambda e: cellcheck.snes_colour((p[cellcheck.PALETTE_AT + 2 * e] | p[cellcheck.PALETTE_AT + 2 * e + 1] << 8) & 0x1FF)
port = struct.unpack_from("<256H", q, 65536 + 544)
bad = [(e, c, vce(e), port[c]) for e, c in sorted(cg.items()) if vce(e) != port[c]]
print(k, "entries", len(cg), "differ", len(bad), "backdrop pce %04x port %04x" % (vce(0), port[0]))
for e, c, a, b in bad[:40]:
    print("  orig %02x (pal %d idx %d) -> CGRAM %3d: pce %04x port %04x" % (e, e >> 4, e & 15, c, a, b))
