#!/usr/bin/env python3
"""colours_probe.py -- run one stage colour effect in the built ROM on bsnes and print a CGRAM entry per frame.

    python3 tools/snes/native/colours_probe.py --rom build/snes/rondo.sfc --stage 0 --character 0 --kind 1 --script 0x84 --entry 0 --frames 80 [--wait 8500]

The ROM runs from power on to --wait (the file menu: nothing else writes the stage's colour entries there that matters for the entry watched), then snesbox's `exchange`
writes the game's own state (BW-RAM / internal RAM through snes/game/state.map names): bg_pal's context 0 (the stage's script slots), the stage and character, room 0/0, and one
script slot with the kind and script number, so the stage's own routines (RunScriptSlotsByPause -> StageEffect*) run on the stage's data. After that each frame is one `run 1`
and a `dump`; the CGRAM words of the entries asked for are read from OUT/NAME.video. Prints `frame entry:$WORD ...`. The original's lists: tools/snes/native/colours.py K1/K2/K4/K5."""
import argparse, os, struct, subprocess, sys, shutil
HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))

BW_ENG = 0x10000                      # BW-RAM bank $41 = memory 1, offset $10000
BGPAL = 0x8000 + 0x3400               # ENG_BG + $3400
ENG_CGRAM = BW_ENG + 0x0400
BGPAL_VARS = BW_ENG + BGPAL + 0x0700
SLOT = {"Kind": 0x0FB0, "Script": 0x0FBC, "Field18": 0x0FC8, "Field24": 0x0FD4, "Timer": 0x0FE0}     # BW-RAM bank $40 ($6xxx window, state.map)
IRAM = {"zStage": 0x81, "zCharacter": 0x9F, "zField82": 0x82, "zField83": 0x83}


def block(mem, off, data):
    return struct.pack("<BIH", mem, off, len(data)) + bytes(data)


def run(rom, stage, character, step, room_entry, kind, script, slot, frames, wait, out):
    """Runs the effect and returns the CGRAM (256 words) after each of `frames` frames."""
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    recs = [block(2, v, [x]) for v, x in ((IRAM["zStage"], stage), (IRAM["zCharacter"], character), (IRAM["zField82"], step), (IRAM["zField83"], room_entry))]
    recs += [block(1, BGPAL_VARS + 0x08, [0]),                                # BgPalCtx = 0: the stage's script slots
             block(1, BGPAL_VARS + 0xB0, [0])]                                # BgPalStOk = 0: the stage's colour data is chosen again
    for k, v in (("Kind", kind), ("Script", script), ("Field18", 0), ("Field24", 0), ("Timer", 0)):
        recs.append(block(1, SLOT[k] + slot, [v]))
    rec = struct.pack("<H", len(recs)) + b"".join(recs) + struct.pack("<BIB", 1, 0x22300, 0)       # flag: a BW-RAM byte that is 0: no frame is waited for
    open(os.path.join(out, "set.in"), "wb").write(b"RONDOXCH" + rec)
    sc = [f"wait {wait}", f"exchange {os.path.relpath(os.path.join(out, 'set.in'), TOP)} {os.path.relpath(os.path.join(out, 'set.out'), TOP)} 4"]
    for f in range(frames):
        sc += ["run 1", f"dump f{f:03d}"]
    open(os.path.join(out, "script.txt"), "w").write("\n".join(sc) + "\n")
    r = subprocess.run([os.path.join(TOP, "build/snes/tools/snesbox"), "--core", os.path.join(TOP, "tools/toolchains/bsnes/bsnes_libretro.dylib"), "--rom", rom,
                        "--script", os.path.join(out, "script.txt"), "--out", out], capture_output=True, text=True, cwd=TOP, timeout=3000)
    if r.returncode:
        sys.exit(r.stdout + r.stderr)
    res = []
    for f in range(frames):
        v = open(os.path.join(out, f"f{f:03d}.video"), "rb").read()
        cg = v[65536 + 544:65536 + 544 + 512]
        res.append([cg[2 * e] | cg[2 * e + 1] << 8 for e in range(256)])
        for ext in ("video", "wram", "bwram", "iram", "frame"):
            pth = os.path.join(out, f"f{f:03d}.{ext}")
            if os.path.exists(pth):
                os.remove(pth)
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--rom", default=os.path.join(TOP, "build/snes/rondo.sfc"))
    ap.add_argument("--stage", type=lambda x: int(x, 0), default=0)
    ap.add_argument("--character", type=int, default=0)
    ap.add_argument("--step", type=int, default=0)
    ap.add_argument("--entry-room", type=int, default=0)
    ap.add_argument("--kind", type=lambda x: int(x, 0), required=True)
    ap.add_argument("--script", type=lambda x: int(x, 0), required=True)
    ap.add_argument("--slot", type=int, default=5)
    ap.add_argument("--entry", default="0", help="CGRAM entries to print, comma separated")
    ap.add_argument("--frames", type=int, default=60)
    ap.add_argument("--wait", type=int, default=8500)
    ap.add_argument("--out", default=os.path.join(TOP, "build/snes/crun/probe"))
    a = ap.parse_args()
    res = run(a.rom, a.stage, a.character, a.step, a.entry_room, a.kind, a.script, a.slot, a.frames, a.wait, a.out)
    ents = [int(x, 0) for x in a.entry.split(",")]
    prev = None
    for f, cg in enumerate(res):
        words = [cg[e] for e in ents]
        if words != prev:
            print(f"{f:4d} " + " ".join(f"{e}:${w:04X}" for e, w in zip(ents, words)))
        prev = words


if __name__ == "__main__":
    main()
