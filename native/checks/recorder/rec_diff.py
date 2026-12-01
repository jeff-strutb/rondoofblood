#!/usr/bin/env python3
"""rec_diff.py: compares two recordings of recorder.c (README.md) and says where they first differ. The recorder's own
check of itself: the same input twice gives no difference (exit 0), a changed input or a planted change does (exit 1).
It is not the conversion's comparison (stage 3, over state_fields.csv); it is the instrument that comparison is built
from, and what shows the instrument can see a change.

  rec_diff.py A B [--ignore-pad] [--plant FRAME:REGION:OFFSET:XOR]

Compares, frame by frame: every scalar column of frames.csv (the pad columns too, unless --ignore-pad), then every
region's bytes. Then the event files that both recordings have (psg.csv, calls.csv, video_writes.csv) line by line.
Prints the first difference of each kind found. --plant changes B in memory before comparing: at frame FRAME (1-based)
the byte at OFFSET of region REGION (a name from regions.csv, e.g. WRAM) is XORed with XOR (decimal or 0x hex), and the
change stays from there on, as a real change in a region would; the comparison must report it at that frame.
Exit 0 when the two are the same, 1 when they differ, 2 for a usage error.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rec_read import Recording  # noqa: E402


def main(argv):
    args = argv[1:]
    ignore_pad = "--ignore-pad" in args
    plant = None
    if "--plant" in args:
        i = args.index("--plant")
        try:
            f, region, off, xor = args[i + 1].split(":")
            plant = (int(f), region, int(off, 0), int(xor, 0))
        except (IndexError, ValueError):
            print(__doc__)
            return 2
        del args[i:i + 2]
    args = [a for a in args if a != "--ignore-pad"]
    if len(args) != 2:
        print(__doc__)
        return 2
    a, b = Recording(args[0]), Recording(args[1])
    differ = False
    if a.frames != b.frames:
        print("frames: %d against %d (comparing the first %d)" % (a.frames, b.frames, min(a.frames, b.frames)))
        differ = True
    n_frames = min(a.frames, b.frames)
    if plant:
        sizes = {name: size for _, name, size in b.regions}
        if plant[1] not in sizes or not 1 <= plant[0] <= n_frames or not 0 <= plant[2] < sizes[plant[1]]:
            print("--plant: frame, region or offset is outside the recording")
            return 2
    if a.columns != b.columns or a.regions != b.regions:
        print("the two recordings have different columns or regions: not comparable")
        return 1

    first_scalar = None
    first_region = None
    skip = set(range(1, 6)) if ignore_pad else set()
    for n in range(1, n_frames + 1):
        ra, rb = a.rows[n - 1], b.rows[n - 1]
        if first_scalar is None:
            for c, (x, y) in enumerate(zip(ra, rb)):
                if c == 0 or c in skip:
                    continue
                if x != y:
                    first_scalar = (n, a.columns[c], x, y)
                    break
    gen_a, gen_b = a.walk(), b.walk()
    for n in range(1, n_frames + 1):
        _, ma = next(gen_a)
        _, mb = next(gen_b)
        if plant and n == plant[0]:
            mb[plant[1]][plant[2]] ^= plant[3]    # the walk keeps B's bytes, so it stays until a delta rewrites it
        if first_region is None:
            for _, name, size in a.regions:
                if ma[name] != mb[name]:
                    x, y = ma[name], mb[name]
                    off = next(i for i in range(size) if x[i] != y[i])
                    first_region = (n, name, off, x[off], y[off])
                    break
        if first_region is not None and first_scalar is not None:
            break
    if first_scalar:
        differ = True
        print("first scalar difference: frame %d, %s: %s against %s" % first_scalar)
    if first_region:
        differ = True
        print("first region difference: frame %d, %s, offset 0x%x: 0x%02x against 0x%02x" % first_region)
    for fn in ("psg.csv", "calls.csv", "video_writes.csv"):
        pa, pb = os.path.join(args[0], fn), os.path.join(args[1], fn)
        if os.path.exists(pa) and os.path.exists(pb):
            with open(pa) as fa, open(pb) as fb:
                la, lb = fa.readlines(), fb.readlines()
            if la != lb:
                differ = True
                k = next((i for i in range(min(len(la), len(lb))) if la[i] != lb[i]), min(len(la), len(lb)))
                print("%s: %d records against %d; first difference at record %d: %s against %s" % (
                    fn, len(la) - 1, len(lb) - 1, k,
                    la[k].strip() if k < len(la) else "(end)", lb[k].strip() if k < len(lb) else "(end)"))
    if not differ:
        print("the same: %d frames, %d scalars, %d regions" % (n_frames, len(a.columns) - 1, len(a.regions)))
        return 0
    return 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
