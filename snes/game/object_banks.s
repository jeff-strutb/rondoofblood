; Each stage's object bank: asm/rondo/object/object_loop.s (RunObjects, 70:A000), hit_handling.s (ObjectHit 70:A186, HitDamage 70:A28D,
; ScoreForKind 70:A2A3), enemies_common_temp.s (DropItemWhenHit 70:A2C5, PlayHitSound 70:A2FE) and object_dispatch.s (DispatchByKind 70:A313),
; one set for each stage's object bank. Conventions: snes/game/CONVENTIONS.md; snes/game/player_input.s's head.
;
; On the disc every stage loads its own object bank at $A000 (bank 70): the code from $A000 to $A312 is the same in all 24 (the slow-mode and
; cue tables, InvulnTimeByHit, HurtTimeByHit and HitSoundByStrength in it included), except six operands, the addresses of its own tables that
; follow its kind table: the damage by attack, the score by kind, the drop chances, the dropped items and the hit sounds. The kind table, its
; length and those tables are each bank's own. The original runs the bank the stage mapped at $A000; here RunObjectsFor runs the stage's set
; (StageSlot, stage_tables.s), and each set (OBJECT_BANK, object_bank.inc) reads its own tables. Slots 0-11 are here, 12-23 in
; object_banks_b.s (the 24 sets are more than one bank of ROM).
; The tables come from the disc (gamegen @disc): ObjWin<bank> is each bank's run of bytes from its kind table to the end of the 257-byte window
; of its score table (every index the original reads is inside it), with the five tables labelled at their offsets; ObjKindJump<bank> is the
; converted handler of each kind its kind table names (an address holding an RTS: DispatchNoHandler; an address with no converted routine yet:
; a pending name, which halts).

.p816
.include "state.inc"
.include "object_bank.inc"

.export RunObjectsFor, ObjDamage0939

.import StageSlot, SlowModeSteps1, SlowModeSteps2, ObjectCueScripts
.import InvulnTimeByHit, HurtTimeByHit, HitSoundByStrength

.segment "CODE"
.a8
.i8

; @original RunObjects 70:A000 (the bank the stage mapped there)
; WHAT IT DOES: Runs the objects through the stage's own object bank.
; HOW: StageSlot; slots 0-11 by a JSR through ObjRunBySlot, slots 12-23 by RunObjectsForB (object_banks_b.s) with X back first; X back.
; Entry: X kept. Exit: as RunObjects (A and the flags as its PLX of X left them; this PLX of the same X leaves the same N and Z; the long
; entry of RunObjectsForB keeps A and P).
RunObjectsFor:
.a8
.i8
    phx
    CALL StageSlot
    cmp #12
    bcs RunObjectsFor_b
    asl a
    tax
    jsr (ObjRunBySlot,x)
    plx
    rts
RunObjectsFor_b:
    plx
    JUMP RunObjectsForB

; Slots 0-11 (stage_tables.s's order: the programs 024D 050D 07CD 092D 0A8D 0BED 0D4D 0EAD 100D 116D 12CD 160D; the bank is the program's
; sector plus $0C).
ObjRunBySlot:
    .addr ObjRun0259, ObjRun0519, ObjRun07D9, ObjRun0939, ObjRun0A99, ObjRun0BF9, ObjRun0D59, ObjRun0EB9
    .addr ObjRun1019, ObjRun1179, ObjRun12D9, ObjRun1619

    OBJECT_BANK "0259", 49
    OBJECT_BANK "0519", 80
    OBJECT_BANK "07D9", 77
    OBJECT_BANK "0939", 73
    OBJECT_BANK "0A99", 78
    OBJECT_BANK "0BF9", 82
    OBJECT_BANK "0D59", 95
    OBJECT_BANK "0EB9", 81
    OBJECT_BANK "1019", 74
    OBJECT_BANK "1179", 64
    OBJECT_BANK "12D9", 60
    OBJECT_BANK "1619", 85

; Each bank's tables, from the disc with that stage loaded: the window from the kind table (ObjWin, the kind table's words) to its score
; table's 257th byte, the five tables labelled in it; the converted handlers of its kinds ($8000-$9FFF: the stage program, bank 6B).
; @disc load stage 0
; @disc bytes ObjWin0259 70:AB3A 0x1BC at=ObjDamageTab0259:0x6C,ObjDropChance0259:0x8C,ObjDropItem0259:0x94,ObjSoundTab0259:0xB4,ObjScoreTab0259:0xBB
; @disc rets ObjKindJump0259 70:AB3A 49 map=8000:6B pick=ABA5:DispatchNoHandler
; @disc load stage 2
; @disc bytes ObjWin0519 70:AB3A 0x1F1 at=ObjDamageTab0519:0xA1,ObjDropChance0519:0xC1,ObjDropItem0519:0xC9,ObjSoundTab0519:0xE9,ObjScoreTab0519:0xF0
; @disc rets ObjKindJump0519 70:AB3A 80 map=8000:6B pick=ABDA:DispatchNoHandler
; @disc load stage 4
; @disc bytes ObjWin07D9 70:AA72 0x20B at=ObjDamageTab07D9:0x9B,ObjDropChance07D9:0xCB,ObjDropItem07D9:0xD3,ObjSoundTab07D9:0x103,ObjScoreTab07D9:0x10A
; @disc rets ObjKindJump07D9 70:AA72 77 map=8000:6B pick=AB0C:DispatchNoHandler,D399:DispatchNoHandler
; @disc load stage 5
; @disc bytes ObjWin0939 70:AB3A 0x203 at=ObjDamageTab0939:0x93,ObjDropChance0939:0xC3,ObjDropItem0939:0xCB,ObjSoundTab0939:0xFB,ObjScoreTab0939:0x102
; @disc rets ObjKindJump0939 70:AB3A 73 map=8000:6B pick=ABCC:DispatchNoHandler
; @disc load stage 6
; @disc bytes ObjWin0A99 70:AB77 0x20D at=ObjDamageTab0A99:0x9D,ObjDropChance0A99:0xCD,ObjDropItem0A99:0xD5,ObjSoundTab0A99:0x105,ObjScoreTab0A99:0x10C
; @disc rets ObjKindJump0A99 70:AB77 78 map=8000:6B pick=AC13:DispatchNoHandler,B52A:DispatchNoHandler,B676:DispatchNoHandler
; @disc load stage 7
; @disc bytes ObjWin0BF9 70:AB3A 0x20E at=ObjDamageTab0BF9:0xAE,ObjDropChance0BF9:0xCE,ObjDropItem0BF9:0xD6,ObjSoundTab0BF9:0x106,ObjScoreTab0BF9:0x10D
; @disc rets ObjKindJump0BF9 70:AB3A 82 map=8000:6B pick=ABE7:DispatchNoHandler,D083:DispatchNoHandler
; @disc load stage 8
; @disc bytes ObjWin0D59 70:AB77 0x29B at=ObjDamageTab0D59:0x12B,ObjDropChance0D59:0x15B,ObjDropItem0D59:0x163,ObjSoundTab0D59:0x193,ObjScoreTab0D59:0x19A
; @disc rets ObjKindJump0D59 70:AB77 95 map=8000:6B pick=AC5F:DispatchNoHandler,B0CA:DispatchNoHandler,BD1A:DispatchNoHandler,BFBA:DispatchNoHandler,BD1B:DispatchNoHandler,BD19:DispatchNoHandler
; @disc load stage 9
; @disc bytes ObjWin0EB9 70:AB77 0x229 at=ObjDamageTab0EB9:0xD9,ObjDropChance0EB9:0xF9,ObjDropItem0EB9:0x101,ObjSoundTab0EB9:0x121,ObjScoreTab0EB9:0x128
; @disc rets ObjKindJump0EB9 70:AB77 81 map=8000:6B pick=AC4F:DispatchNoHandler,B152:DispatchNoHandler,B153:DispatchNoHandler
; @disc load stage 10
; @disc bytes ObjWin1019 70:AB77 0x205 at=ObjDamageTab1019:0x95,ObjDropChance1019:0xD5,ObjDropItem1019:0xDD,ObjSoundTab1019:0xFD,ObjScoreTab1019:0x104
; @disc rets ObjKindJump1019 70:AB77 74 map=8000:6B pick=AC0B:DispatchNoHandler
; @disc load stage 11
; @disc bytes ObjWin1179 70:AB77 0x220 at=ObjDamageTab1179:0x9F,ObjDropChance1179:0xDF,ObjDropItem1179:0xE7,ObjSoundTab1179:0x117,ObjScoreTab1179:0x11F
; @disc rets ObjKindJump1179 70:AB77 64 map=8000:6B pick=ABF7:DispatchNoHandler
; @disc load stage 12
; @disc bytes ObjWin12D9 70:ABAF 0x209 at=ObjDamageTab12D9:0x79,ObjDropChance12D9:0xD9,ObjDropItem12D9:0xE1,ObjSoundTab12D9:0x101,ObjScoreTab12D9:0x108
; @disc rets ObjKindJump12D9 70:ABAF 60 map=8000:6B pick=AC27:DispatchNoHandler,D025:DispatchNoHandler
; @disc load stage 14
; @disc bytes ObjWin1619 70:AB77 0x21B at=ObjDamageTab1619:0xAB,ObjDropChance1619:0xEB,ObjDropItem1619:0xF3,ObjSoundTab1619:0x113,ObjScoreTab1619:0x11A
; @disc rets ObjKindJump1619 70:AB77 85 map=8000:6B pick=AC21:DispatchNoHandler,C9AC:DispatchNoHandler
