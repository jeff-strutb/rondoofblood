; More of the object system's routines: asm/rondo/object/lifecycle.s's ClearObjectInY and
; asm/rondo/object/motion.s's ApplyVelocity, converted for the SA-1 (beside snes/game/objects.s). Conventions:
; snes/game/player_input.s's head; snes/game/objects.s for the words reached by the slot doubled in Y.

.p816
.include "state.inc"

.export ClearObjectInY, ApplyVelocity

.import ClearObject, ApplyVelocityY

.segment "CODE"
.a8
.i8

; SXY, the original's swap of X and Y: both registers swapped, A and every flag kept.
.macro SXY_KEEP
    php
    phx
    phy
    plx
    ply
    plp
.endmacro

; @original ClearObjectInY 69:59E7
; WHAT IT DOES: ClearObject for a caller holding the slot in Y.
; HOW: Swaps X and Y around the call (SXY_KEEP).
; Entry: Y object. Exit: A, X, Y and flags kept.
ClearObjectInY:
    .a8
    .i8
    SXY_KEEP
    CALL ClearObject
    SXY_KEEP
    rts

; @original ApplyVelocity 69:55D2
; WHAT IT DOES: Moves an object by its velocity on both axes.
; HOW: X as ApplyVelocityX: the speed's low byte into the fraction, then one 16-bit add of the speed's high byte
; (sign extended) and the carry into the position word (OBJ_X, OBJ_VX 16-bit, the slot doubled in Y, Y pushed and
; pulled), then on into ApplyVelocityY (the original runs into it; here a jump). The add's A, N, Z are dead (ApplyVelocityY
; sets its own); zTemp10 is not written (dead, ApplyVelocityY overwrites it).
; Entry: X object. Exit: as ApplyVelocityY.
ApplyVelocity:
    .a8
    .i8
    phy
    txa
    asl a
    tay
    lda OBJ_VX,y                ; the speed's low byte into the fraction; its carry runs on into the word
    clc
    adc OBJ_X_FRAC,x
    sta OBJ_X_FRAC,x
    rep #$20
    .a16
    lda OBJ_VX,y                ; the high byte, sign extended to 16 bits
    xba
    bmi @negative
    and #$00FF
    bra @add
@negative:
    ora #$FF00
@add:
    adc OBJ_X,y
    sta OBJ_X,y
    sep #$20
    .a8
    ply
    JUMP ApplyVelocityY
