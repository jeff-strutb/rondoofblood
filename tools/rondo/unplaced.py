#!/usr/bin/env python3
"""unplaced.py -- every call or jump target the code map could not place, and whether code nobody filed can be there.

The code map (codemap.py) follows code from the game's roots and records a target it cannot place: in a window whose
bank is not known at that point ("window unmapped"), or in a bank this memory loaded nothing into there ("bank holds no
disc bytes there": RAM an earlier scene or the code itself filled).  Each such target met in code the map keeps is tried
against every disc byte that can be there:

  window unmapped                 every bank this memory holds at that place;
  bank holds no disc bytes there  that bank in every other memory (RAM keeps what an earlier scene read).

Each candidate is a filed routine's entry or instruction, or bytes that decode cleanly as code (no undefined opcode, no
BRK, to a return or jump within 64 instructions), or not code.  A target is

  covered      some candidate is filed code;
  CHECK        no candidate is filed, but one decodes cleanly: code nobody filed may run there;
  no code      no candidate decodes as code (data, I/O, or RAM the code writes before it runs it).

Writes build/rondo/codemap/unplaced.csv and prints the counts and the CHECK rows.  Nothing here is changed.

    python3 tools/rondo/unplaced.py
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

LOOK = 64


def clean(buf, d, pc):
    """Whether the bytes at disc d, run at pc, decode to a return or jump without an undefined opcode or BRK."""
    for _ in range(LOOK):
        if not 0 <= d < len(buf):
            return False
        n, name, mode, ops, target = huc.decode(buf, d, pc)
        if name is None or name == "brk":
            return False
        if name in ("rts", "rti", "jmp", "bra"):
            return True
        d += n
        pc = (pc + n) & 0xFFFF
    return False


def main():
    disc = cm.Disc()
    buf = disc.buf
    mems = cm.Memories(disc)
    maps = cm.follow_all(disc, mems)
    all_mems = dict(mems.all())
    routines, _ = equiv.load_routines()
    entry, inside = {}, {}
    for r in routines:
        entry[r["disc"]] = r["name"]
        for pc in r["starts"]:
            inside[r["disc"] + pc - r["run"]] = r["name"]

    rows = {}
    for key, m in maps.items():
        kept = m.kstarts
        mem = all_mems.get(key)
        if mem is None:
            continue
        for why, at, target, mpr in m.unplaced_sites:
            if why not in ("window unmapped", "bank holds no disc bytes there"):
                continue
            if at is not None and at not in kept:
                continue                           # met in code that does not run in this memory
            off = target & (cm.BANK - 1)
            page = target >> 13
            if why == "window unmapped":
                cands = {(pb, mem.at(pb, off)) for pb in mem.b if mem.at(pb, off) >= 0}
            else:
                pb = mpr[page]
                cands = {(pb, om.at(pb, off)) for om in all_mems.values() if om.at(pb, off) >= 0}
            status, found = "no code", []
            for pb, d in sorted(cands, key=lambda c: c[1]):
                if d in entry or d in inside:
                    status = "covered"
                    found.append(f"{pb:02X}:{entry.get(d) or inside[d]}")
                elif clean(buf, d, target) and status != "covered":
                    status = "CHECK"
                    found.append(f"{pb:02X}:{d // cm.SECTOR:04X}:{d % cm.SECTOR:03X}")
            k = (why, target, mpr[page] if why != "window unmapped" else None, at)
            old = rows.get(k)
            if old is None or (old[0] != "covered" and status == "covered"):
                rows[k] = (status, found, key)

    out = os.path.join(cm.TOP, "build", "rondo", "codemap", "unplaced.csv")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", newline="") as fh:
        w = csv.writer(fh)
        w.writerow(["status", "why", "target", "bank", "met at", "memory", "candidates"])
        for (why, target, pb, at), (status, found, key) in sorted(rows.items(), key=lambda kv: (kv[1][0], kv[0][1])):
            where = "root" if at is None else f"{at // cm.SECTOR:04X}:{at % cm.SECTOR:03X}"
            w.writerow([status, why, f"{target:04X}", "" if pb is None else f"{pb:02X}", where, key,
                        " ".join(found[:6]) + (f" +{len(found) - 6}" if len(found) > 6 else "")])
    by = collections.Counter((st, why) for (why, *_), (st, *_r) in rows.items())
    print(f"{len(rows)} distinct unplaced targets met in kept code: {out}")
    for (st, why), n in sorted(by.items()):
        print(f"  {st:9} {why:32} {n}")
    checks = sorted({(k[1], k[2], k[3]) for k, v in rows.items() if v[0] == "CHECK"})
    print(f"CHECK: {len(checks)} (target, bank, met at); first 40:")
    for target, pb, at in checks[:40]:
        v = next(v for k, v in rows.items() if (k[1], k[2], k[3]) == (target, pb, at))
        where = "root" if at is None else f"{at // cm.SECTOR:04X}:{at % cm.SECTOR:03X}"
        print(f"  {target:04X} bank {'?' if pb is None else f'{pb:02X}'} met at {where} in {v[2]}: {' '.join(v[1][:4])}")


if __name__ == "__main__":
    main()
