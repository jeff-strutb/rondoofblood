#!/usr/bin/env python3
"""
make_dumps.py: the real window dumps of the original that terraincheck validates against (dumps/*.tcd).

Not part of the check run: the dumps are kept in the tree, this script makes them again. It needs the original's core, the disc and the
System Card of the rondoofblood checkout and the compare state build/compare/states/s1menu.state (the game menu with GAME START under the
cursor, made from a full save), and paltrace built from tools/rondo/paltrace/paltrace.c:

  python3 make_dumps.py PALTRACE SCRATCH_DIR OUT_DIR

The original is started as tools/rondo/stagecompare/compare.py starts it (press I, 24 frames later poke the stage byte $2081 = $40 | stage,
the 32 event-flag bytes cleared, 71 frames later poke the section byte $2082 and the entry byte $2083), then runs on. At each checkpoint it
writes one .tcd file: what the check compares against.

  "TCD1", stage byte (number, bit 7 secret), section, entry, frames since the stage poke, then
  VDC BXR, BYR (u32 each), the work RAM $3E00-$3EFF, the MPR values (8 bytes), the work RAM $2080-$20FF (the section byte $2082, the
  entry byte $2083), the screen map $3D00-$3DFF, the 64 x 64 map ring (VRAM words $0000-$0FFF),
  the 768-byte attribute buffer at CPU $7D00 as the original's MPR3 maps it at that moment, the physical banks $6B (stage overlay),
  $6F (camera overlay), $73 and $74 (block graphics 0 and 1), each 8192 bytes.

Everything runs under SCRATCH_DIR (a private copy of the System Card directory, a private save folder): nothing of the user's is touched.
"""
import os
import shutil
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))                      # rondo-native
ORIGINAL = os.path.abspath(os.path.join(ROOT, '..', 'rondoofblood'))
CORE = os.path.join(ORIGINAL, 'tools/toolchains/pce/mednafen_pce_libretro.dylib')
CUE = os.path.join(ORIGINAL, 'references/Akumajou Dracula X - Chi no Rondo (Japan)/Akumajou Dracula X - Chi no Rondo (Japan).cue')
SYSTEM = os.path.join(ORIGINAL, 'build/rondo/system')
STATE = os.path.join(ROOT, 'build/compare/states/s1menu.state')
EVENT_FLAGS = 0x26D3

# name, stage byte, section, entry; each runs FRAMES frames after the section poke and is dumped
# The entry is the section's order byte (the entry record the section starts in) except where noted.
STARTS = [
    ('s00_sec0', 0x00, 0, 0x00),
    ('s02_sec0', 0x02, 0, 0x00),
    ('s02_sec1', 0x02, 1, 0x01),
    ('s02_sec2', 0x02, 2, 0x02),
    ('s04_sec1', 0x04, 1, 0x0B),
    ('s04_sec2', 0x04, 2, 0x01),
    ('s05_sec2', 0x05, 2, 0x04),
    ('s06_sec1', 0x06, 1, 0x03),
    ('s07_sec1', 0x07, 1, 0x01),
    ('s08_sec1', 0x08, 1, 0x10),
    ('s09_sec2', 0x09, 2, 0x02),
    ('s0A_sec2', 0x0A, 2, 0x02),
    ('s0B_sec3', 0x0B, 3, 0x06),
    ('s0C_sec1', 0x0C, 1, 0x01),
    ('s0C_sec2', 0x0C, 2, 0x02),
    ('s0E_sec2', 0x0E, 2, 0x0A),
    ('s10_sec0', 0x10, 0, 0x00),
    ('s82_sec0', 0x82, 0, 0x00),
    ('s88_sec0', 0x88, 0, 0x00),
    ('s8C_sec1', 0x8C, 1, 0x01),
]
FRAMES = 300
# Richter walking right (RIGHT held) from a section's start: the camera scrolls on and each checkpoint (frames of RIGHT held after the
# FRAMES wait) is dumped, so the window moves over the section's other screens.
PLAYED = [
    ('s02_sec0_walk', 0x02, 0, 0x00, [600]),
    ('s02_sec1_walk', 0x02, 1, 0x05, [120, 240, 360, 480, 600]),
    ('s04_sec0_walk', 0x04, 0, 0x00, [120, 240, 360, 480, 600]),
    ('s06_sec0_walk', 0x06, 0, 0x00, [120, 240, 360, 480]),
    ('s0A_sec0_walk', 0x0A, 0, 0x00, [240]),
]


def script_for(scratch, name, stage, section, entry, checkpoints, walk):
    s = ['load %s' % STATE, 'press I 6', 'wait 24', 'poke 2081 %02X' % (0x40 | stage)]
    s += ['poke %04X 00' % (EVENT_FLAGS + i) for i in range(32)]
    s += ['wait 71', 'poke 2082 %02X' % section, 'poke 2083 %02X' % entry, 'wait %d' % FRAMES]
    names = []
    if not walk:
        names.append((name, None))
        s += snapshot(scratch, name)
    else:
        done = 0
        for c in checkpoints:                   # the pad held as `walk` names, from the first checkpoint's frame count
            nm = '%s_%d' % (name, c)
            s.append('press %s %d' % (walk, c - done))
            done = c
            names.append((nm, c))
            s += snapshot(scratch, nm)
    return '\n'.join(s) + '\n', names


def snapshot(scratch, nm):
    s = ['mpr', 'video %s/%s.video' % (scratch, nm), 'ram 3E00 100', 'ram 2080 80', 'ram 3D00 100']
    for b in (0x6A, 0x6B, 0x6F, 0x73, 0x74):
        s.append('dump %X %s/%s.b%X' % (b, scratch, nm, b))
    return s


def run(paltrace, scratch, script, tag):
    path = os.path.join(scratch, tag + '.txt')
    open(path, 'w').write(script)
    r = subprocess.run([paltrace, '--core', CORE, '--cue', CUE, '--system', os.path.join(scratch, 'sys'), '--script', path, '--frames', '0'],
                       capture_output=True, text=True, cwd=ORIGINAL, timeout=900,
                       env=dict(os.environ, PORT_SAVEDIR=os.path.join(scratch, 'save')))
    if r.returncode != 0:
        sys.exit('make_dumps: paltrace failed for %s:\n%s%s' % (tag, r.stdout[-2000:], r.stderr[-2000:]))
    mprs = [l for l in r.stdout.splitlines() if l.startswith('mpr0 ')]
    rams = [l for l in r.stdout.splitlines() if l.startswith('ram 3E00:')]
    lows = [l for l in r.stdout.splitlines() if l.startswith('ram 2080:')]
    maps = [l for l in r.stdout.splitlines() if l.startswith('ram 3D00:')]
    return mprs, rams, lows, maps


def write_tcd(out, nm, stage, section, entry, frames, mpr_line, ram_line, low_line, map_line, scratch):
    video = open('%s/%s.video' % (scratch, nm), 'rb').read()
    vram = video[:0x2000]                                        # words $0000-$0FFF: the ring
    regs = struct.unpack('<19I', video[131072 + 512 + 1024:])
    bxr, byr = regs[4], regs[5]
    ram = bytes(int(v, 16) for v in ram_line.split(':')[1].split())
    mpr = bytes(int(v, 16) for v in mpr_line.split()[1::2])
    low = bytes(int(v, 16) for v in low_line.split(':')[1].split())
    screens = bytes(int(v, 16) for v in map_line.split(':')[1].split())
    assert len(ram) == 256 and len(mpr) == 8 and len(low) == 128 and len(screens) == 256
    banks = {b: open('%s/%s.b%X' % (scratch, nm, b), 'rb').read() for b in (0x6A, 0x6B, 0x6F, 0x73, 0x74)}
    attr = banks[0x6A][0x1D00:0x1D00 + 0x300]
    with open(os.path.join(out, nm + '.tcd'), 'wb') as f:
        f.write(b'TCD1' + bytes([stage, section, entry, 0]) + struct.pack('<I', frames) + struct.pack('<II', bxr, byr) + ram + mpr + low + screens + vram + attr)
        for b in (0x6B, 0x6F, 0x73, 0x74):
            f.write(banks[b])


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    paltrace, scratch, out = sys.argv[1:4]
    os.makedirs(scratch, exist_ok=True)
    os.makedirs(out, exist_ok=True)
    os.makedirs(os.path.join(scratch, 'save'), exist_ok=True)
    if not os.path.exists(os.path.join(scratch, 'sys')):
        shutil.copytree(SYSTEM, os.path.join(scratch, 'sys'))
    for name, stage, section, entry in STARTS:
        script, names = script_for(scratch, name, stage, section, entry, None, None)
        mprs, rams, lows, maps = run(paltrace, scratch, script, name)
        assert len(mprs) == 1 and len(rams) == 1 and len(lows) == 1 and len(maps) == 1, name
        write_tcd(out, name, stage, section, entry, FRAMES, mprs[0], rams[0], lows[0], maps[0], scratch)
        print('made', name)
    for name, stage, section, entry, checkpoints in PLAYED:
        script, names = script_for(scratch, name, stage, section, entry, checkpoints, 'RIGHT')
        mprs, rams, lows, maps = run(paltrace, scratch, script, name)
        assert len(mprs) == len(names) and len(rams) == len(names) and len(lows) == len(names) and len(maps) == len(names), name
        for (nm, c), m, r, lo, mp in zip(names, mprs, rams, lows, maps):
            write_tcd(out, nm, stage, section, entry, c, m, r, lo, mp, scratch)
            print('made', nm)


if __name__ == '__main__':
    main()
