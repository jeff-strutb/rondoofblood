"""Make the map's pictures from the rooms dump_rooms.py wrote. They go to build/rondo/map/.

  python3 make.py layout                        the rooms alone: layout.png, layout_castle.png
  python3 make.py scenery                       the painting, clean (castle) and with the route (castle_route):
                                                full size (_full.png), a third (.png), and that as .webp
  python3 make.py look STEP [X Y W H] [route]   one view at 1/STEP size, in map coordinates: look.png
"""
import sys
from rooms import *

# rooms whose edges fade into the painting: pixels from the left, right and top
FADE={'00':(150,150,90),'02a':(150,0,60),'02e':(0,0,60),'82':(90,220,70),'04a':(260,0,70),'09a':(0,0,60)}

def blend(d,q,n,ys,xs,sh):
    """lay a room's pixels q on the picture d"""
    al=(q[...,3]>0).astype(np.float32)
    if n in FADE:
        l,r,t=FADE[n]
        e=np.ones(al.shape,np.float32)
        if l: e*=np.clip(xs/l,0,1)[None]
        if r: e*=np.clip((sh[1]-xs)/r,0,1)[None]
        if t: e*=np.clip(ys/t,0,1)[:,None]
        al*=e
    d[:]=(d*(1-al[...,None])+q[...,:3]*al[...,None]+.5).astype(np.uint8)

def build(step,crop=None):
    """the painting with the rooms on it; returns the picture and its top left corner"""
    from scene import RM,P,CX0,CY0,paint,write
    write()
    im=paint(step,1,crop or ()).copy()
    ox,oy=(crop[0],crop[1]) if crop else (CX0,CY0)
    H,W=im.shape[:2]
    for n in sorted(RM,key=lambda n:(n not in('09e','0Aa','8A'),n)):     # these three lie under their neighbours
        a=RM[n]; x,y=P[n]
        ys=oy+np.arange(H)*step+step//2-y; xs=ox+np.arange(W)*step+step//2-x
        yi=np.nonzero((ys>=0)&(ys<a.shape[0]))[0]; xi=np.nonzero((xs>=0)&(xs<a.shape[1]))[0]
        if len(yi) and len(xi): blend(im[yi[0]:yi[-1]+1,xi[0]:xi[-1]+1],a[ys[yi]][:,xs[xi]],n,ys[yi],xs[xi],a.shape)
    return im,ox,oy

def put(n,im,level=6):
    from PIL import Image
    Image.fromarray(im).save(f'{OUT}/{n}.png',compress_level=level)
    print(n,im.shape[1],'x',im.shape[0],flush=True)

def main(a):
    os.makedirs(OUT,exist_ok=True)
    if a[:1]==['layout']:
        from layout import plan
        put('layout',plan(3))
        put('layout_castle',plan(3,(18200,-1900,16800,7200)))
    elif a[:1]==['scenery']:
        import cv2,route
        from PIL import Image
        im,ox,oy=build(1)
        for n in ('castle','castle_route'):
            if n=='castle_route': route.draw(im,ox,oy,1)
            put(n+'_full',im)
            s=cv2.resize(im,(im.shape[1]//3,im.shape[0]//3),interpolation=cv2.INTER_AREA)
            put(n,s,9)
            Image.fromarray(s).save(f'{OUT}/{n}.webp',quality=95,method=6)
    elif a[:1]==['look']:
        import route
        v=[int(x) for x in a[1:] if x!='route']
        im,ox,oy=build(v[0],v[1:] or None)
        if 'route' in a: route.draw(im,ox,oy,v[0])
        put('look',im)
    else: sys.exit(__doc__)

if __name__=='__main__': main(sys.argv[1:])
