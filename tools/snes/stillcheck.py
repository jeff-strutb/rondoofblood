#!/usr/bin/env python3
"""stillcheck.py -- prove a still frame, background and sprites, on bsnes against the original's picture.

    python3 tools/snes/stillcheck.py STAGE STEP DUMPBASE

STAGE is hex; DUMPBASE is a `dump` and `shot` of tools/snes/measure taken in that section
(DUMPBASE.video, DUMPBASE.ppm). The frame is converted twice: from the disc alone,
and with DUMPBASE's video memory and colours (--from-dump). Either way the sprite table is the
one the VDC holds in DUMPBASE.video: the picture shows that table, which is one copy older than
the one the game has just written to VRAM for the next frame. Each conversion is
tools/snes/assets/background.py and tools/snes/assets/still.py into one directory, built into
the test cartridge (tools/snes/build.py --show), run on bsnes by snesbox, and its picture
compared with DUMPBASE.ppm by tools/snes/piccmp.py over the whole 256 x 224, nothing left out.

Prints, for each conversion, the pixels that differ. Exit 1 when the from-dump conversion
differs anywhere, 0 otherwise. Its files go to build/snes/stillcheck/STAGE_STEP/.
"""
import os
import subprocess
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import piccmp  # noqa: E402

FRAMES = 10
ROWS = 224


def run(cmd):
    r = subprocess.run([sys.executable] + cmd if cmd[0].endswith(".py") else cmd,
                       capture_output=True, text=True, timeout=600)
    if r.returncode != 0:
        sys.exit(f"stillcheck: {' '.join(cmd)} failed\n{r.stdout}{r.stderr}")
    return r.stdout


def one(stage, step, base, out, dump):
    """Convert, build, run and compare: the differing pixels."""
    data = os.path.join(out, "dump" if dump else "disc")
    assets = os.path.join(TOP, "tools", "snes", "assets")
    flag = ["--from-dump", base] if dump else []
    sys.stdout.write(run([os.path.join(assets, "background.py"), f"{stage:02X}", str(step), "--out", data] + flag))
    sys.stdout.write(run([os.path.join(assets, "still.py"), f"{stage:02X}", str(step), base, "--out", data]
                         + (["--from-dump"] if dump else [])))
    run([os.path.join(TOP, "tools", "snes", "build.py"), "--show", data])
    script = os.path.join(data, "show.txt")
    with open(script, "w") as f:
        f.write(f"wait {FRAMES}\nshot show\n")
    run([os.path.join(TOP, "build", "snes", "tools", "snesbox"),
         "--core", os.path.join(TOP, "tools", "toolchains", "bsnes", "bsnes_libretro.dylib"),
         "--rom", os.path.join(TOP, "build", "snes", "bgshow.sfc"), "--script", script, "--out", data])
    return piccmp.compare(piccmp.pce_levels(base + ".ppm"), piccmp.snes_levels(os.path.join(data, "show.ppm")),
                          3, 0, ROWS)


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    stage, step, base = int(sys.argv[1], 16), int(sys.argv[2]), sys.argv[3]
    out = os.path.join(TOP, "build", "snes", "stillcheck", f"{stage:02X}_{step}")
    os.makedirs(out, exist_ok=True)
    failed = False
    for dump in (False, True):
        bad = one(stage, step, base, out, dump)
        name = "from the dump" if dump else "from the disc"
        print(f"stillcheck {stage:02X} step {step} {name}: {256 * ROWS} pixels compared, {len(bad)} differ")
        if bad:
            xs, ys = [b[0] for b in bad], [b[1] for b in bad]
            print(f"  in columns {min(xs)}-{max(xs)}, rows {min(ys)}-{max(ys)}")
        for x, y, a, b in bad[:10]:
            print("  (%d, %d): the original is level %d,%d,%d; the port shows %s"
                  % (x, y, *a, "no PC Engine colour" if None in b else "level %d,%d,%d" % b))
        failed |= dump and bool(bad)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
