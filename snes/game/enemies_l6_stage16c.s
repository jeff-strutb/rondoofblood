; Converted from asm/rondo/object/enemies_l6_stage16c.s for the SA-1 (every routine of the file). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head. Word fields of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollX...) are one word for the
; original's low and high byte arrays: reached by WX/WY (the slot doubled, A, Y and every flag as the instruction leaves them).

.p816
.include "state.inc"
.include "slot.inc"

.export LoadThenRandomPlace, StepListBC5CThenAimAtPlayer

.segment "CODE"
.a8
.i8


; @original LoadThenRandomPlace 70:BC0C
; WHAT IT DOES: Loads the object's record and puts it at a random place relative to its screen: X from a random $00 to
; $7F plus a random $00 to $3F plus $20, Y from a random $00 to $3F plus $10 (high bytes 0).
; HOW: LoadObjectRecord, NextRandom three times, adds. The slot is doubled into Y for the word fields. OBJ_X and OBJ_Y are each set by one 16-bit store of the byte (AND #$00FF; the original's STZ of the high byte folded in).
; Entry: X object. Exit: A the Y low, N, Z, C and V from the last add.
LoadThenRandomPlace:
    .a8
    .i8
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$7F
    sta <zTemp00
    CALL VecNextRandom
    and #$3F
    clc
    adc <zTemp00
    clc
    adc #$20
    pha
    txa
    asl a
    tay
    pla
    rep #$20
    .a16
    and #$00FF                  ; OBJ_X: the byte, the high byte 0
    sta OBJ_X,y
    sep #$20
    .a8
    CALL VecNextRandom
    and #$3F
    clc
    adc #$10
    pha
    txa
    asl a
    tay
    pla
    rep #$20
    .a16
    and #$00FF                  ; OBJ_Y: the byte, the high byte 0
    sta OBJ_Y,y
    sep #$20
    .a8
    rts

; @original StepListBC5CThenAimAtPlayer 70:BC36
; WHAT IT DOES: Steps the animation list at $BC5C; when it ends the object sets OBJ_HITBOX_ON to 2, takes the angle to
; the player as OBJ_WORK_F, sets OBJ_WORK_E to $80 and OBJ_WORK_D to 0 and goes on to the next state.
; HOW: StepObjectFrames, AngleToPlayer, stores, an INC. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X object, Y kept unless the step sets it. Exit: the step, or the new state's N and Z (A 0) when the list
; ended.
StepListBC5CThenAimAtPlayer:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(StepListBC5CThenAimAtPlayerListBC5C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    CALL VecAngleToPlayer
    sta OBJ_WORK_F,x
    lda #$80
    sta OBJ_WORK_E,x
    lda #$00
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; @disc load scene 84
; @disc bytes StepListBC5CThenAimAtPlayerListBC5C 70:BC5C 16
