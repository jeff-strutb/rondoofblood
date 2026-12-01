#!/usr/bin/env python3
"""gen_residency.py: where each filed sector runs, from docs/rondo/native/overlay_sectors.csv, as C (machine.c).

The CSV says, for each disc sector that holds filed code, its run bank(s) and the lowest and highest run address of
the routines in it. The sector's own start is taken as the 2 KB page the routines' addresses lie in (the loader puts
whole sectors at 2 KB boundaries: scene reads go to $8000, $9000, $9400; the kernel's sectors 43 to 49 run at $4000,
$4800, $5000, $5800, $6000, $6800, $7000, which this rule reproduces). Where the routines span two pages, or the sector
is work RAM boot code, the base is -1: the harness refuses to load that sector (the case must name where), and says so.

    gen_residency.py OUT.c [CSV]
"""
import csv
import os
import sys


def main():
    out = sys.argv[1]
    top = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
    path = sys.argv[2] if len(sys.argv) > 2 else os.path.join(top, "docs", "rondo", "native", "overlay_sectors.csv")
    rows, unknown = [], 0
    with open(path, newline="") as f:
        for r in csv.reader(f):                 # columns: sector,routines,run_banks,run_low,run_high,files; the
            try:                                # header line is not first in the file, so a row is taken only if hex
                sector, banks = int(r[0], 16), [int(b, 16) for b in r[2].split("|")]
                lo, hi = int(r[3], 16), int(r[4], 16)
            except ValueError:
                continue
            base = lo & 0xF800
            if (hi & 0xF800) != base or 0xF8 in banks:
                base = -1
                unknown += 1
            rows.append((sector, banks[0], banks[1] if len(banks) > 1 else 0, base))
    with open(out, "w") as f:
        f.write("/* Written by gen_residency.py from docs/rondo/native/overlay_sectors.csv; do not edit. */\n")
        f.write('#include "harness.h"\n\nconst ResidentSector resident_table[] = {\n')
        for s, a, b, base in rows:
            f.write(f"    {{ 0x{s:04X}, 0x{a:02X}, 0x{b:02X}, {base} }},\n")
        f.write("    { 0, 0, 0, -1 }\n};\n")
        f.write(f"const unsigned resident_count = {len(rows)};\n")
    print(f"gen_residency: {len(rows)} sectors, {unknown} with no base")


if __name__ == "__main__":
    main()
