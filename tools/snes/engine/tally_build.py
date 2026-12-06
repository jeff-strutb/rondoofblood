#!/usr/bin/env python3
"""tally_build.py -- the build-time data of the stage-clear tally, the banner glyphs and the death's bit rows (snes/engine/tally_*.s, tally_NOTES.txt).

    python3 tools/snes/engine/tally_build.py [--out DIR]      (needs build/rondo/disc/track02.bin; about 10 s)

Writes into build/snes/engine/tally/ (or DIR), three include files, one for each file that reads the tables (a table is a local label of the file that reads it):

  tally_draw_data.inc    TallyGlyphSmall  512 bytes   the board's 64 small glyphs: 8 bytes each, one 8 x 8 picture (the picture at $BF54 of the stage's
                                                      second bank pair, which MapStageBanks maps; TallyCell*)
                         TallyGlyphBig  2,048 bytes   the board's 64 big glyphs: 32 bytes each, the first 16 the HIGH bytes of the 16 words (the left 8 dots
                                                      of a row), the next 16 the LOW bytes (the picture at $C034; TallyReveal*)
  tally_banner_data.inc  TallyBannerPlaces 16 words   the VRAM address of the 16 banner places (WriteBannerGlyph093A $B0AF, DrawGlyph0ECC $DB53)
  tally_bits_data.inc    TallyBitLo / TallyBitHi 16 bytes each   the masks of StageClearBitRows ($9327 / $932F, the 3CD copy's $90E5 / $90ED)

Every table is checked to be the same in every program that holds it: the tally exists only in the 12CF family of overlays (stage $0C, stage $10 and the secret
stages' overlays 05BF ... 18CF) and the pictures are byte for byte the same in all of them (the loads of stage $0C, $10 and secret stages 2-$A, $C, $E); a
difference stops the build.
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
sys.path.insert(0, HERE)
import disc  # noqa: E402
import bgfx_progread as prog_read  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "engine", "tally")

SMALL_AT, SMALL_N = 0x1F54, 64 * 8       # $BF54 in the bank mapped at MPR5 ($A000): the stage's first Super RAM bank ($78)
BIG_AT, BIG_N = 0x0034, 64 * 32          # $C034 in the bank mapped at MPR6 ($C000): the second ($79)
STAGES = [(0x0C, False), (0x10, False)] + [(s, True) for s in (2, 3, 4, 5, 6, 7, 8, 9, 0xA, 0xC, 0xE)]
CELLS_AT = 0x1613                        # TallyBoard12CFCells ($9613 of the overlay bank $6B)


def pictures():
    got = {}
    for s, sec in STAGES:
        m = disc.Memory()
        m.start()
        m.stage(s, 0, secret=sec)
        small = (bytes(m.bank[0x78]) + bytes(m.bank[0x79]))[SMALL_AT:SMALL_AT + SMALL_N]      # $BF54 runs on into the second bank at $C000
        big = bytes(m.bank[0x79][BIG_AT:BIG_AT + BIG_N])
        cells = bytes(m.bank[0x6B][CELLS_AT:CELLS_AT + 62])
        got[(s, sec)] = (small, big, cells)
    first = got[STAGES[0]]
    for k, v in got.items():
        if v != first:
            raise SystemExit(f"stage {k} holds other tally pictures than stage $0C")
    return first[0], first[1]


def table(name, data, width):
    out = [f"{name}:"]
    for i in range(0, len(data), width):
        out.append("    .byte " + ", ".join(f"${b:02X}" for b in data[i:i + width]))
    return "\n".join(out) + "\n"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    small, big = pictures()

    # the banner places of both banner routines (the 093A overlay's table and stage $09's) are one table
    p1 = prog_read.words("093B", 0x22, 0xB022, 0xB0AF, 16)
    p2 = prog_read.words("0ECC", 0x2C6, 0xDAC6, 0xDB53, 16)
    if p1 != p2:
        raise SystemExit("the banner places of stage $05 and stage $09 differ")

    # the stage's cleared-bit masks: 024F's, 03CF's: the same bytes
    lo = prog_read.read("024F", 0x2DF, 0x92DF, 0x9327, 16)
    hi = prog_read.read("024F", 0x2DF, 0x92DF, 0x932F, 16)
    if (lo, hi) != (prog_read.read("03CF", 0x9D, 0x909D, 0x90E5, 16), prog_read.read("03CF", 0x9D, 0x909D, 0x90ED, 16)):
        raise SystemExit("the cleared-bit masks of 024F and 03CF differ")

    with open(os.path.join(a.out, "tally_draw_data.inc"), "w") as f:
        f.write("; the tally board's pictures (tools/snes/engine/tally_build.py); local labels of the file that includes this\n")
        f.write(table("TallyGlyphSmall", small, 8))
        f.write(table("TallyGlyphBig", big, 16))
    with open(os.path.join(a.out, "tally_banner_data.inc"), "w") as f:
        f.write("; the banner places (tools/snes/engine/tally_build.py): the sprite directory's key of each place's 16 x 16 cell\n")
        f.write("TallyBannerKeys:\n    .word " + ", ".join(f"${w >> 6:04X}" for w in p1) + "\n")
    with open(os.path.join(a.out, "tally_bits_data.inc"), "w") as f:
        f.write("; the masks of StageClearBitRows (tools/snes/engine/tally_build.py)\n")
        f.write(table("TallyBitLo", lo, 16))
        f.write(table("TallyBitHi", hi, 16))
    print("tally_draw_data.inc: %d + %d bytes; tally_banner_data.inc: 32 bytes; tally_bits_data.inc: 32 bytes" % (len(small), len(big)))


if __name__ == "__main__":
    main()
