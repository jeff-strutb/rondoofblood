#!/usr/bin/env python3
"""run.py NAME...: measure the original on each tools/snes/scripts/pce/NAME.txt.

Each run goes to build/snes/measure/NAME (frames.csv and the rest; see measure.c).
With no names, every script that does not start with an underscore. Runs side by side.
"""
import glob, os, subprocess, sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
SCRIPTS = os.path.join(TOP, "tools", "snes", "scripts", "pce")
CUE = os.path.join(TOP, "references", "Akumajou Dracula X - Chi no Rondo (Japan)",
                   "Akumajou Dracula X - Chi no Rondo (Japan).cue")
IDLE = "D2174-D2176"    # KernelIdle: bank $69 offset $0174, a jump to itself


def main():
    names = sys.argv[1:] or sorted(os.path.basename(p)[:-4] for p in glob.glob(os.path.join(SCRIPTS, "*.txt"))
                                   if not os.path.basename(p).startswith("_"))
    procs = []
    for n in names:
        out = os.path.join(TOP, "build", "snes", "measure", n)
        os.makedirs(out, exist_ok=True)
        cmd = [os.path.join(TOP, "build", "snes", "tools", "measure"),
               "--core", os.path.join(TOP, "tools", "toolchains", "pce", "mednafen_pce_libretro.dylib"),
               "--cue", CUE, "--system", os.path.join(TOP, "build", "rondo", "system"),
               "--script", os.path.join(SCRIPTS, n + ".txt"), "--out", out, "--idle", IDLE, "--from", "20000"]
        procs.append((n, subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)))
    bad = 0
    for n, p in procs:
        text, _ = p.communicate(timeout=1800)
        last = text.strip().splitlines()[-1] if text.strip() else ""
        print(f"{n}: {last}")
        bad |= p.returncode != 0
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
