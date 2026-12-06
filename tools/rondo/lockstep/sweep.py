#!/usr/bin/env python3
"""
sweep.py: lockstep.py over every stage (or those named) and each of its sections, a few at a time, and a summary of each run's
first differences.

  sweep.py [STAGE ...] [--sections] [--frames N] [--jobs N]

Without --sections only section 0 of each stage is run. Each run's report is build/lockstep/stage_SS_sK/report.txt; the summary is
build/lockstep/summary.txt.
"""
import argparse
import concurrent.futures
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'stagecompare'))
import compare  # noqa: E402


def sections_of(stage):
    """The sections whose entry is below the stage's count of entry records (the section order table is padded with zeros)."""
    count = compare.entry_records(stage)
    out = [0]
    for k in range(1, 32):
        try:
            e = compare.section_entry(stage, k)
        except SystemExit:
            break
        if e == 0 or e >= count:
            break
        out.append(k)
    return out


def run(stage, section, frames):
    out = os.path.join(compare.NATIVE, 'build/lockstep/stage_%02X_s%d' % (stage, section))
    os.makedirs(out, exist_ok=True)
    args = [sys.executable, os.path.join(HERE, 'lockstep.py'), '%02X' % stage, '--section', str(section), '--frames', str(frames),
            '--out', out]
    env = dict(os.environ, PALTRACE_PSG=os.path.join(out, 'original.psg'), RONDO_DEV_PSG=os.path.join(out, 'port.psg'))
    try:
        r = subprocess.run(args, capture_output=True, text=True, timeout=3600, env=env)
        text = r.stdout + r.stderr
        p = subprocess.run([sys.executable, os.path.join(HERE, '..', 'psgcompare', 'psgcompare.py'), env['PALTRACE_PSG'],
                            env['RONDO_DEV_PSG'], '--show', '10'], capture_output=True, text=True, timeout=600)
        with open(os.path.join(out, 'psg.txt'), 'w') as f:
            f.write(p.stdout + p.stderr)
        text += 'psg: ' + ((p.stdout + p.stderr).strip().splitlines() or ['no output'])[-1] + '\n'
    except subprocess.TimeoutExpired:
        text = 'lockstep: timed out'
    with open(os.path.join(out, 'report.txt'), 'w') as f:
        f.write(text)
    return stage, section, text


def main():
    a = argparse.ArgumentParser()
    a.add_argument('stages', nargs='*')
    a.add_argument('--sections', action='store_true')
    a.add_argument('--frames', type=int, default=3000)
    a.add_argument('--jobs', type=int, default=6)
    args = a.parse_args()
    stages = [int(s, 16) for s in args.stages] if args.stages else sorted(compare.STAGE_OVERLAYS)
    compare.build_paltrace()
    work = [(st, k) for st in stages for k in (sections_of(st) if args.sections else [0])]
    print('%d runs' % len(work), flush=True)
    results = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for stage, section, text in pool.map(lambda w: run(w[0], w[1], args.frames), work):
            lines = text.strip().splitlines()
            head = next((l for l in lines if 'paired' in l), lines[0] if lines else 'no output')
            firsts = [l for l in lines if l.startswith('pair ') and 'random bytes part' not in l][:3]
            verdict = 'no differences' if any(l == 'no differences' for l in lines) else ('; '.join(firsts) or lines[-1] if lines else '')
            verdict += ' | ' + next((l for l in lines if l.startswith('psg: ')), 'psg: none')
            results.append((stage, section, head, verdict))
            print('%02X s%d: %s | %s' % (stage, section, head, verdict), flush=True)
    with open(os.path.join(compare.NATIVE, 'build/lockstep/summary.txt'), 'w') as f:
        for stage, section, head, verdict in sorted(results):
            f.write('%02X s%d: %s | %s\n' % (stage, section, head, verdict))


if __name__ == '__main__':
    main()
