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
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disc  # noqa: E402
import gamedata_b2  # noqa: E402
import colourconv  # noqa: E402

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
    # the stage overlay's and the camera program's tables (a fifth field: the bank they are read from)
    ("StageMaskOffsets", 0x9149, 8, "the mask buffer's cells one masking step touches", 0x6B),
    ("StepStageFrameTables", 0x8C19, 9, "the frame the stage object shows, by zField93", 0x6B),
    ("StageScriptByWaveScripts", 0x8C3B, 8, "the script the wave counter's low bits name", 0x6B),
    ("StepStageSequenceValues", 0x8F64, 13, "the opening sequence's first script, by half the count", 0x6B),
    ("StepStageSequenceTables", 0x8F71, 13, "the opening sequence's second script, by half the count", 0x6B),
    ("StepStageSequenceTables2", 0x8F7E, 13, "the opening sequence's sprite frame, by half the count", 0x6B),
    ("StepStageSequenceValues2", 0x8F8B, 13, "the opening sequence's list, by half the count", 0x6B),
    ("StageSpawnSlot", 0x93D0, 8, "the spawn rows' object slots", 0x6B),
    ("StageSpawnFrame", 0x93D8, 8, "the spawn rows' frames", 0x6B),
    ("StageSpawnKind", 0x93E0, 8, "the spawn rows' sprite sets", 0x6B),
    ("StageSpawnXLo", 0x93E8, 8, "the spawn rows' X low bytes", 0x6B),
    ("StageSpawnYLo", 0x93F0, 8, "the spawn rows' Y low bytes", 0x6B),
    # a fifth field is the bank the table is in (otherwise by the address: bank $6A, $6D or $6E)
    ("SaveSlotOffsets", 0x53D4, 3, "where each save slot lies in the backup file (the kernel, bank $69)", 0x69),
    ("AdvanceScrollXScrollXHiAdds", 0xA727, 2, "AdvanceScrollX: the screen high byte's sign extension, by the step's sign (bank $6F)", 0x6F),
    ("StageTileVramAddress", 0x8E96, 16, "the stage overlay's 8 VRAM addresses, a word each (bank $6B)", 0x6B),
]
BANK_BYTES = [                  # name, bank, address, count, what it is: tables of other banks than rd()'s (the object code's $70, the stage's $6B, the kernel's $69)
    ("SineTable", 0x69, 0x56CF, 256, "the sine as 8.8 words by the angle's low seven bits doubled"),
    ("AtanTable", 0x69, 0x58E7, 256, "the angle of a vector by its two axes' high nibbles"),
    ("HitSoundByStrength", 0x70, 0xA269, 4, "the sound of a hit by the object's hit strength"),
    ("InvulnTimeByHit", 0x70, 0xA26D, 256, "frames an object is not hit-tested after a hit, by the hit taken (a byte index: the window)"),
    ("HurtTimeByHit", 0x70, 0xA27D, 256, "frames an object stays hurt after a hit, by the hit taken (a byte index: the window)"),
    ("HitDamageByAttack", 0x70, 0xABA6, 256, "the damage by OBJ_WORK_A times sixteen plus the hit taken (a byte index: the window)"),
    ("ScoreByKind", 0x70, 0xABF5, 257, "the BCD score by kind less $20, two bytes each (a byte index and its next: the window)"),
    ("ObjectCueScripts", 0x70, 0xA13C, 10, "the script the object cue starts, by ObjectCueIndex"),
    ("SlowModeSteps1", 0x70, 0xA146, 32, "time-slow mode 1: whether an object steps, by its pace bits 3-4 and the frame"),
    ("SlowModeSteps2", 0x70, 0xA166, 32, "time-slow mode 2: whether an object steps, by its pace bits 5-6 and the frame"),
]
BANK_WORDS = [                  # name, bank, address, count, what it is: tables of the original's code addresses, kept as words because the
                                # port's routines leave the original's address in zTemp00-01 as the original does (the proof compares those two bytes,
                                # and translates a word that is an address of the animation table into its native address, so such a word is written so)
    ("KindHandlers0259", 0x70, 0xAB3A, 128, "the original's handler address by the object's kind less 1 (the window of 128 kinds)"),
    ("HitTestObjectHandlers", 0x6B, 0x9525, 15, "the original's handler address by the hit slot's value less 1"),
]
BANK_JUMP_TABLES = [            # name, bank, address, the original addresses the port's table of that name is written for
    ("KindHandlers0259", 0x70, 0xAB3A, [0xA329, 0xA36A, 0xA449, 0xA703, 0xA703, 0xA703, 0xA703, 0xA703, 0xA703, 0xA703, 0xA703, 0xA703,
        0xA703, 0xA703, 0xA703, 0xA703, 0xA703, 0xA703, 0xA703, 0xABA5, 0xABA5, 0xABA5, 0xA81D, 0xABA5,
        0x99BB, 0xA92E, 0xA36D, 0xA36D, 0xA36D, 0xA36D, 0xA990, 0xAEFC, 0xB148, 0xB1BC, 0xB229, 0xB1A1,
        0xB266, 0xB308, 0xB471, 0xBDF8, 0xBAC9, 0xBD1C, 0xB36F, 0xAEBA, 0xBEB9, 0xAECF, 0xC040, 0xC0C0,
        0xB182]),
    ("HitTestObjectHandlers", 0x6B, 0x9525, [0x9543] * 4 + [0x9568, 0x955B, 0x9580, 0x9593, 0x9587, 0x9568, 0x9568,
                                                             0x9580, 0x9568, 0x9568, 0x9568]),
]
BANK_CODE = [                   # bank, address, the bytes the port is written for (an RTS the object kind table points at)
    (0x70, 0xABA5, [0x60]),
]
ANIM_TABLE, ANIM_COUNT, ANIM_LO, ANIM_HI = 0xBC1B, 51, 0xBC81, 0xBE8E
OBJ_ANIM_TABLE, OBJ_ANIM_COUNT, OBJ_ANIM_LO, OBJ_ANIM_HI = 0xDA99, 29, 0xDAD3, 0xDD1B
# The scene overlay's palette effect lists of EndingEffectList (bank $6C, the overlay of sector $0251 as Stage 0 runs
# it): two tables of pointers to lists (the negative list numbers' 21 at $89C3, the positive numbers' 24 at $9408,
# which the word at $9400 points to) and the lists they point to, in two blocks. A list is a timer byte, a rounds
# byte, then 4-byte entries up to one that starts with $FF.
ENDING = {"bank": 0x6C, "neg": (0x89C3, 21), "cell": 0x9400, "pos": (0x9408, 24),
          "blocks": [("EndingEffectListData", 0x89ED, 0x8B24), ("EndingEffectPosData", 0x9498, 0x956E)]}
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
    ("CameraModes", 0xA0E6, [0xA6A4, 0xA6AF, 0xA6BA, 0xA3F6, 0xA467, 0xA467, 0xA477, 0xA492, 0xA566, 0xA5F0, 0xA62F, 0xA62B,
                             0xA623, 0xA3EB, 0xA5C9, 0xA3C5, 0xA394, 0xA38D, 0xA2F5, 0xA285, 0xA26F, 0xA224, 0xA210,
                             0xA1FB, 0xA6AF, 0xA167, 0xA529, 0xA145, 0xA44B, 0xA5A4], 0x6F),
    ("RasterStartEntries", 0x4404, [0x44E0, 0x44C8, 0x44C8, 0x449E, 0x44C8, 0x4492, 0x444A, 0x444A, 0x444A, 0x44C8, 0x44C8,
                                    0x44E0, 0x444A, 0x4444, 0x447A, 0x44AA, 0x444A, 0x444A, 0x44AA, 0x444A, 0x444A, 0x447A,
                                    0x44AA, 0x44E0, 0x44AA, 0x44E0, 0x44E0, 0x44E0, 0x4492, 0x44E0, 0x447A, 0x44AA], 0x69),
    ("StagePlayHandlers", 0x822D, [0x823B, 0x823C, 0x823D, 0x8260, 0x82A2, 0x82AD, 0x82BA], 0x6B),
    ("StageModeSteps026D", 0x801F, [0x802D, 0x81BA, 0x82E5, 0x8400, 0x87A1, 0x8851, 0x933F], 0x6B),
    ("StageClearedKinds", 0x8409, [0x8413, 0x8458, 0x85DB, 0x8675, 0x870A], 0x6B),
    ("CameraModeHandlers", 0x6689, [0x678E, 0x6A0F, 0x678E, 0x678E, 0x6722] + [0x678E] * 18 + [0x66C5, 0x6A0F]
                                   + [0x678E] * 5),
    ("RichterHurtByState", 0xB2C1, [0xB2DB, 0xB2DB, 0xB30F, 0xB333, 0xB333, 0xB35D, 0xB35D, 0xB35D, 0xB35D,
                                    0xB333, 0xB30F, 0xB333, 0xB333]),
    ("GameModeHandlers", 0x510E, [0x5124, 0x514F, 0x515E, 0x51B6, 0x51DD, 0x5265, 0x52FE, 0x534E, 0x5432, 0x544E,
                                  0x549A], 0x69),      # a fourth field is the bank, as for BYTES
]


def main():
    m = disc.Memory()
    m.start()
    m.stage(0, 0)
    def rd(a, bank=None):
        if bank is not None:
            return m.bank[bank][a & 0x1FFF]
        if 0x6000 <= a < 0x8000:                # the kernel's bank $6A (object/camera.s and its tables)
            return m.bank[0x6A][a & 0x1FFF]
        assert 0xA000 <= a < 0xE000
        return m.bank[0x6D if a < 0xC000 else 0x6E][a & 0x1FFF]

    def word(a, bank=None):
        return rd(a, bank) | rd(a + 1, bank) << 8

    bad = 0
    for name, at, want, *bank in JUMP_TABLES:
        got = [word(at + 2 * i, *bank) for i in range(len(want))]
        if got != want:
            print(f"gamedata: {name} at ${at:04X} is {[hex(x) for x in got]}, not the targets the port is written for")
            bad = 1
    for name, bank, at, want in BANK_JUMP_TABLES:
        got = [m.bank[bank][(at + 2 * i) & 0x1FFF] | m.bank[bank][(at + 2 * i + 1) & 0x1FFF] << 8 for i in range(len(want))]
        if got != want:
            print(f"gamedata: {name} at ${at:04X} (bank ${bank:02X}) is {[hex(x) for x in got]}, not the targets the port is written for")
            bad = 1
    for bank, at, want in BANK_CODE:
        got = [m.bank[bank][(at + i) & 0x1FFF] for i in range(len(want))]
        if got != want:
            print(f"gamedata: the bytes at ${at:04X} of bank ${bank:02X} are {[hex(x) for x in got]}, not the ones the port is written for")
            bad = 1
    got = [word(HANDLERS[0] + 2 * i) for i in range(9)]
    if got != HANDLERS[1]:
        print(f"gamedata: the item use handlers at $B949 are {[hex(x) for x in got]}, not the ones the port is written for")
        bad = 1
    out = ["; Made by tools/snes/logic/gamedata.py from the disc (Stage 0 as Richter, banks $6A, $6D and $6E). Do not edit.\n"]
    for name, at, n, what, *bank in BYTES:
        out.append(f".export {name}\n{name}:                    ; ${at:04X}, {n} bytes: {what}\n"
                   f"    .byte {', '.join(f'${rd(at + i, *bank):02X}' for i in range(n))}\n")
    for name, bank, at, n, what in BANK_BYTES:
        out.append(f".export {name}\n{name}:                    ; ${at:04X} of bank ${bank:02X}, {n} bytes: {what}\n"
                   + "".join(f"    .byte {', '.join(f'${m.bank[bank][(at + i + k) & 0x1FFF]:02X}' for k in range(min(16, n - i)))}\n"
                             for i in range(0, n, 16)))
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
    for name, bank, at, n, what in BANK_WORDS:
        ws = [m.bank[bank][(at + 2 * i) & 0x1FFF] | m.bank[bank][(at + 2 * i + 1) & 0x1FFF] << 8 for i in range(n)]
        out.append(f".export {name}\n{name}:                    ; ${at:04X} of bank ${bank:02X}, {n} words: {what}\n")
        for i in range(0, n, 8):
            out.append("    .addr " + ", ".join(
                f"RichterAnimationData + ${w - ANIM_LO:03X}" if w in ptrs else
                f"RichterObjectAnimationData + ${w - OBJ_ANIM_LO:03X}" if w in optrs else f"${w:04X}"
                for w in ws[i:i + 8]) + "\n")
    eb = ENDING["bank"]
    neg = [word(ENDING["neg"][0] + 2 * i, eb) for i in range(ENDING["neg"][1])]
    pos = [word(ENDING["pos"][0] + 2 * i, eb) for i in range(ENDING["pos"][1])]
    if word(ENDING["cell"], eb) != ENDING["pos"][0]:
        print(f"gamedata: the word at ${ENDING['cell']:04X} is not ${ENDING['pos'][0]:04X}")
        bad = 1
    block_of = {}
    for p in sorted(set(neg + pos)):
        for label, lo, hi in ENDING["blocks"]:
            if lo <= p < hi:
                y = 2
                while rd(p + y, eb) != 0xFF and p + y < hi:
                    y += 4
                if p + y >= hi:
                    print(f"gamedata: the effect list at ${p:04X} does not end inside its block")
                    bad = 1
                block_of[p] = label
        if p not in block_of:
            print(f"gamedata: the effect list at ${p:04X} is in no block")
            bad = 1
    start = {label: lo for label, lo, hi in ENDING["blocks"]}
    out.append(f".export EndingEffectNegLists, EndingEffectPosPointer, EndingEffectPosLists\n"
               f"EndingEffectNegLists:                 ; ${ENDING['neg'][0]:04X}: {len(neg)} pointers into the blocks below\n")
    for i in range(0, len(neg), 8):
        out.append("    .addr " + ", ".join(f"{block_of[p]} + ${p - start[block_of[p]]:03X}" for p in neg[i:i + 8]) + "\n")
    out.append(f"EndingEffectPosPointer:               ; ${ENDING['cell']:04X}: the word that points to the positive numbers' table\n"
               f"    .addr EndingEffectPosLists\n"
               f"EndingEffectPosLists:                 ; ${ENDING['pos'][0]:04X}: {len(pos)} pointers into the blocks below\n")
    for i in range(0, len(pos), 8):
        out.append("    .addr " + ", ".join(f"{block_of[p]} + ${p - start[block_of[p]]:03X}" for p in pos[i:i + 8]) + "\n")
    # The kind 1 lists among them (a timer, the rounds, then 4 bytes an entry: a colour address and the pointer to a packed palette, up to an entry that starts $FF;
    # the fade lists, 2 bytes an entry, are told apart by their pointer field: it is not an address of the overlay's window) get their pointers as native addresses of
    # the packed palettes, which are copied in the SNES's form (colourconv.py) after the blocks; every other byte is as the disc has it.
    pals, fields = set(), {}
    for p in sorted(set(neg + pos)):
        y, got = 2, {}
        while y < 0x200 and rd(p + y, eb) != 0xFF:
            q = word(p + y + 2, eb)
            n = 1 + 9 * (rd(q, eb) + 1) if 0x8000 <= q < 0xA000 else 0
            if q != 0 and (n == 0 or (q & 0x1FFF) + n > 0x2000):
                got = None
                break
            got[p + y + 2] = q
            y += 4
        if got:
            fields.update(got)
            pals.update(q for q in got.values() if q)
    for label, lo, hi in ENDING["blocks"]:
        out.append(f".export {label}\n{label}:                 ; ${lo:04X}-${hi - 1:04X}: effect lists, as the disc has them (the packed palette pointers native)\n")
        a = lo
        while a < hi:
            if a in fields and fields[a]:
                out.append(f"    .addr EndingPalBlk_{fields[a]:04X}\n")
                a += 2
            elif a in fields:
                out.append("    .word 0\n")
                a += 2
            else:
                run = []
                while a < hi and a not in fields and len(run) < 16:
                    run.append(rd(a, eb))
                    a += 1
                out.append("    .byte " + ", ".join(f"${v:02X}" for v in run) + "\n")
    for q in sorted(pals):
        bs = colourconv.packed_block(lambda x: rd(x, eb), q)
        out.append(f"EndingPalBlk_{q:04X}:                 ; ${q:04X}: a packed palette (the count, then rows of eight SNES colours)\n")
        for i in range(0, len(bs), 16):
            out.append("    .byte " + ", ".join(f"${v:02X}" for v in bs[i:i + 16]) + "\n")
    os.makedirs(GEN, exist_ok=True)
    with open(os.path.join(GEN, "richter_data.inc"), "w") as f:
        f.write("".join(out))
    b2_ptrs, b2_bad = gamedata_b2.build(m, GEN)      # the stage 0 overlay's tables (gamedata_b2.py)
    bad |= b2_bad
    with open(os.path.join(GEN, "pointers.json"), "w") as f:
        json.dump([{"label": "RichterAnimationData", "orig_lo": ANIM_LO, "orig_hi": ANIM_HI, "values": sorted(set(ptrs))},
                   {"label": "RichterObjectAnimationData", "orig_lo": OBJ_ANIM_LO, "orig_hi": OBJ_ANIM_HI,
                    "values": sorted(set(optrs))}]
                  + [{"label": label, "orig_lo": lo, "orig_hi": hi, "values": sorted(p for p in set(neg + pos) if lo <= p < hi)}
                     for label, lo, hi in ENDING["blocks"]] + b2_ptrs, f, indent=1)
    print(f"gamedata: {len(BYTES)} byte tables, {ANIM_COUNT} animation pointers, {len(data)} bytes of lists"
          + ("; FAILED" if bad else ""))
    return bad


if __name__ == "__main__":
    sys.exit(main())
