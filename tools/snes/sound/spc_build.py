#!/usr/bin/env python3
"""spc_build.py -- the SPC700 sound driver and its data, from the disc.

    python3 tools/snes/sound/spc_build.py [--refresh] [--no-voices] [--s65 | --no-s65]

Writes into build/snes/sound/:
    spc_driver.bin   the driver's code, SPC RAM $0600 up (asar, snes/sound/spc/driver.asm)
    spc_layout.asm   the data's addresses, which the driver includes (spc_data.py)
    spc_core.bin     the tables, waveforms, sequences and noise, in the loader's block format (spc_data.py)
    spc_msu.bin      the in-game voices' clips (spc_voices.py; goes into the MSU-1's data)
    spc_rom.s        the ROM data the S-CPU side reads (spc_voices.py); the cartridge links it
    spc_core.json, spc_voices.json   the reports
and assembles the S-CPU and SA-1 sides (snes/sound/spc/apu.s, sound_calls.s) to check that they build; tools/snes/build.py
links them. Needs build/rondo/disc/track02.bin (tools/rondo/disc.py) and asar (tools/snes/sound/spc_asar.sh).
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
OUT = os.path.join(TOP, "build", "snes", "sound")
ASAR = os.path.join(TOP, "tools", "toolchains", "asar", "asar")
CA65 = os.path.join(TOP, "tools", "toolchains", "cc65", "ca65")
SPC = os.path.join(TOP, "snes", "sound", "spc")
GEN = os.path.join(TOP, "build", "snes", "logic", "gen")


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode != 0:
        sys.exit("spc_build: %s\n%s%s" % (" ".join(cmd), r.stdout, r.stderr))
    return r.stdout


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--refresh", action="store_true", help="make the voice-use map again (slow)")
    ap.add_argument("--no-voices", action="store_true")
    args = ap.parse_args()
    os.makedirs(OUT, exist_ok=True)
    if not os.path.exists(ASAR):
        sys.exit("spc_build: %s missing: run tools/snes/sound/spc_asar.sh" % ASAR)
    # the driver includes the layout the data tool writes, and the data tool checks the driver's size: data, the
    # driver, data again
    drv = os.path.join(OUT, "spc_driver.bin")
    if os.path.exists(drv):
        os.remove(drv)
    print(run([sys.executable, os.path.join(HERE, "spc_data.py")]), end="")
    out = run([ASAR, "-I" + OUT, "--symbols=wla", "--symbols-path=" + os.path.join(OUT, "spc_driver.sym"),
               os.path.join(SPC, "driver.asm"), drv])
    print(out, end="")
    print(run([sys.executable, os.path.join(HERE, "spc_data.py")]), end="")
    if not args.no_voices:
        cmd = [sys.executable, os.path.join(HERE, "spc_voices.py")] + (["--refresh"] if args.refresh else [])
        print(run(cmd), end="")
    for name in ("apu", "sound_calls"):
        incs = ["-I", SPC, "-I", os.path.join(TOP, "snes", "sound"), "-I", GEN, "-I", os.path.join(TOP, "snes", "game"), "-I", os.path.join(TOP, "snes", "include"), "-I", os.path.join(TOP, "snes", "engine")]
        run([CA65, "--cpu", "65816"] + incs + ["-o", os.path.join(OUT, name + ".o"), os.path.join(SPC, name + ".s")])
        print("assembled", name + ".s")
    if not args.no_voices:
        run([CA65, "--cpu", "65816", "-o", os.path.join(OUT, "spc_rom.o"), os.path.join(OUT, "spc_rom.s")])
        print("assembled spc_rom.s")
    print("driver %d bytes" % os.path.getsize(drv))


if __name__ == "__main__":
    main()
