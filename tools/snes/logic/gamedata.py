#!/usr/bin/env python3
"""gamedata.py -- the constant tables the converted routines read, taken from the user's disc at build time.

    python3 tools/snes/logic/gamedata.py

The tables are read from the memory Stage 0 runs with as Richter (tools/snes/assets/disc.py: the kernel's
start, then stage 0's scenes), at the original's addresses under the bank the routines run with ($6D at
$A000-$BFFF for his player program). Written to build/snes/logic/gen/:

  richter_data.inc   for the assembler: each byte table as `.byte`, under the original's name; the animation
                     lists as one block (RichterAnimationData, the bytes $BC81-$BE8D, the whole run of lists
                     the table points into, copied as they are: a list is pairs of time and frame, ending in
                     $FF or starting over at $FE) and RichterAnimationLists, its 51 pointers turned into
                     the block's own addresses on the SNES
  pointers.json      the translation the proofs compare pointers through: an original address in
                     [orig_lo, orig_hi) is the native label's address + (address - orig_lo); "values" the
                     addresses the tables hold (the only ones a pointer word is ever given)

What is checked here: each pointer of the animation table falls inside the copied block, and the item use
handler table at $B949 holds the addresses snes/game/player_input.s's RichterItemUseHandlers is written for
(items 0 and 1 RichterUseItemPaid_at0, $B93D; 2-5 RichterUseThrownItem, $B95B; 6, 7, 8 $B9B1, $B9CD,
$B9EC). Exit 1 if either fails.
"""
import json
import os
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
import disc  # noqa: E402

GEN = os.path.join(TOP, "build", "snes", "logic", "gen")
BYTES = [                       # name, address, count, what it is
    ("RichterTurnStates", 0xB72D, 16, "whether each state lets him turn at the screen's middle"),
    ("RichterItemCosts", 0xB84D, 9, "hearts each item's crash costs, BCD"),
    ("RichterItemCrashLists", 0xB856, 9, "the sound list each item's crash starts; 0 none"),
    ("RichterItemCrashScripts", 0xB85F, 9, "the script each item's crash starts; 0 none"),
    ("RichterItemUseCosts", 0xBA1D, 9, "hearts each item's use costs, BCD"),
    ("RichterColumnOffsets", 0xBB4D, 10, "how far across each of the five probe columns lies, by column and facing"),
    ("RichterWallReach", 0xBB57, 2, "how far to the side a wall probe reads, by side"),
    ("RichterWallLift", 0xBB59, 6, "each wall probe's height, low byte"),
    ("RichterWallLiftHigh", 0xBB5F, 6, "each wall probe's height, high byte"),
    ("RichterWallPushBits", 0xBB65, 2, "the zPlayerPush bit that counts as a wall, by side"),
    ("HitInvulnerableFrames", 0xA2DC, 8, "frames he is not hit-tested after a hit, by the hit's low bits"),
    ("WalkSpeeds", 0xA490, 4, "his walking X speed by facing, words"),
    ("BackstepSpeeds", 0xA4A6, 4, "his backstep X speed by facing, words"),
    ("JumpSpeeds", 0xA4AA, 4, "his jump's X speed by facing, words"),
    ("RichterAttackAnimations", 0xA51D, 4, "the attack's animation by PlayerAttackKind"),
    ("RichterInvincibleScripts", 0xB792, 6, "the script each mark of the invincibility's countdown starts"),
    ("RichterInvincibleMarks", 0xB798, 6, "the invincibility countdown's marks"),
    ("AnimationSounds", 0xBE8E, 122, "the sound list each frame starts (0 none); the next two tables follow it on the disc"),
    ("AnimationHitboxIndex", 0xBF08, 124, "each frame's hitbox, by frame"),
    ("AnimationHitbox", 0xBF84, 124, "the hitboxes: X offset, Y offset, half width, half height"),
    ("RichterAirTurnSpeeds", 0xAB85, 4, "his X speed on turning in the air, by facing, words"),
    ("RichterAirAttackAnimations", 0xAC81, 2, "the air attack's animation by PlayerAttackKind"),
    ("RichterLandAttackAnimations", 0xAD08, 4, "the landing attack's animation by PlayerAttackKind"),
    ("RichterKnockSpeedsX", 0xB5AA, 4, "the knock-back X speed by side, words"),
    ("RichterCompanionPlaces", 0xC386, 16, "where the whip's two pieces sit by him, X and Y, by piece and his state"),
    ("RichterCompanionPlaceByState", 0xC396, 17, "the offset into RichterCompanionPlaces by his state"),
    ("RichterChargePads", 0xC4EB, 14, "the pad bit that charges the whip by facing; then the charge's colours"),
    ("RichterFlashFlags", 0xC4F9, 12, "the whip's flash colours by charge (the bytes after RichterChargePads)"),
    ("RichterWhipAnimations", 0xC505, 13, "the whip's animation by his state; $FF none"),
    ("RichterFrameHitboxes", 0xDD56, 146, "the hitbox of each frame of his objects; 0 none"),
    ("WallLeftPush", 0x693E, 8, "how far a wall to the left pushes him, by depth (bank $6A)"),
    ("RichterObjectHitboxes", 0xDDE8, 536, "his objects' hitboxes: X offset, Y offset, half width, half height"),
]
ANIM_TABLE, ANIM_COUNT, ANIM_LO, ANIM_HI = 0xBC1B, 51, 0xBC81, 0xBE8E
OBJ_ANIM_TABLE, OBJ_ANIM_COUNT, OBJ_ANIM_LO, OBJ_ANIM_HI = 0xDA99, 29, 0xDAD3, 0xDD1B
HANDLERS = (0xB949, [0xB93D, 0xB93D, 0xB95B, 0xB95B, 0xB95B, 0xB95B, 0xB9B1, 0xB9CD, 0xB9EC])
JUMP_TABLES = [                 # the jump tables the port writes out by name: the disc's words must be these
    ("PlayerStateHandlers", 0xA27E, [0xA3D6, 0xA739, 0xA85E, 0xABBD, 0xA963, 0xAF54, 0xAF54, 0xB1B6, 0xB1B6,
                                     0xB227, 0xAE5E, 0xABBD, 0xABBD]),
    ("PlayerStandHandlers", 0xA3DB, [0xA3E1, 0xA2FD, 0xA358]),
    ("RichterCrouchHandlers", 0xA864, [0xA86E, 0xA8C7, 0xA8AA, 0xA907, 0xA937]),
    ("RichterAirSteps", 0xABC3, [0xABE6, 0xAA56, 0xAA9E, 0xAAB5]),
    ("RichterHurtSteps", 0xB22D, [0xB245, 0xB574, 0xB4ED]),
    ("RichterCompanionKinds", 0xC340, [0xC409, 0xC241, 0xC241, 0xC2F7, 0xC34A]),
    ("RichterObjectKinds", 0xC3BE, [0xC409, 0xC40C, 0xC57C, 0xC64D, 0xCB6C, 0xC858, 0xC991, 0xCB01, 0xD0BA,
                                    0xC83B, 0xCE13, 0xCF0C, 0xD05F, 0xD2DE, 0xD41A, 0xD4DA, 0xD5AD, 0xD6A5,
                                    0xD6EC, 0xD86F, 0xD945, 0xDA3D, 0xC56E]),
    ("CameraModeHandlers", 0x6689, [0x678E, 0x6A0F, 0x678E, 0x678E, 0x6722] + [0x678E] * 18 + [0x66C5, 0x6A0F]
                                   + [0x678E] * 5),
    ("RichterHurtByState", 0xB2C1, [0xB2DB, 0xB2DB, 0xB30F, 0xB333, 0xB333, 0xB35D, 0xB35D, 0xB35D, 0xB35D,
                                    0xB333, 0xB30F, 0xB333, 0xB333]),
]


def main():
    m = disc.Memory()
    m.start()
    m.stage(0, 0)
    def rd(a):
        if 0x6000 <= a < 0x8000:                # the kernel's bank $6A (object/camera.s and its tables)
            return m.bank[0x6A][a & 0x1FFF]
        assert 0xA000 <= a < 0xE000
        return m.bank[0x6D if a < 0xC000 else 0x6E][a & 0x1FFF]

    def word(a):
        return rd(a) | rd(a + 1) << 8

    bad = 0
    for name, at, want in JUMP_TABLES:
        got = [word(at + 2 * i) for i in range(len(want))]
        if got != want:
            print(f"gamedata: {name} at ${at:04X} is {[hex(x) for x in got]}, not the targets the port is written for")
            bad = 1
    got = [word(HANDLERS[0] + 2 * i) for i in range(9)]
    if got != HANDLERS[1]:
        print(f"gamedata: the item use handlers at $B949 are {[hex(x) for x in got]}, not the ones the port is written for")
        bad = 1
    out = ["; Made by tools/snes/logic/gamedata.py from the disc (Stage 0 as Richter, banks $6A, $6D and $6E). Do not edit.\n"]
    for name, at, n, what in BYTES:
        out.append(f".export {name}\n{name}:                    ; ${at:04X}, {n} bytes: {what}\n"
                   f"    .byte {', '.join(f'${rd(at + i):02X}' for i in range(n))}\n")
    ptrs = [word(ANIM_TABLE + 2 * i) for i in range(ANIM_COUNT)]
    for i, p in enumerate(ptrs):
        if not ANIM_LO <= p < ANIM_HI:
            print(f"gamedata: animation {i} points at ${p:04X}, outside the copied block")
            bad = 1
    out.append(f".export RichterAnimationLists, RichterAnimationData\nRichterAnimationLists:                ; ${ANIM_TABLE:04X}: {ANIM_COUNT} pointers into the block below\n")
    for i in range(0, ANIM_COUNT, 8):
        out.append("    .addr " + ", ".join(f"RichterAnimationData + ${p - ANIM_LO:03X}" for p in ptrs[i:i + 8]) + "\n")
    data = [rd(a) for a in range(ANIM_LO, ANIM_HI)]
    out.append(f"RichterAnimationData:                 ; ${ANIM_LO:04X}-${ANIM_HI - 1:04X}: the animation lists, as the disc has them\n")
    for i in range(0, len(data), 16):
        out.append("    .byte " + ", ".join(f"${v:02X}" for v in data[i:i + 16]) + "\n")
    optrs = [word(OBJ_ANIM_TABLE + 2 * i) for i in range(OBJ_ANIM_COUNT)]
    for i, p in enumerate(optrs):
        if not OBJ_ANIM_LO <= p < OBJ_ANIM_HI:
            print(f"gamedata: object animation {i} points at ${p:04X}, outside the copied block")
            bad = 1
    out.append(f".export RichterObjectAnimations, RichterObjectAnimationData\nRichterObjectAnimations:              ; ${OBJ_ANIM_TABLE:04X}: {OBJ_ANIM_COUNT} pointers into the block below\n")
    for i in range(0, OBJ_ANIM_COUNT, 8):
        out.append("    .addr " + ", ".join(f"RichterObjectAnimationData + ${p - OBJ_ANIM_LO:03X}" for p in optrs[i:i + 8]) + "\n")
    odata = [rd(a) for a in range(OBJ_ANIM_LO, OBJ_ANIM_HI)]
    out.append(f"RichterObjectAnimationData:           ; ${OBJ_ANIM_LO:04X}-${OBJ_ANIM_HI - 1:04X}: his objects' animation lists, as the disc has them\n")
    for i in range(0, len(odata), 16):
        out.append("    .byte " + ", ".join(f"${v:02X}" for v in odata[i:i + 16]) + "\n")
    os.makedirs(GEN, exist_ok=True)
    with open(os.path.join(GEN, "richter_data.inc"), "w") as f:
        f.write("".join(out))
    with open(os.path.join(GEN, "pointers.json"), "w") as f:
        json.dump([{"label": "RichterAnimationData", "orig_lo": ANIM_LO, "orig_hi": ANIM_HI, "values": sorted(set(ptrs))},
                   {"label": "RichterObjectAnimationData", "orig_lo": OBJ_ANIM_LO, "orig_hi": OBJ_ANIM_HI,
                    "values": sorted(set(optrs))}], f, indent=1)
    print(f"gamedata: {len(BYTES)} byte tables, {ANIM_COUNT} animation pointers, {len(data)} bytes of lists"
          + ("; FAILED" if bad else ""))
    return bad


if __name__ == "__main__":
    sys.exit(main())
