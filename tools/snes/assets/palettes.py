#!/usr/bin/env python3
"""palettes.py -- the palettes a section's start loads, read from the game's own data.

A section's start puts a script in script slot 6 (sections.py). Script kind 1 plays a list of
palette loads (EffectList, effect_slots_census.c), run with bank $6C at $8000, $6F at $A000
and $74 at $C000 (interrupt.s):

    list number     below $80: through the table the word at $9400 points at;
                    $80 and up: the overlay's own table (an operand of its EffectList)
    list            a timer (frames between loads), a rounds byte (bit 7: play for ever),
                    then four bytes a load until $FF: the VCE's colour address and a pointer
    load            a count less one, then nine bytes a block: the eight colours' ninth bits
                    (the first colour's in bit 7), then their low bytes

The colours go to the VCE in order from the colour address: 0-255 are the background's
sixteen palettes, 256-511 the sprites'.

    python3 tools/snes/assets/palettes.py check DUMP STAGE [CHARACTER]

plays once through the list of the section the dump is in and compares the colours it sets
with the palette in DUMP.video (a `dump` of tools/snes/measure).
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disc  # noqa: E402
import sections  # noqa: E402

BANKS = {4: 0x6C, 5: 0x6F, 6: 0x74}
POINTER = 0x9400
OWN_TABLE = re.compile(rb"\x10.\x0a\xa8\xb9(..)\x85\x00\xb9..\x85\x01\x80", re.S)


class Palettes:
    def __init__(self, memory):
        self.m = memory
        found = OWN_TABLE.search(bytes(memory.bank[0x6C]))
        self.own = found.group(1)[0] | found.group(1)[1] << 8 if found else None

    def byte(self, addr):
        bank = BANKS.get(addr >> 13)
        if bank is None:
            raise ValueError(f"a palette list reads ${addr:04X}, outside the banks mapped for it")
        return self.m.bank[bank][addr & 0x1FFF]

    def word(self, addr):
        return self.byte(addr) | self.byte(addr + 1) << 8

    def list_at(self, number):
        if number & 0x80:
            if self.own is None:
                raise ValueError("the overlay has no table of its own palette lists")
            return self.word(self.own + ((number << 1) & 0xFF))
        return self.word(self.word(POINTER) + 2 * number)

    def loads(self, number):
        """The list: (timer, rounds byte, [(colour address, [colours])...])."""
        at = self.list_at(number)
        out = []
        for i in range(64):
            e = at + 2 + 4 * i
            if self.byte(e) == 0xFF:
                return self.byte(at), self.byte(at + 1), out
            addr, p = self.word(e) & 0x1FF, self.word(e + 2)
            colours = []
            for b in range(self.byte(p) + 1):
                bits = self.byte(p + 1 + 9 * b)
                colours += [self.byte(p + 2 + 9 * b + k) | ((bits >> (7 - k)) & 1) << 8 for k in range(8)]
            out.append((addr, colours))
        raise ValueError("a palette list of more than 64 loads")

    def played(self, number):
        """The palette after one play of the list: 512 entries, None where it sets nothing."""
        pal = [None] * 512
        for addr, colours in self.loads(number)[2]:
            for i, c in enumerate(colours):
                pal[(addr + i) & 0x1FF] = c
        return pal


def check(base, stage, character):
    ram = open(base + ".ram", "rb").read()[32 * 8192:33 * 8192]
    video = open(base + ".video", "rb").read()
    m = disc.Memory()
    m.start()
    m.stage(stage, character)
    step = ram[0x82]
    script = sections.Sections(m).start_script(step, character)
    p = Palettes(m)
    timer, rounds, loads = p.loads(script)
    pal = p.played(script)
    got = [(video[131584 + 2 * i] | video[131584 + 2 * i + 1] << 8) & 0x1FF for i in range(512)]
    set_ = [i for i in range(512) if pal[i] is not None]
    same = [i for i in set_ if pal[i] == got[i]]
    bad = sorted(set(i >> 4 for i in set_ if pal[i] != got[i]))
    print(f"{os.path.basename(os.path.dirname(base))} step {step}: script {script:02X}, {len(loads)} loads, timer {timer}, rounds {rounds:02X}; "
          f"{len(same)} of {len(set_)} colours the same as the dump"
          + (f"; palettes with a difference: {' '.join(f'{b:02X}' for b in bad)}" if bad else ""))
    return len(same), len(set_)


def main():
    if len(sys.argv) < 4 or sys.argv[1] != "check":
        sys.exit(__doc__)
    check(sys.argv[2], int(sys.argv[3], 16), int(sys.argv[4]) if len(sys.argv) > 4 else 0)


if __name__ == "__main__":
    main()
