"""The rooms alone on a plain ground, with the links between the stages."""
from route import *
from prepare import rooms
# the stages of the main route, by the start of a room's name, and the rooms of shared stages that are on it
MAIN=('00','02a','02b','02c','02e','82','04','84','06','86','08','88','0A','8A','0C','0E','8E','10')
COL=('04','06','08','0A','0C','0E','10')
BG=(44,47,64); LINK=(78,83,112); EDGE=(140,147,184)
def X(n,k=0): return P[n][0]+(w(n) if k else 0)
def Y(n,d=0): return P[n][1]+d
def plan(step,crop=None):
    H=ship(330)                                  # nearer in than the painting has it
    R_=rooms(); m=420
    B=crop or (min(P[n][0] for n in R)-m,min(P[n][1] for n in R)-m-700,0,0)
    if not crop: B=(B[0],B[1],H+200+m-B[0],SEA+880+m-B[1])
    ox,oy,W,H_=B; im=np.empty((H_,W,3),np.uint8); im[:]=BG
    def box(x0,y0,x1,y1,c,e=None):
        cv2.rectangle(im,(int(x0-ox),int(y0-oy)),(int(x1-ox)-1,int(y1-oy)-1),c,-1)
        if e: cv2.rectangle(im,(int(x0-ox),int(y0-oy)),(int(x1-ox)-1,int(y1-oy)-1),e,6)
    def well(x0,y0,x1,y1):       # a stairwell
        box(x0,y0,x1,y1,LINK,EDGE); n=max(1,round((y1-y0)/170)); f=(y1-y0)/n
        for k in range(n):
            a,b=((x0+16,x1-16) if k%2 else (x1-16,x0+16)); cv2.line(im,(int(a-ox),int(y0+k*f-oy)),(int(b-ox),int(y0+(k+1)*f-oy)),EDGE,5,cv2.LINE_AA)
    def hall(x0,y0,x1,y1): box(x0,y0,x1,y1,LINK,EDGE); cv2.line(im,(int(x0-ox),int(y1-22-oy)),(int(x1-ox),int(y1-22-oy)),EDGE,5)
    # ---- what had to be added between stages
    a=X('06a'); b=X('06a',1); f=Y('06a',224)
    hall(a-200,f+20,b+10,f+180); well(b+4,Y('84')+60,b+204,f+180); well(a-204,Y('06a'),a-4,f+180)          # 2 boss -> 3
    i=X('06i',1); ty=Y('86',20)                                                                              # 3 -> its boss: from the hall on the right, and from the far end of the candles
    hall(S3-100,ty,X('86'),ty+160); well(S3-204,Y('06e',20),S3-4,ty+160); well(i+4,Y('06i',20),i+204,ty+160)
    e=X('88',1); well(TL,Y('0C',30),TR-4,SEA+880)                                                              # the sea tower
    hall(e,Y('88',60),TL+10,Y('88',220)); hall(X('0Bf',1),Y('0Bf',20),TL+10,Y('0Bf',180)); hall(X('89',1),Y('89',60),H5-10,Y('89',220))
    hall(TR-14,D-60,X('8A')+10,D+110)                                                                          # the gangway
    hall(TR-14,SEA+720,H+200,SEA+880); well(H+10,D+20,H+200,SEA+880)                                           # the harbour wall, out to the pier
    ry=Y('0C')-190; hall(TL-150,ry,CR+200,ry+160); well(CR+4,ry,CR+204,Y('0C',224)); well(TL-150,ry,TL-4,Y('0Ea',10))      # 6 -> over its roof -> 7
    for n in R:                                                                                              # an outline: gold for the main way, blue for the other
        if n!='09e': box(P[n][0]-10,P[n][1]-10,X(n,1)+10,Y(n,h(n))+10,(150,118,58) if n[:2] in COL or n in MAIN else (66,120,150))
    for n in R:
        if n!='09e': box(P[n][0],P[n][1],X(n,1),Y(n,h(n)),(13,15,30))
    for n in sorted(R,key=lambda n:(n not in('09e','0Aa','8A'),n)):
        q=R_[n]; x,y=P[n][0]-ox,P[n][1]-oy; x0,y0,x1,y1=max(0,x),max(0,y),min(W,x+q.shape[1]),min(H_,y+q.shape[0])
        if x1<=x0 or y1<=y0: continue
        c=q[y0-y:y1-y,x0-x:x1-x]; d=im[y0:y1,x0:x1]; k=c[...,3]>0; 
        if n not in('09e','0Ae','0Ad','8A','0Aa','0Ac'): d[~k & (c[...,3]!=1)]=(10,12,26)
        d[k]=c[...,:3][k]
    s=cv2.resize(im,(W//step,H_//step),interpolation=cv2.INTER_AREA) if step>1 else im
    o=Over(s,ox,oy,step); T=1.0
    def go(p,c,wd=26,dash=None): o.line(rounded(p,90) if not dash else np.array(p),c,wd,dash)
    y2=Y('84',150); my=f+100
    o.line(np.stack([np.linspace(X('82',1)+80,X('04a')-120,120),np.interp(np.linspace(0,1,120),[0,.36,.44,.54,.62,1],[150,150,-110,-110,60,Y('04a',150)])],1),GOLD,26,150)
    go([(-480,150),(-30,150)],GOLD)
    go([(b-60,y2),(b+104,y2),(b+104,my),(a-104,my),(a-104,Y('06a',120)),(a+110,Y('06a',120))],GOLD)
    go([(i-70,Y('06i',75)),(i+104,Y('06i',75)),(i+104,ty+50),(X('86')+110,ty+50)],GOLD)
    go([(X('06e')+150,Y('06e',160)),(S3-104,Y('06e',160)),(S3-104,ty+110),(X('86')+110,ty+110)],GOLD)
    z1,z2,z3=TL+75,TL+180,TL+285
    go([(e-70,Y('88',140)),(z2,Y('88',140)),(z2,SEA+800),(H+105,SEA+800),(H+105,D+85),(H-330,D+85)],GOLD)
    go([(X('89',1)-120,Y('89',150)),(H5+20,Y('89',150)),(H5+20,SEA+80),(H5+330,SEA+80)],SILV)
    m8=X('8A'); go([(m8+560,D+45),(z3,D+45),(z3,Y('0C',190)),(TR+200,Y('0C',190))],GOLD)
    go([(X('0Bf',1)-70,Y('0Bf',100)),(z1,Y('0Bf',100)),(z1,Y('0C',80)),(TR+200,Y('0C',80))],SILV); go([(X('0Bh',1)-60,Y('0Bh',150)),(TL+60,Y('0Bh',150))],SILV)
    go([(CR-70,Y('0C',150)),(CR+104,Y('0C',150)),(CR+104,ry+80),(TL-75,ry+80),(TL-75,Y('0Ea',110)),(TL-330,Y('0Ea',110))],GOLD)
    go([(X('02c')+384,180),(X('02c')+384,Y('02d',90))],SILV)
    for q in ((X('82'),150),(X('84'),Y('84',130)),(X('08a'),Y('08a',150)),(X('88'),Y('88',150)),(X('02a',1),170),(X('02c',1),170)): o.chev(*q,GOLD)
    for q in ((X('8E',1),Y('8E',130)),(X('10a',1),Y('10a',120)),(X('10b')+620,Y('10b',110))): o.chev(*q,GOLD,True)
    for q in ((X('05a'),Y('05a',90)),(X('85'),Y('85',150)),(X('07a'),Y('07a',150)),(X('87'),Y('87',100)),(X('09a'),Y('09a',130)),(X('89'),Y('89',130))): o.chev(*q,SILV)
    G=(255,226,150); S_=(200,240,255)
    for t,x,y,z,c in (('Prologue',-770,-190,230,G),('1',X('02b')+512,-560,520,G),('2',X('04b')+1500,Y('04b')-280,520,G),('3',X('06e')+700,Y('06e')-170,400,G),('4',X('08i')+330,Y('08i')-210,400,G),('5',X('0Aa')-300,Y('0Aa')-420,520,G),('6',X('0C')+560,Y('0C')+480,460,G),('7',X('0Ec')+700,Y('0Ec')-280,520,G),('8',X('10b')-620,Y('10b')-190,520,G),
      ("2'",X('05g',1)+420,Y('05g')+130,460,S_),("3'",X('07e')-150,Y('07e')+480,460,S_),("4'",X('09e')+900,Y('09e')+1700,460,S_),("5'",X('0Be')+900,Y('0Be')-280,460,S_)): o.text(t,x,y,z,c)
    for t,x,y,c in (('boss',X('82')+384,-130,G),('boss',X('84')+384,Y('84')-110,G),('boss',X('86')+450,Y('86')+330,G),('boss',X('88')+450,Y('88')-110,G),('boss',m8+640,Y('8A')-110,G),('boss',X('8E')+600,Y('8E')-110,G),('boss',X('83a')+460,Y('83a')+570,S_),('boss',X('85')+450,Y('85')-110,S_),('boss',X('87')+200,Y('87')+610,S_),('boss',X('89')+400,Y('89')-110,S_),
      ('the road to the castle',11900,-330,G),('throne room',X('10b')-620,Y('10b')+130,G)): o.text(t,x,y,150 if t=='boss' else 190,c)
    return s
