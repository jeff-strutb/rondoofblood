; An enemy's frame routine of Stage 0: asm/rondo/object/enemies_l8_st14.s converted for the SA-1 (the one
; routine Stage 0 runs; LoadRecordFlashByNumberThenMoveOrClear, which it never runs, is not converted).
; Conventions: snes/game/player_input.s's head; snes/game/batch1.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "batch1.inc"

.export LoadRecordRandomLiftThenMoveOrClear

.import VecLoadObjectRecord, VecNextRandom, VecApplyVelocity, VecSetVelocityFromAngle, VecStepObjectFrames
.import VecClearObject

.segment "CODE"
.a8
.i8

; @disc bytes AnimList_C0FC 71:C0FC 35
; @original LoadRecordRandomLiftThenMoveOrClear 71:C0C0
; WHAT IT DOES: In state 0 loads the record, gives it a Y speed high byte of a random number under $20 less
; $10 and an X speed high byte of $18, moves it, and turns the speed on an angle $68 at radius $0100; later it
; steps the animation list at $C0FC and moves by its speed, or is cleared when the list ends.
; HOW: VecLoadObjectRecord, VecNextRandom, VecApplyVelocity, VecSetVelocityFromAngle; the speed high bytes alone (byte data) by the
; slot doubled in Y (saved); the speed word $0100 and the list pointer $C0FC are one 16-bit store each; tail jumps into VecClearObject and VecApplyVelocity.
; Entry: X object. Exit: as the last instruction that ran.
LoadRecordRandomLiftThenMoveOrClear:
.a8
.i8
    lda OBJ_STATE,x
    bne @later
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    phy
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    lda #$18
    sta OBJ_VX+1,y
    ply
    CALL VecApplyVelocity
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    lda #$68
    CALL VecSetVelocityFromAngle
    rts
@later:
    rep #$20
    .a16
    lda #.loword(AnimList_C0FC)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @move
    JUMP VecClearObject
@move:
    JUMP VecApplyVelocity


; ---- Routines added to complete the file: asm/rondo/object/enemies_l8_st14.s converted for the SA-1 ----

.export LoadRecordFlashByNumberThenMoveOrClear

; @original LoadRecordFlashByNumberThenMoveOrClear 71:C040
; WHAT IT DOES: In state 0 loads the record, gives it the speed X -$0400 and Y -$0180 (OBJ_VY_LO $80) and the flash
; flags from the table at $C061 by OBJ_WORK_D. Later it steps the animation list at $C076 and moves, or is cleared
; when the list ends.
; HOW: LoadObjectRecord, stores, StepObjectFrames, tail jumps into ClearObject or ApplyVelocity. The 65816 form: OBJ_VY = $FE80
; is one 16-bit store (OBJ_VX's high byte alone is set: byte data), the list pointer is one 16-bit store; animation lists
; are tables of this file, their pointers native addresses; tables read from the disc (@disc).
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
LoadRecordFlashByNumberThenMoveOrClear:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FE80
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$FC
    sta OBJ_VX+1,y
    ldy OBJ_WORK_D,x
    lda LoadRecordFlashByNumberThenMoveOrClearSpriteAttrs,y
    sta OBJ_SPRITE_ATTR,x
    rts
    SMB_KEEP 0, <zTemp00
@at0:
    rep #$20
    .a16
    lda #.loword(AnimList_00_C076)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at1
    JUMP VecClearObject
@at1:
    JUMP VecApplyVelocity

; ---- The disc's tables the added routines read (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 0
; @disc bytes LoadRecordFlashByNumberThenMoveOrClearSpriteAttrs 71:C061 21
; @disc bytes AnimList_00_C076 71:C076 49
