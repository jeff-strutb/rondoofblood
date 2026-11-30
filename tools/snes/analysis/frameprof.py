#!/usr/bin/env python3
"""frameprof.py -- the profile split into frames, for the frames that run past a vertical blank: each one's length
and what its time is, and what each porting step would take off it.

    python3 tools/snes/analysis/frameprof.py BUILD RUNDIR INV.json [--scale S] [--json OUT]

--scale: the profile build's frames run longer than the cart's (its line interrupt); S = the normal build's median
frame time over the profile build's (frametime.py on both runs), applied to every frame's length.

The profile build samples the SA-1 once a line, in order (profile.py reads the ring between dumps without gaps).
Between two frames the SA-1 is in its idle loop (Native_KernelStart's KernelIdle); a frame is an unbroken run of busy
samples, its length in lines the run's length (a frame starts at the frame interrupt; a late frame's LateFrame stays
inside the run). A run over 262 lines ran past a vertical blank. A frame with the display off for a
load (Native_ClearScreenState or Native_WaitVblankDisplayOff in it: the stage's start, a restart) is counted apart. Each sample of a run is put in one class:
  sprites        the sprite writer (objsprites.s)
  vramedit       the PC Engine VRAM words edited in place, decoded into SNES cells at run time (vram.s: SetVramAddresses,
                 And/OrVramData, MaskVramRowsRandom, ClearStageBitRows, BlendStageTileRows, the NV* routines)
  expansion      translated code beyond the original instruction's length (overhead.py's split, by bytes)
  translated     the rest of the translated code (plain instructions)
  raster, map, colour, frame, helpers   the native PC Engine-shaped layers (raster.s; map.s; video.s NativeColour,
                 palette.s, PalSlot; frame.s and sa1.s apart from idle; helpers.s)
  other          other native code
Per overrunning frame: its excess over 262 lines, and the excess left after the removable classes go (expansion,
raster, map, colour, helpers, vramedit: the steps of ANALYSIS-NATIVE.md 3, each at what its replacement is estimated to cost);
that residue is what the sprite writer and the plain code must still give up, frame by frame.
"""
import bisect
import collections
import glob
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
RING, RING_BYTES, IDX = 0x30000, 0xE000, 0x3E000
LINES = 262
# what the native replacement still costs, as a fraction of the class's time today (ANALYSIS-NATIVE.md 2)
KEEP = {"expansion": 0.0, "raster": 0.15, "map": 0.0, "colour": 0.0, "helpers": 0.0, "vramedit": 0.1}


def main():
    build, run, invp = sys.argv[1], sys.argv[2], sys.argv[3]
    out = sys.argv[sys.argv.index("--json") + 1] if "--json" in sys.argv else None
    scale = float(sys.argv[sys.argv.index("--scale") + 1]) if "--scale" in sys.argv else 1.0
    import huc
    disc = open(os.path.join(TOP, "build", "rondo", "disc", "track02.bin"), "rb").read()
    inv = json.load(open(invp))["routines"]
    native_dir = os.path.join(build, "..", "src", "tools", "snes", "native")
    if not os.path.isdir(native_dir):
        native_dir = os.path.join(TOP, "tools", "snes", "native")
    lab_file = {}
    for p in glob.glob(os.path.join(native_dir, "*.s")):
        for ln in open(p, errors="replace"):
            m = re.match(r"([A-Za-z_]\w*):", ln)
            if m:
                lab_file.setdefault(m.group(1), os.path.basename(p))
    unit_of, unit = {}, None
    for ln in open(os.path.join(build, "game.s")):
        m = re.match(r"; ---- (\S+)", ln)
        if m:
            unit = m.group(1)
            continue
        m = re.match(r"(\w+):", ln)
        if m and unit:
            unit_of[m.group(1)] = unit
    labs = []
    for ln in open(os.path.join(build, "cart.lbl")):
        p = ln.split()
        if len(p) >= 3:
            n = p[2].lstrip(".")
            if not n.startswith("@") and not n.startswith("__"):
                labs.append((int(p[1], 16), n))
    labs.sort()
    addrs = [a for a, _ in labs]
    exp = {}
    for i, (a, n) in enumerate(labs):
        m = re.match(r"N([0-9A-F]{6})_([0-9A-F]{4})_\d+$", n)
        if m and i + 1 < len(labs):
            o = huc.decode(disc, int(m.group(1), 16), int(m.group(2), 16))[0]
            t = labs[i + 1][0] - a
            exp[n] = max(0.0, (t - o) / t) if t > 0 else 0.0

    def classes(n):
        u = unit_of.get(n, n)
        if u == "Native_KernelStart":
            return None
        if u in inv or re.match(r"[REL]_", u):
            e = exp.get(n, 0.0)
            return (("expansion", e), ("translated", 1 - e))
        f = lab_file.get(u, "")
        if f == "objsprites.s":
            return (("colour", 1.0),) if u == "PalSlot" else (("sprites", 1.0),)
        if f == "vram.s":
            return (("vramedit", 1.0),)
        if f == "raster.s":
            return (("raster", 1.0),)
        if f == "map.s":
            return (("map", 1.0),)
        if f == "palette.s" or u == "NativeColour":
            return (("colour", 1.0),)
        if f in ("frame.s", "sa1.s"):
            return (("frame", 1.0),)
        if f == "helpers.s":
            return (("helpers", 1.0),)
        return (("other", 1.0),)
    frames, cur, prev = [], None, None
    frames_units, cur_units = [], None
    for p in sorted(glob.glob(os.path.join(run, "b*.bwram"))):
        bw = open(p, "rb").read()
        idx = struct.unpack_from("<H", bw, IDX)[0]
        if prev is not None:
            for i in range(0, (idx - prev) % RING_BYTES, 4):
                pc, pb = struct.unpack_from("<HB", bw, RING + (prev + i) % RING_BYTES)
                k = bisect.bisect_right(addrs, pb << 16 | pc) - 1
                cl = classes(labs[k][1] if k >= 0 else "?")
                if cl is None:
                    if cur is not None:
                        frames.append(cur)
                        cur = None
                    continue
                if cur is None:
                    cur = collections.Counter()
                    cur_units = collections.Counter()
                    frames_units.append(cur_units)
                for c, w in cl:
                    cur[c] += w * scale
                cur_units[unit_of.get(labs[k][1], labs[k][1]) if k >= 0 else "?"] += scale
        prev = idx
    loads = [i for i, u in enumerate(frames_units) if u["Native_ClearScreenState"] or u["Native_WaitVblankDisplayOff"]]
    print("load frames (display off): %d, lines %s" % (len(loads), sorted(int(sum(frames[i].values())) for i in loads)))
    keep = [i for i in range(len(frames)) if i not in set(loads)]
    lens = [sum(frames[i].values()) for i in keep]
    over = [(sum(frames[i].values()), frames[i]) for i in keep if sum(frames[i].values()) > LINES]
    print("%d game frames; %d over %d lines" % (len(lens), len(over), LINES))
    res = []
    for n, f in over:
        removable = sum(f[c] * (1 - KEEP[c]) for c in KEEP)
        left = n - removable
        res.append((n, n - LINES, left - LINES, f))
    after = [r for r in res if r[2] > 0]
    print("after the removable classes go: %d frames still over" % len(after))
    if after:
        need = sorted(r[2] for r in after)
        sp = sorted(r[2] / max(1, r[3]["sprites"]) for r in after)
        print("  their excess still to cut: median %d lines, 90th %d, max %d" % (
            need[len(need) // 2], need[int(len(need) * .9)], need[-1]))
        print("  as a share of that frame's sprite-writer time: median %.0f%%, 90th %.0f%%, max %.0f%%" % (
            100 * sp[len(sp) // 2], 100 * sp[int(len(sp) * .9)], 100 * sp[-1]))
    big = sorted(range(len(frames)), key=lambda i: -sum(frames[i].values()))[:6]
    print("the longest frames:")
    for i in big:
        print("  %5d lines: %s" % (sum(frames[i].values()), ", ".join("%s %d" % kv for kv in frames_units[i].most_common(5))))
    tot = collections.Counter()
    for n, f in over:
        tot.update(f)
    T = sum(tot.values())
    print("the overrunning frames' time by class:", ", ".join("%s %.1f%%" % (c, 100 * v / T) for c, v in tot.most_common()))
    # the path: the frames still over after each step, in order
    steps = [("the translation's expansion (porting sets A-D)", ("expansion",)), ("raster bands", ("raster",)),
             ("BG map, terrain", ("map",)), ("colours", ("colour",)), ("NativeTst", ("helpers",)),
             ("VRAM edits at build time", ("vramedit",))]
    done = set()
    print("the path, game frames still over %d lines after each step:" % LINES)
    for nm, cl in steps:
        done |= set(cl)
        left = [n - sum(f[c] * (1 - KEEP[c]) for c in done) for n, f in over]
        print("  %-48s %3d" % ("after " + nm, sum(1 for x in left if x > LINES)))
    left = sorted(((n - sum(f[c] * (1 - KEEP[c]) for c in done), f) for n, f in over), key=lambda x: -x[0])
    rest = [(x - LINES, f["sprites"]) for x, f in left if x > LINES]
    if rest:
        need = sorted(r for r, _ in rest)
        frac = sorted(r / max(1.0, s_) for r, s_ in rest)
        print("  then the sprite writer: in those %d frames cut median %d lines (%.0f%% of its time there), 90th %d "
              "(%.0f%%), max %d (%.0f%%)" % (len(rest), need[len(need) // 2], 100 * frac[len(frac) // 2],
                                           need[int(len(need) * .9)], 100 * frac[int(len(frac) * .9)],
                                           need[-1], 100 * frac[-1]))
        idx = {id(f): i for i, f in enumerate(frames)}
        print("  the frames with the most still to cut (their top routines):")
        for x, f in left[:5]:
            u = frames_units[idx[id(f)]]
            print("    %4d over: %s" % (x - LINES, ", ".join("%s %d" % kv for kv in u.most_common(6))))
    if out:
        json.dump({"frames": lens, "over": [[r[0], r[1], r[2], dict(r[3])] for r in res]}, open(out, "w"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
