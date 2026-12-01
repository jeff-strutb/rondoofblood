#!/usr/bin/env python3
"""disc.py -- the game's memory as its own load tables fill it, worked out from the disc alone.

The game has no ROM: the boot and each scene read sectors of track 02 into the 256 KB of
banked RAM (banks $68-$87), and the asset build must know what is where to find the tables
it converts. This module replays the loads:

  boot              the boot program's list at $3134 (sector 2 runs at $3000)
  scene(n)          SceneRecords[n] ($74D1): the scene's disc address and its list of ops
  stage(s, c)       what the game loads to play stage s as character c: scene 5 (the mode's
                    own, game_mode.s), then StageLoad's: the character's scene (0 or 1),
                    StageScenes[s] + c and StageScenes[s] + 2

An op list (LoadSceneScript, disc_load.s) is: 0 b4 b5 b6 maps banks base+b4.. at $8000,
$A000 and $C000; 1-$7F off count reads `count` sectors from the scene's address + off to
SceneReadDestinations[op] ($8000, $9000, $9400 for ops 1 to 3), through that mapping;
$C0 lo hi goes on at another list; $81 copies $1400 bytes from $C000 to $A000 of bank
base+4; $80, $82 and $83 run the scene's overlay, which draws (video.py replays that
through `on_call`); anything else ends the list.

    python3 tools/snes/assets/disc.py DUMP STAGE [CHARACTER]

compares the replay with a RAM dump of tools/snes/measure (`dump`), bank by bank.
"""
import os
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
SECTOR = 2048
TRACK = 3890                    # track 02's first user sector, counted from the disc's start
BASE = 0x68                     # the Super System Card's first RAM bank
KERNEL = 0x43 * SECTOR - 0x4000
READ_TO = {1: 0x8000, 2: 0x9000, 3: 0x9400}


class Memory:
    def __init__(self, path=None):
        self.disc = open(path or os.path.join(TOP, "build", "rondo", "disc", "track02.bin"), "rb").read()
        self.bank = {b: bytearray(8192) for b in range(0x68, 0x88)}
        self.origin = {b: [None] * 8192 for b in range(0x68, 0x88)}     # the disc offset each byte came from
        self.mpr = [None, None, None]                                    # banks at $8000, $A000, $C000
        self.on_call = None             # called with (op, scene) when a list runs the scene's overlay
        self.scene_now = None
        self.run(2 * SECTOR + 0x134, 0x43, boot=True)

    def kernel(self, addr, n):
        return self.disc[KERNEL + addr:KERNEL + addr + n]

    def put(self, logical, data, origin):
        for i, v in enumerate(data):
            a = logical + i
            b = self.mpr[(a >> 13) - 4]
            self.bank[b][a & 0x1FFF] = v
            self.origin[b][a & 0x1FFF] = origin + i

    def run(self, at, base, boot=False):
        """Run the op list at file offset `at`; `base` is the scene's first sector."""
        seen = set()
        while at not in seen:
            seen.add(at)
            op = self.disc[at:at + 4]
            if op[0] == 0:
                self.mpr = [BASE + op[1], BASE + op[2], BASE + op[3]]
                at += 4
            elif op[0] < 0x80:
                if op[0] not in READ_TO:
                    raise ValueError(f"read op {op[0]:02X} has no known destination")
                first = base + op[1]
                self.put(READ_TO[op[0]], self.disc[first * SECTOR:(first + op[2]) * SECTOR], first * SECTOR)
                at += 3
            elif op[0] == 0xC0 and not boot:
                at = KERNEL + (op[1] | op[2] << 8)
            elif op[0] == 0x81 and not boot:
                src = self.bank[self.mpr[2]][:0x1400]
                org = self.origin[self.mpr[2]][:0x1400]
                self.bank[BASE + 4][:0x1400] = src
                self.origin[BASE + 4][:0x1400] = org
                at += 1
            elif op[0] in (0x80, 0x82, 0x83) and not boot:
                if self.on_call:
                    self.on_call(op[0], self.scene_now)
                at += 1
            else:
                return

    def scene(self, n):
        rec = self.kernel(0x74D1 + 5 * n, 5)
        base = (rec[0] | rec[1] << 8 | rec[2] << 16) - TRACK
        self.scene_now = n
        self.run(KERNEL + (rec[3] | rec[4] << 8), base)

    def start(self):
        """What the kernel loads as it starts (interrupt.s): scenes 4 and 6."""
        self.scene(4)
        self.scene(6)

    def stage(self, stage, character=0, secret=False):
        table = 0x74C2 if secret else 0x74B1
        first = self.kernel(table + stage, 1)[0]
        self.scene(5)                   # ModeStageLoad and ModeStageLoadContinue, before StageLoad
        self.scene(character)
        self.scene(first + character)
        self.scene(first + 2)


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    dump = open(sys.argv[1], "rb").read()
    m = Memory()
    m.start()
    m.stage(int(sys.argv[2], 16), int(sys.argv[3]) if len(sys.argv) > 3 else 0)
    total = 0
    for i, b in enumerate(range(0x68, 0x88)):
        got = dump[i * 8192:(i + 1) * 8192]
        diff = [k for k in range(8192) if got[k] != m.bank[b][k]]
        loaded = sum(o is not None for o in m.origin[b])
        total += len(diff)
        where = f"{diff[0]:04X}-{diff[-1]:04X}" if diff else ""
        if diff:
            print(f"bank {b:02X}: {loaded:5} bytes from the disc, {len(diff):5} differ from the dump {where}")
    print(f"{total} bytes of 262,144 differ from the dump")


if __name__ == "__main__":
    main()
