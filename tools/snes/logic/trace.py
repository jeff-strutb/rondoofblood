#!/usr/bin/env python3
"""trace.py -- record the original's routines during Stage 0's play: the cases the port's proofs replay.

    python3 tools/snes/logic/trace.py scope            the window's executed code only (for scope.py)
    python3 tools/snes/logic/trace.py all BB:AAAA      every call of that one routine, to build/snes/logic/all_run/
    python3 tools/snes/logic/trace.py cases FILE...    every routine of those asm/rondo files that scope.py
                                                       found entered in the window, plus build/snes/logic/extra.txt

Both run tools/snes/measure's harness (build/snes/tools/measure) on tools/snes/logic/trace_00.txt: the new
game, then film_00's pad (tools/snes/scripts/pce/film_00.txt: seeded random play 3100 for 2,600 frames,
then 3401 for 4,600), with the trace window over core frames 12,813 to 17,312, the whole pass of Stage 0's
play that film_00 records. Each core frame of the two runs is the same: the pad is the same and the trace
changes nothing the core does.

`scope` writes build/snes/logic/scope_run/trace/ (exec.bin, banks_start.bin, banks_end.bin; its routine
list is RichterReadPad alone, needed to turn the trace on). `cases` writes build/snes/logic/cases_run/trace/
(cases.bin, paths.bin, summary.csv), from the list build/snes/logic/cases_run/list.txt. What a case holds and
how cases are chosen is measure.c's head.
"""
import csv
import os
import subprocess
import sys
import time

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
OUT = os.path.join(TOP, "build", "snes", "logic")
CUE = os.path.join(TOP, "references", "Akumajou Dracula X - Chi no Rondo (Japan)",
                   "Akumajou Dracula X - Chi no Rondo (Japan).cue")
SCRIPT = os.path.join(TOP, "tools", "snes", "logic", "trace_00.txt")


def run(name, lines, extra=""):
    out = os.path.join(OUT, name)
    os.makedirs(out, exist_ok=True)
    lst = os.path.join(out, "list.txt")
    with open(lst, "w") as f:
        f.write("".join(ln + "\n" for ln in lines))
    script = os.path.join(out, "script.txt")
    body = open(SCRIPT).read().replace("trace list LIST", "trace list " + lst + "\n" + extra.rstrip("\n")).replace("LIST", lst).replace(
        "../scripts/pce/", os.path.join(TOP, "tools", "snes", "scripts", "pce") + "/")
    with open(script, "w") as f:
        f.write(body)
    t = time.time()
    r = subprocess.run([os.path.join(TOP, "build", "snes", "tools", "measure"),
                        "--core", os.path.join(TOP, "tools", "toolchains", "pce", "mednafen_pce_libretro.dylib"),
                        "--cue", CUE, "--system", os.path.join(TOP, "build", "rondo", "system"),
                        "--script", script, "--out", out, "--idle", "D2174-D2176", "--from", "99999999"],
                       capture_output=True, text=True, timeout=3600)
    print((r.stdout + r.stderr).strip().splitlines()[-1] if (r.stdout + r.stderr).strip() else "", f"[{time.time() - t:.0f} s]")
    return r.returncode


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "all":
        # every call of one routine (measure's `trace all`), the routine alone in the list
        return run("all_run", [sys.argv[2] + " Routine"], extra=f"trace all {sys.argv[2]}\n")
    if len(sys.argv) >= 2 and sys.argv[1] == "scope":
        return run("scope_run", ["6D:B611 RichterReadPad"])
    if len(sys.argv) >= 3 and sys.argv[1] == "cases":
        files = set(sys.argv[2:])
        lines = []
        with open(os.path.join(OUT, "scope.csv")) as f:
            for row in csv.DictReader(f):
                if row["entered"] == "1" and row["file"] in files and row["class"] != "sound":
                    lines.append(f"{row['run']} {row['routine']}")
        extra = os.path.join(OUT, "extra.txt")
        if os.path.exists(extra):
            lines += [ln.strip() for ln in open(extra) if ln.strip() and not ln.startswith("#")]
        seen, uniq = set(), []
        for ln in lines:
            if ln.split()[0] not in seen:
                seen.add(ln.split()[0])
                uniq.append(ln)
        print(f"trace: {len(uniq)} routines")
        return run("cases_run", uniq)
    sys.exit(__doc__)


if __name__ == "__main__":
    sys.exit(main())
