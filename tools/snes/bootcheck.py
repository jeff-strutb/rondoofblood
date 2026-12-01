#!/usr/bin/env python3
"""bootcheck.py -- prove the cartridge boots on bsnes as an SA-1 cartridge with an MSU-1.

Runs build/snes/rondo.sfc for 120 frames (tools/snes/scripts/snes/boot.txt) and checks what
snes/boot/ is written to leave behind:

  - the core gives it 128 KB of work RAM, 256 KB of BW-RAM and 2 KB of internal RAM;
  - the SA-1 ran: its signature is in BW-RAM and it said it was ready;
  - the MSU-1 answered: its name, the data file's bytes, track 1 opened and playing;
  - both processors count every frame, and the same frames: 59 at the first dump (60
    frames in) and 119 at the second, since a frame ends just before its vblank's NMI
    is taken (see snesbox.c);
  - the picture is 256 x 224 of the backdrop colour the S-CPU set, and CGRAM holds it; the
    colour (red 31, green 18, blue 4) has three different channels, so a picture with any two
    of them exchanged fails;
  - the sound output is silence (nothing has started the sound processor, whose mute
    flag also silences the MSU-1).

Exit 0 when every check holds, 1 otherwise.

    python3 tools/snes/bootcheck.py
"""
import os
import struct
import subprocess
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT = os.path.join(TOP, "build", "snes", "runs", "boot")
BACKDROP = 0x125F               # snes/boot/reset.s: red in bits 0-4, green 5-9, blue 10-14


def main():
    os.makedirs(OUT, exist_ok=True)
    r = subprocess.run([os.path.join(TOP, "build", "snes", "tools", "snesbox"),
                        "--core", os.path.join(TOP, "tools", "toolchains", "bsnes", "bsnes_libretro.dylib"),
                        "--rom", os.path.join(TOP, "build", "snes", "rondo.sfc"),
                        "--script", os.path.join(TOP, "tools", "snes", "scripts", "snes", "boot.txt"),
                        "--out", OUT, "--audio"], capture_output=True, text=True, timeout=300)
    sys.stdout.write(r.stdout)
    sys.stderr.write(r.stderr)
    if r.returncode != 0:
        return 1

    def read(name):
        return open(os.path.join(OUT, name), "rb").read()

    bad = 0

    def check(what, got, want):
        nonlocal bad
        ok = got == want
        bad += not ok
        print(("ok    " if ok else "WRONG ") + what + ("" if ok else f": got {got!r}, expected {want!r}"))

    a = {e: read("a." + e) for e in ("wram", "bwram", "iram", "video")}
    b = {e: read("b." + e) for e in ("wram", "bwram", "iram", "video")}
    check("work RAM is 128 KB", len(a["wram"]), 131072)
    check("BW-RAM is 256 KB", len(a["bwram"]), 262144)
    check("internal RAM is 2 KB", len(a["iram"]), 2048)
    check("the video dump is VRAM, OAM and CGRAM", len(a["video"]), 65536 + 544 + 512)
    bw = a["bwram"]
    check("the SA-1 signed BW-RAM", bw[0x00:0x09], b"RONDO SA1")
    check("the SA-1 said it was ready", bw[0x18], 1)
    check("the MSU-1 gave its name", bw[0x10], 1)
    check("the MSU-1's data file was read", bw[0x11:0x15], b"RNDO")
    check("track 1 opened without error (status bit 3 clear, revision 2)", bw[0x15] & 0x0F, 0x02)
    check("track 1 is playing and repeating (status bits 4 and 5)", bw[0x16] & 0x38, 0x30)
    for name, d, want in (("first", a, 59), ("second", b, 119)):
        nmi = struct.unpack_from("<H", d["wram"], 0)[0]
        sa1 = struct.unpack_from("<H", d["bwram"], 0x20)[0]
        check(f"S-CPU frames at the {name} dump", nmi, want)
        check(f"SA-1 frames at the {name} dump", sa1, want)
    check("CGRAM entry 0 is the backdrop", struct.unpack_from("<H", a["video"], 65536 + 544)[0], BACKDROP)

    ppm = read("a.ppm")
    head, rest = ppm.split(b"\n255\n", 1)
    check("the picture is 256 x 224", head, b"P6\n256 224")
    want = bytes(v << 3 | v >> 2 for v in (BACKDROP & 31, (BACKDROP >> 5) & 31, (BACKDROP >> 10) & 31))
    check("every pixel is the backdrop colour", set(rest[i:i + 3] for i in range(0, len(rest), 3)), {want})

    audio = read("audio.raw")
    check("sound was produced for 120 frames", len(audio) > 4 * 48000 * 120 // 61, True)
    check("and it is silence", audio.count(0) == len(audio), True)
    print("bootcheck: " + ("every check holds" if not bad else f"{bad} wrong"))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
