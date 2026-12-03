#!/usr/bin/env python3
"""
compare.py: one stage start, the original against the port, at the same point.

The original runs in paltrace (tools/rondo/paltrace) from a save state on the game menu with GAME START under the cursor
(build/compare/states/s1menu.state, made from Jeff's 100% save): RUN is pressed, and 24 frames later, while the file menu's
leave step holds the stage byte ($2081 = $40 | stage, until the load takes it about frame 86), the stage byte is set to the
stage asked for, $40 | n (n with bit 7 for a secret route). The port starts the same stage with RONDO_START_STAGE=n, which
sets the same byte the same way. Both then run FRAMES frames and their state is compared:

  palette   the 512 colours (by palette of 16)
  tiles     the pattern words of VRAM $1100-$7FFF, by tile (BG and sprite cells alike; $1000-$10FF is the original's sprite table)
  map       the 64x64 map entries (tile and palette), by row
  objects   each slot's kind, sprite set, frame and state
  sprites   the drawn sprites: position, cell, palette

Timing: the port's frame count runs from its start-up, the original's from the poke; animation frames, colour cycles, random
masks and positions of moving objects differ for that reason alone. Read a difference as a fault only once it is explained.

  compare.py STAGE [--frames N] [--out DIR]       STAGE in hex, e.g. 0C or 82
"""
import argparse
import os
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
NATIVE = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
ORIGINAL = os.path.abspath(os.path.join(NATIVE, '..', 'rondoofblood'))
PALTRACE = '/tmp/paltrace'
CORE = os.path.join(ORIGINAL, 'tools/toolchains/pce/mednafen_pce_libretro.dylib')
CUE = os.path.join(ORIGINAL, 'references/Akumajou Dracula X - Chi no Rondo (Japan)/Akumajou Dracula X - Chi no Rondo (Japan).cue')
SYSTEM = os.path.join(ORIGINAL, 'build/rondo/system')
PORT = os.path.join(NATIVE, 'build/native/macos-clean/rondo.app/Contents/MacOS/rondo')
STATES = os.path.join(NATIVE, 'build/compare/states')

SLOTS = 0x58
COLUMNS = {'kind': 0x2750, 'state': 0x27A8, 'set': 0x2A10, 'frame': 0x2A68}


def build_paltrace():
    src = os.path.join(NATIVE, 'tools/rondo/paltrace/paltrace.c')
    inc = os.path.join(NATIVE, '..', 'stuntracefx/tools/toolchains/src/snes9x/libretro')
    if not os.path.exists(PALTRACE) or os.path.getmtime(PALTRACE) < os.path.getmtime(src):
        subprocess.run(['cc', '-O1', '-Wall', '-I', inc, '-o', PALTRACE, src], check=True)


def run_original(stage, frames, out):
    script = os.path.join(out, 'original.txt')
    with open(script, 'w') as f:
        f.write('load %s\npress I 6\nwait 24\npoke 2081 %02X\nwait %d\n' % (os.path.join(STATES, 's1menu.state'), 0x40 | stage, frames))
        f.write('video %s\nshot %s\nram 2081 2\n' % (os.path.join(out, 'original_video.bin'), os.path.join(out, 'original.ppm')))
        for name, at in COLUMNS.items():
            f.write('ram %04X %X\n' % (at, SLOTS))
    r = subprocess.run([PALTRACE, '--core', CORE, '--cue', CUE, '--system', SYSTEM, '--script', script, '--frames', '0'],
                       capture_output=True, text=True, cwd=ORIGINAL, timeout=300)
    rams = [l for l in r.stdout.splitlines() if l.startswith('ram ')]
    if len(rams) != 1 + len(COLUMNS):
        sys.exit('compare: the original run gave no state:\n' + r.stdout[-2000:] + r.stderr[-2000:])
    stage_bytes = [int(v, 16) for v in rams[0].split(':')[1].split()]
    cols = {}
    for (name, _), line in zip(COLUMNS.items(), rams[1:]):
        cols[name] = [int(v, 16) for v in line.split(':')[1].split()]
    raw = open(os.path.join(out, 'original_video.bin'), 'rb').read()
    vram = struct.unpack('<65536H', raw[:131072])
    sat = struct.unpack('<256H', raw[131072:131072 + 512])
    colours = struct.unpack('<512H', raw[131072 + 512:131072 + 512 + 1024])
    return {'stage': stage_bytes, 'cols': cols, 'vram': vram, 'sat': sat, 'colours': colours}


def run_port(stage, frames, out):
    shots = os.path.join(out, 'port_shots')
    os.makedirs(shots, exist_ok=True)
    log_file = os.path.join(out, 'port.log')
    env = dict(os.environ, RONDO_START_STAGE='0x%02X' % stage, RONDO_DEV_DUMP=out, RONDO_DEV_VRAMCHECK=str(frames),
               RONDO_LOG_FILE=log_file)
    subprocess.run([PORT, '--headless', '--updates', str(frames + 1), '--shots', shots], env=env, capture_output=True,
                   timeout=300)
    log = open(log_file).read()
    shot = os.path.join(shots, '%06d.ppm' % frames)
    if os.path.exists(shot):
        os.replace(shot, os.path.join(out, 'port.ppm'))
    for f in os.listdir(shots):
        os.remove(os.path.join(shots, f))
    os.rmdir(shots)
    tiles = struct.unpack('<32768H', open(os.path.join(out, 'tiles.bin'), 'rb').read())
    colours = struct.unpack('<512H', open(os.path.join(out, 'palette.bin'), 'rb').read())
    lines = open(os.path.join(out, 'map.txt')).read().split('\n')
    cols, rows = map(int, lines[0].split())
    entries = [tuple(map(int, l.split())) for l in lines[1:] if l]
    objects = {}
    sprites = []
    for l in log.splitlines():
        if l.startswith('vramcheck: slot '):
            w = l.split()
            objects[int(w[2], 16)] = {'kind': int(w[4], 16), 'state': int(w[6], 16), 'set': int(w[8], 16), 'frame': int(w[10], 16)}
        elif l.startswith('vramcheck: sprite '):
            w = l.split()
            x, y = w[4].split(',')
            sprites.append((int(x), int(y), w[8]))
    notes = sorted(set(l for l in log.splitlines() if 'not converted' in l or 'STOPPED' in l or 'cannot read' in l
                       or 'outside' in l or 'pattern address read' in l))
    return {'tiles': tiles, 'colours': colours, 'map': (cols, rows, entries), 'objects': objects, 'sprites': sprites,
            'notes': notes}


def ranges(numbers):
    out = []
    for n in numbers:
        if out and n == out[-1][1] + 1:
            out[-1][1] = n
        else:
            out.append([n, n])
    return ' '.join('%03X' % a if a == b else '%03X-%03X' % (a, b) for a, b in out)


def report(stage, o, p):
    lines = ['stage %02X: original $2081 %02X $2082 %02X' % (stage, o['stage'][0], o['stage'][1])]
    for n in p['notes']:
        lines.append('port says: ' + n)
    pal = [k for k in range(32) if o['colours'][16 * k:16 * k + 16] != p['colours'][16 * k:16 * k + 16]]
    lines.append('palettes differing: %s' % (' '.join('%d' % k for k in pal) or 'none'))
    for k in pal:
        d = [i for i in range(16) if o['colours'][16 * k + i] != p['colours'][16 * k + i]]
        lines.append('  palette %2d at %s: original %s  port %s' % (k, d[:8], ' '.join('%03X' % o['colours'][16 * k + i] for i in d[:8]),
                                                                   ' '.join('%03X' % p['colours'][16 * k + i] for i in d[:8])))
    # VRAM $1000-$10FF (tiles $100-$10F) is the original's sprite attribute table (WriteObjectSprites, 00D1:000; SATB $1000); the port
    # draws from a sprite list and keeps no table there, so those tiles are left out and the sprites compared below.
    tiles = [t for t in range(0x110, 0x800) if o['vram'][16 * t:16 * t + 16] != p['tiles'][16 * t:16 * t + 16]]
    blank_p = [t for t in tiles if not any(p['tiles'][16 * t:16 * t + 16])]
    blank_o = [t for t in tiles if not any(o['vram'][16 * t:16 * t + 16])]
    lines.append('tiles differing ($110-$7FF): %d  [%s]' % (len(tiles), ranges(tiles)))
    lines.append('  of them blank in the port: %d [%s]; blank in the original: %d [%s]' % (len(blank_p), ranges(blank_p),
                                                                                         len(blank_o), ranges(blank_o)))
    cols, rows, entries = p['map']
    mrows = {}
    for i in range(min(cols * rows, len(entries))):
        w = o['vram'][i]
        if (w & 0xFFF, w >> 12) != entries[i]:
            mrows.setdefault(i // cols, []).append(i % cols)
    lines.append('map %dx%d rows differing: %s' % (cols, rows, ' '.join('%d(%d)' % (r, len(c)) for r, c in sorted(mrows.items())) or 'none'))
    for r, c in sorted(mrows.items())[:6]:
        i = r * cols + c[0]
        lines.append('  row %d col %d: original %03X/%X  port %03X/%X' % (r, c[0], o['vram'][i] & 0xFFF, o['vram'][i] >> 12, *entries[i]))
    oc = o['cols']
    for s in range(SLOTS):
        ok, pk = oc['kind'][s], p['objects'].get(s, {}).get('kind', 0)
        of, pf = oc['frame'][s], p['objects'].get(s, {}).get('frame', 0)
        oset, pset = oc['set'][s], p['objects'].get(s, {}).get('set', 0)
        if ok or pk or of or pf:
            mark = '' if (ok == pk and oset == pset and bool(of) == bool(pf)) else '   <-- differs'
            lines.append('slot %02X  original kind %02X set %02X frame %02X state %02X   port kind %02X set %02X frame %02X state %02X%s'
                         % (s, ok, oset, of, oc['state'][s], pk, pset, pf, p['objects'].get(s, {}).get('state', 0), mark))
    shown = 0
    for i in range(64):
        y = o['sat'][4 * i] & 0x3FF
        if y and y < 0x130:
            shown += 1
    lines.append('sprites drawn: original %d, port %d' % (shown, len(p['sprites'])))
    return '\n'.join(lines)


def main():
    a = argparse.ArgumentParser()
    a.add_argument('stage')
    a.add_argument('--frames', type=int, default=500)
    a.add_argument('--out')
    args = a.parse_args()
    stage = int(args.stage, 16)
    out = os.path.abspath(args.out or os.path.join(NATIVE, 'build/compare/stage_%02X' % stage))
    os.makedirs(out, exist_ok=True)
    build_paltrace()
    o = run_original(stage, args.frames, out)
    p = run_port(stage, args.frames, out)
    text = report(stage, o, p)
    open(os.path.join(out, 'report.txt'), 'w').write(text + '\n')
    print(text)


if __name__ == '__main__':
    main()
