#!/usr/bin/env python3
"""bgcheck.py -- prove a section's converted background on bsnes against the original's picture.

    python3 tools/snes/bgcheck.py STAGE STEP DUMPBASE

STAGE is hex; DUMPBASE is a `dump` and `shot` of tools/snes/measure taken in that section
(DUMPBASE.video, DUMPBASE.ppm). The section is converted twice by tools/snes/assets/background.py:
from the disc alone, and with DUMPBASE's video memory and colours (--from-dump). Each is built
into the background test cartridge (tools/snes/build.py --show), run on bsnes by snesbox, and
its picture compared with DUMPBASE.ppm by tools/snes/piccmp.py, leaving out every sprite's box:

  - a sprite table entry (y, x, pattern, attribute) of DUMPBASE.video covers picture x - 32 to
    x - 32 + w and y - 64 to y - 64 + h; w is 32 when attribute bit 8 is set, else 16; h is 16,
    32, 64, 64 for attribute bits 12-13 = 0 to 3 (the core's sprite_height_tab, vdc.cpp);
  - each box is widened by 2 pixels on every side, as the picture is a frame later than the
    dump; entries with x and y both 0 are left out.

It also checks the scroll the converter chose against the original's registers: HOFS = BXR
mod 512 and (VOFS + 1) mod 512 = BYR mod 512.

Prints, for each conversion, the pixels compared and those that differ. Exit 1 when the
from-dump conversion differs anywhere or a scroll check fails, 0 otherwise. Its files go to
build/snes/bgcheck/STAGE_STEP/.
"""
import json
import os
import struct
import subprocess
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import piccmp  # noqa: E402

SPRITES_AT = 131072             # the sprite table in a .video dump: 64 entries of 4 words
REGISTERS_AT = 132608           # 19 registers of 4 bytes; 4 is BXR, 5 is BYR
HEIGHT = (16, 32, 64, 64)
PAD = 2
FRAMES = 10


def sprite_boxes(video):
    boxes = []
    for i in range(64):
        y, x, _, attr = struct.unpack_from("<4H", video, SPRITES_AT + 8 * i)
        if x == 0 and y == 0:
            continue
        x, y = (x & 0x3FF) - 32, (y & 0x3FF) - 64
        w, h = 32 if attr & 0x100 else 16, HEIGHT[(attr >> 12) & 3]
        boxes.append((x - PAD, y - PAD, x + w + PAD, y + h + PAD))
    return boxes


def run(cmd):
    r = subprocess.run([sys.executable] + cmd if cmd[0].endswith(".py") else cmd,
                       capture_output=True, text=True, timeout=600)
    if r.returncode != 0:
        sys.exit(f"bgcheck: {' '.join(cmd)} failed\n{r.stdout}{r.stderr}")
    return r.stdout


def one(stage, step, base, out, dump):
    """Convert, build, run and compare: (pixels compared, differing pixels, meta)."""
    data = os.path.join(out, "dump" if dump else "disc")
    cmd = [os.path.join(TOP, "tools", "snes", "assets", "background.py"), f"{stage:02X}", str(step), "--out", data]
    sys.stdout.write(run(cmd + (["--from-dump", base] if dump else [])))
    run([os.path.join(TOP, "tools", "snes", "build.py"), "--show", data])
    script = os.path.join(data, "show.txt")
    with open(script, "w") as f:
        f.write(f"wait {FRAMES}\nshot show\n")
    run([os.path.join(TOP, "build", "snes", "tools", "snesbox"),
         "--core", os.path.join(TOP, "tools", "toolchains", "bsnes", "bsnes_libretro.dylib"),
         "--rom", os.path.join(TOP, "build", "snes", "bgshow.sfc"), "--script", script, "--out", data])
    boxes = sprite_boxes(open(base + ".video", "rb").read())
    rows = 224
    compared = sum(1 for y in range(rows) for x in range(256) if not piccmp.ignored(boxes, x, y))
    bad = piccmp.compare(piccmp.pce_levels(base + ".ppm"), piccmp.snes_levels(os.path.join(data, "show.ppm")),
                         3, 0, rows, boxes)
    return compared, bad, json.load(open(os.path.join(data, "meta.json")))


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    stage, step, base = int(sys.argv[1], 16), int(sys.argv[2]), sys.argv[3]
    out = os.path.join(TOP, "build", "snes", "bgcheck", f"{stage:02X}_{step}")
    os.makedirs(out, exist_ok=True)
    video = open(base + ".video", "rb").read()
    bxr, byr = (struct.unpack_from("<I", video, REGISTERS_AT + 4 * r)[0] for r in (4, 5))
    failed = False
    for dump in (False, True):
        compared, bad, meta = one(stage, step, base, out, dump)
        name = "from the dump" if dump else "from the disc"
        for what, ok in ((f"HOFS {meta['hofs']} = BXR {bxr} mod 512", meta["hofs"] == bxr % 512),
                         (f"VOFS {meta['vofs']} + 1 = BYR {byr} mod 512", (meta["vofs"] + 1) % 512 == byr % 512)):
            print(("ok    " if ok else "WRONG ") + f"{name}: {what}")
            failed |= not ok
        print(f"bgcheck {stage:02X} step {step} {name}: {compared} pixels compared, {len(bad)} differ")
        for x, y, a, b in bad[:10]:
            print("  (%d, %d): the original is level %d,%d,%d; the port shows %s"
                  % (x, y, *a, "no PC Engine colour" if None in b else "level %d,%d,%d" % b))
        if dump and bad:
            failed = True
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
