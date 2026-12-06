#!/usr/bin/env python3
"""roomverify.py -- run the port's stage rooms on bsnes the way the original's room scripts (tools/snes/scripts/pce/room_SS_STEP_ENTRY.txt) enter them, and
compare the picture with the original's dump of the same room (build/snes/measure/room_SS_STEP_ENTRY/room.ppm).

    python3 tools/snes/native/roomverify.py [--base STATE] [--out DIR] [--only 0B_1_01,..] [--jobs N]

BASE is a snesbox state of the port in Stage 0 play (default build/rooms_run/boot/play0.state). The original's script goes: the continue screen, poke zStage,
press I (ModeDead restarts the stage in zStage), wait, poke the entry (zField83, zField87, zField8C, zSubStep), wait 40, shot. Here the continue screen is
replaced by the three pokes that put the port into ModeDead's exit (zGameMode 7, zModeDone 1, zStage), and every other poke and wait is the script's.
Pokes are snesbox `exchange` records with a flag byte that already reads 0 (the writes are made between frames).
Compared: the original's `room` picture rows 3-226 against the port's 224 rows (tools/snes/piccmp.py), leaving out every original sprite's box
(tools/snes/bgcheck.py sprite_boxes) and the HUD's rows 0-39. Writes DIR/SS_STEP_ENTRY/{room.ppm,room.png,result.txt}.
"""
import argparse
import concurrent.futures
import os
import re
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes"))
import bgcheck  # noqa: E402
import piccmp  # noqa: E402

SNESBOX = os.path.join(TOP, "build", "snes", "tools", "snesbox")
CORE = os.path.join(TOP, "tools", "toolchains", "bsnes", "bsnes_libretro.dylib")
MEASURE = os.path.join(TOP, "build", "snes", "measure")
SCRIPTS = os.path.join(TOP, "tools", "snes", "scripts", "pce")
ZMODE, ZMODEDONE, ZSTAGE = 0x30, 0x37, 0x81
WAIT_START = 37
SETTLE = int(os.environ.get('ROOMS_SETTLE', '62'))                     # after a door change the original is picture-ready in 40 frames; the port loads for about 45 (measured: perframe dumps of 0B_1_01), so the picture is taken at 150


def exch(path, pokes):
    """an exchange file of one record: IRAM pokes (offset, value); the flag is WRAM byte 0x1FFFF (nothing sets it)."""
    blocks = b"".join(struct.pack("<BIH", 2, off, 1) + bytes([v]) for off, v in pokes)
    rec = struct.pack("<H", len(pokes)) + blocks + struct.pack("<BIB", 0, 0x1FFFF, 0)
    with open(path, "wb") as f:
        f.write(b"RONDOXCH" + rec)


def parse(name):
    """the original's script after its continue-screen include: [('poke', addr, v) | ('wait', n) | ('shot', name)] up to the dump 'room'."""
    ops = []
    for ln in open(os.path.join(SCRIPTS, name + ".txt")):
        ln = ln.split("#")[0].strip()
        if not ln or ln.startswith("include"):
            continue
        w = ln.split()
        if w[0] == "poke":
            ops.append(("poke", int(w[1], 16), int(w[2], 16)))
        elif w[0] == "wait":
            ops.append(("wait", int(w[1])))
        elif w[0] == "press":
            ops.append(("press", w[1], int(w[2])))
        elif w[0] == "shot":
            ops.append(("shot", w[1]))
    shots = [o[1] for o in ops if o[0] == "shot"]
    last = "room" if "room" in shots else "entered"
    for i, o in enumerate(ops):
        if o == ("shot", last):
            return ops[:i + 1], last
    raise SystemExit("roomverify: no shot room/entered in " + name)


def run_one(base, out, key):
    d = os.path.join(out, key)
    os.makedirs(d, exist_ok=True)
    ops, last = parse("room_" + key)
    lines = ["loadstate " + os.path.relpath(base, d)]
    n = 0
    def poke(pairs):
        nonlocal n
        n += 1
        p = os.path.join(d, "x%d.in" % n)
        exch(p, pairs)
        lines.append("exchange x%d.in x%d.out 1" % (n, n))
    first = True
    after_first = False
    for op in ops:
        if op[0] == "poke":
            a = op[1] - 0x2000
            if first and a == ZSTAGE:
                poke([(ZSTAGE, op[2]), (ZMODE, 7), (ZMODEDONE, 1)])
                first = False
                after_first = True
            else:
                poke([(a, op[2])])
        elif op[0] == "press":
            pass                                    # the continue screen's I: replaced by the pokes above
        elif op[0] == "wait":
            n_w = op[1]
            first_wait = after_first
            if after_first:                         # the port's ModeDead -> StageEnter takes 34-36 frames (the original's 40 frames after `press I` fall just after the load): the step is poked in mode 4, as the original's is, before InitStage reads it (measured on the 13 stages: mode 4 lasts frames 34-42)
                n_w = WAIT_START if n_w <= 100 else n_w
                after_first = False
            lines.append("wait %d" % (max(n_w, SETTLE) if lines[-1].startswith("exchange") and op[1] == 40 and not first_wait else n_w))
        elif op[0] == "shot":
            lines.append("shot " + op[1])
            lines.append("dump " + op[1])
    open(os.path.join(d, "run.txt"), "w").write("\n".join(lines) + "\n")
    for f in ("rondo.sfc", "rondo.msu"):
        if not os.path.exists(os.path.join(d, f)):
            os.symlink(os.path.join(TOP, "build", "snes", f), os.path.join(d, f))
    for f in os.listdir(os.path.join(TOP, "build", "snes")):
        if f.endswith(".pcm") and not os.path.exists(os.path.join(d, f)):
            os.symlink(os.path.join(TOP, "build", "snes", f), os.path.join(d, f))
    r = subprocess.run([SNESBOX, "--core", CORE, "--rom", os.path.join(d, "rondo.sfc"), "--script", os.path.join(d, "run.txt"), "--out", d],
                       capture_output=True, text=True, timeout=900, cwd=d)
    if r.returncode:
        return key, "snesbox failed: " + r.stderr[-300:]
    src = os.path.join(MEASURE, "room_" + key)
    video = open(os.path.join(src, last + ".video"), "rb").read()
    boxes = bgcheck.sprite_boxes(video) + [(0, 0, 256, 40)]
    pce = piccmp.pce_levels(os.path.join(src, last + ".ppm"))
    snes = piccmp.snes_levels(os.path.join(d, last + ".ppm"))
    bad = piccmp.compare(pce, snes, 3, 0, 224, boxes)
    comp = sum(1 for y in range(224) for x in range(256) if not piccmp.ignored(boxes, x, y))
    subprocess.run(["sips", "-s", "format", "png", os.path.join(d, last + ".ppm"), "--out", os.path.join(d, "room.png")], capture_output=True)
    msg = "%s: compared %d, differ %d" % (key, comp, len(bad))
    if bad:
        xs, ys = [b[0] for b in bad], [b[1] for b in bad]
        msg += " (columns %d-%d rows %d-%d)" % (min(xs), max(xs), min(ys), max(ys))
    open(os.path.join(d, "result.txt"), "w").write(msg + "\n")
    return key, msg


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--base", default=os.path.join(TOP, "build", "rooms_run", "boot", "play0.state"))
    ap.add_argument("--out", default=os.path.join(TOP, "build", "rooms_run", "verify"))
    ap.add_argument("--only")
    ap.add_argument("--jobs", type=int, default=4)
    a = ap.parse_args()
    keys = sorted(m.group(1) for f in os.listdir(MEASURE) if (m := re.match(r"^room_(.+)$", f)))
    if a.only:
        keys = [k for k in keys if k in a.only.split(",")]
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        for k, msg in ex.map(lambda k: run_one(a.base, a.out, k), keys):
            print(msg, flush=True)


if __name__ == "__main__":
    main()
