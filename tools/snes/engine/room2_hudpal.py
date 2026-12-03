#!/usr/bin/env python3
"""room2_hudpal.py -- how many BG palettes the HUD needs when its graphics are packed by colour, jointly (analysis, needs the z3 solver; not a build step).

    python3 tools/snes/engine/room2_hudpal.py NP        (NOBOSS=1 leaves the boss gauge out)

Model: tokens are colour values (an entry a colour script writes, 122 123 127, is its own token). Tiles: every core HUD cell (base picture plus every pixel a digit or
the health bar patch can write), every boss gauge cell (all levels), and, per item state (14 states and "none"), the item box's region cells (frame + icon + the
entries the core's patches write in them). A tile lives in one palette holding all its tokens. A token that static tiles (core, boss) use has the same place in every
state; the entries the core's patches write (footprint entries) are in the same place wherever they appear (the patches carry position numbers); region tiles may
add tokens of their own per state. At most 15 tokens a palette. The solver says whether NP palettes hold all 15 states.
Result (see room2_NOTES.txt): 2 palettes: no (state (0,13) already fails: static tokens 21, a region tile needs 10); 3: only without the boss gauge (14 states + Maria's 113);
with the boss gauge 3 fail from state (0,18) on; 4: all 15 states including Maria's frame 113. The HUD as built (palettes 7 core, 6 and 5 items, 4 boss) is that minimum.
"""
sys.path.insert(0,'tools/snes/engine'); sys.path.insert(0,'tools/snes/assets')
import hud2_build as H, background
import itertools, os, sys
from z3 import *
t=H.Tool(H.DUMP); t._section={}
b=t.build_boss()
core={e:t.val(e) for e in t.pos7}
def tokv(e): return ('F',e) if e in t.fixed else ('C',core[e])
# core cell needs
cells_core={}
for k,e in t.base.items():
    cells_core.setdefault((k[0]//8,k[1]//8),set()).add(tokv(e))
for c,es in t.cell_fixed.items():
    cells_core.setdefault(c,set()).update(tokv(e) for e in es)
region=set()
icons=[]
for st in H.ITEM_STATES:
    icon,colours=t.item_canvas(*st); icons.append((st,icon,colours)); region|={(x//8,y//8) for x,y in icon}
region=sorted(region)
statictiles=[ ('core',c,s) for c,s in cells_core.items() if c not in region]

for c,need in b['cell_need'].items():
    statictiles.append(('boss',c,{('C',v) for v in need}))
# states
states=[]
none_tiles=[('none',c,cells_core.get(c,set())) for c in region if cells_core.get(c)]
states.append(('none',none_tiles))
for st,icon,colours in icons:
    canvas=dict(t.base)
    for k,e in icon.items(): canvas[k]=e
    iconset=set(icon.values())
    def tok(e,colours=colours,iconset=iconset):
        if e in t.fixed: return ('F',e)
        c=(colours if e in iconset else t.colours)[256+e[0]*16+e[1]] or 0
        return ('C',background.snes_colour(c))
    tiles=[]
    for c in region:
        ss={tok(canvas[(c[0]*8+x,c[1]*8+y)]) for x in range(8) for y in range(8) if canvas.get((c[0]*8+x,c[1]*8+y))}
        ss|={('F',e) if e in t.fixed else ('C',core[e]) for e in t.cell_fixed.get(c,())}
        if ss: tiles.append(('reg',c,ss))
    states.append((st,tiles))
import os
if os.environ.get('NOBOSS'): statictiles=[x for x in statictiles if x[0]!='boss']
stat_tok=set().union(*[s for _,_,s in statictiles])
print('static tokens',len(stat_tok),'static tiles',len(statictiles))
import sys
NP=int(sys.argv[1]) if len(sys.argv)>1 else 2
FT={tokv(e) for e in t.foot_entries}
def solve(NP, states_sel):
    sol=Solver()
    m={(tk,k):Bool(f"m_{abs(hash(tk))}_{k}") for tk in stat_tok for k in range(NP)}
    for i,(kind,c,s) in enumerate(statictiles):
        v=[Bool(f"cs{i}_{k}") for k in range(NP)]
        sol.add(PbEq([(x,1) for x in v],1))
        for k in range(NP):
            for tk in s: sol.add(Implies(v[k],m[(tk,k)]))
    for si,(name,tiles) in enumerate(states_sel):
        regtoks=set().union(*[s for _,_,s in tiles]) if tiles else set()
        d={(tk,k):Bool(f"d{si}_{abs(hash(tk))}_{k}") for tk in regtoks for k in range(NP)}
        for i,(kind,c,s) in enumerate(tiles):
            v=[Bool(f"r{si}_{i}_{k}") for k in range(NP)]
            sol.add(PbEq([(x,1) for x in v],1))
            for k in range(NP):
                for tk in s:
                    sol.add(Implies(v[k], (m[(tk,k)] if tk in FT else Or(m[(tk,k)],d[(tk,k)])) if tk in stat_tok else d[(tk,k)]))
        for k in range(NP):
            terms=[(m[(tk,k)],1) for tk in stat_tok]
            for tk in regtoks:
                if tk in stat_tok:
                    terms.append((And(d[(tk,k)],Not(m[(tk,k)])),1))
                else: terms.append((d[(tk,k)],1))
            sol.add(PbLe(terms,15))
    return sol,m
import time
for upto in range(1,len(states)+1):
    sol,m=solve(NP,states[:upto])
    t0=time.time(); r=sol.check()
    print(upto, states[upto-1][0], r, round(time.time()-t0,1)); sys.stdout.flush()
    if r!=sat: break
for name,tiles in states[7:8]:
    print(name,[ (c,len(s)) for _,c,s in tiles])
for name,tiles in states[6:7]:
    print(name)
    for _,c,s in tiles: print(c,len(s),sorted(map(str,s)))
