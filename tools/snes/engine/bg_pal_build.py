#!/usr/bin/env python3
"""bg_pal_build.py -- the build-time data of the engine's palette subsystem (snes/engine/bg_pal_core.s), and the palette-map writer scenes use.

    python3 tools/snes/engine/bg_pal_build.py [--out DIR]

Writes into DIR (default build/snes/engine/bg_pal), each included by bg_pal_core.s by its plain name (the engine's assembly needs `-I DIR`):

  bg_pal_oldcard.inc  the old-card program's palette tables, for BiosExColorcmd. The program (asm/rondo/system/old_card.s) is read from track 02 at
                      sector $23, 20 sectors to $4000 (snes/game/old_card.s). The System Card's colour command is given the original's address of a
                      table of 16 palettes of 16 colours (512 bytes of nine-bit colours, low byte first) for the background and another for the
                      sprites; the program names three, at $55DF, $57DF and $59DF (the title's own colours at the first, a black screen with colour 15
                      white at the others). Each is written as the address word (the command's key, an address of the old card's program, not a
                      colour) then 256 colour words converted to the SNES's BGR555 (tools/snes/logic/colourconv.py); a zero word ends the list.
  bg_pal_levels.inc   the colour effects' steps in the SNES's own 5-bit levels (no run-time arithmetic on the disc's 3-bit levels): the colours the game uses are
                      the 8 levels LEVELS = 0 4 9 13 18 22 27 31 per channel (colourconv.level5 of 0-7); ShadeTab is 8 rows (k = 0-7 levels taken off) of 32
                      bytes: for a channel value c, LEVELS[max(level(c) - k, 0)] where level(c) is the highest level that is not above c (a fade step is row 1;
                      row 0 leaves a colour as it is); UpTab is 32 bytes, the next level up, 31 stays.
  bg_pal_hud.inc      the HUD's colours: the entries of the HUD palette (BG palette HUD_PAL_BASE) and the sprite colours of the game they show, from
                      build/snes/engine/hud/hud.json ("snes_to_pce", written by tools/snes/engine/hud_build.py, run first): a count byte, then a pair
                      of bytes each: the sprite colour number P * 16 + E (the chip's colour $100 + that) and the CGRAM colour number (palette * 16 +
                      position).

What the room maps are: bg_load's (tools/snes/engine/bg_load_build.py writes a palette map for every room: 256 words by the original's background
entry P * 16 + E, an offset to a list or 0, the list a count and that many bytes palette << 4 | position, from room.py's mixed packing). bg_pal reads the
current room's map through BgRoom+BgrPceToSnes. A scene that is not a room and packs its own palettes (menus, pictures) makes its map in the same form with
palette_map(pce_to_snes) below and installs it with BgPalMapSet, or gives a palette-to-palette table (BgPalMapPalettes).
"""
import argparse
import json
import os
import struct
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "logic"))
import colourconv  # noqa: E402
SECTOR = 2048
FIRST = 0x23
LOAD = 0x4000
TABLES = (0x55DF, 0x57DF, 0x59DF)


def palette_map(pce_to_snes):
    """bg_load's palette-map blob from {"P,E": [[snes palette, position], ...]} (room.py's meta["pce_to_snes"]): 256 words (offset of the entry's list, 0
    unused; the header is 512 bytes so a used offset is never 0), then the lists: a count and that many bytes palette << 4 | position."""
    offs, body = [], bytearray()
    for ent in range(256):
        places = pce_to_snes.get(f"{ent >> 4},{ent & 15}")
        if not places:
            offs.append(0)
            continue
        offs.append(512 + len(body))
        body.append(len(places))
        body += bytes(k << 4 | j for k, j in places)
    return b"".join(struct.pack("<H", o) for o in offs) + bytes(body)


def oldcard(out):
    d = open(os.path.join(TOP, "build", "rondo", "disc", "track02.bin"), "rb").read()
    with open(os.path.join(out, "bg_pal_oldcard.inc"), "w") as f:
        for at in TABLES:
            o = FIRST * SECTOR + at - LOAD
            words = [d[o + 2 * i] | d[o + 2 * i + 1] << 8 for i in range(256)]
            if any(w > 0x1FF for w in words):
                raise SystemExit(f"table at ${at:04X} holds a value over $1FF: not a palette table")
            f.write(f".word ${at:04X}\n")
            for i in range(0, 256, 16):
                f.write(".word " + ",".join(f"${colourconv.snes(w):04X}" for w in words[i:i + 16]) + "\n")
        f.write(".word $0000\n")
    return len(TABLES) * 514 + 2


def levels(out):
    lv = [colourconv.level5(v) for v in range(8)]

    def level(c):
        return max(i for i, x in enumerate(lv) if x <= c)
    with open(os.path.join(out, "bg_pal_levels.inc"), "w") as f:
        f.write("ShadeTab:\n")
        for k in range(8):
            f.write(f".byte {','.join(str(lv[max(level(c) - k, 0)]) for c in range(32))}\n")
        f.write("UpTab:\n")
        f.write(f".byte {','.join(str(lv[min(level(c) + 1, 7)]) for c in range(32))}\n")
    return 8 * 32 + 32


def hud(out):
    path = os.path.join(TOP, "build", "snes", "engine", "hud", "hud.json")
    if not os.path.exists(path):
        raise SystemExit(f"{path} is missing: run tools/snes/engine/hud_build.py first")
    j = json.load(open(path))
    base = j["palette_base"]
    pairs = []
    for pal, row in enumerate(j["snes_to_pce"]):
        for pos, h in enumerate(row, 1):
            n = int(h, 16)
            if n < 0x100 or n > 0x1FF:
                raise SystemExit(f"hud.json: HUD palette entry {pos} is colour ${n:03X}, not a sprite colour")
            pairs.append((n & 0xFF, (base + pal) * 16 + pos))
    if len(pairs) > 32:
        raise SystemExit("more HUD colours than bg_pal's table of 32")
    with open(os.path.join(out, "bg_pal_hud.inc"), "w") as f:
        f.write(f".byte {len(pairs)}\n")
        for n, c in pairs:
            f.write(f".byte ${n:02X},${c:02X}\n")
    return len(pairs)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(TOP, "build", "snes", "engine", "bg_pal"))
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    n = oldcard(a.out)
    h = hud(a.out)
    lv = levels(a.out)
    print(f"bg_pal_oldcard.inc: 3 tables, {n} bytes; bg_pal_hud.inc: {h} HUD colours; bg_pal_levels.inc: {lv} bytes")


if __name__ == "__main__":
    main()
