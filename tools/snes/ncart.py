#!/usr/bin/env python3
"""ncart.py -- the native cart: stage 0's translated code (native.py) and the native routines (tools/snes/native),
assembled and linked, with the disc's bytes placed where native.py's homes put them.

    python3 tools/snes/ncart.py         writes build/snes/native/rondo-native.sfc (untracked: it holds game data)

ROM (4 MB, SA-1; the Super MMC at its power-on banks: $C0-$FF the whole ROM, $00-$1F:$8000 its first MB):
  $000000  bank $00:8000-$FFFF: the S-CPU's start and vertical blank, the SA-1's start and interrupt, the header
  $010000  $C1: the code bank (game.s, stubs.s, the native routines)
  $022000  $C2:2000-$DFFF: BW-RAM bank $40's $2000-$DFFF at boot: work RAM (zero), the kernel's $69 and $6A, the
           stage's $6B, $6D and $6E, at their logical addresses (native.py, BW40)
  $080000  $C8 on: the read-only banks, each at the offset of the window it is read through (game.json,
           rom_layout)
The bytes are those of codemap's stage00-R memory with scene $12's move into $6C (native.py, MOVES).
"""
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
ND = os.path.join(HERE, "native")
OUT = os.path.join(TOP, "build", "snes", "native")
INC = os.path.join(TOP, "asm", "rondo", "include")
CA65 = os.path.join(TOP, "tools", "toolchains", "cc65", "ca65")
LD65 = os.path.join(TOP, "tools", "toolchains", "cc65", "ld65")
SIZE = 0x400000


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=600)
    if r.returncode:
        sys.stderr.write(r.stdout + r.stderr)
        raise SystemExit("ncart: failed: " + " ".join(os.path.basename(c) for c in cmd[:1]) + " " + cmd[-1])
    return r.stdout


def memory():
    import codemap
    import native
    disc = codemap.Disc()
    mems = codemap.Memories(disc)
    mem = codemap.Mem(dict(mems.all())[native.MEMORY])
    for bank, runs in native.MOVES.items():
        for off, sector, count in runs:
            a = mem.b[bank]
            for i in range(count * 2048):
                a[off + i] = sector * 2048 + i

    def bank_bytes(b):
        out = bytearray(0x2000)
        for i in range(0x2000):
            d = mem.at(b, i)
            if d >= 0:
                out[i] = disc.buf[d]
        return out
    return bank_bytes


def main():
    import native
    os.makedirs(OUT, exist_ok=True)
    info = json.load(open(os.path.join(OUT, "game.json")))
    objs = []
    srcs = [os.path.join(OUT, "game.s"), os.path.join(OUT, "stubs.s")] + \
        [os.path.join(ND, f) for f in sorted(os.listdir(ND)) if f.endswith(".s")]
    for src in srcs:
        o = os.path.join(OUT, os.path.basename(src)[:-2] + ".o")
        run([CA65, "-g", "--cpu", "65816", "--auto-import", "-I", ND, "-I", INC, "-I", OUT, "-l", o[:-2] + ".lst", "-o", o,
             src])
        objs.append(o)
    linked = os.path.join(OUT, "linked.bin")
    run([LD65, "-C", os.path.join(ND, "cart.cfg"), "-m", os.path.join(OUT, "cart.map"), "-Ln",
         os.path.join(OUT, "cart.lbl"), "-o", linked] + objs)
    rom = bytearray(b"\xFF" * SIZE)
    image = open(linked, "rb").read()
    rom[:len(image)] = image
    bank_bytes = memory()
    # bank $40's image: work RAM zero, the BW-RAM homes at their logical addresses
    at = 0x022000
    rom[at:at + 0xC000] = bytes(0xC000)
    for b, base in native.BW40.items():
        if b != 0xF8:
            rom[at + base - 0x2000:at + base] = bank_bytes(b)
    # the read-only banks' homes
    for i, sl in enumerate(info["rom_layout"]):
        rb = (native.ROM_LAYOUT_FIRST - 0xC0 + i) * 0x10000
        for w, b in sl.items():
            off = rb + int(w) * 0x2000
            rom[off:off + 0x2000] = bank_bytes(int(b, 16))
    rom[0x7FDC:0x7FE0] = b"\xFF\xFF\x00\x00"
    s = sum(rom) & 0xFFFF
    rom[0x7FDC:0x7FDE] = (s ^ 0xFFFF).to_bytes(2, "little")
    rom[0x7FDE:0x7FE0] = s.to_bytes(2, "little")
    path = os.path.join(OUT, "rondo-native.sfc")
    with open(path, "wb") as f:
        f.write(rom)
    print(f"ncart: {path}; code bank {sum(1 for x in image[0x10000:0x20000] if x != 0xFF):,} B used of 64 KB "
          f"(approximate: $FF bytes not counted); {len(info['rom_layout'])} ROM layout banks")
    return 0


if __name__ == "__main__":
    sys.exit(main())
