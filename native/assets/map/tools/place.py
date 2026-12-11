"""one castle: down through it to the sea, then one climb to the throne room"""
from rooms import *
def grp(*pre): return [n for n in R if n.startswith(pre)]
def move(names,dx,dy):
    for n in names: P[n]=(P[n][0]+dx,P[n][1]+dy)
def put(names,ref,x,y): move(names,x-P[ref][0],y-P[ref][1])
join_rooms()
P['00']=(-1024,0)
# the way under the town runs on without a break: 1 lower, 1' boss, 2', 2' boss, 3', 3' boss, 4', 4' boss
put(grp('05','85','07','87'),'05a',P['83b'][0]+w('83b'),P['83b'][1])
put(grp('09','89'),'09a',P['87'][0]+512,P['87'][1]+256)
P['05g']=(P['05b'][0]+700,P['05b'][1]+330)
# the quays and sea halls (5') along the foot of the cliff
SEA=P['89'][1]+224+110; H5=P['89'][0]+w('89')+60
put(grp('0B'),'0Ba',H5,SEA); GATE=P['0Bh'][0]+w('0Bh')
TL,TR=GATE+4,GATE+364                      # the sea tower, from the water up to 6
# the castle: 4 lowest, 3 over it, 2 at the top of the cliff, level with the town
T3=390; S3=TL-60-5544-896-540-3072; Y4=T3+1716
put(grp('06'),'06f',S3,T3)
put(['86'],'86',P['06i'][0]+w('06i')+540,Y4)
put(grp('08','88'),'08a',P['86'][0]+w('86'),Y4)
put(grp('04','84'),'84',P['06a'][0]+w('06a')-w('84'),T3-470)
# over everything: the keep (8), the clock tower (7), and 6 beside it at the same height
TH=P['04a'][1]-608-530; X0=TL-2560-4608
for n,(dx,dy) in {'10b':(0,0),'10c':(256,-224),'10a':(512,224),'8E':(1024,160),'0Ec':(2048,160),'0Ed':(1792,384),'0Eb':(3328,160),'0Ea':(4608,928)}.items(): P[n]=(X0+dx,TH+dy)
P['0C']=(TR,P['0Ea'][1]); CR=TR+w('0C')
# the ghost ship, out on the open sea past the last tower
def ship(gap):
    """put the ship `gap` pixels off the tower; returns the far end of its pier"""
    b=TR+gap+768; ax=b+1972
    P.update({'0Aa':(ax,SEA),'0Ab':(b,SEA),'0Ac':(b-448,SEA+224),'0Ad':(b-448,SEA+448),'0Ae':(b-448+2304,SEA+224),'0Af':(b+512,SEA-96),'8A':(b-768,SEA-616)})
    return ax+1280
D=SEA; H=ship(1560)
for n in P: P[n]=(int(P[n][0]),int(P[n][1]))
CX0,CY0,CX1,CY1=-1900,-4000,37000,5400
WW,HH=CX1-CX0,CY1-CY0; WL=SEA+208; HZ=3640
if __name__=='__main__':
    for n in R: print(n,P[n][0],P[n][1],P[n][0]+w(n),P[n][1]+h(n),end=' | ')
    print('\nS3',S3,T3,'H',H,SEA,'GATE',GATE,'TH',X0,TH)
    print('bounds',min(P[n][0] for n in R),min(P[n][1] for n in R),max(P[n][0]+w(n) for n in R),max(P[n][1]+h(n) for n in R))
    N=list(R)
    for i,a in enumerate(N):
        for c in N[i+1:]:
            ox=min(P[a][0]+w(a),P[c][0]+w(c))-max(P[a][0],P[c][0]); oy=min(P[a][1]+h(a),P[c][1]+h(c))-max(P[a][1],P[c][1])
            if ox>0 and oy>0: print('overlap',a,c,ox,oy)
