; Maria's kinds 23 and 24: asm/rondo/object/maria_objects_kind23.s converted for the SA-1 (3 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are one word a slot, reached 16-bit with the slot doubled.

.p816
.include "state.inc"
.include "huc.inc"

.export MariaKind17, MariaKind23, MariaKind24

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc bytes MariaKind23SpeedsYLo 6E:DCEF 9
; @disc bytes MariaKind23SpeedsYHi 6E:DCF8 9
; @disc bytes MariaKind23SpeedsXLo 6E:DD01 9
; @disc bytes MariaKind23SpeedsXHi 6E:DD0A 9
; @disc bytes MariaKind24Speeds 6E:DD74 16

; @original MariaKind17 6E:DBDD
; WHAT IT DOES: The handler of kind 17. State 0: cleared when she is hit; at her frame $50 its next state, sprite set
; 1, frame $2D, her flip and facing, her place plus (9, -$11). After: at her frame $50 the same place; at $51 her place
; plus (7, -$17); at $52 the first time slots 6 to 14 become kind $17 at its place, then frame $30 and that place; at
; any other frame it is cleared.
; HOW: Her OBJ_STATE and OBJ_FRAME; MariaObjectNextState, MariaObjectFromPlayer, MariaObjectAtPlayer; OBJ_WORK_D as the
; spawn's flag; ClearObject by the tail JMP. The spawn copies only the LOW bytes of OBJ_Y and OBJ_X (as the original does),
; so those stay 8-bit accesses to the low byte of the doubled slot; no 16-bit run here.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaKind17:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    bne MariaKind17_at0
    lda OBJ_STATE
    cmp #$09
    bne MariaKind17_at1
    JUMP VecClearObject
MariaKind17_at1:
    lda OBJ_FRAME
    cmp #$50
    beq MariaKind17_at2
    rts
MariaKind17_at2:
    CALL MariaObjectNextState
    lda #$01
    sta OBJ_SPRITE_SET,x
    lda #$2D
    sta OBJ_FRAME,x
MariaKind17_at3:
    CALL MariaObjectFromPlayer
    lda #$09
    sta <zTemp04
    lda #$EF
    sta <zTemp06
    CALL MariaObjectAtPlayer
    rts
MariaKind17_at0:
    lda OBJ_FRAME
    cmp #$50
    beq MariaKind17_at3
    cmp #$51
    beq MariaKind17_at4
    cmp #$52
    beq MariaKind17_at5
    JUMP VecClearObject
MariaKind17_at4:
    lda #$07
    sta <zTemp04
    lda #$E9
    sta <zTemp06
    CALL MariaObjectAtPlayer
    JUMP MariaObjectFromPlayer
MariaKind17_at5:
    lda OBJ_WORK_D,x
    bne MariaKind17_at6
    txa
    asl a
    tay
    lda OBJ_Y,y
    pha
    lda OBJ_X,y
    pha
    phx
    ldx #$00
    ldy #$00
MariaKind17_at7:
    lda #$17
    sta OBJ_KIND+6,y
    lda 3,s
    sta OBJ_Y+12,x
    lda 2,s
    sta OBJ_X+12,x
    inx
    inx
    iny
    cpy #$09
    bne MariaKind17_at7
    plx
    pla
    pla
    inc OBJ_WORK_D,x
MariaKind17_at6:
    lda #$30
    sta OBJ_FRAME,x
    lda #$07
    sta <zTemp04
    lda #$E9
    sta <zTemp06
    CALL MariaObjectAtPlayer
    JUMP MariaObjectFromPlayer

; @original MariaKind23 6E:DC64
; WHAT IT DOES: The handler of kind 23. State 0: her flip and facing, a fall of $0006 a frame, its speeds by slot
; (MariaKind23SpeedsY and X), slot 14 with sprite attribute $85, then its hitbox as item 6's pieces have it. State 1:
; its animation, move and fall; once her frame is past $52, no Y speed, X speed entry 0 and Y entry $10 the way it
; faces, a fall of $FFF0, and its next state. Later: the same, and cleared once on the next screen between $10 and $F0.
; HOW: OBJ_VY and OBJ_VX are written as words (the two byte tables joined in A through B); the test of the X word against
; $10 to $F0 is one 16-bit subtract and compare (C only is read; no other flag or A is read after it). MariaObjectFromPlayer, the tables by slot less 6, the tail JMP to MariaItem6PieceHitbox; MariaObjectAnimationTick,
; MariaObjectMove, MariaObjectFallCapped; MariaObjectStopY, the velocity tables, MariaObjectFacingVelocity,
; MariaObjectNextState; ClearObject by the tail JMP.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaKind23:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    beq @r141
    jmp MariaKind23_at0
@r141:
    CALL MariaObjectFromPlayer
    txa
    sec
    sbc #$06
    tay
    lda #$06
    sta OBJ_FALL_LO,x
    lda #$00
    sta OBJ_FALL_HI,x
    phx
    txa
    asl a
    tax
    lda MariaKind23SpeedsYHi,y
    xba
    lda MariaKind23SpeedsYLo,y
    rep #$20
    .a16
    sta OBJ_VY,x
    sep #$20
    .a8
    lda MariaKind23SpeedsXHi,y
    xba
    lda MariaKind23SpeedsXLo,y
    rep #$20
    .a16
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    cpy #$08
    bne MariaKind23_at1
    lda #$85
    sta OBJ_SPRITE_ATTR,x
MariaKind23_at1:
    JUMP MariaItem6PieceHitbox
MariaKind23_at0:
    dec a
    bne MariaKind23_at2
    CALL MariaObjectAnimationTick
    CALL MariaObjectMove
    CALL MariaObjectFallCapped
    lda OBJ_FRAME
    cmp #$52
    bne MariaKind23_at3
    rts
MariaKind23_at3:
    CALL MariaObjectStopY
    lda #$00
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    lda #$10
    CALL MariaSetVelocityYFromTable
    lda #$F0
    sta OBJ_FALL_LO,x
    lda #$FF
    sta OBJ_FALL_HI,x
    JUMP MariaObjectNextState
MariaKind23_at2:
    CALL MariaObjectAnimationTick
    CALL MariaObjectMove
    CALL MariaObjectFallCapped
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    sec
    sbc #$0010
    cmp #$00E0
    sep #$20
    .a8
    bcs MariaKind23_at4
    JUMP VecClearObject
MariaKind23_at4:
    rts

; @original MariaKind24 6E:DD13
; WHAT IT DOES: The handler of kind 24. State 0: her flip and facing, her place plus (-4, $17), its speeds by slot
; (MariaKind24Speeds) turned the way it faces, a fall of $0022 a frame, animation $14, and its animation's timer
; lengthened by its slot less 11. After: it falls and moves, and is cleared when its animation has stopped.
; HOW: OBJ_VX and OBJ_VY are 16-bit copies from the table. MariaObjectFromPlayer, MariaObjectAtPlayer, the table by slot less 11 times four, MariaObjectFacingVelocity,
; MariaObjectStartAnimation; MariaObjectFallCapped, MariaObjectMove, MariaObjectAnimationRunning's Z, ClearObject by the
; tail JMP.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaKind24:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    beq @r213
    jmp MariaKind24_at0
@r213:
    CALL MariaObjectFromPlayer
    lda #$FC
    sta <zTemp04
    lda #$17
    sta <zTemp06
    CALL MariaObjectAtPlayer
    txa
    sec
    sbc #$0B
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda MariaKind24Speeds,y
    sta OBJ_VX,x
    lda MariaKind24Speeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL MariaObjectFacingVelocity
    lda #$22
    sta OBJ_FALL_LO,x
    lda #$00
    sta OBJ_FALL_HI,x
    lda #$14
    CALL MariaObjectStartAnimation
    txa
    sec
    sbc #$0B
    clc
    adc OBJ_HURT_TIMER,x
    sta OBJ_HURT_TIMER,x
    rts
MariaKind24_at0:
    CALL MariaObjectFallCapped
    CALL MariaObjectMove
    CALL MariaObjectAnimationRunning
    beq MariaKind24_at1
    rts
MariaKind24_at1:
    JUMP VecClearObject
