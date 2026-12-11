"""The way between the game's rooms: every stair, pit, door and gate in the placement lists, and where it leads.

  python3 doors.py         after dump_rooms.py
"""
import glob,re
from rooms import DUMPS
# object kinds by stage: stairs and pits (A, B: the two sorts store their target differently) and doors (D); $19 is the gate to the next section
A={2:[0x27],4:[0x36],5:[0x23],6:[0x20],7:[0x22],8:[0x3b],9:[0x26],10:[0x21],11:[0x21],14:[0x25,0x27],16:[0x21]}
B={2:[0x28],4:[0x43,0x4c],5:[0x25,0x48],6:[0x40,0x42],7:[0x24,0x25],8:[0x39],9:[0x25,0x3c,0x51],10:[0x22],11:[0x22],14:[0x23,0x26],16:[0x23]}
D={2:[0x44],5:[0x24,0x49],8:[0x56],9:[0x32,0x46,0x50],11:[0x3f],14:[0x43,0x28],7:[0x27,0x2f],6:[0x46],4:[0x4a,0x4d]}
def entries():
    E={};st=None
    for l in open(DUMPS+'/tables.txt'):
        m=re.match(r'ROUTE \d+ stage (\w+)',l)
        if m: st=int(m[1],16);continue
        m=re.match(r' E (\d+) x (\w+) y (\w+) cam (\w+) blocks (\w+) xs (\d+)-(\d+) ys (\d+)-(\d+) start (\w+),(\w+) raster (\w+) facing (\w+)',l)
        if m: E[st,int(m[1])]=dict(x=int(m[2],16),y=int(m[3],16),cam=int(m[4],16),xs=(int(m[6]),int(m[7])),ys=(int(m[8]),int(m[9])),px=int(m[10],16),py=int(m[11],16),face=m[13])
    return E
def exits(st):
    out=[]
    d=sorted(glob.glob(f'{DUMPS}/{st:02X}_*/stream.txt'))
    for l in open(d[0]) if d else ():          # a stage the map does not use has none
        s,ax,pos,ac,h,k,a,n,t=map(int,l.split())
        if h not in(0,5) or pos==0xffff: continue
        k&=0x7f
        x,y=(ac,pos) if ax==1 else (pos,ac)
        kind=None;tgt=None
        if k in A.get(st,[]): kind='T';tgt=(a&15)|(16 if st==14 and k==0x27 else 0); ent=a>>6
        elif k in B.get(st,[]): kind='T';tgt=a&31; ent=a>>6
        elif k==0x19: kind='gate';ent=a
        elif k in D.get(st,[]): kind='door%02X'%k;ent=a
        if kind: out.append((s,kind,x,y,tgt,ent,ax))
    return out
if __name__=='__main__':
    E=entries()
    for st in sorted({k[0] for k in E}):
        print('== %02X'%st)
        for s,kind,x,y,t,e,ax in exits(st):
            r=E.get((st,s)); 
            # y: a fixed height level record gives y on the screen
            ya=y+(r['y']&0xff00 if ax!=1 and r else 0)
            q=f' e{s:<2} {kind:6} at ({x:04X},{y:04X} ax{ax})'
            if t is not None:
                z=E.get((st,t))
                if z: q+=f' -> e{t} cam({z["x"]:04X},{z["y"]:04X}) player({z["x"]+z["px"]:04X},{z["y"]+z["py"]:04X}) xs{z["xs"]} ys{z["ys"]} ent{e}'
                else: q+=f' -> e{t}?'
            else: q+=f' arg {e:02X}'
            print(q)
