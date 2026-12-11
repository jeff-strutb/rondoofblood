"""Richter's way through, and the names, drawn over a picture of the map."""
import numpy as np,cv2
from PIL import Image,ImageDraw,ImageFont
from place import *
F='/System/Library/Fonts/Supplemental/Luminari.ttf'
GOLD=(255,206,84); SILV=(150,226,255)
def rounded(p,r=60):
    p=[np.array(a,float) for a in p]; o=[p[0]]
    for a,b,c in zip(p,p[1:],p[2:]):
        u=a-b; v=c-b; lu,lv=np.hypot(*u),np.hypot(*v); q=min(r,lu*.45,lv*.45); s=b+u/lu*q; e=b+v/lv*q
        o+= [(1-t)**2*s+2*t*(1-t)*b+t*t*e for t in np.linspace(0,1,9)]
    return np.array(o+[p[-1]])
class Over:
    def __init__(s,im,ox,oy,sc): s.im,s.ox,s.oy,s.sc=im,ox,oy,sc
    def p(s,a): return ((np.asarray(a,float)-(s.ox,s.oy))/s.sc)
    def patch(s,x0,y0,x1,y1):
        H,W=s.im.shape[:2]; x0,y0=max(0,int(x0)),max(0,int(y0)); x1,y1=min(W,int(x1)),min(H,int(y1)); return (x0,y0,x1,y1) if x1>x0 and y1>y0 else None
    def comp(s,b,mask,col,k=1.):
        x0,y0,x1,y1=b; d=s.im[y0:y1,x0:x1]; m=(mask.astype(np.float32)/255*k)[...,None]; d[:]=(d*(1-m)+np.array(col,np.float32)*m+.5).astype(np.uint8)
    def line(s,pts,col,wd=15,dash=None):
        q=s.p(pts); g=90/s.sc+4; b=s.patch(q[:,0].min()-g,q[:,1].min()-g,q[:,0].max()+g,q[:,1].max()+g)
        if not b: return
        z=q-(b[0],b[1]); sh=(b[3]-b[1],b[2]-b[0]); m=np.zeros(sh,np.uint8); t=max(1,round(wd/s.sc))
        if dash:
            L=np.r_[0,np.cumsum(np.hypot(*np.diff(z,axis=0).T))]; n=dash/s.sc; k=0
            while k*n<L[-1]:
                u=np.linspace(k*n,min(L[-1],(k+.58)*n),6); w=np.stack([np.interp(u,L,z[:,i]) for i in(0,1)],1); cv2.polylines(m,[np.round(w*8).astype(np.int32)],False,255,t,cv2.LINE_AA,3); k+=1
        else: cv2.polylines(m,[np.round(z*8).astype(np.int32)],False,255,t,cv2.LINE_AA,3)
        a=z[-1]-z[-6 if dash else -2]; a/=np.hypot(*a)+1e-6; nrm=np.array([-a[1],a[0]]); h=62/s.sc; tip=z[-1]+a*h*.55; cv2.fillPoly(m,[np.round(np.array([tip,tip-a*h*1.35+nrm*h*.72,tip-a*h*.95,tip-a*h*1.35-nrm*h*.72])*8).astype(np.int32)],255,cv2.LINE_AA,3)
        if not dash: cv2.circle(m,tuple(int(v*8) for v in z[0]),int(17/s.sc*8),255,-1,cv2.LINE_AA,3)
        s.ink(b,m,col)
    def ink(s,b,m,col,dark=13):
        f=max(1,s.sc); r=max(1,int(30/f)); gl=cv2.GaussianBlur(m,(0,0),r); s.comp(b,np.clip(gl.astype(float)*1.5,0,255),tuple(int(c*.72) for c in col),.45)
        k=max(1,int(dark/f/2))*2+1; o=cv2.dilate(m,cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(k,k))); s.comp(b,o,(8,6,18),.92); s.comp(b,m,col)
    def chev(s,x,y,col,left=False):
        q=s.p((x,y)); h=52/s.sc; b=s.patch(q[0]-h*3,q[1]-h*3,q[0]+h*3,q[1]+h*3)
        if not b: return
        z=q-(b[0],b[1]); m=np.zeros((b[3]-b[1],b[2]-b[0]),np.uint8); d=-1 if left else 1
        for o in(-.55,.35): cv2.polylines(m,[np.round(np.array([z+(d*(o-.3)*h,-h*.75),z+(d*(o+.4)*h,0),z+(d*(o-.3)*h,h*.75)])*8).astype(np.int32)],False,255,max(1,round(17/s.sc)),cv2.LINE_AA,3)
        s.ink(b,m,col)
    def text(s,t,x,y,size,col,an='m'):
        f=ImageFont.truetype(F,max(5,round(size/s.sc))); a=f.getbbox(t); tw,th=a[2]-a[0],a[3]-a[1]; q=s.p((x,y)); X=q[0]-(tw/2 if an=='m' else 0 if an=='l' else tw); Y=q[1]-th/2; g=int(70/s.sc)+4; b=s.patch(X-g,Y-g,X+tw+g,Y+th+g)
        if not b: return
        im=Image.new('L',(b[2]-b[0],b[3]-b[1]),0); ImageDraw.Draw(im).text((X-a[0]-b[0],Y-a[1]-b[1]),t,font=f,fill=255); s.ink(b,np.array(im),col,20 if size>150 else 13)
def X(n,k=0): return P[n][0]+(w(n) if k else 0)
def Y(n,d=0): return P[n][1]+d
def draw(im,ox,oy,step):
    o=Over(im,ox,oy,step); a=X('06a'); b=X('06a',1); f=Y('06a',224); i=X('06i',1); ty=Y('86',20); e=X('88',1); ry=Y('0C')-190; g=GATE; y2=Y('84',150); my=f+100
    def go(p,c,wd=26,dash=None): o.line(rounded(p,90) if not dash else np.array(p),c,wd,dash)
    y2=Y('84',150); my=f+100
    from scene import SURF; xs=np.linspace(X('82',1)+40,X('04a')-60,160); ys=[104 if x<8900 else float(np.interp(x,[q[0] for q in SURF],[q[1] for q in SURF]))-72 for x in xs]; ys=np.convolve(np.pad(ys,6,mode='edge'),np.ones(13)/13,'valid'); o.line(np.stack([xs,ys],1),GOLD,24,150)
    go([(-480,150),(-30,150)],GOLD)
    go([(b-60,y2),(b+104,y2),(b+104,my),(a-104,my),(a-104,Y('06a',120)),(a+110,Y('06a',120))],GOLD)
    go([(i-70,Y('06i',75)),(i+104,Y('06i',75)),(i+104,ty+50),(X('86')+110,ty+50)],GOLD)
    go([(X('06e')+150,Y('06e',160)),(S3-104,Y('06e',160)),(S3-104,ty+110),(X('86')+110,ty+110)],GOLD)
    MOLE=SEA+724; z1,z2,z3=TL+75,TL+180,TL+285
    go([(e-70,Y('88',140)),(z2,Y('88',140)),(z2,MOLE-70),(H+120,MOLE-70),(H+120,D+85),(H-330,D+85)],GOLD)
    go([(X('89',1)-120,Y('89',150)),(H5+20,Y('89',150)),(H5+20,SEA+80),(H5+330,SEA+80)],SILV)
    m8=X('8A'); go([(m8+560,D+45),(m8+330,D+45),(z3,D+45),(z3,Y('0C',190)),(TR+200,Y('0C',190))],GOLD)
    go([(X('0Bf',1)-70,Y('0Bf',100)),(z1,Y('0Bf',100)),(z1,Y('0C',80)),(TR+200,Y('0C',80))],SILV); go([(X('0Bh',1)-60,Y('0Bh',150)),(TL+60,Y('0Bh',150))],SILV)
    go([(CR-70,Y('0C',150)),(CR+104,Y('0C',150)),(CR+104,ry+80),(TL-75,ry+80),(TL-75,Y('0Ea',110)),(TL-330,Y('0Ea',110))],GOLD)
    go([(X('02c')+384,180),(X('02c')+384,Y('02d',90))],SILV)
    for q in ((X('82'),150),(X('84'),Y('84',130)),(X('08a'),Y('08a',150)),(X('88'),Y('88',150)),(X('02a',1),170),(X('02c',1),170)): o.chev(*q,GOLD)
    for q in ((X('8E',1),Y('8E',130)),(X('10a',1),Y('10a',120)),(X('10b')+620,Y('10b',110))): o.chev(*q,GOLD,True)
    for q in ((X('05a'),Y('05a',90)),(X('85'),Y('85',150)),(X('07a'),Y('07a',150)),(X('87'),Y('87',100)),(X('09a'),Y('09a',130)),(X('89'),Y('89',130))): o.chev(*q,SILV)
    G=(255,226,150); S_=(200,240,255)
    for t,x,y,z,c in (('Prologue',-770,-400,200,G),('Stage 1',1530,-860,270,G),('Stage 2',21700,-1170,270,G),('Stage 3',21000,300,220,G),('Stage 4',28700,1440,200,G),('Stage 5',33900,3480,270,G),('Stage 6',30880,170,230,G),('Stage 7',25250,-1240,200,G),('Stage 8',22980,-1660,190,G),
      ("Stage 2'",8000,1250,260,S_),("Stage 3'",11300,1120,260,S_),("Stage 4'",17600,2500,260,S_),("Stage 5'",26500,3330,230,S_)): o.text(t,x,y,z,c)
    for t,x,y,c in (('boss',X('82')+420,-170,G),('boss',X('84')+384,Y('84')-80,G),('boss',X('86')+450,Y('86')+300,G),('boss',X('88')+450,Y('88')-80,G),('boss',m8+300,Y('8A')+200,G),('boss',X('8E')+620,Y('8E')-80,G),('boss',X('83a')+420,Y('83a')+560,S_),('boss',X('85')+450,Y('85')+310,S_),('boss',X('87')+250,Y('87')+580,S_),('boss',X('89')+450,Y('89')-80,S_)): o.text(t,x,y,115,c)
    o.text('Throne room',X('10b')+330,Y('10b')+345,105,G)
    for t,x,y in (("to the Stage 2' boss",X('04d',1)+30,Y('04d')+112),("to the Stage 4' boss",X('08j',1)-760,Y('08j')+290),("to the Stage 4 boss",X('09f',1)+40,Y('09f')+112)): o.text(t,x,y,78,(224,230,244),'l')
    o.text("to the Stage 3' boss",X('06f',1)+40,Y('06f')+100,78,(224,230,244),'l'); o.text("to Stage 3'",X('05g')-30,Y('05g')-70,78,(224,230,244),'r')
    o.text('Castlevania: Rondo of Blood',-1500,4350,400,G,'l')
    o.line(np.array([(-1480,4770),(-850,4770)]),GOLD,26); o.text('Main route, Stages 1 to 8',-700,4770,150,G,'l')
    o.line(np.array([(-1480,5000),(-850,5000)]),SILV,26); o.text("Alternate route, Stages 2' to 5'",-700,5000,150,S_,'l')
