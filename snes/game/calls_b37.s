; Object calls, calls_b37: asm/rondo/object/calls_b37.s converted for the SA-1 (21 routines).
.p816
.include "state.inc"
.include "huc.inc"
.export NearStateElseCount0E0B, FarStateElseCount0E0B, SpawnThenClearUnless23_0E0C, PushBySpeed0EBB, PushOnWhenHit0EBC, PushOffWhenHit0EBC
.export AnimateThenBecome9C_0EBF, OnToD6BA0ECB, ListByRowThenBox101C, ListSpawnOrFrame101C, LoadThenTakeBit7_101C, SubstateUnlessEvent101C
.export ScriptByScroll117B, ListCheckThenRush117E, StockUpWithSound12CF, BobSpawnWhileList12DC, BobFallThenState2_12DC, DissolveThenClear12DC
.export ScriptByScroll161F, ListThenRiseFaster16CC, LoadThenClearBuffer18DD

.segment "CODE"
.a8
.i8

; @original NearStateElseCount0E0B 70:B286
; WHAT IT DOES: Walks; within 88 dots along X state 5, else the count towards state 6.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
NearStateElseCount0E0B:
.a8
.i8
    CALL WalkByStateTurning0E0B
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$58
    bcc @at0
    JUMP CountDownThenState6
@at0:
    lda #$05
    sta OBJ_STATE,x
    rts

; @original FarStateElseCount0E0B 70:B36F
; WHAT IT DOES: Walks; at 120 or more dots along X state 4, else the count towards state 6.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
FarStateElseCount0E0B:
.a8
.i8
    CALL WalkByStateTurning0E0B
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$78
    bcs @at0
    JUMP CountDownThenState6
@at0:
    lda #$04
    sta OBJ_STATE,x
    rts

; @original SpawnThenClearUnless23_0E0C 70:BED8
; WHAT IT DOES: Spawns with its sound; cleared unless slot $10 is kind $23.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
SpawnThenClearUnless23_0E0C:
.a8
.i8
    CALL SpawnWithSoundAtRandom0E0C
    lda OBJ_KIND+16
    cmp #$23
    beq @at0
    JUMP VecClearObject
@at0:
    rts

; @original PushBySpeed0EBB 70:B533
; WHAT IT DOES: The player's push from the object's X speed, then bit 0 of its loop flags.
; HOW: The calls in turn. Converted: 16-bit words (OBJ_VX/OBJ_VY, zPushXLo/Hi) as native words, the slot doubled in Y, A N Z dead after (the next instruction loads); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
PushBySpeed0EBB:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VX,y
    sta <zPushXLo
    sep #$20
.a8
    JUMP LoopFlagBit00EBC_183

; @original PushOnWhenHit0EBC 70:B8DE
; WHAT IT DOES: Unless bit 0 of zPlayerPush: the test at $AA35 with $20 by $16; carry set when it hits (bits 1 and 2 cleared and bit 4 set), else the push zeroed.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: C when the push applies.
PushOnWhenHit0EBC:
.a8
.i8
    TST_KEEP $01, <zPlayerPush
    bne @at0
    lda #$20
    sta <zTemp08
    lda #$16
    sta <zTemp09
    CALL ContactWithPlayer
    bcc @at1
    lda <zPlayerPush
    ora #$10
    and #$F9
    sta <zPlayerPush
    sec
    rts
@at1:
    stz <zPlayerPush
@at0:
    clc
    rts

; @original PushOffWhenHit0EBC 70:BD8A
; WHAT IT DOES: Unless bit 0 of zPlayerPush: the test at $AA35 with $20 by $16; carry set when it hits (bits 1 and 2 cleared), else the push zeroed.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: C when the push applies.
PushOffWhenHit0EBC:
.a8
.i8
    TST_KEEP $01, <zPlayerPush
    bne @at0
    lda #$20
    sta <zTemp08
    lda #$16
    sta <zTemp09
    CALL ContactWithPlayer
    bcc @at1
    lda <zPlayerPush
    and #$F9
    sta <zPlayerPush
    sec
    rts
@at1:
    stz <zPlayerPush
@at0:
    clc
    rts

; @original AnimateThenBecome9C_0EBF 71:D462
; WHAT IT DOES: Faces the player and animates; at the list's end becomes kind $9C.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
AnimateThenBecome9C_0EBF:
.a8
.i8
    ldy #$08
    CALL FaceAndAnimate0EBF
    bne @at0
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
@at0:
    rts

; @original OnToD6BA0ECB 74:D403
; WHAT IT DOES: A jump on to the code at $D6BA.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: nothing. Exit: as the code jumped to.
OnToD6BA0ECB:
.a8
.i8
    JUMP RunRippleB0ECB

; @original ListByRowThenBox101C 70:B87C
; WHAT IT DOES: Plays the frame list at row Y of the table after it and sets the hit box by frame, keeping the list's flags.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y the row. Exit: Z and C from the animation step (kept over the box).
; @disc load stage 10
; @disc bytes Frames101C_0A5 70:B8A5 14
; @disc bytes Frames101C_0B2 70:B8B2 14
; @disc bytes Frames101C_0BF 70:B8BF 36
; @disc bytes Frames101C_0E2 70:B8E2 50
; @disc bytes Frames101C_113 70:B913 40
; @disc bytes Frames101C_13A 70:B93A 14
; @disc bytes Frames101C_147 70:B947 8
; @disc bytes Frames101C_14E 70:B94E 14
; @disc bytes Frames101C_15B 70:B95B 16
; @disc bytes Frames101C_16A 70:B96A 8
; @disc bytes Frames101C_171 70:B971 14
ListByRowThenBox101C:
.a8
.i8
    rep #$20
.a16
    lda ListByRowThenBox101CLists,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    php
    CALL HitBoxByFrameRow101B
    plp
    rts

; @original ListSpawnOrFrame101C 70:BCC6
; WHAT IT DOES: Plays the list at $BCE1: at its end frame $74 and state 1; on a step with carry, SpawnAtStep101C with 3 and 1.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames101C_4E1 70:BCE1 36
ListSpawnOrFrame101C:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames101C_4E1)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq ListSpawnOrFrame101C_tail
    bcc ListSpawnOrFrame101C_at0
    lda #$03
    sta <zTemp00
    lda #$01
    sta <zTemp01
    CALL SpawnAtStep101C
ListSpawnOrFrame101C_at0:
    rts
ListSpawnOrFrame101C_tail:
    lda #$74
    sta OBJ_FRAME,x
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original LoadThenTakeBit7_101C 70:BE70
; WHAT IT DOES: Loads; bit 7 of the start argument moves into OBJ_WORK_L; slot $1A faces left.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
LoadThenTakeBit7_101C:
.a8
.i8
    CALL LoadThenSet101C_307
    asl OBJ_START_ARG,x
    rol OBJ_WORK_L,x
    lsr OBJ_START_ARG,x
    cpx #$1A
    bne @at0
    lda #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @original SubstateUnlessEvent101C 70:BEA8
; WHAT IT DOES: Substate on; with start argument $18 only once event $2A is recorded.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
SubstateUnlessEvent101C:
.a8
.i8
    ldy OBJ_START_ARG,x
    cpy #$18
    bne @at0
    lda OBJ_START_ARG,x
    lda #$2A
    CALL VecBitOfIndex
    and EventFlags,y
    beq @at1
@at0:
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original ScriptByScroll117B 70:B3AA
; WHAT IT DOES: Once loaded, starts list channel 4 with a list by the scroll's low bits, every frame.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
ScriptByScroll117B:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda ScrollX+0
    lsr a
    and #$07
    phx
    ldx #$04
    CALL VecStartListChannelKind3
    plx
    rts

; @original ListCheckThenRush117E 71:CB6D
; WHAT IT DOES: State 4 from 120 dots; list 1 and the state choice, then goes on into the end of GuardThenRush117E.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
ListCheckThenRush117E:
.a8
.i8
    CALL VecDistanceXToPlayer
    cmp #$78
    bcc @at0
    lda #$04
    sta OBJ_STATE,x
@at0:
    lda #$01
    CALL ListByAThenCheck117E
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_H,x
    CALL ChooseState117E
    JUMP GuardThenRush117E_01A

; @original StockUpWithSound12CF 6B:9597
; WHAT IT DOES: One more of the stock (decimal, held at 99), and sound $52.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X and Y as the caller holds them (the sound command keeps them). Exit: no caller reads a register after it.
StockUpWithSound12CF:
.a8
.i8
    sed
    lda <zStock
    clc
    adc #$01
    bcc @at0
    lda #$99
@at0:
    sta <zStock
    cld
    lda #$52
    CALL VecSoundCommand
    rts

; @original BobSpawnWhileList12DC 70:BDC8
; WHAT IT DOES: Steers and spawns while the list at $BDE4 plays; at its end state 2.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 12
; @disc bytes Frames12DC_5E4 70:BDE4 32
BobSpawnWhileList12DC:
.a8
.i8
    CALL SteerAndBob12DC
    CALL SpawnThreeAtStep12DC
    rep #$20
.a16
    lda #.loword(Frames12DC_5E4)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @s1
    JUMP SpitWhileList12DC_03A
@s1:
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original BobFallThenState2_12DC 70:BEE5
; WHAT IT DOES: Steers and falls; on the floor state 2.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
BobFallThenState2_12DC:
.a8
.i8
    CALL SteerAndBob12DC
    CALL FallToFloorA4_12DC
    bcc @at0
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original DissolveThenClear12DC 70:BFE3
; WHAT IT DOES: A dissolve step; after OBJ_WORK_L of them the object is cleared.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
DissolveThenClear12DC:
.a8
.i8
    CALL DissolveStepWorkO12DC
    dec OBJ_WORK_L,x
    bne @at0
    CALL VecClearObject
@at0:
    rts

; @original ScriptByScroll161F 71:D203
; WHAT IT DOES: Once loaded, starts list channel 4 with a list by the scroll's low bits, every frame.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
ScriptByScroll161F:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda ScrollX+0
    lsr a
    lsr a
    lsr a
    and #$0F
    clc
    adc #$03
    phx
    ldx #$04
    CALL VecStartListChannelKind3
    plx
    rts

; @original ListThenRiseFaster16CC 70:BA2F
; WHAT IT DOES: Plays the list at $B901, then goes on into the end of ListRiseFasterThenClear16CC.
; HOW: The calls in turn. Converted: 16-bit words (OBJ_VX/OBJ_VY, zPushXLo/Hi) as native words, the slot doubled in Y, A N Z dead after (the next instruction loads); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 82 84
; @disc bytes Frames16CC_101 70:B901 18
ListThenRiseFaster16CC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames16CC_101)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bra ListThenRiseFaster16CC_tail
ListThenRiseFaster16CC_tail:
    CALL VecApplyVelocity
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    sec
    sbc #$0020
    sta OBJ_VY,y
    sep #$20
.a8
    lda OBJ_Y+1,y
    beq ListThenRiseFaster16CC_tail_end
    lda OBJ_Y,y
    bmi ListThenRiseFaster16CC_tail_end
    JUMP VecClearObject
ListThenRiseFaster16CC_tail_end:
    rts

; @original LoadThenClearBuffer18DD 71:C158
; WHAT IT DOES: Loads the record and zeroes the 112 bytes at $3F90.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
LoadThenClearBuffer18DDBuffer = RasterMarks+1
LoadThenClearBuffer18DD:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy #$6F
    CLA_KEEP
@at0:
    sta LoadThenClearBuffer18DDBuffer,y
    dey
    bpl @at0
    rts

; Tables written from the disc (pointers to routines and lists of this file).
ListByRowThenBox101CLists:                    ; 70:B88F, 11 pointers, written from the disc
    .addr Frames101C_0A5
    .addr Frames101C_0B2
    .addr Frames101C_0BF
    .addr Frames101C_0E2
    .addr Frames101C_113
    .addr Frames101C_13A
    .addr Frames101C_147
    .addr Frames101C_14E
    .addr Frames101C_15B
    .addr Frames101C_16A
    .addr Frames101C_171
