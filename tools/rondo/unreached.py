#!/usr/bin/env python3
"""unreached.py -- the filed routines the code map does not reach although a load puts them in memory, and what could.

codemap.py --check counts them as "not found as code". For each, the bytes of its own stretch of the disc (the same
overlay: the 0x6000 bytes either side) are searched for what could lead to it:

  called     a decoded JSR, JMP or BSR there whose target is its run address, or a branch to it;
  run into   the bytes just before it are a filed routine that does not end in RTS, RTI, JMP or BRA;
  stored     its run address written there as a little-endian word (a table's entry, a pointer);
  nothing    none of these.

and whether that place is code the map reached ("from reached code") or not. Writes build/rondo/codemap/unreached.csv and
prints the counts. Nothing here is changed.

    python3 tools/rondo/unreached.py
"""
import collections
import csv
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import codemap as cm  # noqa: E402
import equiv  # noqa: E402
import huc  # noqa: E402

NEAR = 0x6000


def main():
    disc = cm.Disc()
    buf = disc.buf
    mems = cm.Memories(disc)
    maps = cm.follow_all(disc, mems)
    code = set()
    for m in maps.values():
        code.update(m.kstarts)
    res, miss = cm.check(disc, mems, maps)
    routines, _ = equiv.load_routines()
    by_disc = {r["disc"]: r for r in routines}
    ends = {}                                       # disc just past a filed routine -> that routine
    for r in routines:
        ends[r["disc"] + r["len"]] = r
    # every instruction of every filed routine, decoded: (disc, run, name, target)
    instr = []
    for r in routines:
        d, pc = r["disc"], r["run"]
        for _ in r["starts"]:
            n, name, mode, ops, target = huc.decode(buf, d, pc)
            if name is None:
                break
            instr.append((d, pc, name, target))
            d += n
            pc = (pc + n) & 0xFFFF

    rows, counts = [], collections.Counter()
    for f, _ in miss:
        r = by_disc.get(f["disc"])
        if r is None or f.get("run") is None:
            continue
        run, d0 = r["run"], r["disc"]
        lo, hi = d0 - NEAR, d0 + NEAR
        how = []
        for d, pc, name, target in instr:
            if lo <= d < hi and target == run and d + (run - pc) == d0:      # the same overlay's code names it
                how.append(("called", d, d in code))
        prev = ends.get(d0)
        if prev is not None and prev["len"]:
            pd = prev["disc"] + prev["starts"][-1] - prev["run"]
            n, name, *_ = huc.decode(buf, pd, prev["starts"][-1])
            if name not in ("rts", "rti", "jmp", "bra", "brk"):
                how.append(("run into", pd, pd in code))
        w = bytes((run & 0xFF, run >> 8))
        at = buf.find(w, max(lo, 0), hi)
        while at >= 0 and len(how) < 50:
            how.append(("stored", at, at in code))
            at = buf.find(w, at + 1, hi)
        kinds = sorted({k for k, _, _ in how})
        reached = any(c for _, _, c in how)
        label = ("nothing" if not how else "+".join(kinds)) + (" (from reached code)" if reached else "")
        counts[label] += 1
        rows.append((r["name"], f"{d0 // cm.SECTOR:04X}:{d0 % cm.SECTOR:03X}", f"{r['bank']:02X}:{run:04X}", label,
                     " ".join(f"{k}@{d // cm.SECTOR:04X}:{d % cm.SECTOR:03X}" for k, d, _ in how[:6])))
    out = os.path.join(cm.TOP, "build", "rondo", "codemap", "unreached.csv")
    with open(out, "w", newline="") as fh:
        w = csv.writer(fh)
        w.writerow(["routine", "place", "run", "what could lead to it", "where"])
        w.writerows(sorted(rows, key=lambda x: (x[3], x[1])))
    print(f"{len(rows)} filed routines loaded but not reached: {out}")
    for k, n in counts.most_common():
        print(f"  {n:4} {k}")


if __name__ == "__main__":
    main()
