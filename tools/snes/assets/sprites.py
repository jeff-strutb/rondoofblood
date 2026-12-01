#!/usr/bin/env python3
"""sprites.py -- the game's sprite frames, read from its own tables, and the sprite table they make.

The game draws every sprite through one routine (EmitObjectSprites, layer_draw.s, run with
bank $68 at $6000, $72 at $8000 and $6F at $A000). An object's sprite set picks a table of
frame pointers from SpriteSetTable ($81A3); a frame is a count and five bytes a part:

    flags      the sprite's attribute high byte: sizes and flips (bit 3 X flip, bit 0 width 32)
    y, x       signed offsets from the object's place
    pattern    the pattern number's low byte
    attr       bits 4-6 the pattern number's bits 8-10; bit 7 priority; bits 0-3 a palette

This module reads those tables from the memory disc.py builds, and writes the sprite table
exactly as WriteObjectSprites and EmitObjectSprites do, so the reading can be proved against
the original:

    python3 tools/snes/assets/sprites.py check DUMP STAGE [CHARACTER]
    python3 tools/snes/assets/sprites.py survey

DUMP is a `dump` of tools/snes/measure without its extension (DUMP.ram and DUMP.video); the
frame tables come from the disc, the objects from the dump's RAM, and the table made is
compared word for word with the one in the dump's VRAM at $1000.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disc  # noqa: E402

MIRROR_WIDTH, X_MIN, SET_TABLE, LIST_TABLE = 0x819F, 0x81A1, 0x81A3, 0x81B5
BANKS = {3: 0x68, 4: 0x72, 5: 0x6F}             # the mapping of the sprite pass (interrupt.s)
OBJ = {"kind": 0x2750, "set": 0x2A10, "frame": 0x2A68, "facing": 0x2AC0, "attr": 0x2B18, "x_hi": 0x2B70,
       "x_lo": 0x2BC8, "y_hi": 0x2C78, "y_lo": 0x2CD0, "flip": 0x2FE8}
SLOTS = 0x58


class Frames:
    def __init__(self, memory):
        self.m = memory

    def byte(self, addr):
        bank = BANKS.get(addr >> 13)
        if bank is None:
            raise ValueError(f"the sprite tables reach ${addr:04X}, outside the banks the sprite pass maps")
        return self.m.bank[bank][addr & 0x1FFF]

    def word(self, addr):
        return self.byte(addr) | self.byte(addr + 1) << 8

    def parts(self, sprite_set, frame):
        """The frame's parts, five bytes each, as the tables hold them."""
        at = self.word((self.word(SET_TABLE + 2 * sprite_set) + 2 * frame) & 0xFFFF)
        return [tuple(self.byte(at + 1 + 5 * i + k) for k in range(5)) for i in range(self.byte(at))]

    def sets(self):
        """Every sprite set's frames: {set: [parts of frame 0, of frame 1, ...]}. The tables do not
        say how long they are: a set's table of frame pointers runs until it meets the first frame
        it points at, the next set's table, or a pointer outside the banks of the sprite pass.
        Frame 0 is never drawn (WriteObjectSprites skips it) and its pointer is not read."""
        starts = [self.word(SET_TABLE + 2 * k) for k in range((LIST_TABLE - SET_TABLE) // 2)]
        out = {}
        for k, at in enumerate(starts):
            if at >> 13 not in BANKS:
                continue
            stop = min([s for s in starts if s > at] + [0x10000])
            frames = [[]]                       # frame 0 is "no frame": an object with it is not drawn
            while at + 2 * len(frames) < stop and len(frames) < 512:
                ptr = self.word(at + 2 * len(frames))
                if ptr >> 13 not in BANKS:
                    break
                if ptr > at:
                    stop = min(stop, ptr)
                n = self.byte(ptr)
                if n > 64 or (ptr + 1 + 5 * n - 1) >> 13 not in BANKS:
                    break
                frames.append([tuple(self.byte(ptr + 1 + 5 * i + j) for j in range(5)) for i in range(n)])
            out[k] = frames
        return out

    def emit(self, parts, x, y, facing, attr, flip, room):
        """The table words EmitObjectSprites writes for one object, at most `room` sprites."""
        out = []
        y0 = (y + 0x40) & 0xFFFF
        x0 = (x + 0x20) & 0xFFFF
        pal = attr & 0x0F
        for flags, dy, dx, pattern, pattr in parts:
            wide = flags & 1
            yy = ((dy | (0xFF00 if dy & 0x80 else 0)) + y0) & 0xFFFF
            if yy >> 8 > 1 or (yy >> 8 == 1 and yy & 0xFF >= 0x30):
                continue
            if facing:
                flags ^= 0x08
                dx = (self.byte(MIRROR_WIDTH + wide) - dx) & 0xFF
            xx = ((dx | (0xFF00 if dx & 0x80 else 0)) + x0) & 0xFFFF
            if xx >> 8 > 1 or (xx >> 8 == 1 and xx & 0xFF >= 0x20) or (xx >> 8 == 0 and xx < self.byte(X_MIN + wide)):
                continue
            if attr & 0x80:
                low = (pattr & 0x80) | pal
            elif attr & 0x40:
                low = (pattr + pal) & 0x8F
            else:
                low = pattr & 0x8F
            low ^= flip & 0x80
            out.append((yy, xx, pattern | ((pattr & 0x70) >> 4) << 8, low | flags << 8))
            if len(out) == room:
                break
        return out

    def table(self, ram, raster_stage, frame_tick):
        """The 64-entry sprite table WriteObjectSprites leaves, from the objects in base RAM.
        The last entry is None when the routine leaves it as it was (63 sprites written)."""
        def field(name, slot):
            return ram[OBJ[name] - 0x2000 + slot]
        out = []
        lst = self.word(LIST_TABLE + 2 * raster_stage)
        for i in range(SLOTS):
            slot = self.byte(lst + i)
            if field("frame", slot) == 0:
                continue
            attr = field("attr", slot)
            if attr & 0x10 and not (slot ^ frame_tick) & 1:
                continue
            got = self.emit(self.parts(field("set", slot), field("frame", slot)),
                            field("x_hi", slot) << 8 | field("x_lo", slot), field("y_hi", slot) << 8 | field("y_lo", slot),
                            field("facing", slot), attr, field("flip", slot), 64 - len(out))
            out += got
            if len(out) == 64:
                return out
        if len(out) == 63:
            return out + [None]
        return out + [(0, 0, 0, 0)] * (64 - len(out))


def check(base, stage, character):
    m = disc.Memory()
    m.start()
    m.stage(stage, character)
    dump = open(base + ".ram", "rb").read()
    video = open(base + ".video", "rb").read()
    ram = dump[32 * 8192:33 * 8192]
    want = Frames(m).table(ram, ram[0x9E], ram[0x32])
    got = [tuple(video[2 * (0x1000 + 4 * i + k)] | video[2 * (0x1000 + 4 * i + k) + 1] << 8 for k in range(4)) for i in range(64)]
    drawn = sum(1 for w in want if w and w != (0, 0, 0, 0))
    bad = [i for i in range(64) if want[i] is not None and want[i] != got[i]]
    print(f"{os.path.basename(base)}: {drawn} sprites; " + ("the table is the original's, word for word" if not bad else
          f"{len(bad)} entries differ, the first at {bad[0]}: made {want[bad[0]]}, the original has {got[bad[0]]}"))
    return not bad


def size(flags):
    """A part's width and height from its flags (the attribute word's high byte)."""
    return (32 if flags & 0x01 else 16), (16, 32, 64, 64)[(flags >> 4) & 3]


def survey():
    """Every stage's sprite sets: how many frames, the most parts in one, and the most OBJ one
    needs on the SNES with its 16 x 16 and 32 x 32 sizes, before any blank part is dropped."""
    seen = {}
    stages = [s for s in range(0x11) if disc.Memory().kernel(0x74B1 + s, 1)[0] or s == 0]
    for stage in stages:
        for character in (0, 1):
            m = disc.Memory()
            m.start()
            m.stage(stage, character)
            try:
                sets = Frames(m).sets()
            except ValueError as e:
                print(f"stage {stage:02X} character {character}: {e}")
                continue
            for k, frames in sets.items():
                key = (k, tuple(tuple(f) for f in frames))
                seen.setdefault(key, []).append((stage, character))
    print("set  frames  most parts  most OBJ  sizes used                      in (stage, character)")
    sizes_all = set()
    for (k, frames), where in sorted(seen.items(), key=lambda kv: (kv[0][0], kv[1])):
        most = objs = 0
        sizes = set()
        for f in frames:
            n = 0
            for part in f:
                w, h = size(part[0])
                sizes.add((w, h))
                n += (h // 32) if w == 32 and h >= 32 else (w // 16) * (h // 16)
            most, objs = max(most, len(f)), max(objs, n)
        sizes_all |= sizes
        places = ", ".join(f"{s:02X}/{c}" for s, c in where[:6]) + (" ..." if len(where) > 6 else "")
        print(f"{k:3}  {len(frames) - 1:6}  {most:10}  {objs:8}  {' '.join(f'{w}x{h}' for w, h in sorted(sizes)):30}  {places}")
    print("sizes used anywhere: " + " ".join(f"{w}x{h}" for w, h in sorted(sizes_all)))


def main():
    if len(sys.argv) >= 2 and sys.argv[1] == "survey":
        survey()
        return 0
    if len(sys.argv) < 4 or sys.argv[1] != "check":
        sys.exit(__doc__)
    return 0 if check(sys.argv[2], int(sys.argv[3], 16), int(sys.argv[4]) if len(sys.argv) > 4 else 0) else 1


if __name__ == "__main__":
    sys.exit(main())
