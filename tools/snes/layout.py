"""layout.py -- the native cart's ROM, laid out at build time by one allocator.

Every item asks for a size and an alignment and gets the next ROM offset that fits; nothing else in the build
names a bank. The cart is SA-1 (ExHiROM-size, 4 MB, the Super MMC at its power-on banks): SNES bank $C0 + n is
ROM $n0000. ROM $000000-$00FFFF is the hardware's (bank $00's vectors and header, the S-CPU's and the SA-1's
start: cart.cfg's ROM0 areas); the allocator starts at ROM $010000 ($C1).

Code banks come first (ld65 links them as one run of 64 KB areas from $C1, in CODE's order); then the data
(ncart.py places each into the ROM image after linking). An item asked for is placed in the order it is asked.

    CODE                 the code segments, each a 64 KB bank, by name (cart.cfg's segment names)
    FIXED_DATA           data whose size is known before native.py runs (its banks are baked into the code):
                         the BW-RAM image, the read-only window banks' layout (ROM_LAYOUT_BANKS reserved) and
                         OVL, the overlays' data at fixed SNES places (native addressing)
    ncart.py asks for the rest (the VRAM lists' blob, the cells' colour masks, ...) as it builds them.
"""

ROM_SIZE = 0x400000
FIRST = 0x010000                 # ROM $010000: SNES $C1
BANK = 0x10000

# the code segments, in bank order (each one 64 KB bank of ld65 output)
CODE = ["GAME", "SPRBANK", "SNDBANK"]

# the read-only window banks' layout (native.py's Homes): banks reserved for it
ROM_LAYOUT_BANKS = 8

# the overlays' data at fixed SNES places (native SNES addressing, ANALYSIS-NATIVE.md 2b): the PC Engine's banks
# $68-$7F whole, 8 KB each in bank order: SNES = OVL + (bank - $68) x $2000 + (address AND $1FFF)
OVL_FIRST = 0x68
OVL_COUNT = 24

# the background map's data in SNES form (step 3): the stage's block graphics (PC Engine banks $73 and $74, 4 x 4 BAT
# entries a block) as SNES BG1 entries, converted at build time (ncart.py), in bank order
MAPDATA_BANKS = (0x73, 0x74)
MAPDATA_SIZE = 0x2000 * len(MAPDATA_BANKS)
# the palette effects' single-colour records (EffectColour0251) with their colours as BGR555, built at build time: the
# stage overlay's ($6C:$9438, its table's pointer at $9406) and the kernel's ($6C:$8A0D), $104 bytes each (a record
# at offset (script x 4 AND $FF) + the shift's carry: 4 bytes, the colour address then the colour)
COLOURRECS = ((0x6C, 0x9438), (0x6C, 0x8A0D))
COLOURRECS_SIZE = 0x104 * len(COLOURRECS)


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
    ovl = rom.take("OVL", OVL_COUNT * 0x2000)
    rom.take("MAPDATA", MAPDATA_SIZE)
    rom.take("COLOURRECS", COLOURRECS_SIZE)
    return rom, code, bw40, rom_layout, ovl


_rom, _code, _bw40, _layout, _ovl = fixed()
OVL = (Rom.bank(_ovl) << 16) | (_ovl & 0xFFFF)  # the SNES address of PC Engine bank OVL_FIRST's first byte


def ovl_address(bank, addr):
    """The SNES address of the PC Engine's (bank, logical address) in OVL."""
    return OVL + (bank - OVL_FIRST) * 0x2000 + (addr & 0x1FFF)
MAPDATA_ROM = [at for n, at, _ in _rom.items if n == "MAPDATA"][0]
MAPDATA = (Rom.bank(MAPDATA_ROM) << 16) | (MAPDATA_ROM & 0xFFFF)   # its SNES address
COLOURRECS_ROM = [at for n, at, _ in _rom.items if n == "COLOURRECS"][0]
COLOURRECS_SNES = (Rom.bank(COLOURRECS_ROM) << 16) | (COLOURRECS_ROM & 0xFFFF)
ROM_LAYOUT_FIRST = Rom.bank(_layout)        # native.py: the first ROM layout bank
BW40_IMAGE = ((Rom.bank(_bw40)) << 16) | 0x2000     # bank $40's $2000-$DFFF at boot: at its logical offsets
