"""the real game started in a room and zoomed out one step: one_room.py OUT room ..."""
import sys,os,subprocess
HERE=os.path.dirname(os.path.abspath(__file__)); REPO=os.path.abspath(HERE+'/../../..'); W=REPO+'/build/rondo/world'; sys.path.insert(0,REPO+'/native/assets/map/tools')
from place import *
from PIL import Image
o=sys.argv[1]; os.makedirs(o,exist_ok=True)
for n in sys.argv[2:]:
    st,se,en=R[n][:3]; d=o+'/'+n+'.d'
    subprocess.run([HERE+'/record.sh',d,'330','200',f'RONDO_START_STAGE={st}',f'RONDO_START_SECTION={se}',f'RONDO_START_ENTRY={en}','RONDO_WORLD_EVERY=5'],stderr=subprocess.DEVNULL)
    f=sorted(x for x in os.listdir(d) if x.endswith('.ppm'))
    if not f: print(n,'no picture'); continue
    Image.open(d+'/'+f[-1]).save(f'{o}/{n}.png'); subprocess.run(['rm','-rf',d])
