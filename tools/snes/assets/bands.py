#!/usr/bin/env python3
"""bands.py -- the background scroll the SNES must hold on each picture line under a raster effect,
and the HDMA table that holds it.

    python3 tools/snes/assets/bands.py DUMPBASE [--out DIR]

DUMPBASE is a `dump` of tools/snes/measure (DUMPBASE.ram). From the dump's RAM alone, and the disc's
table bytes for the effect, this works out the scroll writes the original makes for the picture the
dump's bands draw, the line each first shows on, the scroll (HOFS, VOFS) the SNES needs on each of its
224 lines, and one HDMA channel's table that writes BG1HOFS and BG1VOFS (transfer mode 3: two
registers, each written twice) to hold it.

What is read from the dump's base page (bank $F8, include/ram.inc):

  - the effect: RasterEffectNow ($3F31), which FrameInterrupt (system/interrupt.s) copies from
    zRasterEffect ($2045) at the vertical blank that starts the frame's work; the dump is taken at
    the end of that work, so this is the effect of the picture its bands draw (zRasterEffect may by
    then hold the next frame's request; it is printed too);
  - the first raster line: RasterLine ($3F32), copied there from zRasterArg ($2046);
  - the bands: ScrollBgxLo ($3E39), ScrollBgxHi ($3E42), ScrollBgyLo ($3E54), ScrollBgyHi ($3E5D),
    indexed by band. Band 0 is what FrameInterrupt wrote to the VDC at the blank (it stores the same
    bytes there as it writes); bands 1 to 7 are RasterStart's copies of the game's wanted scroll;
    band 8 is the handler's working band and is computed here, never read.

The effects known, each a function from the RAM to the frame's writes (EFFECTS); any other effect
is refused:

  $0C  RasterEffect12 (system/raster.s, 69:48CE), "five bands from tables". FrameInterrupt sets the
       raster compare register RCR to RasterLine + $40 and writes band 0. Then, each at a raster
       interrupt, step 0 writes band 2 and sets RCR to $7F (RasterBandThenLine writes the line as
       given, with no $40 added); steps 1 to 3 take Y = 1 to 3 into the disc's tables at 69:4931
       (Effect12Bands + Y: the band; Effect12YAdds + Y: added to its Y, with the carry into the high
       byte; Effect12Lines + Y: the next RCR less $40), write that band's X and the sum to the working
       band and set RCR; step 4 writes band 5's X with Y low $B8 and the working band's Y high as
       step 3 left it, and sets no further line. On the disc the tables are bands 3, 4, 1, adds $3F,
       $4F, $7F and lines $4F, $7F, $B7.

Which picture line each write first shows on. The rules are the pinned core's (tools/toolchains/
src/pce/mednafen, Mednafen's HuC6270 as built by setup.sh); file:line below are in that tree.

  - The VDC's line counter RCRCount is 0 on the first display line: IncRCR sets it to 0 as the
    vertical phase becomes VDW (hw_video/huc6270/vdc.cpp:357) and adds 1 at the end of each line's
    display, at HPHASE_HDW_FINAL (vdc.cpp:725, IncRCR at 341). A raster interrupt is raised there,
    when the new count equals RCR - $40 (vdc.cpp:397). So RCR = n + $40 interrupts at the end of
    display line n - 1, with the count already n.
  - Each line latches the scroll at the start of its horizontal display: at HPHASE_HDS_PART2 the
    vertical position BG_YOffset = BG_YMoo, where BG_YMoo is first set to BYR on line 0 and is
    otherwise the last line's plus 1 (vdc.cpp:655-667); at HPHASE_HDS_PART3 BG_XOffset = BXR
    (vdc.cpp:670-675); the line is drawn from them at HPHASE_HDW (vdc.cpp:678, DrawBG at 716; the
    row is BG_YOffset, vdc.cpp:781). A write to BYR also sets BG_YMoo = BYR at once, on each of its
    two bytes (vdc.cpp:1267-1269); BXR is only latched (vdc.cpp:1263).
  - So a write made at the vertical blank shows from line 0, BXR as the X and BYR as line 0's row:
    on the SNES, HOFS = BXR mod 512 and VOFS = (BYR - 1) mod 512 (the SNES's first line shows row
    VOFS + 1). A write made after line n's latches and before line n + 1's shows from line n + 1,
    with line n + 1's row BYR + 1 (BG_YMoo = BYR, then the increment): HOFS = BXR mod 512 and
    VOFS = (BYR - (n + 1)) mod 512. The BAT is 64 by 64 here (MWR $50), 512 pixels each way, so
    both wrap at 512 as the SNES's 64 by 64 map does.
  - That the handler's writes land after line n's latches: with the screen timing the game sets
    (zVideoMode 0: VCE control $00, so a VDC clock is 4 master clocks, pce/vce.cpp:55 and 707-710;
    HSR $0202 and HDR $041F from VdcHsrTable and VdcHdrTable, system/video.s WriteScreenTiming)
    a line is 1,365 master clocks (pce/vce.cpp:600: 237 of horizontal blank, 1,128 after), and
    from the end of the blank the VDC spends 8 clocks (HSync, vdc.cpp:475), then HDS_Start, 1
    clock to the BYR latch (TimeFromHDSStartToBYRLatch with HDS 2, vdc.cpp:415), 2 to the BXR
    latch (vdc.cpp:423), 21 more to HDW and 252 drawing ((HDW + 1) * 8 less the 4 of
    Cycles_Between_RCRIRQ_And_HDWEnd, vdc.cpp:413 and 687) before HDW_FINAL raises the
    interrupt: 284 clocks in. The next line's BYR latch is 9 clocks after the next blank ends,
    1,365 / 4 = 341.25 clocks a line, so 66.25 clocks (265 master clocks, 88 CPU cycles at 3
    master clocks a cycle) after the interrupt, the BXR latch 91 cycles after. The shortest way
    from the interrupt to the first scroll byte is longer (HuC6280 cycle counts): the
    interrupt's own 8 cycles, FrameInterrupt's saves, status read and branch to RasterInterrupt
    (56), RasterInterrupt's dispatch (16), RasterEffect12's test and step 0's jump (17; the other
    steps take longer), RasterBandThenLine's push and call (10), WriteBandScroll's selection of
    BXR with SelectVdcRegister (25) and the load and store of BXR's low byte (10): 142 cycles,
    before the System Card's own dispatch to the game's vector is counted. So no write reaches
    line n's latch.
  - That they land before line n + 1's latch (the line's 455 cycles later) is not settled by
    reading: an interrupt waits for a block move in progress and for code with interrupts off.
    It is measured: the band log of tools/snes/scripts/pce/bands_00.txt (measure's `bands on`)
    puts every one of the 125,320 scroll bytes the effect's interrupts wrote in 6,266 frames of
    Stage 0 inside HPHASE_HDW of line n itself, with at least 133 VDC clocks of it left, and
    tools/snes/bandcheck.py checks this model against the log line by line at each dump.

For effect $0C with RasterLine L (Stage 0: 0), the picture's lines are therefore: band 0 on lines
0 to L; band 2 from line L + 1; band 3 (+$3F) from line $40 (64); band 4 (+$4F) from $50 (80);
band 1 (+$7F) from $80 (128); band 5's X with Y $B8 from $B8 (184) to the last. An interrupt whose
line is not past the last one's never comes that frame (the counter only goes up), and one at
line 223 or later shows nothing of the 224 lines; both are handled as such.

The SNES side: the picture's line y is the SNES's line y + 1 (it shows the original's first 224
lines). HDMA loads a channel's first entry at the frame's start and writes it in line 0's
horizontal blank, so an entry of count N (1 to 127, written once) holds lines 0 to N - 1 of the
picture and the next entry takes over at line N. The table is: for each run of lines with the
same (HOFS, VOFS), split at 127 lines, the count and then HOFS low, HOFS high, VOFS low, VOFS high
(mode 3 writes BG1HOFS twice then BG1VOFS twice); then a 0 to end it.

Prints the effect, the writes and the bands; with --out writes DIR/hdma.bin (the table) and
DIR/bands.json (the writes, each with the line it first shows on, and the 224 lines' HOFS and
VOFS).
"""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

RAM_ZP = 32 * 8192              # bank $F8 in a .ram dump: byte $20xx at RAM_ZP + xx
Z_RASTER_EFFECT, Z_RASTER_ARG = 0x45, 0x46
RASTER_EFFECT_NOW, RASTER_LINE = 0x1F31, 0x1F32
BGX_LO, BGX_HI, BGY_LO, BGY_HI = 0x1E39, 0x1E42, 0x1E54, 0x1E5D
LINES = 224                     # the picture lines the port shows
RCR_BASE = 0x40                 # RCR = line + $40 (vdc.cpp:397)
EFFECT12_TABLES = 0x4931        # Effect12Bands, Effect12YAdds = +3, Effect12Lines = +4 (69:4931)
WORK = 8                        # the raster handler's working band


def word(lo, hi):
    return lo | hi << 8


def kernel_bytes(at, n):
    """n bytes of the kernel (bank $69 at $4000) as the disc holds them (disc.py)."""
    import disc
    return disc.Memory().kernel(at, n)


def effect_0c(zp, line0, kernel=kernel_bytes):
    """RasterEffect12: the interrupts' writes, as (interrupt line, BXR, BYR) in order."""
    t = kernel(EFFECT12_TABLES, 8)
    bands, adds, lines = (lambda y: t[y]), (lambda y: t[3 + y]), (lambda y: t[4 + y])

    def x(b):
        return word(zp[BGX_LO + b], zp[BGX_HI + b])

    out = []
    at = line0
    out.append((at, x(2), word(zp[BGY_LO + 2], zp[BGY_HI + 2])))       # step 0: band 2, RCR $7F
    at = 0x7F - RCR_BASE
    work_hi = zp[BGY_HI + WORK]
    for y in (1, 2, 3):                                                  # steps 1 to 3: the tables
        b = bands(y)
        lo = zp[BGY_LO + b] + adds(y)
        work_hi = (zp[BGY_HI + b] + (lo >> 8)) & 0xFF
        out.append((at, x(b), word(lo & 0xFF, work_hi)))
        at = (RCR_BASE + lines(y)) - RCR_BASE
    out.append((at, x(5), word(0xB8, work_hi)))                          # step 4: band 5's X, Y $B8
    return out


EFFECTS = {0x0C: effect_0c}


class Refused(Exception):
    pass


def model(ram, kernel=kernel_bytes):
    """From a .ram dump's bytes: {"effect", "requested", "line", "writes": [{"line": interrupt line
    or None for the blank's write, "first": first picture line shown, "bxr", "byr"}], "lines":
    [[hofs, vofs]] * 224}."""
    zp = ram[RAM_ZP:RAM_ZP + 8192]
    effect, line0 = zp[RASTER_EFFECT_NOW], zp[RASTER_LINE]
    if effect not in EFFECTS:
        raise Refused(f"raster effect ${effect:02X} (RasterEffectNow): bands.py knows only "
                      + ", ".join(f"${e:02X}" for e in sorted(EFFECTS)))
    writes = [{"line": None, "first": 0, "bxr": word(zp[BGX_LO], zp[BGX_HI]) & 0x3FF,
               "byr": word(zp[BGY_LO], zp[BGY_HI]) & 0x1FF}]
    last = -1
    for at, bxr, byr in EFFECTS[effect](zp, line0, kernel):
        if at <= last:
            break                   # the counter is past this line already: no interrupt this frame
        last = at
        writes.append({"line": at, "first": at + 1, "bxr": bxr & 0x3FF, "byr": byr & 0x1FF})
    lines = []
    for y in range(LINES):
        w = [w for w in writes if w["first"] <= y][-1]
        row = w["byr"] if w["line"] is None else w["byr"] + 1      # the row on its first line
        lines.append([w["bxr"] % 512, (row - w["first"] - 1) % 512])
    return {"effect": effect, "requested": zp[Z_RASTER_EFFECT], "line": line0, "writes": writes, "lines": lines}


def hdma(lines):
    """The HDMA table (mode 3, BG1HOFS then BG1VOFS) holding `lines`' scroll."""
    out = bytearray()
    y = 0
    while y < len(lines):
        n = 1
        while y + n < len(lines) and lines[y + n] == lines[y] and n < 127:
            n += 1
        h, v = lines[y]
        out += bytes((n, h & 0xFF, h >> 8, v & 0xFF, v >> 8))
        y += n
    return bytes(out + b"\x00")


def main():
    ap = argparse.ArgumentParser(description="a raster effect's scroll by line, and its HDMA table")
    ap.add_argument("base")
    ap.add_argument("--out")
    a = ap.parse_args()
    try:
        m = model(open(a.base + ".ram", "rb").read())
    except Refused as e:
        print(f"bands: {a.base}: {e}: refused")
        return 2
    table = hdma(m["lines"])
    print(f"bands: {a.base}: raster effect ${m['effect']:02X} (requested next: ${m['requested']:02X}), "
          f"first line {m['line']}: {len(m['writes'])} bands, an HDMA table of {(len(table) - 1) // 5} "
          f"entries, {len(table)} bytes")
    for w in m["writes"]:
        at = "the blank" if w["line"] is None else f"the interrupt at line {w['line']}"
        print(f"  {at}: BXR {w['bxr']}, BYR {w['byr']}, from line {w['first']}: "
              f"HOFS {m['lines'][w['first']][0]}, VOFS {m['lines'][w['first']][1]}"
              if w["first"] < LINES else f"  {at}: BXR {w['bxr']}, BYR {w['byr']}: past the picture")
    if a.out:
        os.makedirs(a.out, exist_ok=True)
        open(os.path.join(a.out, "hdma.bin"), "wb").write(table)
        with open(os.path.join(a.out, "bands.json"), "w") as f:
            json.dump(m, f, indent=1)
            f.write("\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
