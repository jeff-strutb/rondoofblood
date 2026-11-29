#!/usr/bin/env python3
"""sprnorec.py -- the objects drawn with no metasprite over a snesbox trace (PLAN 4c), split by whether the C draws any
of their parts (sprwriter.py), and the game frames of those it draws.

    python3 tools/snes/port/sprnorec.py TRACE     (snesbox: trace NAME 402A10 5E0 3000 424)
"""
import sys, collections
sys.path.insert(0, 'tools/snes/port'); import sprwriter as W
d = open(sys.argv[1], 'rb').read(); n = 0x5E0 + 0x424
rom = open("build/snes/native/rondo-native.sfc", "rb").read()
sym = {l.split()[0]: int(l.split()[2][1:], 16) for l in open("build/snes/native/sprdata.inc") if "=" in l}
R = lambda a, k: rom[((a >> 16) - 0xC0) << 16 | a & 0xFFFF:][:k]
p24 = lambda b: b[0] | b[1] << 8 | b[2] << 16
lp = W.V.word(0x81B5); order = [W.V.byte(lp + i) for i in range(0x58)]
c = collections.Counter(); shown = collections.Counter()
for f in range(len(d) // n):
    r = d[f * n:(f + 1) * n]; ob, ir = r[:0x5E0], r[0x5E0:]
    if not (ir[0x2D8] | ir[0x2D9] << 8): continue        # SprGOn: the game's frames only
    state = p24(ir[0x421:0x424])
    game = bytearray(0xC000); game[0xA10:0xA10 + 0x5E0] = ob
    vis = {e["slot"] for e in W.write(bytes(game), ir, budget=10 ** 6) if not e.get("bad")}
    for obj in order:
        st, fr = ob[obj], ob[0x58 + obj]
        if not fr: continue
        if st >= 9: miss = True
        else:
            tab = p24(R(state + (0 if st == 5 else 3), 3)) if st in (5, 6) else p24(R(sym["SdSets"] + 3 * st, 3))
            miss = not tab or not p24(R(tab + 3 * fr, 3))
        if miss:
            c["miss"] += 1
            if obj in vis: shown[(obj, st, fr)] += 1
print(c, "of them with a part the C shows:", sum(shown.values()), shown.most_common(15))
gs = collections.Counter()
for f in range(len(d) // n):
    r = d[f * n:(f + 1) * n]; ob, ir = r[:0x5E0], r[0x5E0:]
    if not (ir[0x2D8] | ir[0x2D9] << 8): continue
    state = p24(ir[0x421:0x424]); g = ir[0x2D6] | ir[0x2D7] << 8
    game = bytearray(0xC000); game[0xA10:0xA10 + 0x5E0] = ob
    vis = {e["slot"] for e in W.write(bytes(game), ir, budget=10 ** 6) if not e.get("bad")}
    for obj in vis:
        st, fr = ob[obj], ob[0x58 + obj]
        if st in (5, 6):
            tab = p24(R(state + (0 if st == 5 else 3), 3))
            if not tab or not p24(R(tab + 3 * fr, 3)): gs[g] += 1
ks = sorted(gs); runs = []
for g in ks:
    if runs and g <= runs[-1][1] + 2: runs[-1][1] = g; runs[-1][2] += gs[g]
    else: runs.append([g, g, gs[g]])
print("g runs:", runs)
