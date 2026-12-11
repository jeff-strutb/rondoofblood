"""The rooms made ready for the map: backdrops completed the way the game scrolls them, skies and sea cleared."""
from rooms import *
from scipy import ndimage as nd
def rpt(a,y0,y1,sx,sw,dx0,dx1,only_empty=False):
    """repeat the picture columns sx..sx+sw over dx0..dx1"""
    x=np.arange(dx0,dx1); src=a[y0:y1,sx+(x-sx)%sw].copy(); d=a[y0:y1,dx0:dx1]
    if only_empty: m=(d[...,3]==0)|((d[...,:3].sum(-1)==0)); d[m]=src[m]
    else: a[y0:y1,dx0:dx1]=src
def comp_touch(m,sides):
    lb,n=nd.label(m); ids=set()
    if 'l' in sides: ids|=set(np.unique(lb[:,0]))
    if 'r' in sides: ids|=set(np.unique(lb[:,-1]))
    if 't' in sides: ids|=set(np.unique(lb[0]))
    if 'b' in sides: ids|=set(np.unique(lb[-1]))
    ids.discard(0); return np.isin(lb,list(ids))
# rooms open to the sky: their empty cells show the painting
SKY={'02b','02c','02e','82','83b','05a','05b','05c','05d','05e','05f','05g','09a','09b','09e','09g','89','0Aa','0Af','0Ba','0Be','0Bg','0Ea','10a'}
THROUGH={'09e','0Ac','0Ad','0Ae','0Aa','0Af','8A','0Ab'}     # what lies behind is the map's, not plain sky
RM={}
RIV0=[(0,178),(762,520),(1016,800),(2047,1295),(2302,1562),(3318,2057),(3673,2388),(3840,2470)]
tree5=None
def prep():
    global tree5
    a=room('05a'); tree5=a[184:224,0:512].copy()
    for n in R:
        a=room(n); bd=sec(n).pal[0]; v0=a[...,3]==0; miss=a[...,3]==1; key=np.zeros_like(v0)
        if n=='82':
            rpt(a,92,128,64,128,320,768); rpt(a,128,204,0,224,512,768); rpt(a,0,92,0,128,320,768) ; v0=a[...,3]==0
        if n=='02e': rpt(a,0,152,0,736,736,1280); v0=a[...,3]==0
        if n=='04a':
            for d0,d1 in((512,768),(1024,2048)): rpt(a,0,108,0,512,d0,d1)
        if n=='06b': rpt(a,0,122,640,384,256,640)
        if n in('05a','05c','05e'):
            if n=='05a': a[184:224,0:512]=(0,0,0,0)
            rpt(a,0,96,0,512,512,2048,False) if n=='05a' else [rpt(a,0,92,0,512,512,d) for d in ((1536,) if n=='05c' else (2048,))]
            v0=a[...,3]==0
        if n=='0Be': a[184:224]=(0,0,0,0); v0=a[...,3]==0
        if n=='02a': rpt(a,0,58,0,640,640,1024)
        v0=a[...,3]==0
        if n in SKY: key=v0.copy()
        def stone(z,m=2):
            q=z.astype(int); st=(q[...,3]>1)&(q[...,0]>=q[...,2])&(q[...,:3].sum(-1)>0); st=nd.binary_opening(st,np.ones((2,2))); return nd.binary_dilation(st,iterations=m)&~((q[...,2]>q[...,0]))
        if n=='0Ea': a[160:]=0; a[(np.arange(224)[:,None]<60)&(a[...,2]>=a[...,0])]=0; a[:58]=0; key=a[...,3]==0
        if n in('0Aa','0Ba'): a[:54][(a[:54,:,0]==0)&(a[:54,:,1]==0)]=0; key=a[...,3]==0
        if n=='10a': z=a[150:]; z[(z[...,2]>z[...,0])]=0; key=a[...,3]==0
        if n=='0Ab': key=v0&(np.arange(a.shape[0])[:,None]<100)
        if n in('0Ac','0Ad','0Ae'):
            c=a[8,-8,:3] if n=='0Ae' else (a[200,4,:3] if n=='0Ac' else a[200,4,:3])
            key=comp_touch((a[...,:3]==c).all(-1),'lrb' if n!='0Ac' else 'l')
        if n=='0Eb':
            key=np.zeros_like(v0); key[256:512,1280:]=v0[256:512,1280:]; key[768:,256:512]=v0[768:,256:512]; key[:224,:0]=0
            z=a[256:512,1280:]; kp=stone(z); key[256:512,1280:]=~kp; z2=a[768:850,256:480]; z2k=(z2[...,2]>z2[...,0]); key[768:850,256:480]|=z2k
        if n=='10b': key[:,680:]=v0[:,680:]
        if n=='10c': key[:,440:]=v0[:,440:]
        if n=='8A':   # the mast and the sails; the far sea and hills behind are the map's own
            b=np.zeros_like(a); b[256:,512:768]=a[256:,512:768]; b[132:256]=a[132:256]; a=b; key=a[...,3]==0; 
            a[(a[...,3]==1)]=0; miss=np.zeros_like(miss)
        if n=='09e':
            xx=np.arange(a.shape[1]); ry=np.interp(xx,[q[0] for q in RIV0],[q[1] for q in RIV0]); low=np.arange(a.shape[0])[:,None]>ry[None]+120
            key|=low&(a[...,0]==0)&(a[...,1]==0)&(a[...,2]>0)
            blob=nd.binary_dilation(key&low,iterations=2)&low&(a[...,:3].sum(-1)==0); key|=blob
        m=v0&~key; a[m,:3]=bd; a[...,3]=255; a[key]=0; a[miss]=0
        if n=='09e': a[...,3][miss]=0
        if n=='87': a[224:256][v0[224:256]]=0
        RM[n]=a
def rooms():
    prep()
    for n in ('05a','05b','05c','05d','05e','05f','05g'):
        a=RM[n]; a[(a[...,:3]==np.array([72,145,255])).all(-1)]=0
    for n in ('0Be','0Bg'):
        a=RM[n]; a[(a[...,:3]==sec(n).pal[0]).all(-1)]=0
    for n in ('05a','05c','05e','0Be','0Bg'):     # their painted day sky gives way to the world's own
        z=RM[n][:100]; i=z.astype(int); sky=(i[...,2]>=i[...,0])&(i[...,2]>i[...,1]-1)&(i[...,2]>=145) if n[:2]=='05' else (i[...,0]>i[...,1])&(i[...,2]>=i[...,1])
        yy=np.arange(100)[:,None]; z[sky&(yy<(94 if n[:2]=='05' else 92))]=0
    for n in ('0Be','0Bg'): RM[n][:92]=0                       # the last flecks of their clouds
    a=RM['09e']; xx=np.arange(a.shape[1]); ry=np.interp(xx,[q[0] for q in RIV0],[q[1] for q in RIV0])   # under the rapids: the painted rock, not the woven tiles
    rg=np.random.default_rng(4); nz=np.interp(xx/24,np.arange(400),rg.uniform(-14,14,400)); a[np.arange(a.shape[0])[:,None]>(ry+64+nz)[None]]=0
    return RM
