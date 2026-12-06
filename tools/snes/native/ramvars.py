#!/usr/bin/env python3
"""ramvars.py KEY -- the original's and the port's stage variables side by side for one roomverify.py room (stage, step, entry, camera, player)."""
import os, sys
TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
k = sys.argv[1]
m = os.path.join(TOP, "build/snes/measure/room_" + k)
v = os.path.join(TOP, "build/rooms_run/verify", k)
L = "room" if os.path.exists(os.path.join(m, "room.ram")) else "entered"
ram = open(os.path.join(m, L + ".ram"), "rb").read()[32 * 8192:32 * 8192 + 8192]
ir = open(os.path.join(v, L + ".iram"), "rb").read()
bw = open(os.path.join(v, L + ".bwram"), "rb").read()
P = lambda a: ram[a - 0x2000]
S = lambda a: ir[a - 0x3000]                # the base RAM page $2000-$30FF is the direct page: PCE $20xx = SNES $30xx
W = lambda o: bw[o - 0x6000 + 0x0000]       # BW-RAM bank $40 window $6000-$7FFF
print("PCE : stage %02X step %02X entry %02X mode %02X sub %02X" % (P(0x2081), P(0x2082), P(0x2083), P(0x2030), P(0x2031)))
print("SNES: stage %02X step %02X entry %02X mode %02X sub %02X" % (S(0x3081), S(0x3082), S(0x3083), S(0x3030), S(0x3031)))
# scroll words: PCE ScrollXLo $3E08 / ScrollXHiScreen $3E96, ScrollYLo $3E20 / ScrollYHiScreen $3E8E ; SNES ScrollX $7018 (word), ScrollY $7030, ScrollXHiScreen $7068, ScrollYHiScreen $7060
print("PCE : scroll X %04X Y %04X" % (P(0x3E96) * 256 + P(0x3E08), P(0x3E8E) * 256 + P(0x3E20)))
print("SNES: scroll X %04X Y %04X" % (W(0x7068) * 256 + W(0x7018), W(0x7060) * 256 + W(0x7030)))
