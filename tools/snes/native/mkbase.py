#!/usr/bin/env python3
"""mkbase.py -- power on the built ROM (build/snes/rondo.sfc) and drive it, with the pad only, into Stage 0 play (title, file menu, PLAYER1 new game, prologue):
writes build/rooms_run/boot/play0.state (a snesbox state: roomverify.py's base). The script is the file-menu key sequence of the earlier power-on runs (START every
300 frames to the menu, then the menu presses) and 5,400 frames of waiting. A state belongs to the ROM that made it: run this after every build."""
import os, subprocess, sys
TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
d = os.path.join(TOP, "build", "rooms_run", "boot")
os.makedirs(d, exist_ok=True)
for f in ("rondo.sfc", "rondo.msu"):
    p = os.path.join(d, f)
    if os.path.lexists(p):
        os.remove(p)
    os.symlink(os.path.join(TOP, "build", "snes", f), p)
for f in os.listdir(os.path.join(TOP, "build", "snes")):
    if f.endswith(".pcm") and not os.path.lexists(os.path.join(d, f)):
        os.symlink(os.path.join(TOP, "build", "snes", f), os.path.join(d, f))
for f in os.listdir(d):
    if f.endswith(".srm"):                 # the core keeps BW-RAM as a save file in the out directory and loads it at the next start
        os.remove(os.path.join(d, f))
s = []
s += ["press START 4", "wait 296"] * 44
s += ["wait 300", "press DOWN 10", "wait 60"] + ["press DOWN 10", "wait 60"] * 2
s += ["press B 12", "wait 360", "press B 12", "wait 360", "press B 12", "wait 60"]
s += ["press DOWN 10", "wait 60"] * 4 + ["press B 12", "wait 360"]
s += ["press DOWN 10", "wait 60"] * 3 + ["press B 12", "wait 360"]
s += ["press UP 10", "wait 60"] * 3 + ["press B 12", "wait 360", "press B 12", "wait 300"]
s += ["wait 5400", "savestate play0.state", "shot play0"]
open(os.path.join(d, "mkbase.txt"), "w").write("\n".join(s) + "\n")
r = subprocess.run([os.path.join(TOP, "build/snes/tools/snesbox"), "--core", os.path.join(TOP, "tools/toolchains/bsnes/bsnes_libretro.dylib"), "--rom", "rondo.sfc",
                    "--script", "mkbase.txt", "--out", "."], cwd=d, capture_output=True, text=True, timeout=1500)
print(r.stderr.strip().splitlines()[-1] if r.stderr.strip() else r.stdout[-200:])
