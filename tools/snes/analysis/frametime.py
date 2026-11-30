#!/usr/bin/env python3
"""frametime.py -- the SA-1's frame times over a run, from the cart's own log (sa1.s): each finished frame's start and
end H/V counters (TimeLog, $40:0800, 64 entries of 8 bytes, the next at TimeIdx in I-RAM $020A) and the vertical
blanks it ran past (TimeK, $40:0A00), with SaFrames (I-RAM $0210) the frames finished.

    python3 tools/snes/analysis/frametime.py RUNDIR [--from FRAME] [--json OUT]

RUNDIR holds snesbox dumps bNNNNN.bwram and iNNNNN.iram taken every 50 frames or less (the log holds 64 frames).
A frame's time in lines: TimeK * 262 + (end V - start V) mod 262 (a frame starts at the vertical blank, line ~225, and the line counter wraps at 262).
Printed: frames finished (SaFrames) against the vertical blanks run, and the frame times' median, 90th percentile
and maximum, in lines and as vertical blanks.
"""
import glob
import json
import os
import re
import struct
import sys

LINES = 262


def main():
    run = sys.argv[1]
    start = int(sys.argv[sys.argv.index("--from") + 1]) if "--from" in sys.argv else 0
    out = sys.argv[sys.argv.index("--json") + 1] if "--json" in sys.argv else None
    dumps = sorted((int(re.search(r"b(\d+)\.bwram", p).group(1)), p) for p in glob.glob(os.path.join(run, "b*.bwram")))
    times, prev_frames, first = [], None, None
    frames_at = {}
    for f, p in dumps:
        bw = open(p, "rb").read()
        ir = open(os.path.join(run, "i%05d.iram" % f), "rb").read()
        idx = struct.unpack_from("<H", ir, 0x20A)[0]
        done = struct.unpack_from("<H", ir, 0x210)[0]
        frames_at[f] = done
        if prev_frames is not None and f > start:
            new = (done - prev_frames) & 0xFFFF
            if new > 64:
                sys.exit("frametime: %d frames between two dumps; the log holds 64" % new)
            for j in range(new):
                at = (idx - 8 * (new - j)) % 0x200
                sh, sv, eh, ev = struct.unpack_from("<HHHH", bw, 0x800 + at)
                k = bw[0xA00 + at // 8]
                times.append(k * LINES + ((ev & 0x1FF) - (sv & 0x1FF)) % LINES)
            if first is None:
                first = (dumps[dumps.index((f, p)) - 1][0], prev_frames)
        prev_frames = done
    last_f = dumps[-1][0]
    vb = last_f - first[0]
    fin = (frames_at[last_f] - first[1]) & 0xFFFF
    s = sorted(times)
    med = s[len(s) // 2]
    p90 = s[int(len(s) * 0.9)]
    print("vertical blanks %d (frames %d-%d), frames finished %d (%.1f%%)" % (vb, first[0], last_f, fin, 100 * fin / vb))
    print("frame time, lines: median %d (%.2f vblanks), 90th %d (%.2f), max %d (%.2f); %d frames logged" % (
        med, med / LINES, p90, p90 / LINES, s[-1], s[-1] / LINES, len(s)))
    if out:
        json.dump({"vblanks": vb, "finished": fin, "median": med, "p90": p90, "max": s[-1], "times": times},
                  open(out, "w"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
