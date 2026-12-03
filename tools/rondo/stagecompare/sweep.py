#!/usr/bin/env python3
"""
sweep.py: every entry record of every stage (or the stages named), the original against the port, with compare.py, a few at a time,
and a summary that sets aside what is known to be timing and flags the rest.

  sweep.py [STAGE ...] [--frames N] [--offset N] [--jobs N] [--out DIR]

Known timing, left out of the flags (each shown by the comparisons of the stage starts and sections):
  tiles $600-$67F    Richter's cells and the HUD's numbers and health bar (animation frame, hits taken)
  tiles $6C0-$6FF    the stage-start fade's random masks
  palettes 16-19     the sprite palettes' cycles and flashes (Richter's hurt flash, the HUD's fade-in and blink)
  slot 00 and object frames of the same kind and sprite set (animation phase)
What is flagged: any "port says" line; map rows that differ; tiles outside those ranges that differ, and above all tiles blank on one
side only; palettes empty on one side only (a colour cycle or a ramp in a background palette is timing, as the sections showed);
object slots whose kind or sprite set differ.
A flag is a lead, not a fault: a moving object, a colour cycle in a background palette or a spawn phase can raise one.
"""
import argparse
import concurrent.futures
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import compare  # noqa: E402

KNOWN_TILES = [(0x600, 0x67F), (0x6C0, 0x6FF)]


def known_tile(t):
    return any(a <= t <= b for a, b in KNOWN_TILES)


def tile_list(text):
    out = []
    for part in text.split():
        if '-' in part:
            a, b = part.split('-')
            out.extend(range(int(a, 16), int(b, 16) + 1))
        elif part:
            out.append(int(part, 16))
    return out


def flags_of(report):
    flags = []
    for line in report.splitlines():
        if line.startswith('port says'):
            flags.append(line)
        m = re.match(r'palettes empty on one side: original (.*); port (.*)', line)
        if m and (m.group(1) != 'none' or m.group(2) != 'none'):
            flags.append('palettes empty on one side: original %s, port %s' % (m.group(1), m.group(2)))
        m = re.match(r'tiles differing \(\$110-\$7FF\): \d+  \[(.*)\]', line)
        if m:
            other = [t for t in tile_list(m.group(1)) if not known_tile(t)]
            if other:
                flags.append('tiles differ outside the known ranges: %d (first %s)' % (len(other), ' '.join('%03X' % t for t in other[:8])))
        m = re.match(r'  of them blank in the port: (\d+) \[(.*)\]; blank in the original: (\d+) \[(.*)\]', line)
        if m:
            bp = [t for t in tile_list(m.group(2)) if not known_tile(t)]
            bo = [t for t in tile_list(m.group(4)) if not known_tile(t)]
            if bp or bo:
                flags.append('blank on one side: port %d, original %d' % (len(bp), len(bo)))
        m = re.match(r'map \d+x\d+ rows differing: (.*)', line)
        if m and m.group(1) != 'none':
            flags.append('map rows differ: %s' % m.group(1)[:80])
        m = re.match(r'slot (\w\w)  original kind (\w\w) set (\w\w) .*port kind (\w\w) set (\w\w)', line)
        if m and m.group(1) != '00' and (m.group(2) != m.group(4) or m.group(3) != m.group(5)):
            flags.append('slot %s: original kind %s set %s, port kind %s set %s' % m.groups())
    return flags


def run_one(stage, entry, frames, offset, out):
    d = os.path.join(out, 'stage_%02X_e%02X' % (stage, entry))
    args = [sys.executable, os.path.join(HERE, 'compare.py'), '%02X' % stage, '--frames', str(frames), '--offset', str(offset),
            '--out', d]
    if entry:
        args += ['--entry', '%X' % entry]
    try:
        r = subprocess.run(args, capture_output=True, text=True, timeout=600)
        text = r.stdout + (r.stderr if r.returncode else '')
    except subprocess.TimeoutExpired:
        text = 'compare: timed out'
    return stage, entry, text


def main():
    a = argparse.ArgumentParser()
    a.add_argument('stages', nargs='*')
    a.add_argument('--frames', type=int, default=600)
    a.add_argument('--offset', type=int, default=260)
    a.add_argument('--jobs', type=int, default=6)
    a.add_argument('--out', default=os.path.join(compare.NATIVE, 'build/compare/sweep'))
    args = a.parse_args()
    stages = [int(s, 16) for s in args.stages] if args.stages else sorted(compare.STAGE_OVERLAYS)
    compare.build_paltrace()
    work = [(st, e) for st in stages for e in range(compare.entry_records(st))]
    os.makedirs(args.out, exist_ok=True)
    results = {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for stage, entry, text in pool.map(lambda w: run_one(w[0], w[1], args.frames, args.offset, args.out), work):
            results[(stage, entry)] = text
            print('%02X e%02X: %s' % (stage, entry, '; '.join(flags_of(text)) or 'no flags'), flush=True)
    with open(os.path.join(args.out, 'summary.txt'), 'w') as f:
        for (stage, entry), text in sorted(results.items()):
            flags = flags_of(text)
            f.write('%02X e%02X: %s\n' % (stage, entry, '; '.join(flags) or 'no flags'))
    print('summary in', os.path.join(args.out, 'summary.txt'))


if __name__ == '__main__':
    main()
