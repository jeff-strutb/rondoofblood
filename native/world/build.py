"""Make the live castle view in build/rondo/world: a patched copy of the native game, built twice: the game, and the helper
it starts (no window). The game's own source is not changed. Needs build/rondo/map/castle_full.png (README.md).
   python3 build.py"""
import os,shutil,subprocess,sys
HERE=os.path.dirname(os.path.abspath(__file__)); REPO=os.path.abspath(HERE+'/../..'); W=REPO+'/build/rondo/world'
ENG=os.path.abspath(os.environ.get('NPCE_ROOT',REPO+'/../nativepce')); C=W+'/game'; N=C+'/native/rondo'
def sub(path,*pairs):
    p=N+'/'+path; s=open(p).read()
    for a,b in pairs:
        if s.count(a)!=1: raise SystemExit(f'{path}: {s.count(a)} places for {a[:60]!r}')
        s=s.replace(a,b)
    open(p,'w').write(s)
os.makedirs(C+'/native',exist_ok=True)
if not os.path.exists(W+'/map/level6.rgb'):
    os.makedirs(W+'/map',exist_ok=True); subprocess.run([sys.executable,HERE+'/gen_levels.py',REPO+'/build/rondo/map/castle_full.png',W+'/map'],check=True)
subprocess.run(['rsync','-a','--delete','--exclude','*.o','--exclude','__pycache__',REPO+'/native/rondo/',N+'.new/'],check=True)
if not os.path.islink(C+'/tests'): os.symlink(REPO+'/tests',C+'/tests')
n=N; N=n+'.new'; S='src/system/'
for f in ('world.h','world.c','world_worker.c','dev_start.c','world_horse.inc'): shutil.copy(HERE+'/'+f,N+'/'+S+f)
subprocess.run([sys.executable,HERE+'/gen_rooms.py',REPO,N+'/'+S+'world_rooms.h'],check=True)
for f,i in (('src/video/video.c','world_video.inc'),('src/video/raster.c','world_raster.inc'),('src/object/stream.c','world_stream.inc')):
    open(N+'/'+f,'a').write('\n'+open(HERE+'/'+i).read())
sub('src/system/stage_start.c',('#include "video/video.h"\n','#include "video/video.h"\n#include "system/world.h"\n'),
    ('    uint8_t a;\n\n    g.raster_stage = 0;','    uint8_t a;\n    StageEntryRecord asked;\n\n    if (world_worker) {\n        asked = *p;\n        asked.x = (uint16_t)world_job.x;\n        asked.y = (uint16_t)world_job.y;\n        asked.start_x = 0x80;\n        p = &asked;\n    }\n    g.raster_stage = 0;'))
sub('src/video/object_sprites.c',('        bool flip_x = part.flip_x, front;','        bool flip_x = part.flip_x, front, off;'),('            continue;\n        if (o->facing_left)','            off = true;\n        else\n            off = false;\n        if (o->facing_left)'),('        sprite.vflip = part.flip_y;\n','        sprite.vflip = part.flip_y;\n        { extern void world_wide_put(unsigned object, const npce_sprite *s, int x); world_wide_put(object, &sprite, (int)(int16_t)(uint16_t)x - X_BIAS); }\n        if (off)\n            continue;\n'),('        sprite_put(sprite);\n        if','        { extern uint8_t world_sprite_slot[]; const npce_sprite *l; unsigned n = sprite_list_read(&l); if (n < SPRITE_LIST_MAX) world_sprite_slot[n] = (uint8_t)object; }\n        sprite_put(sprite);\n        if'))
sub('src/video/video.c',('void sprites_clear(void)\n{\n','void sprites_clear(void)\n{\n    extern void world_wide_clear(void);\n    world_wide_clear();\n'),('    sprite_shown_count = sprite_count;\n}','    { extern uint8_t world_sprite_slot[], world_sprite_slot_shown[]; memcpy(world_sprite_slot_shown, world_sprite_slot, SPRITE_LIST_MAX); extern void world_wide_show(void); world_wide_show(); }\n    sprite_shown_count = sprite_count;\n}'))
sub('src/system/main.c',('#include "video/video.h"\n','#include "video/video.h"\n#include "system/world.h"\n#include <stdlib.h>\n'),
    ('    game_start();\n}','    game_start();\n    if (!world_worker)\n        world_init();\n}'),
    ('    static uint32_t updates;\n','    static uint32_t updates;\n\n    if (world_worker) {\n        world_worker_update();\n        return;\n    }\n    if (world_update(input))\n        return;\n'),
    ('    video_draw();\n','    if (!world_worker && world_draw())\n        return;\n    video_draw();\n'),
    ('    dev_log_open();\n','    world_worker = getenv("WORLD_PART") != NULL;\n    setenv("RONDO_START_STAGE", "2", 0);\n'),
    ('game.id = "rondo"','game.id = "rondo-world"'),('game.title = "Rondo of Blood"','game.title = "Rondo of Blood: the whole castle"'),
    ('    game.update_hz = 60;','    game.update_hz = world_worker ? 1000 : 60;\n    game.window_aspect = 16.0f / 9.0f;'))
open(N+'/src/system/dev_log.c','w').write('#include "system/dev_log.h"\nvoid dev_log_open(void) {}\nvoid dev_log_frame(unsigned a, unsigned b) { (void)a; (void)b; }\n')
s=open(N+'/src/audio/audio.c').read()
s=s.replace('    npce_music_send(m, sizeof *m);','    { extern int world_worker; if (!world_worker) npce_music_send(m, sizeof *m); }')
s=s.replace('    g.cd_track = (uint8_t)entry;\n','    g.cd_track = (uint8_t)entry;\n    { extern int world_worker; if (world_worker) return; }\n'); open(N+'/src/audio/audio.c','w').write(s)
c=open(N+'/CMakeLists.txt').read(); c+=f'\ntarget_compile_definitions(rondo PRIVATE WORLD_FOLDER="{W}")\n'; open(N+'/CMakeLists.txt','w').write(c)
# only what differs is copied over, so a build after a small change is quick
subprocess.run(['rsync','-a','--delete','--checksum',N+'/',n+'/'],check=True); shutil.rmtree(N); N=n
def build(d,host,render):
    subprocess.run(['cmake','-S',N,'-B',d,'-G','Ninja','-DCMAKE_BUILD_TYPE=Release','-DRONDO_DEV=ON','-DRONDO_STOP_ON_FAULT=OFF',f'-DNPCE_ROOT={ENG}',f'-DNPCE_HOST={host}',f'-DNPCE_RENDER={render}'],check=True,stdout=subprocess.DEVNULL)
    r=subprocess.run(['cmake','--build',d],capture_output=True,text=True); t=r.stdout+r.stderr
    print('\n'.join(l for l in t.split('\n') if 'error' in l or 'warning:' in l)[:6000])
    if r.returncode: raise SystemExit('build failed\n'+t[-3000:])
build(W+'/helper','null','none'); build(W+'/app','macos','metal'); print('built',W+'/app/rondo.app')
