#!/usr/bin/env python3
"""build.py -- assemble the SNES cartridge(s).

The default build is the small boot-test cartridge, build/snes/boot.sfc: every .s under snes/ except test/, game/, engine/ and sound/, linked by
snes/rondo.cfg (no MSU-1 files). The game is `--game`:

    python3 tools/snes/build.py --game       build/snes/rondo.sfc (+ rondo.msu and the rondo-N.pcm tracks beside it, rondo.sym, unresolved.txt, rom_overflow.txt)

    python3 tools/snes/build.py
    python3 tools/snes/build.py --show DIR
    python3 tools/snes/build.py --costs
    python3 tools/snes/build.py --film DIR
    python3 tools/snes/build.py --proof
    python3 tools/snes/build.py --playshow DIR
    python3 tools/snes/build.py --game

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

The fourth builds the film test cartridge, build/snes/filmshow.sfc: snes/boot's header.s, sa1.s and
ports.s with snes/test/filmshow.s, linked by snes/test/filmshow.cfg, with DIR's film.inc and
film.bin (written by tools/snes/assets/filmdata.py). The header's ROM size byte is set to $0C
(4 MB) in the linked image, the only header byte changed; then padded and checksummed the same way.

The fifth builds the proof test cartridge, build/snes/proof.sfc: snes/boot's header.s and ports.s with
snes/test/proof.s and every snes/game/*.s, linked by snes/test/proof.cfg, with build/snes/logic/gen/ on the
include path (state.inc, the game's tables and proof_routines.inc, written by tools/snes/logic/); padded and
checksummed the same way, and every label (ca65's -g) written to build/snes/proof/proof.labels (ld65's -Ln).
tools/snes/logic/prove.py builds and runs it.

The sixth builds the play test cartridge, build/snes/playshow.sfc: snes/boot's header.s and ports.s with
snes/test/playshow.s and every snes/game/*.s, linked by snes/test/playshow.cfg, with build/snes/logic/gen/ and DIR
on the include path (DIR's play.inc, tables.inc and play.bin, written by tools/snes/assets/playdata.py); padded
to the header's 1 MB and checksummed the same way, every label written to build/snes/playshow/obj/playshow.labels.
tools/snes/playcheck.py builds and runs it.

--game builds the whole game, build/snes/rondo.sfc: snes/boot, every snes/game/*.s, the engine (snes/engine) and the sound (snes/sound), their data tools run
first (only if stale), packed into banks and linked by tools/snes/logic/gamebuild.py; names no file defines get placeholders that stop on the halt screen
(kernel_halt.s). See snes/game/CONVENTIONS.md and snes/engine/ENGINE.md.
"""
import glob
import json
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


def film(data):
    """The film test cartridge (snes/test/filmshow.s), with the film's data in `data`."""
    data = os.path.abspath(data)
    work = os.path.join(OUT, "film")
    os.makedirs(work, exist_ok=True)
    objs = []
    for s in ("boot/header.s", "boot/sa1.s", "boot/ports.s", "test/filmshow.s"):
        o = os.path.join(work, s.replace("/", "_")[:-2] + ".o")
        run([CA65, "--cpu", "65816", "-I", os.path.join(SRC, "include"), "-I", data,
             "--bin-include-dir", data, "-o", o, os.path.join(SRC, s)])
        objs.append(o)
    image = os.path.join(work, "filmshow.bin")
    run([LD65, "-C", os.path.join(SRC, "test", "filmshow.cfg"), "-m", os.path.join(work, "filmshow.map"), "-o", image] + objs)
    rom = bytearray(open(image, "rb").read())
    rom[HEADER + 0x17] = 0x0C               # ROM size: 4 MB
    open(image, "wb").write(rom)
    rom, c = finish(image, os.path.join(OUT, "filmshow.sfc"))
    print(f"build: filmshow.sfc {len(rom)} bytes, checksum {c:04X}, from {os.path.relpath(data, TOP)}")


def proof():
    """The proof test cartridge (snes/test/proof.s with snes/game/*.s)."""
    sys.path.insert(0, os.path.join(TOP, "tools", "snes", "logic"))
    import statemap                     # the map and the pending list, fragments included; a duplicate fails here
    try:
        statemap.main()
    except ValueError as e:
        sys.exit(f"build: {e}")
    work = os.path.join(OUT, "proof")
    gen = os.path.join(OUT, "logic", "gen")
    os.makedirs(work, exist_ok=True)
    objs = []
    srcs = ["boot/header.s", "boot/ports.s", "test/proof.s"] + sorted(
        os.path.relpath(p, SRC) for p in glob.glob(os.path.join(SRC, "game", "*.s")))
    for s in srcs:
        o = os.path.join(work, s.replace("/", "_")[:-2] + ".o")
        run([CA65, "--cpu", "65816", "-g", "-I", os.path.join(SRC, "include"), "-I", os.path.join(SRC, "game"), "-I", gen,
             "-o", o, os.path.join(SRC, s)])
        objs.append(o)
    image = os.path.join(work, "proof.bin")
    run([LD65, "-C", os.path.join(SRC, "test", "proof.cfg"), "-m", os.path.join(work, "proof.map"),
         "-Ln", os.path.join(work, "proof.labels"), "-o", image] + objs)
    rom, c = finish(image, os.path.join(OUT, "proof.sfc"))
    print(f"build: proof.sfc {len(rom)} bytes, checksum {c:04X}")


def playshow(data):
    """The play test cartridge (snes/test/playshow.s with snes/game/*.s), with its data in `data`."""
    data = os.path.abspath(data)
    sys.path.insert(0, os.path.join(TOP, "tools", "snes", "logic"))
    import statemap                     # the map and the pending list, fragments included; a duplicate fails here
    try:
        statemap.main()
    except ValueError as e:
        sys.exit(f"build: {e}")
    work = os.path.join(OUT, "playshow", "obj")
    gen = os.path.join(OUT, "logic", "gen")
    os.makedirs(work, exist_ok=True)
    objs = []
    srcs = ["boot/header.s", "boot/ports.s", "test/playshow.s"] + sorted(
        os.path.relpath(p, SRC) for p in glob.glob(os.path.join(SRC, "game", "*.s")))
    for s in srcs:
        o = os.path.join(work, s.replace("/", "_")[:-2] + ".o")
        run([CA65, "--cpu", "65816", "-g", "-I", os.path.join(SRC, "include"), "-I", os.path.join(SRC, "game"), "-I", gen,
             "-I", data, "--bin-include-dir", data, "-o", o, os.path.join(SRC, s)])
        objs.append(o)
    image = os.path.join(work, "playshow.bin")
    run([LD65, "-C", os.path.join(SRC, "test", "playshow.cfg"), "-m", os.path.join(work, "playshow.map"),
         "-Ln", os.path.join(work, "playshow.labels"), "-o", image] + objs)
    rom, c = finish(image, os.path.join(OUT, "playshow.sfc"))
    print(f"build: playshow.sfc {len(rom)} bytes, checksum {c:04X}, from {os.path.relpath(data, TOP)}")


def game():
    """The whole game: snes/boot and every snes/game/*.s, packed into banks and linked to build/snes/rondo.sfc."""
    sys.path.insert(0, os.path.join(TOP, "tools", "snes", "logic"))
    import gamebuild
    gamebuild.build(sys.modules[__name__])


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "--game-one":
        sys.path.insert(0, os.path.join(TOP, "tools", "snes", "logic"))
        import gamebuild
        sys.exit(gamebuild.one(sys.modules[__name__], sys.argv[2]))
    if len(sys.argv) == 2 and sys.argv[1] == "--game":
        return game()
    if len(sys.argv) == 3 and sys.argv[1] == "--playshow":
        return playshow(sys.argv[2])
    if len(sys.argv) == 2 and sys.argv[1] == "--proof":
        return proof()
    if len(sys.argv) == 3 and sys.argv[1] == "--film":
        return film(sys.argv[2])
    if len(sys.argv) == 3 and sys.argv[1] == "--show":
        return show(sys.argv[2])
    if len(sys.argv) == 2 and sys.argv[1] == "--costs":
        return costs()
    if len(sys.argv) != 1:
        sys.exit(__doc__)
    os.makedirs(os.path.join(OUT, "obj"), exist_ok=True)
    objs = []
    for s in sorted(glob.glob(os.path.join(SRC, "**", "*.s"), recursive=True)):
        if os.path.relpath(s, SRC).split(os.sep)[0] in ("test", "game", "engine", "sound"):
            continue
        o = os.path.join(OUT, "obj", os.path.relpath(s, SRC).replace(os.sep, "_")[:-2] + ".o")
        run([CA65, "--cpu", "65816", "-I", os.path.join(SRC, "include"), "-o", o, s])
        objs.append(o)
    image = os.path.join(OUT, "boot.bin")
    run([LD65, "-C", os.path.join(SRC, "rondo.cfg"), "-m", os.path.join(OUT, "boot.map"), "-o", image] + objs)
    rom, c = finish(image, os.path.join(OUT, "boot.sfc"))
    print(f"build: boot.sfc {len(rom)} bytes, checksum {c:04X}")


if __name__ == "__main__":
    main()
