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
snes/test/ holds test cartridges and is not part of the cartridge.

    python3 tools/snes/build.py
    python3 tools/snes/build.py --show DIR
    python3 tools/snes/build.py --costs

The second builds the background test cartridge instead, build/snes/bgshow.sfc: snes/boot's
header.s, sa1.s and ports.s with snes/test/bgshow.s, linked by snes/test/bgshow.cfg, with
DIR's tiles.bin, map.bin and palette.bin (written by tools/snes/assets/background.py) and a
show.inc made from DIR's meta.json and the files' sizes; padded and checksummed the same way.
When DIR also has obj.bin, oam.bin and objpal.bin (tools/snes/assets/still.py), the cartridge
shows those sprites over the background. When DIR has hdma.bin (tools/snes/assets/bands.py), an
HDMA table for BG1HOFS and BG1VOFS, the cartridge plays it every frame (SHOW_HDMA).

The third builds the costs test cartridge, build/snes/costs.sfc: snes/boot's header.s, sa1.s
and ports.s with snes/test/costs.s, linked by snes/test/costs.cfg, padded and checksummed the
same way. tools/snes/costs.py runs it.
"""
import glob
import json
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


def finish(image, sfc):
    """The linked image padded to the ROM size its header names, with the header's checksum."""
    rom = bytearray(open(image, "rb").read())
    size = 1024 << rom[HEADER + 0x17]
    if len(rom) > size:
        sys.exit(f"build: the image is {len(rom)} bytes, the header says {size}")
    rom += b"\xff" * (size - len(rom))
    c = checksum(rom)
    rom[HEADER + 0x1C:HEADER + 0x20] = struct.pack("<HH", c ^ 0xFFFF, c)
    open(sfc, "wb").write(rom)
    return rom, c


def show(data):
    """The background test cartridge, with the converted background in `data`."""
    data = os.path.abspath(data)
    work = os.path.join(OUT, "show")
    os.makedirs(work, exist_ok=True)
    meta = json.load(open(os.path.join(data, "meta.json")))
    sizes = {name: os.path.getsize(os.path.join(data, name + ".bin")) for name in ("tiles", "map", "palette")}
    if not 32 <= sizes["tiles"] <= 0x8000 or sizes["map"] != 8192 or sizes["palette"] != 256:
        sys.exit(f"build: {data} has files of the wrong size: {sizes}")
    sprites = {name: os.path.join(data, name + ".bin") for name in ("obj", "oam", "objpal")}
    if all(os.path.exists(p) for p in sprites.values()):
        sizes.update({name: os.path.getsize(p) for name, p in sprites.items()})
        if (sizes["obj"], sizes["oam"], sizes["objpal"]) != (16384, 544, 256):
            sys.exit(f"build: {data} has sprite files of the wrong size: {sizes}")
    elif any(os.path.exists(p) for p in sprites.values()):
        sys.exit(f"build: {data} has some of obj.bin, oam.bin and objpal.bin but not all")
    if os.path.exists(os.path.join(data, "hdma.bin")):
        sizes["hdma"] = os.path.getsize(os.path.join(data, "hdma.bin"))
        if not 1 <= sizes["hdma"] <= 0x1000 or (sizes["hdma"] - 1) % 5:
            sys.exit(f"build: {data}'s hdma.bin is {sizes['hdma']} bytes, not entries of 5 and an end")
    with open(os.path.join(work, "show.inc"), "w") as f:
        f.write(f"; Made by tools/snes/build.py --show from {os.path.relpath(data, TOP)}.\n"
                f"SHOW_HOFS = ${meta['hofs']:04X}\nSHOW_VOFS = ${meta['vofs']:04X}\n"
                + "".join(f"SHOW_{n.upper()}_SIZE = ${v:04X}\n" for n, v in sizes.items())
                + ("SHOW_OBJ = 1\n" if "obj" in sizes else "")
                + ("SHOW_HDMA = 1\n" if "hdma" in sizes else ""))
    objs = []
    for s in ("boot/header.s", "boot/sa1.s", "boot/ports.s", "test/bgshow.s"):
        o = os.path.join(work, s.replace("/", "_")[:-2] + ".o")
        run([CA65, "--cpu", "65816", "-I", os.path.join(SRC, "include"), "-I", work,
             "--bin-include-dir", data, "-o", o, os.path.join(SRC, s)])
        objs.append(o)
    image = os.path.join(work, "bgshow.bin")
    run([LD65, "-C", os.path.join(SRC, "test", "bgshow.cfg"), "-m", os.path.join(work, "bgshow.map"), "-o", image] + objs)
    rom, c = finish(image, os.path.join(OUT, "bgshow.sfc"))
    print(f"build: bgshow.sfc {len(rom)} bytes, checksum {c:04X}, from {os.path.relpath(data, TOP)}")


def costs():
    """The costs test cartridge (snes/test/costs.s)."""
    work = os.path.join(OUT, "costs")
    os.makedirs(work, exist_ok=True)
    objs = []
    for s in ("boot/header.s", "boot/sa1.s", "boot/ports.s", "test/costs.s"):
        o = os.path.join(work, s.replace("/", "_")[:-2] + ".o")
        run([CA65, "--cpu", "65816", "-I", os.path.join(SRC, "include"), "-o", o, os.path.join(SRC, s)])
        objs.append(o)
    image = os.path.join(work, "costs.bin")
    run([LD65, "-C", os.path.join(SRC, "test", "costs.cfg"), "-m", os.path.join(work, "costs.map"), "-o", image] + objs)
    rom, c = finish(image, os.path.join(OUT, "costs.sfc"))
    print(f"build: costs.sfc {len(rom)} bytes, checksum {c:04X}")


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "--show":
        return show(sys.argv[2])
    if len(sys.argv) == 2 and sys.argv[1] == "--costs":
        return costs()
    if len(sys.argv) != 1:
        sys.exit(__doc__)
    os.makedirs(os.path.join(OUT, "obj"), exist_ok=True)
    objs = []
    for s in sorted(glob.glob(os.path.join(SRC, "**", "*.s"), recursive=True)):
        if os.path.relpath(s, SRC).split(os.sep)[0] == "test":
            continue
        o = os.path.join(OUT, "obj", os.path.relpath(s, SRC).replace(os.sep, "_")[:-2] + ".o")
        run([CA65, "--cpu", "65816", "-I", os.path.join(SRC, "include"), "-o", o, s])
        objs.append(o)
    image = os.path.join(OUT, "rondo.bin")
    run([LD65, "-C", os.path.join(SRC, "rondo.cfg"), "-m", os.path.join(OUT, "rondo.map"), "-o", image] + objs)
    rom, c = finish(image, os.path.join(OUT, "rondo.sfc"))

    open(os.path.join(OUT, "rondo.msu"), "wb").write(b"RNDO")
    tone = b"".join(struct.pack("<hh", v, v) for v in
                    (round(16384 * math.sin(2 * math.pi * 440 * n / 44100)) for n in range(44100)))
    open(os.path.join(OUT, "rondo-1.pcm"), "wb").write(b"MSU1" + struct.pack("<I", 0) + tone)
    print(f"build: rondo.sfc {len(rom)} bytes, checksum {c:04X}")


if __name__ == "__main__":
    main()
