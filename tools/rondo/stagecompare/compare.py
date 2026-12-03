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

  compare.py STAGE [--section K | --entry E] [--frames N] [--out DIR]
      STAGE in hex, e.g. 0C or 82; K a later section of it; E (hex) one of its entry records, the room a section, a door or a restart
      starts in, started as section 0

A later section: the port starts it with RONDO_START_SECTION=K (the section byte $2082 = K and the entry byte $2083 = the stage's
section order for K, set once the stage entry has cleared them) and logs the entry; the original is given the same two bytes at frame
95 after RUN, between the entry's clear (about frame 86) and the stage load's reads.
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


EVENT_FLAGS = 0x26D3                    # 32 bytes: the events the save remembers; the menu state holds the save's, the port's start none
EVENT_FLAG_BYTES = 32


def clear_event_flags():
    return ''.join('poke %04X 00\n' % (EVENT_FLAGS + i) for i in range(EVENT_FLAG_BYTES))


def run_original(stage, frames, out, section=0, entry=0):
    script = os.path.join(out, 'original.txt')
    with open(script, 'w') as f:
        if section or entry:
            f.write('load %s\npress I 6\nwait 24\npoke 2081 %02X\n%swait 71\npoke 2082 %02X\npoke 2083 %02X\nwait %d\n'
                    % (os.path.join(STATES, 's1menu.state'), 0x40 | stage, clear_event_flags(), section, entry, frames - 71))
        else:
            f.write('load %s\npress I 6\nwait 24\npoke 2081 %02X\n%swait %d\n' % (os.path.join(STATES, 's1menu.state'), 0x40 | stage,
                                                                                clear_event_flags(), frames))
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


def run_port(stage, frames, out, section=0, entry=0):
    shots = os.path.join(out, 'port_shots')
    os.makedirs(shots, exist_ok=True)
    log_file = os.path.join(out, 'port.log')
    env = dict(os.environ, RONDO_START_STAGE='0x%02X' % stage, RONDO_DEV_DUMP=out, RONDO_DEV_VRAMCHECK=str(frames),
               RONDO_LOG_FILE=log_file, RONDO_START_SECTION=str(section), RONDO_START_ENTRY=str(entry))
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
    entry = 0
    for l in log.splitlines():
        if 'development start at section' in l:
            entry = int(l.split()[-1], 16)
    notes = sorted(set(l for l in log.splitlines() if 'not converted' in l or 'STOPPED' in l or 'cannot read' in l
                       or 'outside' in l or 'pattern address read' in l))
    return {'tiles': tiles, 'colours': colours, 'map': (cols, rows, entries), 'objects': objects, 'sprites': sprites,
            'notes': notes, 'entry': entry}


def ranges(numbers):
    out = []
    for n in numbers:
        if out and n == out[-1][1] + 1:
            out[-1][1] = n
        else:
            out.append([n, n])
    return ' '.join('%03X' % a if a == b else '%03X-%03X' % (a, b) for a, b in out)


def report(stage, o, p):
    lines = ['stage %02X: original $2081 %02X $2082 %02X; port section entry %02X' % (stage, o['stage'][0], o['stage'][1], p['entry'])]
    for n in p['notes']:
        lines.append('port says: ' + n)
    pal = [k for k in range(32) if o['colours'][16 * k:16 * k + 16] != p['colours'][16 * k:16 * k + 16]]
    lines.append('palettes differing: %s' % (' '.join('%d' % k for k in pal) or 'none'))
    empty_o = [k for k in pal if not any(o['colours'][16 * k + 1:16 * k + 16])]
    empty_p = [k for k in pal if not any(p['colours'][16 * k + 1:16 * k + 16])]
    lines.append('palettes empty on one side: original %s; port %s' % (' '.join(map(str, empty_o)) or 'none', ' '.join(map(str, empty_p)) or 'none'))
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
        # The original's VRAM is one space: the map's words are also tiles $000-$0FF's patterns (word i is tile i/16's). The port keeps
        # the two apart, so a word that equals the port's pattern word at the same address is a tile write (e.g. stage 5's banner clear
        # of $0C00-$0FFF), not a map difference.
        if (w & 0xFFF, w >> 12) != entries[i] and w != p['tiles'][i]:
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


TRACK2 = os.path.join(ORIGINAL, 'references/Akumajou Dracula X - Chi no Rondo (Japan)/Akumajou Dracula X - Chi no Rondo (Japan) (Track 02).bin')
STAGE_OVERLAYS = {0x00: 0x024D, 0x02: 0x050D, 0x04: 0x07CD, 0x05: 0x092D, 0x06: 0x0A8D, 0x07: 0x0BED, 0x08: 0x0D4D, 0x09: 0x0EAD,
                  0x0A: 0x100D, 0x0B: 0x116D, 0x0C: 0x12CD, 0x0E: 0x160D, 0x10: 0x18CD, 0x82: 0x05BD, 0x83: 0x071D, 0x84: 0x087D,
                  0x85: 0x09DD, 0x86: 0x0B3D, 0x87: 0x0C9D, 0x88: 0x0DFD, 0x89: 0x0F5D, 0x8A: 0x10BD, 0x8C: 0x13ED, 0x8E: 0x16BD}


def stage_overlay(stage):
    tag = STAGE_OVERLAYS[stage]
    data = b''
    with open(TRACK2, 'rb') as f:
        for i in range(4):
            f.seek((tag + i + 0xE1) * 2352 + 16)
            data += f.read(2048)
    return data


def entry_records(stage):
    """How many entry records the stage has: the entry table is the operand of the stage start's LDA entries,Y at $8958 (B9 lo hi), a
    word per record, and the first record follows the table, so the table ends at the lowest pointer it holds."""
    data = stage_overlay(stage)
    if data[0x958] != 0xB9:
        sys.exit('compare: stage %02X: no LDA entries,Y at $8958' % stage)
    table = data[0x959] | data[0x95A] << 8
    lowest = 0x10000
    at = table
    while at < lowest:
        word = data[at - 0x8000] | data[at - 0x8000 + 1] << 8
        if word <= table or word >= 0xA000:
            break
        lowest = min(lowest, word)
        at += 2
    return (at - table) // 2


def section_entry(stage, section):
    """The stage's section order for `section`, from its stage overlay on the disc: the order table is the operand of the stage start's
    LDA order,Y at $8050 (B9 lo hi), the same place in both builds."""
    data = stage_overlay(stage)
    if data[0x50] != 0xB9:
        sys.exit('compare: stage %02X: no LDA order,Y at $8050' % stage)
    order = data[0x51] | data[0x52] << 8
    return data[order - 0x8000 + section]


def main():
    a = argparse.ArgumentParser()
    a.add_argument('stage')
    a.add_argument('--frames', type=int, default=500)
    a.add_argument('--section', type=int, default=0)
    a.add_argument('--entry')
    a.add_argument('--offset', type=int, default=0,
                   help='frames the port runs fewer than the original (about 260: the original loads that much longer)')
    a.add_argument('--out')
    args = a.parse_args()
    stage = int(args.stage, 16)
    suffix = '_s%d' % args.section if args.section else ('_e%s' % args.entry.upper() if args.entry is not None else '')
    out = os.path.abspath(args.out or os.path.join(NATIVE, 'build/compare/stage_%02X%s' % (stage, suffix)))
    os.makedirs(out, exist_ok=True)
    build_paltrace()
    entry = section_entry(stage, args.section) if args.section else 0
    if args.entry is not None:
        entry = int(args.entry, 16)
        if args.section:
            sys.exit('compare: --section and --entry together')
    if (args.section or args.entry is not None) and entry >= entry_records(stage):
        sys.exit('compare: stage %02X section %d names entry %02X, but the stage has %d entry records: not a section of it'
                 % (stage, args.section, entry, entry_records(stage)))
    p = run_port(stage, args.frames - args.offset, out, args.section, entry)
    o = run_original(stage, args.frames, out, args.section, entry)
    text = report(stage, o, p)
    open(os.path.join(out, 'report.txt'), 'w').write(text + '\n')
    print(text)


if __name__ == '__main__':
    main()
