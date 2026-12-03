; Each stage's object bank, slots 12-23: snes/game/object_banks.s's head (the original routines, the tables, OBJECT_BANK in object_bank.inc).

.p816
.include "state.inc"
.include "object_bank.inc"

.export RunObjectsForB, ObjRun13F9

.import StageSlot, SlowModeSteps1, SlowModeSteps2, ObjectCueScripts
.import InvulnTimeByHit, HurtTimeByHit, HitSoundByStrength

.segment "CODE"
.a8
.i8

; @original RunObjects 70:A000 (the bank the stage mapped there, slots 12-23)
; WHAT IT DOES: Runs the objects through the stage's own object bank, for the slots 12 to 23 (RunObjectsFor sends them here).
; HOW: StageSlot less 12; a JSR through ObjRunBySlotB; X back.
; Entry: X kept. Exit: as RunObjects (this PLX of the same X leaves the same N and Z).
RunObjectsForB:
.a8
.i8
    phx
    CALL StageSlot
    sec
    sbc #12
    asl a
    tax
    jsr (ObjRunBySlotB,x)
    plx
    rts

; Slots 12-23 (stage_tables.s's order: the programs 18CD, then 05BD 071D 087D 09DD 0B3D 0C9D 0DFD 0F5D 10BD 13ED 16BD; the bank is the
; program's sector plus $0C).
ObjRunBySlotB:
    .addr ObjRun18D9, ObjRun05C9, ObjRun0729, ObjRun0889, ObjRun09E9, ObjRun0B49, ObjRun0CA9, ObjRun0E09
    .addr ObjRun0F69, ObjRun10C9, ObjRun13F9, ObjRun16C9

    OBJECT_BANK "18D9", 50
    OBJECT_BANK "05C9", 42
    OBJECT_BANK "0729", 46
    OBJECT_BANK "0889", 47
    OBJECT_BANK "09E9", 50
    OBJECT_BANK "0B49", 49
    OBJECT_BANK "0CA9", 47
    OBJECT_BANK "0E09", 43
    OBJECT_BANK "0F69", 49
    OBJECT_BANK "10C9", 48
    OBJECT_BANK "13F9", 68
    OBJECT_BANK "16C9", 44

; Each bank's tables, from the disc with that stage loaded (as object_banks.s's).
; @disc load stage 16
; @disc bytes ObjWin18D9 70:AAD5 0x1D5 at=ObjDamageTab18D9:0x65,ObjDropChance18D9:0xA5,ObjDropItem18D9:0xAD,ObjSoundTab18D9:0xCD,ObjScoreTab18D9:0xD4
; @disc rets ObjKindJump18D9 70:AAD5 50 map=8000:6B pick=AB39:DispatchNoHandler
; @disc load stage 19
; @disc bytes ObjWin05C9 70:AB3A 0x1B5 at=ObjDamageTab05C9:0x55,ObjDropChance05C9:0x85,ObjDropItem05C9:0x8D,ObjSoundTab05C9:0xAD,ObjScoreTab05C9:0xB4
; @disc rets ObjKindJump05C9 70:AB3A 42 map=8000:6B pick=AB8E:DispatchNoHandler,BC97:DispatchNoHandler
; @disc load stage 20
; @disc bytes ObjWin0729 70:AB3A 0x1BD at=ObjDamageTab0729:0x5D,ObjDropChance0729:0x8D,ObjDropItem0729:0x95,ObjSoundTab0729:0xB5,ObjScoreTab0729:0xBC
; @disc rets ObjKindJump0729 70:AB3A 46 map=8000:6B pick=AB96:DispatchNoHandler
; @disc load stage 21
; @disc bytes ObjWin0889 70:AA35 0x1AF at=ObjDamageTab0889:0x5F,ObjDropChance0889:0x8F,ObjDropItem0889:0x97,ObjSoundTab0889:0xA7,ObjScoreTab0889:0xAE
; @disc rets ObjKindJump0889 70:AA35 47 map=8000:6B pick=AA93:DispatchNoHandler
; @disc load stage 22
; @disc bytes ObjWin09E9 70:AB3A 0x1E5 at=ObjDamageTab09E9:0x65,ObjDropChance09E9:0xB5,ObjDropItem09E9:0xBD,ObjSoundTab09E9:0xDD,ObjScoreTab09E9:0xE4
; @disc rets ObjKindJump09E9 70:AB3A 50 map=8000:6B pick=AB9E:DispatchNoHandler
; @disc load stage 23
; @disc bytes ObjWin0B49 70:AA35 0x1B3 at=ObjDamageTab0B49:0x63,ObjDropChance0B49:0x93,ObjDropItem0B49:0x9B,ObjSoundTab0B49:0xAB,ObjScoreTab0B49:0xB2
; @disc rets ObjKindJump0B49 70:AA35 49 map=8000:6B pick=AA97:DispatchNoHandler,C08F:JumpByStateTable0B4D08F
; @disc load stage 24
; @disc bytes ObjWin0CA9 70:AB9D 0x1CF at=ObjDamageTab0CA9:0x5F,ObjDropChance0CA9:0x9F,ObjDropItem0CA9:0xA7,ObjSoundTab0CA9:0xC7,ObjScoreTab0CA9:0xCE
; @disc rets ObjKindJump0CA9 70:AB9D 47 map=8000:6B pick=ABFB:DispatchNoHandler
; @disc load stage 25
; @disc bytes ObjWin0E09 70:AAAA 0x1A7 at=ObjDamageTab0E09:0x57,ObjDropChance0E09:0x87,ObjDropItem0E09:0x8F,ObjSoundTab0E09:0x9F,ObjScoreTab0E09:0xA6
; @disc rets ObjKindJump0E09 70:AAAA 43 map=8000:6B pick=AB00:DispatchNoHandler
; @disc load stage 26
; @disc bytes ObjWin0F69 70:AA35 0x1D3 at=ObjDamageTab0F69:0x63,ObjDropChance0F69:0xA3,ObjDropItem0F69:0xAB,ObjSoundTab0F69:0xCB,ObjScoreTab0F69:0xD2
; @disc rets ObjKindJump0F69 70:AA35 49 map=8000:6B pick=AA97:DispatchNoHandler
; @disc load stage 27
; @disc bytes ObjWin10C9 70:AB4A 0x1E0 at=ObjDamageTab10C9:0x61,ObjDropChance10C9:0xB0,ObjDropItem10C9:0xB8,ObjSoundTab10C9:0xD8,ObjScoreTab10C9:0xDF
; @disc rets ObjKindJump10C9 70:AB4A 48 map=8000:6B pick=ABAA:DispatchNoHandler
; @disc load stage 29
; @disc bytes ObjWin13F9 70:ABAF 0x1E9 at=ObjDamageTab13F9:0x89,ObjDropChance13F9:0xB9,ObjDropItem13F9:0xC1,ObjSoundTab13F9:0xE1,ObjScoreTab13F9:0xE8
; @disc rets ObjKindJump13F9 70:ABAF 68 map=8000:6B pick=AC37:DispatchNoHandler
; @disc load stage 31
; @disc bytes ObjWin16C9 70:AB0D 0x1B9 at=ObjDamageTab16C9:0x59,ObjDropChance16C9:0x89,ObjDropItem16C9:0x91,ObjSoundTab16C9:0xB1,ObjScoreTab16C9:0xB8
; @disc rets ObjKindJump16C9 70:AB0D 44 map=8000:6B pick=AB65:DispatchNoHandler
