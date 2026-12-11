"""world_video.inc's drawing of the game's picture against the engine's own, pixel for pixel: same.py OUT STAGE ..."""
import sys,os,subprocess,numpy as np
from PIL import Image
HERE=os.path.dirname(os.path.abspath(__file__)); REPO=os.path.abspath(HERE+'/../../..'); W=REPO+'/build/rondo/world'; o=sys.argv[1]; st=sys.argv[2:]
for s in st:
    a,b=o+'/eng'+s,o+'/soft'+s; subprocess.run(['rm','-rf',a,b]); os.makedirs(b)
    subprocess.run([W+'/app/rondo.app/Contents/MacOS/rondo','--headless','--updates','700','--input',HERE+'/demo.txt','--shots',a],env=dict(os.environ,RONDO_START_STAGE=s,RONDO_WORLD_SOFT=b,PORT_SAVEDIR=o+'/save'),stderr=subprocess.DEVNULL)
    F=sorted(os.listdir(a)); bad=0; worst=(0,'')
    for i,f in enumerate(F):
        e=np.asarray(Image.open(a+'/'+f)); r=np.fromfile(b+'/%06d.raw'%i,np.uint8).reshape(-1,256,4)[...,[2,1,0]]
        if e.shape!=r.shape: print('shape',e.shape,r.shape); break
        d=(e!=r).any(-1).sum(); bad+=d>0
        if d>worst[0]: worst=(int(d),f)
    print('stage',s,'pictures',len(F),'that differ',bad,'most pixels',worst)
