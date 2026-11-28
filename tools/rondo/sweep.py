#!/usr/bin/env python3
"""sweep.py -- code the static code map does not reach: candidates to read, with the evidence for each.

The code map (codemap.py) finds code by following it from its roots, so code that nothing reaches is not in it: a
routine no table or call names, or one reached only through a value the map cannot know. This sweep looks for such
code in the gaps of the sectors that hold reached code: the bytes no reached instruction and no filed routine
covers.

A stretch of a gap is a candidate when, from its first byte at the run address its sector is loaded at:
  - it decodes cleanly (no undefined opcode, no BRK) to a return or a jump, or into reached code at an instruction
    start, without leaving the gap; and
  - it holds a JSR or JMP to an address that is an entry the map reached at that run address, in that memory.
Data almost never holds a call to a known entry by chance, so each candidate carries the calls that make it one.
A candidate is not counted as code until a writer has read it: nothing here changes the progress counts.

    python3 tools/rondo/sweep.py      writes build/rondo/codemap/sweep.csv and prints a summary by area
"""
import collections
import csv
import os
import sys
import threading

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import codemap as cm  # noqa: E402
import huc  # noqa: E402

SECTOR = cm.SECTOR
LOOK = 64                       # instructions a candidate may run before its end


def sweep():
    disc = cm.Disc()
    mems = cm.Memories(disc)
    maps = cm.follow_all(disc, mems)
    buf = disc.buf
    import asmbuild
    covered = bytearray(len(buf))
    for p in asmbuild.filed_pieces(buf):
        covered[p["disc"]:p["disc"] + p["end"]] = b"\x01" * p["end"]
    starts = {}                 # reached instruction start -> run address
    for m in maps.values():
        for d, runs in m.kstarts.items():
            n = disc.decode(d, next(iter(runs)))[0]
            covered[d:d + n] = b"\x01" * n
            starts.setdefault(d, next(iter(runs)))
    # each sector that holds reached code: its run address (from a reached instruction in it) and the entries the
    # memories it is reached in know at that run address
    run_of = {}
    for d, pc in starts.items():
        run_of.setdefault(d // SECTOR, (pc - d % SECTOR) & 0xFFFF)
    entries = collections.defaultdict(set)     # sector -> run addresses of entries reached in its memories
    for m in maps.values():
        secs = {d // SECTOR for d in m.kstarts}
        runs = {k[1] for k in m.keep}
        for s in secs:
            entries[s] |= runs
    names, _ = cm.areas(mems)
    rows = []
    for sec, base in sorted(run_of.items()):
        lo, hi = sec * SECTOR, (sec + 1) * SECTOR
        d = lo
        while d < hi:
            if covered[d]:
                d += 1
                continue
            g = d
            while g < hi and not covered[g]:
                g += 1
            # the gap is [d, g): try each start in order, take the first that qualifies, go on after it
            s = d
            while s < g:
                found = candidate(disc, s, (base + s - lo) & 0xFFFF, g, starts, entries[sec])
                if found:
                    n, calls, ending = found
                    rows.append((names.get(sec, "Not loaded"), s, (base + s - lo) & 0xFFFF, n, ending,
                                 " ".join(f"{c:04X}" for c in sorted(calls))))
                    s += n
                else:
                    s += 1
            d = g
    return rows


def candidate(disc, d, pc, gap_end, starts, known):
    """(bytes, calls to known entries, how it ends) for a clean, anchored stretch from d, or None."""
    d0, calls = d, set()
    for _ in range(LOOK):
        if d >= gap_end:
            return ((d - d0, calls, "runs into reached code") if d in starts and calls else None)
        n, name, mode, ops, target = disc.decode(d, pc)
        if name is None or name == "brk" or d + n > gap_end:
            return None
        if name in ("jsr", "jmp") and mode == "abs" and target in known:
            calls.add(target)
        d, pc = d + n, (pc + n) & 0xFFFF
        if name in huc.ENDS:
            return (d - d0, calls, name) if calls else None
    return None


def main():
    rows = sweep()
    out = os.path.join(cm.OUT, "sweep.csv")
    os.makedirs(cm.OUT, exist_ok=True)
    with open(out, "w", newline="") as fh:
        w = csv.writer(fh)
        w.writerow(["area", "place", "run", "bytes", "ends", "calls"])
        for a, d, pc, n, e, c in rows:
            w.writerow([a, f"{d // SECTOR:04X}:{d % SECTOR:03X}", f"{pc:04X}", n, e, c])
    by = collections.Counter()
    nb = collections.Counter()
    for r in rows:
        by[r[0]] += r[3]
        nb[r[0]] += 1
    print(f"sweep: {len(rows)} candidates, {sum(by.values()):,} B: {out}")
    for a, b in by.most_common():
        print(f"  {a:24} {nb[a]:5} candidates {b:7,} B")
    return 0


if __name__ == "__main__":
    sys.setrecursionlimit(200000)
    threading.stack_size(1 << 30)
    rc = []
    t = threading.Thread(target=lambda: rc.append(main()))
    t.start()
    t.join()
    sys.exit(rc[0] if rc else 1)
