"""Build a copy of the native game that writes out what it is showing, and have it show every room of the map.

  NPCE_ROOT=../nativepce python3 dump_rooms.py

The copy is made under build/rondo/map/, with mapdump.c added and called from video.c; the game itself is not changed.
It needs native/rondo/assets and gen/, which native/rondo/tools/extract_assets.py makes from the disc.
Each room goes to build/rondo/map/rooms/STAGE_SECTION_ENTRY/ : its screen map, colours, tiles, screens and placement list.
"""
import shutil,subprocess
from concurrent.futures import ThreadPoolExecutor
from rooms import *
HERE=os.path.dirname(os.path.abspath(__file__))
COPY=OUT+'/game'; EXE_DIR=OUT+'/game-build'
PICTURE=200          # the one written: late enough that the stage's fade from black is over

def build():
    engine=os.path.abspath(os.environ.get('NPCE_ROOT',REPO+'/../nativepce'))
    shutil.rmtree(COPY,ignore_errors=True)
    shutil.copytree(REPO+'/native/rondo',COPY+'/native/rondo',ignore=shutil.ignore_patterns('*.o','__pycache__'))
    os.symlink(REPO+'/tests',COPY+'/tests')
    shutil.copy(HERE+'/mapdump.c',COPY+'/native/rondo/src/system/dev_mapdump.c')
    v=COPY+'/native/rondo/src/video/video.c'; s=open(v).read(); at='    dev_vram_check();\n'
    if s.count(at)!=1: raise SystemExit('video.c: the place mapdump.c is called from has changed')
    open(v,'w').write(s.replace(at,at+'    { extern void dev_mapdump(const uint16_t *, const void *, size_t); dev_mapdump(palette, tile_store, sizeof tile_store); }\n'))
    subprocess.run(['cmake','-S',COPY+'/native/rondo','-B',EXE_DIR,'-G','Ninja','-DCMAKE_BUILD_TYPE=Debug','-DRONDO_DEV=ON',f'-DNPCE_ROOT={engine}','-DNPCE_HOST=null','-DNPCE_RENDER=none'],check=True,stdout=subprocess.DEVNULL)
    subprocess.run(['cmake','--build',EXE_DIR],check=True,stdout=subprocess.DEVNULL)
    for p in (EXE_DIR+'/rondo.app/Contents/MacOS/rondo',EXE_DIR+'/rondo'):
        if os.path.isfile(p): return p
    raise SystemExit('no game was built')

def dump(exe,job,first):
    d=DUMPS+'/%02X_%d_%d'%job; shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
    e=dict(os.environ,MAPDUMP=d,MAPDUMP_AT=str(PICTURE),RONDO_LOG_FILE=d+'/log.txt',RONDO_START_STAGE=str(job[0]),RONDO_START_SECTION=str(job[1]),RONDO_START_ENTRY=str(job[2]))
    if first: e['MAPDUMP_TABLES']='1'                        # tables.txt: every stage's sections and entries
    subprocess.run([exe,'--headless','--updates','3000'],cwd=os.path.dirname(exe),env=e,capture_output=True,timeout=120)
    if not os.path.exists(d+'/state.txt'): raise SystemExit('nothing written for stage %02X section %d entry %d'%job)

if __name__=='__main__':
    exe=build(); jobs=sorted({r[:3] for r in R.values()})
    with ThreadPoolExecutor(6) as ex: list(ex.map(lambda i:dump(exe,jobs[i],i==0),range(len(jobs))))
    shutil.move(DUMPS+'/%02X_%d_%d/tables.txt'%jobs[0],DUMPS+'/tables.txt')
    print(len(jobs),'rooms in',DUMPS)
