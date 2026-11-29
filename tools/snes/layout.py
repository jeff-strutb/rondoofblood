"""layout.py -- the native cart's ROM, laid out at build time by one allocator.

Every item asks for a size and an alignment and gets the next ROM offset that fits; nothing else in the build
names a bank. The cart is SA-1 (ExHiROM-size, 4 MB, the Super MMC at its power-on banks): SNES bank $C0 + n is
ROM $n0000. ROM $000000-$00FFFF is the hardware's (bank $00's vectors and header, the S-CPU's and the SA-1's
start: cart.cfg's ROM0 areas); the allocator starts at ROM $010000 ($C1).

Code banks come first (ld65 links them as one run of 64 KB areas from $C1, in CODE's order); then the data
(ncart.py places each into the ROM image after linking). An item asked for is placed in the order it is asked.

    CODE                 the code segments, each a 64 KB bank, by name (cart.cfg's segment names)
    FIXED_DATA           data whose size is known before native.py runs (its banks are baked into the code):
                         the BW-RAM image and the read-only window banks' layout (ROM_LAYOUT_BANKS reserved)
    ncart.py asks for the rest (the VRAM lists' blob, the cells' colour masks, ...) as it builds them.
"""

ROM_SIZE = 0x400000
FIRST = 0x010000                 # ROM $010000: SNES $C1
BANK = 0x10000

# the code segments, in bank order (each one 64 KB bank of ld65 output)
CODE = ["GAME", "SPRBANK", "SNDBANK"]

# the read-only window banks' layout (native.py's Homes): banks reserved for it
ROM_LAYOUT_BANKS = 8


class Rom:
    def __init__(self):
        self.next = FIRST
        self.items = []          # (name, offset, size)

    def take(self, name, size, align=BANK):
        at = (self.next + align - 1) // align * align
        if at + size > ROM_SIZE:
            raise SystemExit("layout: %s ($%X bytes) does not fit: the ROM is %d MB, $%06X used" %
                             (name, size, ROM_SIZE >> 20, at))
        self.items.append((name, at, size))
        self.next = at + size
        return at

    @staticmethod
    def bank(off):
        return 0xC0 + (off >> 16)

    def report(self):
        return ["  $%06X  $%02X  %-12s %8d B" % (at, self.bank(at), n, sz) for n, at, sz in self.items]


def fixed():
    """The layout up to what native.py needs: the code banks, the BW-RAM image, the window banks' layout."""
    rom = Rom()
    code = {name: rom.take(name, BANK) for name in CODE}
    bw40 = rom.take("BW40", BANK)
    rom_layout = rom.take("ROM_LAYOUT", ROM_LAYOUT_BANKS * BANK)
    return rom, code, bw40, rom_layout


_rom, _code, _bw40, _layout = fixed()
ROM_LAYOUT_FIRST = Rom.bank(_layout)        # native.py: the first ROM layout bank
BW40_IMAGE = ((Rom.bank(_bw40)) << 16) | 0x2000     # bank $40's $2000-$DFFF at boot: at its logical offsets
