#!/usr/bin/env python3
"""psgshow.py RUN ITEM [FRAMES]: the original's PSG port writes after the item's command, by frame (VERIFICATION).
Ports: 0 select channel, 1 main balance, 2/3 frequency lo/hi, 4 control (bit7 on, bit6 dda, 0-4 volume), 5 balance, 6 wave data, 7 noise (bit7 enable, 0-4 freq), 8 LFO freq, 9 LFO ctl."""
import os, sys
TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
run, item = sys.argv[1], sys.argv[2]
span = int(sys.argv[3]) if len(sys.argv) > 3 else 60
d = os.path.join(TOP, "build", "snes", "sndruns", run, "pce")
start = [int(l.split(",")[1]) for l in open(os.path.join(d, "marks.csv")).read().split("\n")[1:] if l.startswith(item + ",")][0]
cur = {}
sel = 0
last = None
for l in open(os.path.join(d, "psg.csv")).read().split("\n")[1:]:
    if not l: continue
    fr, au, port, val = l.split(",")
    fr = int(fr); port = int(port); val = int(val, 16)
    if fr < start or fr > start + span: continue
    if port == 0: sel = val & 7; continue
    if port == 6: continue
    print("f+%-3d ch%d port%d=%02X" % (fr - start, sel, port, val)) if port not in (1, 8, 9) else print("f+%-3d port%d=%02X" % (fr - start, port, val))
