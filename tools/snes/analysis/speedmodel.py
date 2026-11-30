#!/usr/bin/env python3
"""speedmodel.py -- the frame times and frames finished to expect after each porting step, from a run's measured
frame times (frametime.py's JSON) and the profile's shares (profile.py, overhead.py).

    python3 tools/snes/analysis/speedmodel.py FT.json PROFILE.json OVERHEAD.json

The model: a frame's time is its busy lines; a step that removes a share s of all the SA-1's samples (busy share b)
shortens every frame by the fraction s / b (uniform: the profile is the run's average, so a frame heavy in one
subsystem gains more or less than this). A frame of t lines finishes in ceil(t / 262) vertical blanks, so frames
finished = vertical blanks / mean blanks a frame. The steps and their removed shares:
  sets A-D (translated.py's subsystems): the translation's expansion in each (overhead.py), hand-ported away;
  I-RAM: the hottest object arrays moved from BW-RAM to I-RAM: one SA-1 cycle saved a BW-RAM byte (measured: 20.0
    master clocks a loop pass reading BW-RAM, 18.0 reading I-RAM), taken as 1/5 of the BW-RAM samples' time in the
    ten arrays' share (hotram.py: 74% of the object arrays' samples);
  the layers: the native layers that redo PC Engine work (raster bands, BAT reads, colours by write, map folding,
    NativeTst), at the share they cost today, less what the native design still spends (each stated below).
Every number printed is the model's; the doc gives the measured ones beside them.
"""
import json
import math
import sys

LINES = 262


def finished(times, scale):
    blanks = [max(1, math.ceil(t * scale / LINES)) for t in times]
    return len(times) * len(times) / sum(blanks), sorted(t * scale for t in times)


def main():
    ft = json.load(open(sys.argv[1]))
    pr = json.load(open(sys.argv[2]))
    ov = json.load(open(sys.argv[3]))
    total = pr["samples"]
    idle = pr["units"].get("Native_KernelStart", 0)
    busy = (total - idle) / total
    times = ft["times"]
    vb, fin = ft["vblanks"], ft["finished"]
    sets = {s: v[2] / total for s, v in ov["sets"].items()}
    steps = [
        ("set B objects and enemies: the translation's expansion", sets.get("B", 0)),
        ("set A Richter", sets.get("A", 0)),
        ("set C stage frame, camera, scroll", sets.get("C", 0)),
        ("set D modes, kernel", sets.get("D", 0)),
        ("I-RAM for the ten hottest object arrays", 0.2 * 0.74 * 0.65 * 0.213 * ov["total"] / total),
        ("raster bands from build-time HDMA tables (raster.s 2.06%, ~0.3% left)", 0.0176),
        ("terrain from a build-time collision map (NativeBatRead 0.86%)", 0.0086),
        ("colours at build time (NativeColour 0.37%, palette.s 0.15%)", 0.0052),
        ("BG map in SNES form, no BAT shadow or fold (MapPut, NativeFoldHV, MapFold 0.54%)", 0.0054),
    ]
    print("measured: %d vertical blanks, %d frames finished (%.1f%%); busy %.1f%% of the SA-1's samples" % (
        vb, fin, 100 * fin / vb, 100 * busy))
    s0 = sorted(times)
    print("  frame time median %d lines, 90th %d, max %d" % (s0[len(s0) // 2], s0[int(len(s0) * .9)], s0[-1]))
    removed = 0.0
    for name, share in steps:
        removed += share
        scale = (busy - removed) / busy
        per, st = finished(times, scale)
        print("after %-78s -%.2f%% (cum. %.2f%%): median %3d, 90th %3d, max %3d; finished ~%.0f of %d (%.1f%%)" % (
            name, 100 * share, 100 * removed, st[len(st) // 2], st[int(len(st) * .9)], st[-1],
            vb * len(times) / sum(max(1, math.ceil(t * scale / LINES)) for t in times),
            vb, 100 * len(times) / sum(max(1, math.ceil(t * scale / LINES)) for t in times)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
