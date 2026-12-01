#!/usr/bin/env python3
"""video.py -- what the game's loads put in video memory, worked out from the disc alone.

As a scene loads, its list of ops runs the scene's overlay ($80, $82, $83: LoadSceneScript and
SceneCallOverlay, disc_load.s), and the overlay's entry runs a VRAM list from SceneCallTable
($72C8) with bank base+4 at $8000. This module runs those lists as the game's interpreter does
(vram_list_build and vram_commands, vram_update.c), into a model of VRAM that remembers where
each word came from.

A list is entries until $FF: a bank (mapped with the next at $A000 and $C000), flags, the VRAM
address, a source pointer, and for flags bit 7 a count of 16-word blocks copied from the source;
otherwise the source is a stream of commands:

    $00 n hi lo...     n words, each a byte from the stream with the high byte hi
    $01-$7F lo hi      the word lo/hi, that many times
    $80+n (to $FC)     n words from the stream
    $FD lo hi          the write address
    $FE lo hi          the write address, as the entry's address plus this (kept to 12 bits
                       unless flags bit 0)
    $FF                the stream's end

The bank byte is changed by the character-dependent rule of the loaded build: bank 0 becomes
$31 when zIdleFlag ($202F) bit 0 is set, and banks $28-$2F drop by $18 when it is clear.

    python3 tools/snes/assets/video.py check DUMP STAGE [CHARACTER]

compares the model after the stage's loads with DUMP.video of tools/snes/measure.

    python3 tools/snes/assets/video.py explain DUMP STAGE [CHARACTER]
    python3 tools/snes/assets/video.py section DUMP STAGE [CHARACTER]

runs the loads and then the one list the section's start runs, and compares.

`explain` says how much of the dump's pattern memory some list accounts for: the load lists, and every
list in the two tables of the overlay at $8000 (the shared one $9802 points at, numbers below
$80; the stage's own, $80 and up).
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disc  # noqa: E402

CALL_TABLE = 0x72C8
BY_SCENE = {0x02: 0x0C, 0x58: 0x0C, 0x5A: 0x0C, 0x5C: 0x0C, 0x0E: 0x06, 0x0C: 0x0A, 0x0A: 0x08, 0x08: 0x0E}


class Video:
    def __init__(self, memory, idle_flag=0):
        self.m = memory
        self.idle = idle_flag
        self.vram = [None] * 0x8000         # words, None where nothing has been written
        self.source = [None] * 0x8000       # per word: (disc offset of its low byte, of its high byte), None for made values
        self.lists = []                     # (scene, list address) in the order run
        self.entries = []                   # per list entry run: (list address, entry number, the addresses it wrote)
        self.wrote = None
        self.mpr = {2: 0x69, 3: 0x6A, 4: 0x6C}
        self.addr = 0
        memory.on_call = self.call

    def at(self, logical):
        bank = self.mpr.get(logical >> 13)
        if bank is None:
            raise ValueError(f"a VRAM list reads ${logical:04X}, where nothing is mapped")
        if bank not in self.m.bank:
            raise ValueError(f"a VRAM list reads ${logical:04X} in bank ${bank:02X}, outside the RAM the replay holds")
        return self.m.bank[bank][logical & 0x1FFF], self.m.origin[bank][logical & 0x1FFF]

    def byte(self, logical):
        return self.at(logical)[0]

    def put(self, low, high, low_from=None, high_from=None):
        a = self.addr & 0xFFFF
        if a < 0x8000:
            self.vram[a] = low | high << 8
            if self.wrote is not None:
                self.wrote.append(a)
            self.source[a] = (low_from, high_from)
        self.addr = (a + 1) & 0xFFFF

    def call(self, op, scene):
        offsets = {0x80: (0x00, 0x04), 0x83: (0x02,)}.get(op) or (BY_SCENE.get(scene, 0x10),)
        for x in offsets:
            w = self.m.kernel(CALL_TABLE + x, 2)
            self.run_list(w[0] | w[1] << 8, scene)

    def run_list(self, lst, scene=None):
        self.lists.append((scene, lst))
        first = lst
        for number in range(256):
            bank = self.byte(lst)
            if bank == 0xFF:
                self.wrote = None
                return
            self.wrote = []
            self.entries.append((first, number, self.wrote))
            if bank == 0 and self.idle & 1:
                bank = 0x31
            if 0x28 <= bank < 0x30 and not self.idle & 1:
                bank -= 0x18
            self.mpr[5] = (disc.BASE + bank) & 0xFF
            self.mpr[6] = (disc.BASE + bank + 1) & 0xFF
            flags = self.byte(lst + 1)
            base = self.byte(lst + 2) | self.byte(lst + 3) << 8
            self.addr = base
            src = self.byte(lst + 4) | self.byte(lst + 5) << 8
            if flags & 0x80:
                for i in range(self.byte(lst + 6) * 16 or 256 * 16):
                    lo, hi = self.at(src + 2 * i), self.at(src + 2 * i + 1)
                    self.put(lo[0], hi[0], lo[1], hi[1])
                lst += 7
            else:
                self.stream(src, flags, base)
                lst += 6
        raise ValueError("a VRAM list of more than 256 entries")

    def stream(self, p, flags, base):
        for _ in range(8192):
            c = self.byte(p)
            if c == 0xFF:
                return
            if c == 0x00:
                n, hi = self.byte(p + 1) or 256, self.at(p + 2)
                for i in range(n):
                    lo = self.at(p + 3 + i)
                    self.put(lo[0], hi[0], lo[1], hi[1])
                p += 3 + n
            elif c < 0x80:
                lo, hi = self.at(p + 1), self.at(p + 2)
                for _ in range(c):
                    self.put(lo[0], hi[0], lo[1], hi[1])
                p += 3
            elif c == 0xFE:
                a = (base + (self.byte(p + 1) | self.byte(p + 2) << 8)) & 0xFFFF
                self.addr = a if flags & 1 else a & 0x0FFF
                p += 3
            elif c == 0xFD:
                base = self.byte(p + 1) | self.byte(p + 2) << 8
                self.addr = base
                p += 3
            else:
                n = c & 0x7F
                for i in range(n):
                    lo, hi = self.at(p + 1 + 2 * i), self.at(p + 2 + 2 * i)
                    self.put(lo[0], hi[0], lo[1], hi[1])
                p += 1 + 2 * n
        raise ValueError("a VRAM command stream of more than 8192 commands")


def second_table(memory):
    """Where the overlay at $8000 keeps its own table of lists (numbers $80 and up): the operand of
    its VramListFromTable, the 15 bytes `asl a / tay / lda T,y / sta $14 / lda T+1,y / sta $15`."""
    import re
    found = re.search(rb"\x0a\xa8\xb9(..)\x85\x14\xb9..\x85\x15", bytes(memory.bank[0x6C]), re.S)
    return found.group(1)[0] | found.group(1)[1] << 8 if found else None


def tables(memory, idle_flag):
    """Every list in the two tables of the overlay at $8000 that reads as a list: {number: Video}.
    Numbers below $80 are in the table $9802 points at, $80 and up in the overlay's own."""
    out = {}
    first = memory.bank[0x6C][0x1802] | memory.bank[0x6C][0x1803] << 8
    for base, table in ((0x00, first), (0x80, second_table(memory))):
        if table is None:
            continue
        for n in range(0x80):
            v = Video(memory, idle_flag)
            memory.on_call = None
            try:
                lst = v.byte(table + 2 * n) | v.byte(table + 2 * n + 1) << 8
                if not 0x4000 <= lst < 0xA000:
                    break
                v.run_list(lst)
            except ValueError:
                break
            out[base + n] = v
    return out


def check(base, stage, character):
    dump = open(base + ".ram", "rb").read()
    video = open(base + ".video", "rb").read()
    m = disc.Memory()
    v = Video(m, dump[32 * 8192 + 0x2F])
    m.start()
    m.stage(stage, character)
    got = [video[2 * i] | video[2 * i + 1] << 8 for i in range(0x8000)]
    written = [i for i in range(0x8000) if v.vram[i] is not None]
    same = [i for i in written if v.vram[i] == got[i]]
    print(f"{os.path.basename(base)}: {len(v.lists)} lists run, {len(written)} words written, {len(same)} the same in the dump")
    runs, start = [], None
    bad = sorted(set(written) - set(same))
    for i in bad:
        if start is None:
            start = prev = i
        elif i > prev + 64:
            runs.append((start, prev))
            start = i
        prev = i
    if start is not None:
        runs.append((start, prev))
    for a, b in runs[:12]:
        n = sum(1 for i in bad if a <= i <= b)
        print(f"  ${a:04X}-${b:04X}: {n} words differ")
    untouched = sum(1 for i in range(0x8000) if v.vram[i] is None and got[i] != 0)
    print(f"  words the model never wrote that are not zero in the dump: {untouched}")
    return v


def explain(base, stage, character):
    """How much of a dump's pattern memory ($1100 up, past the tilemap and the sprite table) is what
    some list writes there: the stage's load lists and every list in the overlay's two tables."""
    import collections
    dump = open(base + ".ram", "rb").read()
    video = open(base + ".video", "rb").read()
    idle = dump[32 * 8192 + 0x2F]
    m = disc.Memory()
    v = Video(m, idle)
    m.start()
    m.stage(stage, character)
    listed = tables(m, idle)
    can = collections.defaultdict(set)
    for one in [v] + list(listed.values()):
        for i, w in enumerate(one.vram):
            if w is not None:
                can[i].add(w)
    got = [video[2 * i] | video[2 * i + 1] << 8 for i in range(0x8000)]
    words = [i for i in range(0x1100, 0x8000) if got[i]]
    bad = [i for i in words if got[i] not in can[i]]
    blocks = collections.Counter(i >> 8 for i in bad)
    print(f"stage {stage:02X}: {len(v.lists)} load lists, {len(listed)} lists in the tables "
          f"({sum(1 for k in listed if k < 0x80)} shared, {sum(1 for k in listed if k >= 0x80)} the stage's own); "
          f"{len(words) - len(bad)} of {len(words)} pattern words are what a list writes there; "
          f"the rest by $xx00: " + " ".join(f"{k:02X}:{c}" for k, c in sorted(blocks.items())))


def run_numbered(v, memory, number):
    """Run the list of that number: below $80 from the table $9802 points at, else the overlay's own."""
    table = memory.bank[0x6C][0x1802] | memory.bank[0x6C][0x1803] << 8 if number < 0x80 else second_table(memory)
    n = number & 0x7F
    v.run_list(v.byte(table + 2 * n) | v.byte(table + 2 * n + 1) << 8)


def section(base, stage, character):
    """The stage's loads and then the list its section's start runs (sections.py), against the
    pattern words ($1100 up) of a dump taken soon after the section starts."""
    import sections
    dump = open(base + ".ram", "rb").read()
    video = open(base + ".video", "rb").read()
    ram = dump[32 * 8192:33 * 8192]
    m = disc.Memory()
    v = Video(m, ram[0x2F])
    m.start()
    m.stage(stage, character)
    got = [video[2 * i] | video[2 * i + 1] << 8 for i in range(0x8000)]
    words = [i for i in range(0x1100, 0x8000) if v.vram[i] is not None]
    before = sum(1 for i in words if v.vram[i] == got[i])
    step = ram[0x82]
    number = sections.Sections(m).start_list(step)
    m.on_call = None
    run_numbered(v, m, number)
    words2 = [i for i in range(0x1100, 0x8000) if v.vram[i] is not None]
    after = sum(1 for i in words2 if v.vram[i] == got[i])
    print(f"{os.path.basename(os.path.dirname(base))} step {step}: start list {number:02X}; pattern words the same as the dump: "
          f"{before} of {len(words)} after the loads, {after} of {len(words2)} with the start list")
    return before, len(words), after, len(words2)


def main():
    if len(sys.argv) < 4 or sys.argv[1] not in ("check", "explain", "section"):
        sys.exit(__doc__)
    {"check": check, "explain": explain, "section": section}[sys.argv[1]](sys.argv[2], int(sys.argv[3], 16), int(sys.argv[4]) if len(sys.argv) > 4 else 0)


if __name__ == "__main__":
    main()
