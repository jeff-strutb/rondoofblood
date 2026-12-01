#!/usr/bin/env python3
"""gen_routines.py: the routine table of the record's C, for resident_at and routine_at (machine.c).

The record's C reaches code by a run address (`routine_at(0x5640)()`), which the machine answers from the routines
resident. Each routine in src/rondo is tagged
    @routine SSSS:OOO Name      its first byte's disc sector and offset in it
    @run BB:AAAA                the bank and address it runs at
and its C wrapper is `abi_Name`. This writes one table row for every tag that has a run and a non-static wrapper, so
that a case that makes a stage's overlay resident can call through its tables. A tag with no wrapper is counted in the
comment at the top of the output and left out: routine_at then reaches outside (machine.c), as it should.

    gen_routines.py OUT.c [SRC_DIR]
"""
import os
import re
import sys

TAG = re.compile(r"@routine\s+([0-9A-Fa-f]{4}):([0-9A-Fa-f]{1,4})\s+(\w+)")
RUN = re.compile(r"@run\s+([0-9A-Fa-f]{2}):([0-9A-Fa-f]{4})")
WRAPPER = re.compile(r"^void\s+(abi_\w+)\s*\(\s*void\s*\)\s*(?:\{|$)", re.M)


def main():
    out = sys.argv[1]
    top = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
    src = sys.argv[2] if len(sys.argv) > 2 else os.path.join(top, "src", "rondo")
    entries, wrappers = [], set()
    for area in sorted(os.listdir(src)):
        d = os.path.join(src, area)
        if area == "include" or not os.path.isdir(d):
            continue
        for fn in sorted(os.listdir(d)):
            if not fn.endswith(".c"):
                continue
            text = open(os.path.join(d, fn), encoding="utf-8", errors="replace").read()
            wrappers.update(WRAPPER.findall(text))
            pending = None
            for line in text.splitlines():
                t = TAG.search(line)
                if t:
                    pending = [int(t.group(1), 16), int(t.group(2), 16), t.group(3), None]
                    entries.append(pending)
                    continue
                r = RUN.search(line)
                if r and pending is not None and pending[3] is None:
                    pending[3] = (int(r.group(1), 16), int(r.group(2), 16))
    rows, skipped_run, skipped_wrapper = [], 0, 0
    for sector, offset, name, run in entries:
        if run is None:
            skipped_run += 1
        elif "abi_" + name not in wrappers:
            skipped_wrapper += 1
        else:
            rows.append((sector, offset, run[0], run[1], name))
    rows = sorted(set(rows))
    with open(out, "w") as f:
        f.write("/* Written by gen_routines.py from the @routine and @run tags of src/rondo; do not edit. */\n")
        f.write(f"/* {len(entries)} tags: {len(rows)} in the table, {skipped_run} with no @run, {skipped_wrapper} with no "
                f"abi_ wrapper. */\n")
        f.write('#include "harness.h"\n\n')
        for name in sorted({r[4] for r in rows}):
            f.write(f"void abi_{name}(void);\n")
        f.write("\nconst RoutineEntry routine_table[] = {\n")
        for sector, offset, bank, run, name in rows:
            f.write(f'    {{ 0x{sector:04X}, 0x{offset:03X}, 0x{bank:02X}, 0x{run:04X}, abi_{name}, "{name}" }},\n')
        f.write("    { 0, 0, 0, 0, 0, 0 }\n};\n")
        f.write(f"const unsigned routine_count = {len(rows)};\n")
    print(f"gen_routines: {len(entries)} tags, {len(rows)} in the table, {skipped_run} with no @run, "
          f"{skipped_wrapper} with no wrapper")


if __name__ == "__main__":
    main()
