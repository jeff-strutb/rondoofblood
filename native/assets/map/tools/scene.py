"""The world round the rooms, as a list of pieces for paint.c: land, castle, passages, trees."""
from place import *
from PIL import Image,ImageDraw
from scipy import ndimage as nd
import os,subprocess,sys
HERE=os.path.dirname(os.path.abspath(__file__))
MOON=(15400,-2250,860)
Q=8; MW,MH=WW//Q+1,HH//Q+1
def mask(adds,cuts=()):
    im=Image.new('L',(MW,MH),0); d=ImageDraw.Draw(im)
    for k,L in ((255,adds),(0,cuts)):
        for p in L: d.polygon([((x-CX0)/Q,(y-CY0)/Q) for x,y in p],fill=k)
    return np.array(im)>0
def sdf(m): return ((nd.distance_transform_edt(m)-nd.distance_transform_edt(~m))*Q).astype(np.float32)
def box(x0,y0,x1,y1): return [(x0,y0),(x1,y0),(x1,y1),(x0,y1)]
def rr(n,g=0): x,y=P[n]; return x-g,y-g,x+w(n)+g,y+h(n)+g
import math
def blob(x0,y0,x1,y1,top=0): # an opening with an uneven roof
    xs=np.linspace(x0,x1,max(3,int((x1-x0)/90))); r=np.random.default_rng(int(x0)); t=(xs-x0)/(x1-x0); e=np.minimum(1,np.minimum(t,1-t)*8)**.6
    return [(x0,y1)]+[(x,y0-top*k*(.55+.45*math.sin(x/410+1)+.16*r.uniform(-1,1))) for x,k in zip(xs,e)]+[(x1,y1)]
SURF=[(-2400,216),(4130,216),(4200,420),(4290,692),(8940,692),(8975,420),(9060,196),(9900,180),(10700,40),(11150,-92),(12650,-100),(13500,10),(15000,120),(16800,158),(19500,158)]
MAIN=SURF+[(19560,330),(26000,720),(29900,720),(31000,900),(31560,1500),(31600,2400),(31480,3300),(31560,4400),(19300,4420),(19000,5600),(-2400,5600)]
ARCH=[(25440,4345),(25440,3900),(25640,3600),(26100,3440),(26600,3400),(27100,3450),(27430,3600),(27600,3900),(27600,4345)]
CUT=[[(2790,692),(2800,330),(3000,262),(3500,250),(4300,250),(4300,692)],ARCH]
CAVE=[blob(3440,800,7180,1030,60),blob(12900,1090,16000,1310,90),blob(20420,3880,24760,4420,420)]
rock=mask([MAIN],CUT); R_=sdf(rock); C_=sdf(mask(CAVE))
rm=np.zeros((MH,MW),bool)
def fillr(m,x0,y0,x1,y1): m[max(0,int((y0-CY0)/Q)):int((y1-CY0)/Q)+1,max(0,int((x0-CX0)/Q)):int((x1-CX0)/Q)+1]=True
PR=[]; BK=[]
def add(k,x0,y0,x1,y1,*p,back=False):
    p=list(p)+[0]*(8-len(p)); 
    if back: p[7]=-9
    (BK if back else PR).append((k,x0,y0,x1,y1,*p))
V,PK,G=0,1,2
sd=[0]
def seed(): sd[0]+=1; return sd[0]
def wall(pal,x0,y0,x1,y1,sh=3.2,cren=1,win=0,dx=220,dy=420,lit=.35): add(0,x0,y0,x1,y1,pal,sh,cren,win,dx,dy,lit,seed())
def tower(x,hw,y0,y1,roof,pal=V,sh=3.4,hang=0,wdy=380,lit=.45,ov=None): add(1,x-hw,y0,x+hw,y1,roof,ov if ov else max(10,hw*.24),pal,sh,hang,wdy,lit,seed())
def roof(x0,y0,x1,y1,l=80,r=80,dorm=0): add(2,x0,y0,x1,y1,l,r,seed(),dorm)
def spire(x,hw,y0,y1,far=.5): add(9,x-hw,y0,x+hw,y1,far,back=True)
def shaft(x0,y0,x1,y1,f=None): add(3,x0,y0,x1,y1,0,f or (x1-x0)*.62,31); fillr(rm,x0,y0,x1,y1)
def hall(x0,y0,x1,y1,per=150): add(4,x0,y0,x1,y1,0,per,31); fillr(rm,x0,y0,x1,y1)
def bridge(x0,y0,x1,y1,sp=300,th=60,pal=V,sh=3.2,par=1,pw=60): add(5,x0,y0,x1,y1,sp,th,pal,sh,par,pw)
def steps(x0,y0,x1,y1,th=60,pal=V,sh=3.8,rail=1): add(6,x0,y0,x1,y1,th,pal,sh,rail)
def clock(x,y,r): add(16,x-r,y-r,x+r,y+r)
def lamp(x,y,r=120,s=12): add(17,x-s,y-s,x+s,y+s,r)
def door(x0,y0,x1,y1,lit=1,pal=V): add(13,x0,y0,x1,y1,pal,lit)
def frame(n,ty=0,th=20,skip=0,pal=V):
    st,se,en,r0,c0,rr_,cc=R[n]; m=sec(n).map; x,y=P[n]; W_,H_=w(n),h(n)
    have=lambda r,c: 0<=r<rr_ and 0<=c<cc and c*256<W_ and m[r0+r][c0+c]!=0
    for r in range(rr_):
        for c in range(cc):
            if not have(r,c): continue
            sd_=(not have(r,c-1))*1|(not have(r,c+1))*2|(not have(r-1,c))*4|(not have(r+1,c))*8; sd_&=~skip
            if sd_: add(7,x+c*256,y+r*256,x+min(W_,c*256+256),y+min(H_,r*256+256),ty,th,sd_,pal)
for n in R: fillr(rm,*rr(n))
from prepare import rooms
RM=rooms()
exec(open(HERE+'/castle_parts.py').read())
def write():
    L=BK+PR
    with open(OUT+'/scene.txt','w') as f:
        f.write(f'{CX0} {CY0} {WW} {HH} {MW} {MH} {MOON[0]} {MOON[1]} {MOON[2]} {len(L)}\n')
        for p in L: f.write(' '.join('%g'%v if i else str(v) for i,v in enumerate(p))+'\n')
    R_.tofile(OUT+'/rock.f32'); C_.tofile(OUT+'/cave.f32'); (nd.distance_transform_edt(~rm)*Q).astype(np.float32).tofile(OUT+'/rooms.f32'); print(len(L),'pieces')
def paint(step,aa=1,crop=()):
    exe=OUT+'/paint'; src=HERE+'/paint.c'
    if not os.path.exists(exe) or os.path.getmtime(exe)<os.path.getmtime(src): subprocess.run(['cc','-O3','-ffast-math','-march=native','-o',exe,src,'-lm','-lpthread'],check=True)
    subprocess.run([exe,'scene.txt','rock.f32','cave.f32','rooms.f32','picture.raw',str(step),str(aa),*map(str,crop)],check=True,capture_output=True,cwd=OUT)
    W_,H_=(crop[2]//step,crop[3]//step) if crop else (WW//step,HH//step); return np.fromfile(OUT+'/picture.raw',np.uint8).reshape(H_,W_,3)
