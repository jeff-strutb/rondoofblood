#!/usr/bin/env python3
"""build.py -- assemble the SNES cartridge and make its MSU-1 files.

Every .s under snes/ is assembled for the 65816 with the pinned ca65 and linked by
snes/rondo.cfg. The image is padded to the ROM size its header names and the header's
checksum is written. Beside it go the two files an MSU-1 reads, named as bsnes and the
flash cartridges look for them:

    build/snes/rondo.sfc      the cartridge (SA-1, 256 KB of BW-RAM)
    build/snes/rondo.msu      the MSU-1's data file
    build/snes/rondo-1.pcm    audio track 1

Until the port has data of its own, the data file is the four bytes "RNDO" and track 1 is
one second of a 440 Hz tone that loops: enough for the boot check to prove both paths.

    python3 tools/snes/build.py
"""
import glob
import math
import os
import struct
import subprocess
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
SRC = os.path.join(TOP, "snes")
OUT = os.path.join(TOP, "build", "snes")
CA65 = os.path.join(TOP, "tools", "toolchains", "cc65", "ca65")
LD65 = os.path.join(TOP, "tools", "toolchains", "cc65", "ld65")
HEADER = 0x7FC0             # $00:FFC0 in the image


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit("build: " + " ".join(os.path.relpath(c, TOP) if os.path.isabs(c) else c for c in cmd)
                 + "\n" + r.stdout + r.stderr)


def checksum(rom):
    """The header's checksum: the 16-bit sum of every byte, with the checksum itself counted
    as $FFFF + $0000 (its complement and itself), which is what the four bytes always sum to."""
    body = bytearray(rom)
    body[HEADER + 0x1C:HEADER + 0x20] = b"\xff\xff\x00\x00"
    return sum(body) & 0xFFFF


def main():
    os.makedirs(os.path.join(OUT, "obj"), exist_ok=True)
    objs = []
    for s in sorted(glob.glob(os.path.join(SRC, "**", "*.s"), recursive=True)):
        o = os.path.join(OUT, "obj", os.path.relpath(s, SRC).replace(os.sep, "_")[:-2] + ".o")
        run([CA65, "--cpu", "65816", "-I", os.path.join(SRC, "include"), "-o", o, s])
        objs.append(o)
    image = os.path.join(OUT, "rondo.bin")
    run([LD65, "-C", os.path.join(SRC, "rondo.cfg"), "-m", os.path.join(OUT, "rondo.map"), "-o", image] + objs)

    rom = bytearray(open(image, "rb").read())
    size = 1024 << rom[HEADER + 0x17]
    if len(rom) > size:
        sys.exit(f"build: the image is {len(rom)} bytes, the header says {size}")
    rom += b"\xff" * (size - len(rom))
    c = checksum(rom)
    rom[HEADER + 0x1C:HEADER + 0x20] = struct.pack("<HH", c ^ 0xFFFF, c)
    open(os.path.join(OUT, "rondo.sfc"), "wb").write(rom)

    open(os.path.join(OUT, "rondo.msu"), "wb").write(b"RNDO")
    tone = b"".join(struct.pack("<hh", v, v) for v in
                    (round(16384 * math.sin(2 * math.pi * 440 * n / 44100)) for n in range(44100)))
    open(os.path.join(OUT, "rondo-1.pcm"), "wb").write(b"MSU1" + struct.pack("<I", 0) + tone)
    print(f"build: rondo.sfc {len(rom)} bytes, checksum {c:04X}")


if __name__ == "__main__":
    main()
