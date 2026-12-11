"""is each room where the map has it: starts in every room and compares the live picture with the map. fit.py"""
import sys,os,subprocess,tempfile
from concurrent.futures import ThreadPoolExecutor
HERE=os.path.dirname(os.path.abspath(__file__)); REPO=os.path.abspath(HERE+'/../../..'); W=REPO+'/build/rondo/world'; sys.path.insert(0,REPO+'/native/assets/map/tools')
from place import *
W=REPO+'/build/rondo/world'        # place.py has a W of its own
def one(n):
    st,se,en=R[n][:3]
    t=subprocess.run([W+'/app/rondo.app/Contents/MacOS/rondo','--headless','--updates','330'],env=dict(os.environ,RONDO_START_STAGE=str(st),RONDO_START_SECTION=str(se),RONDO_START_ENTRY=str(en),RONDO_WORLD_FIT='1',RONDO_WORLD_AUTO='200',PORT_SAVEDIR=tempfile.gettempdir()+'/rondo-fit'),capture_output=True,text=True,timeout=110).stderr
    return n,[l for l in t.split('\n') if l.startswith('fit')] or 'nothing'
with ThreadPoolExecutor(3) as ex:
    for n,l in ex.map(one,list(R)): print(n,*l if isinstance(l,list) else [l],flush=True)
