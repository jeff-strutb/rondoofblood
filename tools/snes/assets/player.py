#!/usr/bin/env python3
"""player.py -- the player's graphics: which VRAM list draws the player's cells for each frame.

The player is object slot 0. Each character's program starts the list for his current frame
on list channel 7 (RichterAnimationSound, richter_state.s; MariaAnimationSound, maria_frame.s):

    ldy OBJ_FRAME / lda TABLE,y / ldx #$07 / jmp ...        AC 68 2A B9 lo hi A2 07 4C

TABLE is a byte a frame: the number of a VRAM list below $80, through the shared table that
video.run_numbered uses. The routine and its table are found in the loaded program (bank $6D
at $A000 and bank $6E at $C000, which the character's scene loads), by the routine's bytes and
its own operand. The lists it names write only the player's cells, VRAM words $6080-$61FF.

A list started on a channel runs at the start of the next frame. Base RAM $3C80 + channel is
the channel's kind (0 idle, 2 when one list is waiting) and $3C88 + channel its list number.
So in a dump, if $3C87 is 0 the player's cells in VRAM are his current frame's list; if not,
the list named at $3C8F is still waiting and VRAM holds an earlier frame's list.

    python3 tools/snes/assets/player.py check DUMPBASE

says which of those two the dump is and whether it holds (the stage is $2081, bit 7 the second
route, and the character $209F, from DUMPBASE.ram): "the frame's list is in VRAM", or "the
frame's list is waiting on channel 7 and VRAM holds player list(s) NN" (the lists of the shared
table that write only inside $6080-$61FF whose words are all the dump's), or "neither".
Exit 0 for the first two, 1 for neither.

    python3 tools/snes/assets/player.py survey

for each stage of kinds.STAGES and each character: how many frames of the table name a list
that writes only inside $6080-$61FF, and how many such lists there are.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disc  # noqa: E402
import kinds  # noqa: E402
import video  # noqa: E402

ROUTINE = re.compile(rb"\xac\x68\x2a\xb9(..)\xa2\x07\x4c", re.S)
BANKS = {5: 0x6D, 6: 0x6E}      # the program's mapping: $A000 and $C000
CELLS = range(0x6080, 0x6200)
CHANNEL_KIND = 0x3C87 - 0x2000  # in base RAM
CHANNEL_LIST = 0x3C8F - 0x2000
OBJ_FRAME = 0x2A68 - 0x2000     # slot 0


class Player:
    def __init__(self, memory):
        self.m = memory
        found = {m.group(1)[0] | m.group(1)[1] << 8 for b in BANKS.values() for m in ROUTINE.finditer(bytes(memory.bank[b]))}
        if len(found) != 1:
            raise ValueError("the character's program has no frame-list routine" if not found else
                             "the frame-list routine is there more than once, with tables at "
                             + " ".join(f"${a:04X}" for a in sorted(found)))
        self.table = found.pop()
        if self.table >> 13 not in BANKS:
            raise ValueError(f"the frame-list table at ${self.table:04X} is outside the program's banks")

    def list_for(self, frame):
        """The number of the VRAM list that draws the player's cells for that frame."""
        a = self.table + frame
        bank = BANKS.get(a >> 13)
        if bank is None:
            raise ValueError(f"frame {frame} is past the program's banks")
        return self.m.bank[bank][a & 0x1FFF]


def player_lists(memory, idle_flag):
    """The lists of the shared table that write only inside $6080-$61FF: {number: {address: word}}.
    The table is walked as video.tables walks it (until a pointer outside $4000-$9FFF or a list
    that does not read as one), but alone: the overlay's own table is not needed here, and on the
    second route one of its lists names a bank the replay does not hold."""
    out = {}
    table = memory.bank[0x6C][0x1802] | memory.bank[0x6C][0x1803] << 8
    for n in range(0x80):
        v = video.Video(memory, idle_flag)
        memory.on_call = None
        try:
            lst = v.byte(table + 2 * n) | v.byte(table + 2 * n + 1) << 8
            if not 0x4000 <= lst < 0xA000:
                break
            v.run_list(lst)
        except ValueError:
            break
        wrote = {a for _, _, addrs in v.entries for a in addrs}
        if wrote and all(a in CELLS for a in wrote):
            out[n] = {a: v.vram[a] for a in wrote}
    return out


def loaded(ram):
    """The memory of the stage a dump is in, from its stage, route and character."""
    m = disc.Memory()
    m.start()
    m.stage(ram[0x81] & 0x7F, ram[0x9F], secret=bool(ram[0x81] & 0x80))
    m.on_call = None
    return m


def check(base):
    ram = open(base + ".ram", "rb").read()[32 * 8192:33 * 8192]
    d = open(base + ".video", "rb").read()
    got = [d[2 * i] | d[2 * i + 1] << 8 for i in range(0x8000)]
    m = loaded(ram)
    frame = ram[OBJ_FRAME]
    number = Player(m).list_for(frame)
    lists = player_lists(m, ram[0x2F])
    held = sorted(n for n, words in lists.items() if all(got[a] == w for a, w in words.items()))
    name = os.path.relpath(base, os.getcwd())
    if number not in lists:
        print(f"{name}: frame {frame:02X} names list {number:02X}, which is not a player list: neither")
        return False
    if ram[CHANNEL_KIND] == 0 and number in held:
        print(f"{name}: frame {frame:02X}, list {number:02X}: the frame's list is in VRAM")
        return True
    if ram[CHANNEL_KIND] != 0 and ram[CHANNEL_LIST] == number and held:
        print(f"{name}: frame {frame:02X}, list {number:02X}: the frame's list is waiting on channel 7 and VRAM "
              f"holds player list(s) {' '.join(f'{n:02X}' for n in held)}")
        return True
    print(f"{name}: frame {frame:02X}, list {number:02X}; channel 7 kind {ram[CHANNEL_KIND]}, list "
          f"{ram[CHANNEL_LIST]:02X}; VRAM holds player list(s) {' '.join(f'{n:02X}' for n in held) or 'none'}: neither")
    return False


def survey():
    for stage in kinds.STAGES:
        for character in (0, 1):
            m = disc.Memory()
            m.start()
            m.stage(stage, character)
            m.on_call = None
            try:
                p = Player(m)
            except ValueError as e:
                print(f"stage {stage:02X} character {character}: {e}")
                continue
            lists = player_lists(m, 0)
            named = [p.list_for(f) for f in range(256) if (p.table + f) >> 13 in BANKS]
            frames = [n for n in named if n in lists]
            print(f"stage {stage:02X} character {character}: table ${p.table:04X}; {len(frames)} frames name a player list, "
                  f"{len(set(frames))} distinct; {len(lists)} player lists in the shared table")


def main():
    if len(sys.argv) == 2 and sys.argv[1] == "survey":
        survey()
        return 0
    if len(sys.argv) == 3 and sys.argv[1] == "check":
        return 0 if check(sys.argv[2]) else 1
    sys.exit(__doc__)


if __name__ == "__main__":
    sys.exit(main())
