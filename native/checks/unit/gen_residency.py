#!/usr/bin/env python3
"""gen_residency.py: where each filed disc sector runs, as C (machine.c).

A routine of the record is tagged
    @routine SSSS:OOO Name      the sector its first byte is in, and the byte's offset in that sector
    @run BB:AAAA                the bank and address the byte runs at
so the sector's own first byte runs at AAAA - OOO in bank BB: that is where the loader put the sector, exactly, with no
guess about page boundaries (the earlier rule, the 2 KB page a sector's routines lie in, was wrong for sectors whose
routines run past the page). One row is written for each distinct (sector, bank, base) the tags give; a sector that runs
in two banks gets a row for each, and one whose tags disagree about the base of the same bank is listed in the comment
at the top and takes the base most of them give. Each row carries the files docs/rondo/native/overlay_sectors.csv lists
for the sector, which is what `stage:NN` and `file:NAME` select by (machine.c).

Work-RAM boot code (bank F8) is not a loadable overlay and is left out.

    gen_residency.py OUT.c [CSV] [SRC_DIR]
"""
import collections
import csv
import os
import re
import sys

TAG = re.compile(r"@routine\s+([0-9A-Fa-f]{4}):([0-9A-Fa-f]{1,4})\s+(\w+)")
RUN = re.compile(r"@run\s+([0-9A-Fa-f]{2}):([0-9A-Fa-f]{4})")


def main():
    out = sys.argv[1]
    top = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
    path = sys.argv[2] if len(sys.argv) > 2 else os.path.join(top, "docs", "rondo", "native", "overlay_sectors.csv")
    src = sys.argv[3] if len(sys.argv) > 3 else os.path.join(top, "src", "rondo")
    files = {}
    with open(path, newline="") as f:
        for r in csv.reader(f):                 # sector,routines,run_banks,run_low,run_high,files (the header line is
            try:                                # not first in the file: a row is taken only if its sector is hex)
                files[int(r[0], 16)] = r[5]
            except ValueError:
                continue
    votes = collections.defaultdict(collections.Counter)    # (sector, bank) -> Counter of bases
    for area in sorted(os.listdir(src)):
        d = os.path.join(src, area)
        if area == "include" or not os.path.isdir(d):
            continue
        for fn in sorted(os.listdir(d)):
            if not fn.endswith(".c"):
                continue
            pending = None
            for line in open(os.path.join(d, fn), encoding="utf-8", errors="replace"):
                t = TAG.search(line)
                if t:
                    pending = (int(t.group(1), 16), int(t.group(2), 16))
                    continue
                r = RUN.search(line)
                if r and pending is not None:
                    sector, offset = pending
                    bank, run = int(r.group(1), 16), int(r.group(2), 16)
                    pending = None
                    if sector in files and bank != 0xF8 and offset < 0x800:
                        votes[(sector, bank)][(run - offset) & 0xFFFF] += 1
    rows, disputed = [], []
    for (sector, bank), counter in sorted(votes.items()):
        base, n = counter.most_common(1)[0]
        if len(counter) > 1:
            disputed.append(f"{sector:04X} bank {bank:02X}: " + ", ".join(f"{b:04X} x{c}" for b, c in counter.most_common()))
        rows.append((sector, bank, base, files[sector]))
    with open(out, "w") as f:
        f.write("/* Written by gen_residency.py from the @routine/@run tags and overlay_sectors.csv; do not edit. */\n")
        f.write(f"/* {len(rows)} rows (sector, bank, base); sectors whose tags disagree on a base: {len(disputed)} */\n")
        for line in disputed:
            f.write(f"/*   {line} */\n")
        f.write('#include "harness.h"\n\nconst ResidentSector resident_table[] = {\n')
        for s, b, base, fl in rows:
            f.write(f'    {{ 0x{s:04X}, 0x{b:02X}, 0x{base:04X}, "{fl}" }},\n')
        f.write('    { 0, 0, 0, 0 }\n};\n')
        f.write(f"const unsigned resident_count = {len(rows)};\n")
    print(f"gen_residency: {len(rows)} rows for {len({r[0] for r in rows})} sectors, {len(disputed)} with a disputed base")


if __name__ == "__main__":
    main()
