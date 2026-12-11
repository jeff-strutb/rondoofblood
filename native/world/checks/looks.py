"""pictures of places: looks.py OUT name[:scale] ... (room names of rooms.py)"""
import sys,os,subprocess
HERE_=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE_+'/../../assets/map/tools')
from place import *
from PIL import Image
from concurrent.futures import ThreadPoolExecutor
out=sys.argv[1]; os.makedirs(out,exist_ok=True)
def one(a):
    n,_,s=a.partition(':'); s=float(s or 1); d=f'{out}/{n}.d'
    subprocess.run([HERE_+'/record.sh',d,'120','60',f'RONDO_WORLD_LOOK={P[n][0]+w(n)/2},{P[n][1]+h(n)/2},{s}'],stderr=subprocess.DEVNULL,timeout=100)
    f=sorted(x for x in os.listdir(d) if x.endswith('.ppm'))[-1]; Image.open(d+'/'+f).save(f'{out}/{n}.png'); subprocess.run(['rm','-rf',d])
for a in sys.argv[2:]: one(a)
