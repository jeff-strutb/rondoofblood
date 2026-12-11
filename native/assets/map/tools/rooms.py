"""The game's rooms, as dump_rooms.py wrote them: which screens each is made of, and its pixels."""
import os
import numpy as np
REPO=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../../..'))
OUT=REPO+'/build/rondo/map'; DUMPS=OUT+'/rooms'
# name: (stage, section, entry, r0, c0, rows, cols)
R={
'00':(0,0,0,0,0,1,2),
'02a':(2,0,0,0,0,1,4),'02b':(2,1,3,0,0,1,4),'02c':(2,1,1,1,0,1,4),'02d':(2,1,7,2,0,1,4),'02e':(2,2,2,1,2,1,5),
'82':(0x82,0,0,0,0,1,3),'83a':(0x83,0,0,0,0,2,1),'83b':(0x83,0,1,0,1,1,2),
'04a':(4,0,0,0,0,1,8),'04b':(4,1,11,0,0,1,8),'04c':(4,2,1,0,0,1,6),'04d':(4,2,12,2,0,1,8),'04e':(4,3,2,0,0,1,4),'04f':(4,3,3,1,0,1,3),'04g':(4,3,7,1,4,1,1),
'05a':(5,0,0,0,0,1,8),'05b':(5,0,9,2,0,1,8),'05c':(5,1,1,0,0,1,8),'05d':(5,1,2,2,0,1,8),'05e':(5,2,5,0,0,1,8),'05g':(5,1,10,4,0,1,14),'05f':(5,2,4,2,0,1,8),
'84':(0x84,0,0,0,0,1,3),'85':(0x85,0,0,0,0,1,4),
'06a':(6,0,0,3,5,1,5),'06b':(6,0,1,1,3,1,6),'06c':(6,1,3,0,2,2,9),'06d':(6,1,10,3,3,4,5),'06e':(6,2,4,0,0,1,6),'06f':(6,2,5,2,0,1,1),'06g':(6,2,12,3,1,3,5),'06h':(6,3,7,9,0,4,1),'06i':(6,3,8,8,1,1,6),
'86':(0x86,0,0,0,0,1,4),'87':(0x87,0,0,0,0,2,2),
'07a':(7,0,0,0,1,1,5),'07b':(7,0,11,2,0,1,1),'07c':(7,1,1,0,2,1,5),'07d':(7,1,3,1,0,1,1),'07e':(7,1,7,1,1,1,3),'07f':(7,1,5,2,3,1,3),'07g':(7,2,2,2,0,1,1),'07h':(7,2,9,0,0,1,5),
'08a':(8,0,0,2,0,1,4),'08b':(8,0,13,3,0,1,7),'08c':(8,0,14,4,0,1,5),'08d':(8,1,16,5,1,1,4),'08e':(8,1,1,0,5,4,2),'08f':(8,2,2,0,1,1,4),'08g':(8,2,8,1,0,1,8),'08h':(8,2,20,2,1,1,1),'08i':(8,3,18,4,1,1,7),'08j':(8,2,11,2,0,1,1),
'88':(0x88,0,0,0,0,1,4),'89':(0x89,0,0,0,0,1,4),
'09a':(9,0,0,0,0,1,6),'09b':(9,1,1,0,0,1,7),'09c':(9,1,4,1,2,1,4),'09d':(9,1,5,1,7,1,1),'09e':(9,1,3,2,0,10,15),'09f':(9,2,2,0,1,1,7),'09g':(9,3,7,0,0,1,5),
'0Aa':(10,0,0,0,2,1,5),'0Ab':(10,1,1,2,2,1,2),'0Ac':(10,1,3,4,0,1,9),'0Ad':(10,1,5,6,0,1,7),'0Ae':(10,2,2,4,1,1,2),'0Af':(10,2,9,2,0,1,9),
'8A':(0x8a,0,0,2,2,3,5),
'0Ba':(11,0,0,0,0,1,10),'0Bb':(11,1,1,0,0,1,5),'0Bc':(11,1,3,1,0,1,4),'0Bd':(11,1,5,2,0,1,5),'0Be':(11,2,2,0,0,1,8),'0Bf':(11,3,6,0,0,1,7),'0Bg':(11,4,2,0,0,1,8),'0Bh':(11,5,7,0,0,1,8),
'0C':(12,0,0,0,0,1,5),
'0Ea':(14,0,0,0,1,1,10),'0Eb':(14,1,1,1,0,4,6),'0Ec':(14,2,10,1,1,1,7),'0Ed':(14,2,11,2,1,1,7),
'8E':(0x8e,0,0,0,0,1,4),
'10a':(16,0,0,4,3,1,2),'10b':(16,0,1,2,1,1,4),'10c':(16,0,4,0,2,1,2),
}
# seen whole, three of them are narrower or start a screen later than their entries say
R['08a']=(8,0,0,2,1,1,3); R['0Ec']=(14,2,10,1,2,1,6); R['85']=(0x85,0,0,0,0,1,4)
V=224
P={}          # name -> x,y
def at(n,x,y): P[n]=(int(x),int(y))
W={'88':896,'89':896,'85':896,'86':896,'0C':1152}                      # rooms whose last screen is half outside the room
def w(n): return W.get(n,R[n][6]*256)
def h(n): return R[n][5]*256-32
def right(a,b,dy=0): at(b,P[a][0]+w(a),P[a][1]+dy)   # b to the right of a
def left(a,b,dy=0): at(b,P[a][0]-w(b),P[a][1]+dy)
def up(a,b,shift): at(b,P[a][0]+(R[b][4]-R[a][4])*256+shift,P[a][1]-V*R[b][5] if R[b][5]==1 else P[a][1]-R[b][5]*256)
def down(a,b,shift): at(b,P[a][0]+(R[b][4]-R[a][4])*256+shift,P[a][1]+(R[a][5]-1)*256+V)
def palettes():
    """a palette another section left behind, for the sections that load only a part of their own"""
    return {'0Ec':'0Eb','0Ed':'0Eb','0Ae':'0Ac','0Af':'0Ac','06h':'06g','06i':'06g'}
def rgb9(raw):
    raw=np.asarray(raw); return np.stack([((raw>>3)&7)*255//7,((raw>>6)&7)*255//7,(raw&7)*255//7],-1).astype(np.uint8)
class Sec:
    def __init__(s,key,other=None):
        d=f'{DUMPS}/{key}/'; L=open(d+'state.txt').read().split('\n')
        s.map=[list(map(int,l.split())) for l in L[10:26]]
        p=np.frombuffer(open(d+'palette.bin','rb').read(),'<u2')
        if other is not None:
            q=np.frombuffer(open(f'{DUMPS}/{other}/palette.bin','rb').read(),'<u2'); p=np.where(p!=0,p,q)
        s.pal=rgb9(p); s.vram=np.frombuffer(open(d+'tiles.bin','rb').read(),'<u2').astype(np.uint16)
        t=s.vram[:2048*16].reshape(2048,16); pl=[(t[:,:8]&255),(t[:,:8]>>8),(t[:,8:]&255),(t[:,8:]>>8)]
        s.t=np.zeros((4096,8,8),np.uint8)
        for k,b in enumerate(pl):
            for x in range(8): s.t[:2048,:,x]|=(((b>>(7-x))&1)<<k).astype(np.uint8)
        s.sets=np.frombuffer(open(d+'sets.bin','rb').read(),'<u2').reshape(-1,1024)
    def screen(s,n):
        """palette index (256 colours) of one screen; 0 = see-through"""
        m=s.sets[n]; v=s.t[m&0xfff]; p=(m>>12).astype(np.uint8)[:,None,None]
        i=np.where(v>0,p*16+v,0).astype(np.uint8)
        return i.reshape(32,32,8,8).transpose(0,2,1,3).reshape(256,256)
_sec={}
def sec(n):
    k='%02X_%d_%d'%R[n][:3]; b=palettes().get(n); o='%02X_%d_%d'%R[b][:3] if b else None
    if (k,o) not in _sec: _sec[k,o]=Sec(k,o)
    return _sec[k,o]
def room(n):
    """RGBA; alpha 0 where nothing is drawn (the backdrop), 255 elsewhere; missing screens alpha 1"""
    s=sec(n); st,se,en,r0,c0,rr,cc=R[n]; a=np.zeros((rr*256,cc*256,4),np.uint8); a[...,3]=1
    for r in range(rr):
        for c in range(cc):
            m=s.map[r0+r][c0+c]
            if m:
                i=s.screen(m); b=a[r*256:r*256+256,c*256:c*256+256]; b[...,:3]=s.pal[i]; b[...,3]=np.where(i>0,255,0)
    return a[:h(n),:w(n)].copy()
# the rooms of a stage, set against each other by the doors and stairs that join them
def join_rooms(O=dict(o6=(11520,-1072),ship=(19600,-400),e=(0,2300))):
    at('00',-900,0); at('02a',0,0)
    right('02a','02c'); up('02c','02b',0); down('02c','02d',0); P['02d']=(P['02d'][0],P['02d'][1]+240)
    right('02c','02e',8); right('02e','82',-24); right('02d','83a',-224); right('83a','83b')
    right('82','04a',16); right('04a','04b'); right('04b','04c'); right('04c','04e'); down('04e','04f',0x100); right('04f','04g')
    at('04d',P['04c'][0]+0x1B8,P['04c'][1]+2*V); right('04e','84',-16)
    at('05a',P['83b'][0]+640,700); down('05a','05b',0); right('05a','05c'); down('05c','05d',0); right('05c','05e'); down('05e','05f',0)
    at('05g',P['05d'][0]-14*256-160,P['05d'][1]+V+230)
    right('05f','85'); right('85','07a')
    up('07a','07b',0x180); right('07a','07c'); down('07c','07d',0x160); down('07c','07e',0x310); up('07c','07f',0); left('07f','07g'); up('07g','07h',0x78)
    right('07h','86',0x60); right('07e','87',0x60)
    right('86','08a',-16); up('08a','08b',0x150); up('08b','08c',0x400); right('08b','08d'); at('08e',P['08d'][0]+1024,P['08d'][1]-90-512)
    left('08e','08f'); up('08f','08g',0x350); up('08g','08h',0x108); right('08h','88',-0x60)
    at('08i',P['08e'][0]+600,P['08c'][1]); right('08i','08j')
    at('09a',P['87'][0]+512,P['87'][1]+256+16); right('09a','09b'); right('09b','09f'); down('09b','09c',0); down('09b','09d',-256); down('09b','09e',0x90)
    at('09g',P['09e'][0]+3840,P['09e'][1]+9*256-15); right('09g','89',-15)
    right('89','0Ba',0x30); right('0Ba','0Bb'); up('0Bb','0Bc',0x4B8); down('0Bb','0Bd',0x4E0); right('0Bc','0Be',-15); right('0Be','0Bf'); right('0Bd','0Bg',-15); right('0Bg','0Bh'); right('0Bh','0C',-0x70)
    X,Y=O['o6']; at('06a',X,Y); up('06a','06b',-0x200); at('06c',P['06b'][0]-2304,P['06b'][1]-256); left('06c','06e'); up('06e','06f',0)
    at('06i',P['06c'][0],P['06b'][1]); at('06d',P['06c'][0]+256,Y); at('06h',P['06c'][0],Y); at('06g',P['06e'][0]+256,P['06e'][1]+V)
    X,Y=O['ship']; at('0Ac',X,Y+448); right('0Ac','0Ae'); down('0Ac','0Ad',0); up('0Ac','0Ab',-0x40); at('0Af',X+696,Y); at('0Aa',X+3000+160,Y+448); at('8A',X+696-1280,Y-640)
    X,Y=O['e']; at('0Ea',P['0C'][0]+1152-2560-X,Y+768); at('0Eb',P['0Ea'][0]-1280,Y); at('0Ec',P['0Eb'][0]-1280+0,Y); at('0Ed',P['0Eb'][0]-1536,Y+V)
    left('0Ec','8E'); left('8E','10a',64); at('10b',P['10a'][0]-512,P['10a'][1]-V); at('10c',P['10b'][0]+256,P['10b'][1]-V)
