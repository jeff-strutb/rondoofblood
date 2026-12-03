#!/usr/bin/env python3
"""colourconv.py -- the build-time conversion of the game's colour DATA from the disc's PC Engine form to the SNES's.

The disc holds colours as nine bits, GGGRRRBBB (bits 0-2 blue, 3-5 red, 6-8 green), three levels of 0-7; the SNES holds BGR555, a word with red in
bits 0-4, green in bits 5-9, blue in bits 10-14. Every level v (0-7) becomes the 5-bit level v << 2 | v >> 1 (the rule every converter of this port uses:
tools/snes/assets/palettes.py, room.py, scenepic_build.py). Nothing at run time converts a colour: the game's code and data hold SNES words only.

  snes(v)                  a nine-bit colour -> the SNES word
  packed_block(read, a)    the packed palette block at address a (a count byte, then count + 1 rows of 9 bytes: a byte of the eight colours' ninth bits,
                           bit 7 the first colour's, then the eight low bytes; what LoadPackedPalette reads) -> the native block: the count byte, then
                           count + 1 rows of eight SNES words (16 bytes), little-endian
  packed_len(count)        the original block's length in bytes (1 + 9 * (count + 1))
"""


def level5(v):
    """The SNES level (0-31) of a PC Engine level (0-7)."""
    return v << 2 | v >> 1


def snes(v):
    """The SNES word of the nine-bit colour v (GGGRRRBBB)."""
    v &= 0x1FF
    b, r, g = v & 7, (v >> 3) & 7, (v >> 6) & 7
    return level5(r) | level5(g) << 5 | level5(b) << 10


def packed_len(count):
    return 1 + 9 * (count + 1)


def packed_block(read, a):
    """The native bytes of the packed palette block at the original address a; `read(x)` is the original's byte at address x."""
    count = read(a)
    out = [count]
    for row in range(count + 1):
        base = a + 1 + 9 * row
        flags = read(base)
        for i in range(8):
            nine = read(base + 1 + i) | (flags >> (7 - i) & 1) << 8
            w = snes(nine)
            out += [w & 0xFF, w >> 8]
    return out
