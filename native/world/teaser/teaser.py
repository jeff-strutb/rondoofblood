"""The 22 second teaser: teaser.py FILM_DIR OUT.mkv [frame,frame,... -> OUT is a folder of PNGs]"""
import sys,os,re,subprocess,math
import numpy as np, cv2
from functools import lru_cache
from multiprocessing import Pool
from PIL import Image,ImageDraw,ImageFont,ImageFilter
cv2.setNumThreads(1)
FILM,OUT=sys.argv[1:3]
REPO=os.path.abspath(os.path.dirname(os.path.abspath(__file__))+'/../../..')
W,H,FPS,N=1920,1080,60,1320
BAR=60/140.08*4; at=lambda b:round((6.93+b*BAR)*FPS)      # bar b counted from the theme's drop
F_FLASH,F_CODE,F_DROP,F_C2,F_C3,F_C4,F_C5,F_WORLD,F_TITLE=at(-3),at(-2),at(0),at(1),at(1.5),at(2),at(2.5),at(3),at(7)
X0,X1=(W-round(256*8/7*H/224))//2,0; X1=W-X0             # the original 4:3 picture
GOLD,WHITE=(255,212,90),(245,242,236)
FD=os.path.expanduser('~/Library/Fonts/')
@lru_cache(None)
def font(name,size):
    if name=='mono': return ImageFont.truetype('/System/Library/Fonts/Menlo.ttc',size)
    f=ImageFont.truetype(FD+{'C':'Cinzel','M':'Montserrat'}[name[0]]+'-VariableFont_wght.ttf',size); f.set_variation_by_axes([int(name[1:])]); return f
def text_w(s,f,track=0): return sum(f.getlength(c)+track for c in s)-track if track else f.getlength(s)
@lru_cache(None)
def label(s,name,size,colour,track=0,shadow=1.0):
    """a line of text as premultiplied float RGBA with a soft shadow; returns (picture, pad)"""
    f=font(name,size); pad=40; w=int(text_w(s,f,track))+2*pad; h=int(size*1.5)+2*pad
    m=Image.new('L',(w,h)); d=ImageDraw.Draw(m)
    if track:
        x=pad
        for c in s: d.text((x,pad),c,255,f); x+=f.getlength(c)+track
    else: d.text((pad,pad),s,255,f)
    a=np.asarray(m,np.float32)/255; sh=np.asarray(m.filter(ImageFilter.GaussianBlur(max(3,size*.14))),np.float32)/255
    sh=np.clip(sh*1.7,0,1)*.8*shadow; al=a+sh*(1-a)
    return np.dstack([a*colour[0],a*colour[1],a*colour[2],al]),pad
def blit(im,pic,x,y,o=1.0):
    x,y=int(round(x)),int(round(y)); h,w=pic.shape[:2]; a,b,c,d=max(0,x),max(0,y),min(W,x+w),min(H,y+h)
    if a>=c or b>=d or o<=0: return
    p=pic[b-y:d-y,a-x:c-x]; im[b:d,a:c]=im[b:d,a:c]*(1-p[...,3:]*o)+p[...,:3]*o
def ease(x): x=min(1,max(0,x)); return 1-(1-x)**3
def smooth(x): x=min(1,max(0,x)); return x*x*(3-2*x)
def line(im,f,s,x,y,a,b,name='C700',size=76,colour=WHITE,track=0,anchor='l',fade=10,rise=14):
    """text on frames a..b: up and in, then out"""
    if not a<=f<b: return
    p,pad=label(s,name,size,colour,track); w=p.shape[1]-2*pad
    if anchor=='m': x-=w/2
    if anchor=='r': x-=w
    i=ease((f-a)/(fade*1.6)); o=min(1,i*1.3)*min(1,(b-f)/fade)
    blit(im,p,x-pad,y-pad+(1-i)*rise,o)
def shot(n):
    p=cv2.imread(f'{FILM}/{n:05d}.ppm'); return p[...,::-1].astype(np.float32)
SHADE=(np.clip((np.arange(H)-640)/330,0,1)**1.3)[:,None,None].astype(np.float32)
def shade(im,o): im*=1-SHADE*.82*o
def flash(im,f,a,n,o): 
    if a<=f<a+n: k=o*(1-(f-a)/n)**2; im+= (255-im)*k
def punch(im,f,a,n=14,z=.05):
    k=z*(1-ease((f-a)/n)) if f>=a else 0
    if k<.0005: return im
    m=np.float32([[1+k,0,-k*W/2],[0,1+k,-k*H/2]]); return cv2.warpAffine(im,m,(W,H),flags=cv2.INTER_LINEAR)
# ---- the code: one real run of the disc, its assembly, its C
def code():
    u=open(REPO+'/build/rondo/disc/track02.bin','rb').read(); s=open(REPO+'/asm/rondo/object/richter_climb.s').read(); c=open(REPO+'/src/rondo/object/richter_climb.c').read()
    rows=[]; cc=[]
    for name,off in (('RichterClimbAttack',0x717),('RichterClimbStepSpeed',0x766)):
        o=0x1BA*2048+off; body=s.split('\n'+name+':\n')[1].split('\n\n')[0].split('\n')
        if rows: rows.append(('',''))
        rows.append(('',name+':'))
        for l in body:
            if not l.startswith(' '): rows.append(('',l)); continue
            t=l.split(); op=t[0]; arg=t[1] if len(t)>1 else ''
            n=3 if op in('jsr','jmp') or 'a:' in arg else 1 if not arg or arg=='a' else 2
            rows.append((u[o:o+n].hex(' '),'  '+' '.join(t))); o+=n
            if op in('lda','jsr','rts') : assert u[o-n]=={'lda':(0xAD if arg[:2]=='a:' and ',' not in arg else 0xB9 if 'a:' in arg else 0xA5),'jsr':0x20,'rts':0x60}[op],l
        f='void '+name+'(RegLog *log)\n'; b=c[c.index(f):]; b=b[:b.index('\n}')+2]; cc+=b.split('\n')+['']
    return rows,cc
ASM,CSRC=code(); LH=27
def column(rows,kind):
    f=font('mono',18); w=560; m=np.zeros((LH*len(rows)+8,w,3),np.uint8); p=Image.fromarray(m); d=ImageDraw.Draw(p)
    for i,r in enumerate(rows):
        y=i*LH+2
        if kind=='asm':
            d.text((0,y),r[0],GOLD,f)
            d.text((112,y),r[1],(236,232,224) if r[1].endswith(':') else (176,186,204),f)
        else:
            x=0
            for t in re.findall(r'\w+|\s+|[^\w\s]+',r):
                col=(222,150,130) if t in('void','if','return','uint8_t','bool','true','uint16_t') else (150,205,180) if t.startswith('Richter') else (176,186,204)
                d.text((x,y),t,col,f); x+=f.getlength(t)
    return np.asarray(p,np.float32)
COLA,COLC=column(ASM,'asm'),column(CSRC,'c')
def scroll(im,col,x,y,w,h,off,o):
    off=int(off); p=col[off:off+h,:w]; hh=p.shape[0]
    e=np.minimum(np.clip(np.arange(hh)/60,0,1),np.clip((h-np.arange(hh))/60,0,1))[:,None,None]
    g=np.clip((p.shape[1]-np.arange(p.shape[1]))/50,0,1)[None,:,None]
    im[y:y+hh,x:x+p.shape[1]]+=p*e*g*o
BACK=np.zeros((H,W,3),np.float32); BACK[:]=(9,9,15); BACK+=(np.exp(-((np.arange(W)-420)/700.)**2)[None,:,None]*np.exp(-((np.arange(H)-520)/420.)**2)[:,None,None]*np.array([8,10,24])).astype(np.float32)
def digits(im,v,x,y,size,o):
    f=font('M600',size); cell=f.getlength('0')*1.02
    for c in f'{v:,}'.rjust(10):
        w=cell if c!=',' else f.getlength(',')*1.1
        if c!=' ': p,pad=label(c,'M600',size,WHITE,0,0); blit(im,p,x+(w-f.getlength(c))/2-pad,y-pad,o)
        x+=w
    return x
def frame(f):
    if f<F_FLASH:                                           # the name, on black
        im=np.zeros((H,W,3),np.float32)
        line(im,f,'Akumajō Dracula X',W/2,400,6,F_FLASH+9,'C600',104,WHITE,4,'m',16,0)
        line(im,f,'Chi no Rondo',W/2,540,16,F_FLASH+9,'C500',60,GOLD,6,'m',16,0)
        line(im,f,'PC Engine Super CD-ROM²  ·  1993',W/2,668,28,F_FLASH+9,'M400',27,(170,170,178),2,'m',16,0)
    elif f<F_DROP:                                          # the original, then its bytes
        g=shot(1152+f-F_FLASH)[:,X0:X1]
        if f<F_CODE:
            im=np.zeros((H,W,3),np.float32); im[:,X0:X1]=g
        else:
            t=f-F_CODE; k=smooth(t/26); o=smooth((t-12)/18); im=BACK*k
            w0=X1-X0; w=w0+(640-w0)*k; h=w*H/w0; x=X0+(110-X0)*k; y=0+318*k; wi,hi=int(round(w)),int(round(h))
            s=cv2.resize(g,(wi,hi),interpolation=cv2.INTER_AREA); xi,yi=int(round(x)),int(round(y)); hi=min(hi,H-yi); im[yi:yi+hi,xi:xi+wi]=s[:hi]
            line(im,f,'Bit-exact decompilation',106,120,F_CODE+14,F_DROP+9,'C700',92)
            line(im,f,'Akumajō Dracula X: Chi no Rondo, every byte of the data track',111,236,F_CODE+20,F_DROP+9,'M400',30,(190,192,200))
            for xx,s_ in((810,'DISC'),(922,'ASSEMBLY'),(1382,'C')): line(im,f,s_,xx,318,F_CODE+18,F_DROP+9,'M600',19,GOLD,3)
            off=max(0,t-30)*1.9
            scroll(im,COLA,810,356,540,462,min(off,COLA.shape[0]-480),o); scroll(im,COLC,1382,356,460,462,min(off*1.15,COLC.shape[0]-480),o)
            if t>20:
                c=ease((t-20)/95); v=20785152 if c>=.9999 else int(20785152*c); oo=smooth((t-20)/12)
                digits(im,v,110,880,84,oo)
                line(im,f,'bytes rebuilt',646,913,F_CODE+24,F_DROP+9,'M400',38,(190,192,200))
                line(im,f,'0',1382,880,F_CODE+96,F_DROP+9,'M600',84,GOLD); line(im,f,'bytes differ',1456,913,F_CODE+96,F_DROP+9,'M400',38,(190,192,200))
    elif f<F_WORLD:                                         # native: the bars open on the drop
        if f<F_C2: im,a=shot(11236+f-F_DROP),F_DROP
        elif f<F_C3: im,a=shot(44818+f-F_C2),F_C2
        elif f<F_C4: im,a=shot(40898+f-F_C3),F_C3
        elif f<F_C5: im,a=shot(72392+f-F_C4),F_C4
        else: im,a=shot(108957+f-F_C5),F_C5
        im=punch(im,f,a); shade(im,1)
        mid=F_C3
        line(im,f,'True native, end to end',110,872,F_DROP+16,mid,'C700',88); line(im,f,'No emulator. No translation layer.',114,986,F_DROP+26,mid,'M500',32,(226,226,230))
        line(im,f,'Integrated with NativePCE',110,872,mid+3,F_WORLD+9,'C700',88); line(im,f,'Every routine rewritten in C',114,986,mid+12,F_WORLD+9,'M500',32,(226,226,230))
        if a==F_DROP:
            b=int(X0*(1-ease((f-F_DROP-5)/26)))
            if b: im[:,:b]=0; im[:,W-b:]=0
        flash(im,f,a,10 if a==F_DROP else 6,.9 if a==F_DROP else .35)
    else:
        n=92700+f-F_WORLD; im=shot(n); t=f-F_WORLD
        T=smooth((f-F_TITLE+8)/26); s1=F_WORLD+26; s2=F_WORLD+round(1.9*BAR*FPS)
        if t<40: im=punch(im,f,F_WORLD); flash(im,f,F_WORLD,6,.35)
        shade(im,smooth((f-s1)/20)*(1-T*.3))
        line(im,f,'The entire game world',110,872,s1,s2,'C700',88); line(im,f,'87 rooms, 483 screens, all running at once',114,986,s1+10,s2,'M500',32,(226,226,230))
        line(im,f,'Live. At all times.',110,872,s2+4,F_TITLE,'C700',88); line(im,f,'Every room moving in real time',114,986,s2+14,F_TITLE,'M500',32,(226,226,230))
        if T:
            im*=1-.52*T
            line(im,f,'Rondo of Blood',W/2,352,F_TITLE-2,N+99,'C800',176,WHITE,2,'m',14,0)
            line(im,f,'REMASTERED',W/2,598,F_TITLE+12,N+99,'C600',70,GOLD,30,'m',14,0)
            line(im,f,'Akumajō Dracula X: Chi no Rondo © 1993 Konami',114,994,F_TITLE+26,N+99,'M400',24,(190,192,200),0,'l',14,0)
        line(im,f,'World map art: work in progress',W-110,993,s2+14,N+99,'M500',25,(226,226,230),0,'r',14,0)
        im*=1-smooth((f-(N-26))/24)
    return np.clip(im+.5,0,255).astype(np.uint8)
if __name__=='__main__':
    print([F_FLASH,F_CODE,F_DROP,F_C2,F_C3,F_C4,F_C5,F_WORLD,F_TITLE])
    if len(sys.argv)>3:
        os.makedirs(OUT,exist_ok=True)
        with Pool(8) as p:
            fs=[int(x) for x in sys.argv[3].split(',')]
            for n,im in zip(fs,p.imap(frame,fs)): Image.fromarray(im).save(f'{OUT}/{n:04d}.png')
        raise SystemExit
    e=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{H}','-r','60','-i','-','-c:v','ffv1','-pix_fmt','gbrp','-g','1',OUT],stdin=subprocess.PIPE)
    with Pool(10) as p:
        for im in p.imap(frame,range(N),4): e.stdin.write(im.tobytes())
    e.stdin.close(); print(e.wait())
