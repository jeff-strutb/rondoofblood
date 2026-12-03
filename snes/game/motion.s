; Object motion: asm/rondo/object/motion.s converted for the SA-1 (2 routines; ApplyVelocity, ApplyVelocityY and ApplyVelocityX are in snes/game/objects_b.s and objects.s already). Conventions: snes/game/player_input.s's head.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are two bytes a slot: slot 0's are read as the original's _LO and _HI bytes
; (NAME, NAME+1), the others by the slot doubled (macros WX, WXX, WY below).

.p816
.include "state.inc"
.include "slot.inc"

.export NegateVelocityX, NegateVelocityY

.segment "CODE"
.a8
.i8

; @original NegateVelocityX 69:5B2D
; WHAT IT DOES: Reverses an object's X velocity.
; HOW: OBJ_VX is one 16-bit word: eor #$FFFF, clc, adc #1 in one 16-bit run; Z and A (the high byte) are put back by an 8-bit load of the high byte; N, C, V come from the 16-bit add (same as the high-byte add).
; Entry: X object. Exit: A the high byte, N, Z, C and V from its add. X and Y kept.
NegateVelocityX:
    .a8
    .i8
    SLOT2
    rep #$20
    .a16
    lda OBJ_VX,y
    eor #$FFFF
    clc
    adc #$0001
    sta OBJ_VX,y
    sep #$20
    .a8
    lda OBJ_VX+1,y
    YKEEP
    rts

; @original NegateVelocityY 69:5B43
; WHAT IT DOES: Reverses an object's Y velocity.
; HOW: as NegateVelocityX, on OBJ_VY. 16-bit runs (rep #$20 / sep #$20): OBJ_VY.
; Entry: X object. Exit: as NegateVelocityX.
NegateVelocityY:
    .a8
    .i8
    SLOT2
    rep #$20
    .a16
    lda OBJ_VY,y
    eor #$FFFF
    clc
    adc #$0001
    sta OBJ_VY,y
    sep #$20
    .a8
    lda OBJ_VY+1,y
    YKEEP
    rts
