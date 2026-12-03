; Angles, sines, the multiply under them and the game's random numbers: asm/rondo/math/trig.s converted for
; the SA-1 (the routines Stage 0 runs). Conventions: snes/game/player_input.s's head; snes/game/huc.inc.
;
; The multiply's, the random numbers' and the work bytes' names (zProduct0-2, zMultiplierLo-Hi, zRandom0-3) are
; placed in BW-RAM (snes/game/map.d/batch3.map), not in the direct page, so they are written without the
; direct-page prefix. An object's X and Y are words reached with the slot doubled in Y: where the original
; reaches them by X, these routines double X into Y, a register the original's routine overwrites later anyway.

.p816
.include "state.inc"

.export SetVelocityFromAngle, ScaleByCosine, ScaleBySine, MultiplyBySineWord, AngleToPoint
.export AngleToPlayerOffset, AngleFromDelta, AngleOfFirstQuadrant, NextRandom
.export AngleToPlayer, TurnAngleToward

.import SineTable, AtanTable

.segment "CODE"
.a8
.i8

; @original SetVelocityFromAngle 69:5640
; WHAT IT DOES: Points an object along an angle at a given speed: its X velocity becomes speed times cosine,
; its Y velocity speed times sine.
; HOW: The angle kept on the stack, ScaleByCosine and ScaleBySine in turn, the top two bytes of each product
; (zProduct1-2) copied as one 16-bit word to the velocity's word (OBJ_VX, OBJ_VY by the slot doubled in Y). After the sine the carry
; and V are kept on the stack while Y is used (its exit is 0, as the multiply leaves it); N and Z are set
; from A again at the end (A is the low byte after the 16-bit copy, so the closing ORA sets them as the original).
; Entry: A angle, X object, zTemp00-01 speed. Exit: A the Y velocity's low byte, N and Z from it, C and V from
; the sine (V from the cosine if the sine set none), Y 0. X kept. Clobbers zTemp10-12, zProduct0-2,
; zMultiplierLo-Hi.
SetVelocityFromAngle:
.a8
.i8
    pha
    jsr ScaleByCosine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda zProduct1
    sta OBJ_VX,y
    sep #$20
    .a8
    pla
    jsr ScaleBySine
    php
    txa
    asl a
    tay
    rep #$20
    .a16
    lda zProduct1
    sta OBJ_VY,y
    sep #$20
    .a8
    ldy #$00
    plp
    ora #$00
    rts

; @original ScaleByCosine 69:565D
; WHAT IT DOES: Scales the value in zTemp00 by the cosine of an angle: a quarter turn added to the angle, then
; ScaleBySine, which it runs into.
; Entry: A angle, zTemp00-01 value. Exit: as ScaleBySine; V from the angle's add when no later add set it.
ScaleByCosine:
.a8
.i8
    clc
    adc #$40

; @original ScaleBySine 69:5660
; WHAT IT DOES: Scales the value in zTemp00 by the sine of an angle: 256 steps to the turn, angle 64 the
; peak, angles from 128 up negative.
; HOW: Doubles the angle for a word index: bit 7 goes out as the sign, the rest indexes the half wave in
; SineTable. Multiplies, and for the negative half takes the two's complement of the 24-bit product.
; Entry: A angle, zTemp00-01 value. Exit: zProduct0-2 result; A, N, Z, C and V from the multiply, or from the
; complement's last add when negative; Y 0. X kept. Clobbers zTemp10-12, zMultiplierLo-Hi.
; HOW (negative half): the low byte negated as a byte, zProduct1-2 as one 16-bit EOR and ADC with the carry coming
; in; C, V and N are the original's; Z and A (the high byte's) are reproduced by the closing 8-bit LDA zProduct2.
ScaleBySine:
.a8
.i8
    asl a
    bcs @negative
    tay
    lda SineTable,y
    sta zMultiplierLo
    lda SineTable+1,y
    sta zMultiplierHi
    jsr MultiplyBySineWord
    rts
@negative:
    tay
    lda SineTable,y
    sta zMultiplierLo
    lda SineTable+1,y
    sta zMultiplierHi
    jsr MultiplyBySineWord
    lda zProduct0
    eor #$FF
    clc
    adc #$01
    sta zProduct0
    rep #$20
    .a16
    lda zProduct1
    eor #$FFFF
    adc #$0000
    sta zProduct1
    sep #$20
    .a8
    lda zProduct2
    rts

; @original MultiplyBySineWord 69:569A
; WHAT IT DOES: Multiplies the 16-bit value in zTemp00 by the 9-bit word in zMultiplierLo, for a 24-bit
; product in zProduct0-2; the word is a sine, so the product is the value scaled by that sine as 8.8.
; HOW: Shift and add, nine rounds: the multiplier shifts right through RAM, a 24-bit copy of the value in
; zTemp10-12 shifts left, and each bit shifted out set adds the copy to the product, byte by byte with the
; carry running on.
; HOW (16-bit): the multiplier word shifts right as one word, the copy's low word zTemp10-11 shifts left as one
; word (its carry into zTemp12), the product's low word zProduct0-1 takes one 16-bit add and zProduct2 the
; 8-bit add that follows with the carry. A (the original's last byte loaded) is reproduced by XBA after the
; 16-bit copy (A = zTemp01) and by the byte LDA/ADC/STA of zProduct2; V and C come from the byte adds as before.
; Entry: zTemp00-01 value, zMultiplierLo-Hi word. Exit: A the last byte loaded (the top of the product if any
; bit was set, else zTemp01), Y 0, N 0, Z 1, C the top bit shifted out of zTemp12, V from the last add if any.
; X kept. Clobbers zTemp10-12, zMultiplierLo-Hi.
MultiplyBySineWord:
.a8
.i8
    rep #$20
    .a16
    stz zProduct0
    lda <zTemp00
    sta <zTemp10
    sep #$20
    .a8
    xba
    stz zProduct2
    stz <zTemp12
    ldy #$09
@round:
    rep #$20
    .a16
    lsr zMultiplierLo
    sep #$20
    .a8
    bcc @no_add
    rep #$20
    .a16
    lda zProduct0
    clc
    adc <zTemp10
    sta zProduct0
    sep #$20
    .a8
    lda zProduct2
    adc <zTemp12
    sta zProduct2
@no_add:
    rep #$20
    .a16
    asl <zTemp10
    sep #$20
    .a8
    rol <zTemp12
    dey
    bne @round
    rts

; @original AngleToPoint 69:57CF
; WHAT IT DOES: The angle from an object to a point: the point's coordinates (zTemp08-0B) minus the object's,
; each axis a 16-bit subtract, then AngleFromDelta.
; HOW: The object's words by the slot doubled in Y (AngleOfFirstQuadrant sets Y at the end); a branch into
; AngleFromDelta.
; Entry: X object, zTemp08-0B the point. Exit: as AngleFromDelta. Clobbers zTemp00-03.
AngleToPoint:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zTemp08
    sec
    sbc OBJ_X,y
    sta <zTemp00
    lda <zTemp0A
    sec
    sbc OBJ_Y,y
    sta <zTemp02
    sep #$20
    .a8
    bra AngleFromDelta

; @original AngleToPlayerOffset 69:57EF
; WHAT IT DOES: The angle from an object to a point offset from the player: the player's position minus the
; object's, plus the offset in zTemp08-0B, each axis 16 bits, then AngleFromDelta.
; HOW: As AngleToPoint, the player's words being slot 0's; then the four adds of the offset; a branch into
; AngleFromDelta.
; Entry: X object, zTemp08-0B the offset. Exit: as AngleFromDelta. Clobbers zTemp00-03.
AngleToPlayerOffset:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X
    sec
    sbc OBJ_X,y
    clc
    adc <zTemp08
    sta <zTemp00
    lda OBJ_Y
    sec
    sbc OBJ_Y,y
    clc
    adc <zTemp0A
    sta <zTemp02
    sep #$20
    .a8
    bra AngleFromDelta

; @original AngleToPlayer 69:582D
; WHAT IT DOES: The angle from an object to the player: the player's position minus the object's,
; each axis a 16-bit subtract, then AngleFromDelta.
; HOW: As AngleToPlayerOffset without the offset: the player's words being slot 0's, the object's by the slot
; doubled in Y; it runs into AngleFromDelta.
; Entry: X object. Exit: as AngleFromDelta. Clobbers zTemp00-03.
AngleToPlayer:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X
    sec
    sbc OBJ_X,y
    sta <zTemp00
    lda OBJ_Y
    sec
    sbc OBJ_Y,y
    sta <zTemp02
    sep #$20
    .a8

; @original AngleFromDelta 69:584F
; WHAT IT DOES: The angle of a vector from its signed 16-bit axes (zTemp00-01 across, zTemp02-03 up): both are
; made positive, AngleOfFirstQuadrant gives the angle in the first quarter turn, and the signs fold it into
; its quarter.
; HOW: Tests the signs of the two high bytes; the negative axes are negated in place; the folds are: across
; negative, up positive: $81 minus the angle; both negative: the angle plus $80; across positive, up
; negative: 2 minus the angle (in bytes, $FF minus it plus 1 plus 1).
; HOW (16-bit): the signs are word sign tests (zTemp02, zTemp00), the negations 16-bit EOR/INC, the shift
; together two word shifts; their flags (Z, N, A) are all overwritten before any read.
; Entry: zTemp00-03 the axes. Exit: A the angle, N and Z from it, C and V as the last add or subtract (or the
; first quarter's: C 0, V 1) left them, Y the table index.
AngleFromDelta:
.a8
.i8
    rep #$20
    .a16
    lda <zTemp02
    sep #$20
    .a8
    bmi @up_negative
    rep #$20
    .a16
    lda <zTemp00
    sep #$20
    .a8
    bmi @across_negative
    bra AngleOfFirstQuadrant
@across_negative:
    rep #$20
    .a16
    lda <zTemp00
    eor #$FFFF
    inc a
    sta <zTemp00
    sep #$20
    .a8
    jsr AngleOfFirstQuadrant
    sec
    sbc #$80
    eor #$FF
    inc a
    inc a
    rts
@up_negative:
    rep #$20
    .a16
    lda <zTemp00
    sep #$20
    .a8
    bpl @only_up_negative
    rep #$20
    .a16
    lda <zTemp00
    eor #$FFFF
    inc a
    sta <zTemp00
    lda <zTemp02
    eor #$FFFF
    inc a
    sta <zTemp02
    sep #$20
    .a8
    jsr AngleOfFirstQuadrant
    clc
    adc #$80
    rts
@only_up_negative:
    rep #$20
    .a16
    lda <zTemp02
    eor #$FFFF
    inc a
    sta <zTemp02
    sep #$20
    .a8
    jsr AngleOfFirstQuadrant
    eor #$FF
    inc a
    inc a
    rts

; @original AngleOfFirstQuadrant 69:58B8
; WHAT IT DOES: The angle of a vector whose two axes (16-bit, zTemp00-01 across and zTemp02-03 up) are both
; positive, within the first quarter turn.
; HOW: Both axes shift down together until the larger fits in a byte, then until both fit four bits (the
; counts kept in A), and the two nibbles index a table of angles (AtanTable: Y first, X in the low nibble).
; The original's BIT #$F0 sets Z from A and N and V from the immediate; the 65816's does not set N and V, so
; the same test is BIT of a byte holding $F0 (FourBitsMask).
; Entry: zTemp00-03 the axes. Exit: A the angle, N and Z from it, C 0, V 1 (the BIT #$F0 leaves V set), Y the
; table index; zTemp00-03 shifted down.
AngleOfFirstQuadrant:
.a8
.i8
    lda <zTemp01
    ora <zTemp03
    beq @narrow
@shift_both:
    rep #$20
    .a16
    lsr <zTemp00
    lsr <zTemp02
    sep #$20
    .a8
    lsr a
    bne @shift_both
@narrow:
    lda <zTemp00
    ora <zTemp02
    bit FourBitsMask
    beq @nibbles
@shift_nibble:
    lsr <zTemp00
    lsr <zTemp02
    lsr a
    bit FourBitsMask
    bne @shift_nibble
@nibbles:
    lda <zTemp02
    asl a
    asl a
    asl a
    asl a
    ora <zTemp00
    tay
    lda AtanTable,y
    rts

FourBitsMask:
    .byte $F0

; @original NextRandom 69:5A9A
; WHAT IT DOES: Steps the game's random numbers and returns the next byte. The frame interrupt also steps it
; once a frame, so it depends on time as well as on calls.
; HOW: A 32-bit counter generator: the state becomes state * $01010101 + 1. Each byte is added into those
; above it, the carry running on between the adds, top byte first, then the 32-bit increment, and the top
; byte is read again as the answer.
; HOW (16-bit): the 32-bit increment is two 16-bit INCs (zRandom0-1, then zRandom2-3 when the first wrapped to 0).
; The adds stay byte adds: each adds one byte of the state into another byte, at offsets of one and two bytes, with
; the carry hopping between them (no word operand), and the exit's C and V are the last byte add's.
; Entry: nothing. Exit: A zRandom3, N and Z from it, C and V from the last add (the top byte plus zRandom0
; with the carry of the one before). X and Y kept.
NextRandom:
.a8
.i8
    lda zRandom3
    clc
    adc zRandom2
    sta zRandom3
    lda zRandom2
    clc
    adc zRandom1
    sta zRandom2
    lda zRandom3
    adc zRandom1
    sta zRandom3
    lda zRandom1
    clc
    adc zRandom0
    sta zRandom1
    lda zRandom2
    adc zRandom0
    sta zRandom2
    lda zRandom3
    adc zRandom0
    sta zRandom3
    rep #$20
    .a16
    inc zRandom0
    sep #$20
    .a8
    bne @done
    rep #$20
    .a16
    inc zRandom2
    sep #$20
    .a8
@done:
    lda zRandom3
    rts

; @original TurnAngleToward 69:5AD2
; WHAT IT DOES: Turns an angle one step toward a target, the short way round.
; HOW: Equal angles stay. Otherwise compares them in the half of the circle the current angle
; lies in, a half turn deciding which way is shorter, and adds or subtracts the step. A step
; can overshoot the target: nothing here clamps it.
; Entry: zTemp00 step, zTemp01 current, zTemp02 target. Exit: A the new angle, N and Z
; from it, C and V from the step; on equal angles A current, N 0, Z 1, C 1, V kept. X and Y
; kept.
TurnAngleToward:
.a8
.i8
    lda <zTemp01
    cmp <zTemp02
    beq @at0
    lda <zTemp01
    bmi @at1
    cmp <zTemp02
    bcs @at2
    clc
    adc #$80
    cmp <zTemp02
    bcc @at2
    bra @at3
@at1:
    cmp <zTemp02
    bcc @at3
    sec
    sbc #$80
    cmp <zTemp02
    bcs @at3
    bra @at2
@at0:
    rts
@at2:
    lda <zTemp01
    sec
    sbc <zTemp00
    rts
@at3:
    lda <zTemp01
    clc
    adc <zTemp00
    rts
