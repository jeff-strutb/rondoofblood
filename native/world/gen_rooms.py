"""the list of rooms and live screens, from the castle map's tools: gen_rooms.py REPO OUT.h"""
import sys,os
sys.path.insert(0,sys.argv[1]+'/native/assets/map/tools')
from place import *
N=list(R); out=['static const WorldRoom world_rooms[] = {']
def before(n):
    """the room whose colours and tiles are still there when this one is entered"""
    q=palettes().get(n)
    if q: return N.index(q)
    st,se,en=R[n][:3]; same=[m for m in N if R[m][0]==st and R[m][1]==se]
    if same[0]!=n: return N.index(same[0])
    prev=[m for m in N if R[m][0]==st and R[m][1]<se]
    return N.index(prev[-1]) if prev else -1
for n in N:
    st,se,en,r0,c0,rr,cc=R[n]
    out.append('    {"%s",0x%02X,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d},'%(n,st,se,en,r0,c0,rr,cc,w(n),h(n),P[n][0],P[n][1],before(n)))
out.append('};\n#define WORLD_ROOMS %d'%len(N)); cells=[]
for i,n in enumerate(N):
    st,se,en,r0,c0,rr,cc=R[n]
    if st&0x80 or n in('00','0C'): continue        # bosses' rooms are left empty
    m=sec(n).map
    for r in range(rr):
        for c in range(cc):
            if m[r0+r][c0+c]: cells.append((i,r,c))
out.append('static const WorldCell world_cells[] = {'+','.join('{%d,%d,%d}'%c for c in cells)+'};\n#define WORLD_CELLS %d'%len(cells))
out.append('#define WORLD_X0 %d\n#define WORLD_Y0 %d\n#define WORLD_W %d\n#define WORLD_H_ %d'%(CX0,CY0,WW,HH))
open(sys.argv[2],'w').write('/* made by gen_rooms.py */\n'+'\n'.join(out)+'\n'); print(len(N),'rooms',len(cells),'screens')
