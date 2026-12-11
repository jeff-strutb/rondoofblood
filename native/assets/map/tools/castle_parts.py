# read by scene.py: everything that is built or planted, back to front
# ---------------- far spires behind the castle
for x,hw,y0 in ((20950,80,-900),(21700,60,-1150),(24300,95,-2350),(25250,70,-2150),(26150,60,-1900)): spire(x,hw,y0,700,.5 if hw>75 else .9)
# ---------------- the road over the valley
bridge(4104,196,9010,700,410,44,V,3.0,1,74)
def surf(x): return float(np.interp(x,[q[0] for q in SURF],[q[1] for q in SURF]))
xs=list(range(9010,18520,190))
for a,b in zip(xs,xs[1:]): steps(a,surf(a)-8,b,surf(b)-8,24,V,4.4,0)
for x in range(4320,9000,820): add(14,x-8,70,x+8,172); lamp(x,60,150,9)
# ---------------- the keep: the throne room at the top of everything
roof(22560,-2620,23420,-2090,230,230,0); tower(23010,185,-2780,-2080,860,PK,4.0)
wall(PK,22440,-2100,23560,-640,3.7,1,1,230,400)
tower(22430,130,-2180,-560,760,PK,3.8); tower(23560,110,-2260,-1400,640,PK,3.9)
roof(23560,-1880,26060,-1540,130,200,340); wall(PK,23480,-1550,26420,-560,3.5,1,1,230,400)
tower(24560,78,-2000,-1500,520,PK,3.8,200); tower(25420,78,-1960,-1500,480,PK,3.8,200)
# the clock tower
wall(PK,26120,-1480,27640,-20,3.5,1,1,230,400)
roof(26560,-2960,27220,-2330,310,310,0); wall(PK,26500,-2340,27280,-1440,3.9,1); clock(26890,-1870,215)
for x in (26500,27280): tower(x,74,-2420,-1440,420,PK,3.9)
tower(27640,110,-1620,60,640,PK,3.6); tower(26110,95,-1700,-500,560,PK,3.7)
# ---------------- the entrance halls (2), on the cliff's edge
roof(20640,-900,22560,-520,110,60,320); wall(PK,20520,-530,22760,420,3.4,1,1,230,400)
wall(PK,22400,-700,26040,520,3.3,0,1,260,420)
tower(20500,165,-900,700,820,PK,3.6); tower(21560,70,-760,-420,380,PK,3.7,200)
# ---------------- the chapel and the cells (3, 4): the castle's face, down the cliff
wall(V,19420,150,26300,2560,3.2,0,1,290,520); wall(V,26040,610,30000,2620,3.2,1,1,290,520)
wall(V,19480,2180,30100,2860,2.9,1,2,330,560)
for x,hw,y0,y1,r,pal in ((19430,150,60,2900,760,V),(26060,125,60,2700,680,V)):
    tower(x,hw,y0,y1,r,pal)
for x,y0 in ((26900,560),): tower(x,62,y0,y0+300,330,V,3.6,210,300)
for x in (20300,21500,22700,25500,26700,27900,29100): add(12,x-48,2300,x+48,2930,V,3.0)
# ---------------- the ramparts of 7, carried on tall arches
bridge(27560,-64,29900,760,390,60,V,3.2,0,84)
# ---------------- 6, on its own bastion over the sea
wall(V,30180,-540,31520,2500,3.4,1,1,260,440); wall(V,30120,1500,31600,4350,3.1,0,2,330,560)
roof(30360,-960,31420,-530,200,200,300); tower(30890,90,-1120,-700,480,V,3.8)
tower(31540,140,-760,4352,760,V,3.6)
# the sea tower: from the water up to 6
tower((TL+TR)//2,262,-900,5420,1000,V,3.6,0,0); wall(V,29560,3560,30000,4350,3.0,1)
# ---------------- the sea halls (5') at the cliff's foot
wall(V,23180,3560,25500,4350,3.0,1,0); wall(V,27520,3420,29700,4350,3.0,1,3,130,330)
for x,hw,y0,y1,r in ((23180,95,3420,4352,480),(25440,105,3330,4352,540),(27560,105,3290,4352,540),(28640,85,3180,3580,460)): tower(x,hw,y0,y1,r,V,3.4)
bridge(25480,3820,27560,4110,256,26,V,2.8,0,40); bridge(25780,4268,27850,4400,256,30,V,2.8,0,44)
# ---------------- how one stage leads to the next
a6=P['06a'][0]; b6=a6+w('06a'); f6=P['06a'][1]+224
hall(a6-200,f6+18,b6+10,f6+180,170); shaft(b6+4,P['84'][1]+60,b6+204,f6+180,180); shaft(a6-204,P['06a'][1],a6-4,f6+180,150)        # 2 -> 3
i6=P['06i'][0]+w('06i'); t6=P['86'][1]+24                                                                       # 3 -> its boss, both ways
hall(S3-100,t6,P['86'][0],t6+164,190); shaft(S3-204,P['06e'][1]-10,S3-4,t6+164,185); shaft(i6+4,P['06i'][1]+10,i6+204,t6+164,185)
e8=P['88'][0]+w('88'); hall(e8,P['88'][1]+56,TL+12,P['88'][1]+220,190)                                          # 4 -> the sea tower
shaft(TL,P['0C'][1]+20,TR-4,SEA+880,300)
hall(P['0Bf'][0]+w('0Bf'),P['0Bf'][1]+20,TL+10,P['0Bf'][1]+190,180)                                             # 5' -> the sea tower
hall(P['89'][0]+w('89'),P['89'][1]+56,H5+60,P['89'][1]+222,120); add(8,H5+30,P['89'][1]+206,H5+130,SEA+460); steps(H5+120,P['89'][1]+206,H5+330,SEA+118,34,4,4.2)
ry=P['0C'][1]-186; CR=TR+w('0C')
hall(TL-154,ry,CR+200,ry+170,180); shaft(CR+4,ry,CR+204,P['0C'][1]+224,150); shaft(TL-154,ry,TL-4,P['0Ea'][1]+30,150)       # 6 -> over its roof -> 7
# the quay from the tower to the ship, and the harbour wall round to the pier
add(8,TR+2,SEA+100,P['8A'][0]+470,SEA+500)
MOLE=SEA+724; bridge(TR-20,MOLE,H+10,5420,330,66,V,3.5,1,150)
tower(H+120,150,SEA-420,5420,420,V,3.6,0,0); lamp(H+120,SEA-330,420,34); shaft(H+10,SEA+20,H+230,MOLE+90,160)
for x in range(TR+420,H-200,620): add(14,x-8,MOLE-130,x+8,MOLE-26); lamp(x,MOLE-142,150,9)
# ---------------- room surrounds
DRESS={'04b','04c','04d','04e','04f','04g','84','06a','06b','06c','06d','06e','06f','06g','06h','06i','86','08a','08b','08c','08d','08e','08f','08g','08h','08i','08j','88','0Bb','0Bc','0Bd','0Bf','0Bh','0C','10b','10c','8E','0Ec','0Ed','0Eb','89','85','87'}
ROCKY={'02d','83a','83b','07a','07b','07c','07d','07e','07f','07g','07h','09a','09b','09c','09d','09f','09g'}
for n in sorted(DRESS): frame(n,0,18,15,{'04':PK,'84':PK,'0E':PK,'10':PK,'8E':PK}.get(n[:2],V))
for n in sorted(ROCKY): frame(n,1,22)
# ---------------- woods along the road and round the town
for n in range(46):
    x=-1880+int(1880*((n*0.618)%1)); add(10,x,0,x+1,224,150+int(230*((n*0.377)%1)),0,n)
rg=np.random.default_rng(12)
for cx_ in np.sort(rg.uniform(9100,18300,26)):                       # in stands, with the road showing between them
    for k in range(int(rg.integers(1,6))):
        x=float(cx_+rg.normal(0,95)); 
        if 9060<x<18400: add(10,x,0,x+1,surf(x)+8,float(rg.uniform(120,390)),0,int(rg.integers(99)))
for x in range(9300,18400,610): add(14,x-9,surf(x)-110,x+9,surf(x)-6); lamp(x,surf(x)-122,150,9)
for a0,a1 in((1040,1300),(1300,1520),(1786,2036)): roof(a0,-330,a1,-222,70,70,0)
roof(1520,-470,1790,-222,132,132,0); tower(1655,24,-470,-380,150,V,3.6)
# ---------------- the aqueducts' legs
for up,lo in(('05a','05b'),('05c','05d'),('05e','05f')):
    U=RM[up]; ux,uy=P[up]; lx,ly=P[lo]
    for k in range(16):
        x=48+128*k
        if U[164:168,x+10:x+22,3].all(): add(12,ux+x+1,uy+164,ux+x+31,ly+38,G,2.6)
add(11,3395,960,3525,2500,3)                              # the lower canal spills down the cliff
# ---------------- the ship's side, stern and mast
ox=P['0Ab'][0]; add(15,ox-60,SEA+110,P['0Aa'][0]+20,SEA+232); add(15,P['8A'][0]+480,SEA+112,ox+10,SEA+232)
mx_=P['8A'][0]+512+128; add(14,mx_-17,P['8A'][1]+118,mx_+17,SEA+120)
