#!/usr/bin/env python3
"""bg_raster_data.py -- the build-time data of the raster subsystem (snes/engine/bg_raster_main.s).

    python3 tools/snes/engine/bg_raster_data.py [--out DIR]

The raster effects of asm/rondo/system/raster.s read small tables out of the kernel's own code bank (bank $69,
logical $4000 up; the disc's sector $43 on): the band, Y-offset and compare-line tables of the table effects
(6, 7, 8, 12, 13, 16, 17, 30), the water and wave offset words (effects 15, 24, 26, 27) and the two masks of
effect 8's flicker. This writes them, byte for byte as the original holds them, into

    DIR/bg_raster_tables.inc      (default DIR: build/snes/engine/bg_raster/; also copied to snes/engine/)

one labelled block per table, each longer than the original indexes it, so the code indexes them as the
original does (`Effect6Bands,y`). The original's tables overlap one another and the code around them; each
label here has its own copy of the bytes from its address on. About 300 bytes in all, in the code file's bank.
"""
import argparse
import os
import shutil
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
SECTOR = 2048
KERNEL = 0x43 * SECTOR - 0x4000         # the disc offset of logical $4000 of bank $69 (assets/disc.py)
DISC = os.path.join(TOP, "build", "rondo", "disc", "track02.bin")

# name, logical address (asm/rondo/include/ram.inc), bytes to copy. The largest index each table gets:
# bands/adds/lines are indexed by the step 1-5; the word tables by twice the step (or by the wave phase 0-7 doubled).
TABLES = [
    ("Effect6Bands", 0x46A6, 8), ("Effect6YAdds", 0x46AB, 8), ("Effect6Lines", 0x46B0, 8),
    ("Effect7YAdds", 0x4724, 16),
    ("Effect8Bands", 0x4832, 4), ("Effect8YAdds", 0x4833, 8), ("Effect8Lines", 0x4838, 4),
    ("FlickerMasks", 0x483B, 2),
    ("Effect12Bands", 0x4931, 6), ("Effect12YAdds", 0x4934, 6), ("Effect12Lines", 0x4935, 6),
    ("Effect13Bands", 0x49C0, 8), ("Effect13YAdds", 0x49C3, 12), ("Effect13Lines", 0x49CC, 8),
    ("WaterWave", 0x4AA1, 16),
    ("Effect16Bands", 0x4B14, 8), ("Effect16YAdds", 0x4B18, 8), ("Effect16Lines", 0x4B1C, 8),
    ("Effect17Bands", 0x4B84, 8), ("Effect17YAdds", 0x4B89, 8), ("Effect17Lines", 0x4B8A, 8),
    ("DeepWave", 0x4EA0, 16),
    ("Effect30Bands", 0x5093, 6), ("Effect30YAdds", 0x5096, 6), ("Effect30Lines", 0x5097, 6),
]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(TOP, "build", "snes", "engine", "bg_raster"))
    a = ap.parse_args()
    disc = open(DISC, "rb").read()
    out = ["; bg_raster_tables.inc -- made by tools/snes/engine/bg_raster_data.py from the disc's kernel bank ($69).",
           "; Every table is the original's bytes from its logical address on (asm/rondo/include/ram.inc).", ""]
    total = 0
    for name, at, n in TABLES:
        data = disc[KERNEL + at:KERNEL + at + n]
        assert len(data) == n
        total += n
        out.append(f"{name}:                       ; ${at:04X}")
        out.append("    .byte " + ",".join(f"${b:02X}" for b in data))
    text = "\n".join(out) + "\n"
    os.makedirs(a.out, exist_ok=True)
    path = os.path.join(a.out, "bg_raster_tables.inc")
    open(path, "w").write(text)
    shutil.copyfile(path, os.path.join(TOP, "snes", "engine", "bg_raster_tables.inc"))
    print(f"bg_raster_data: {len(TABLES)} tables, {total} bytes -> {path} (and snes/engine/)")


if __name__ == "__main__":
    sys.exit(main())
