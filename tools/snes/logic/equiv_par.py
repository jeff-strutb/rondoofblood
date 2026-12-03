#!/usr/bin/env python3
"""equiv_par.py -- tools/snes/logic/equiv.py over many routines at once, one process per core.

    python3 tools/snes/logic/equiv_par.py [snes/game/FILE.s ...]     (no files: every file of snes/game)

Writes build/snes/equiv/ALL.txt (one line a routine: verdict, file, routine, detail) and prints the totals.
"""
import multiprocessing as mp
import os
import re
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
OUT = os.path.join(TOP, "build", "snes", "equiv")


def jobs(files):
    out = []
    for p in files:
        for m in re.finditer(r"^; @original\s+(\w+)", open(p, errors="replace").read(), re.M):
            out.append((p, m.group(1)))
    return out


def work(job):
    p, name = job
    sys.path.insert(0, HERE)
    import equiv
    t = time.time()
    try:
        res = equiv.check_file(p, {name}, quiet=True)
        v = res.get(name, ("UNPROVED", "not checked"))
    except Exception as e:
        v = ("UNPROVED", f"tool error: {type(e).__name__}: {e}")
    return os.path.basename(p), name, v, time.time() - t


def main():
    files = [a if os.path.isabs(a) else os.path.join(TOP, a) for a in sys.argv[1:]]
    if not files:
        d = os.path.join(TOP, "snes", "game")
        files = sorted(os.path.join(d, f) for f in os.listdir(d) if f.endswith(".s"))
    js = jobs(files)
    # assemble each file once, before the workers start, so they do not race on the same object files
    sys.path.insert(0, HERE)
    import equiv_conv as C
    for p in files:
        try:
            C.Conv(p)
        except Exception:
            pass
    t0 = time.time()
    tot, rows = {}, []
    n = 0
    with mp.Pool(os.cpu_count()) as pool:
        for f, name, v, dt in pool.imap_unordered(work, js, chunksize=1):
            n += 1
            tot[v[0]] = tot.get(v[0], 0) + 1
            rows.append((v[0], f, name, v[1], dt))
            if n % 200 == 0:
                print(f"{n}/{len(js)}  {tot}  {time.time() - t0:.0f}s", flush=True)
    rows.sort()
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, "ALL.txt"), "w") as fo:
        for v, f, name, d, dt in rows:
            fo.write(f"{v:9} {f} {name} ({dt:.1f}s)  {d}\n")
    print(f"{len(js)} routines in {time.time() - t0:.0f}s: {tot}")


if __name__ == "__main__":
    main()
