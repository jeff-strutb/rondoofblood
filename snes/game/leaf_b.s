; Small leaf routines of the stage overlays (second group): asm/rondo/object/leaf_b.s converted for the SA-1. The tables are the
; disc's, read at build time.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
; The object-table words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollX, ...) are reached with the slot doubled, as 16-bit words where the
; original carries across their two bytes, as single bytes where it uses one byte on its own.

.p816
.include "state.inc"
.include "slot.inc"

.export StopWhenSlot16Marked0E0C, SumXVelocity0EBC, HitBoxByFrameRow101B, MoveXWithScrollBand117B
.export HitBoxByFrameRange161C

.segment "CODE"
.a8
.i8

; @original StopWhenSlot16Marked0E0C 70:B8F1
; WHAT IT DOES: While in states 1 to 6, stops the object once bit 7 of slot $10's OBJ_HIT_STATUS is set (Secret stage
; 08's overlay): Y velocity, hit box and animation cleared, attribute bit 4, frame $1E, OBJ_WORK_E $60, state 7.
; HOW: Two tests of the state, one of slot $10's byte, the stores. OBJ_VY is zeroed as one 16-bit store.
; Entry: X object. Exit: X kept; no caller reads more.
StopWhenSlot16Marked0E0C:
.a8
.i8
    lda OBJ_STATE,x
    beq @at0
    cmp #$07
    bcs @at0
    lda OBJ_HIT_STATUS+16
    and #$80
    beq @at0
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
    .a8
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_SPRITE_ATTR,x
    ora #$10
    sta OBJ_SPRITE_ATTR,x
    lda #$1E
    sta OBJ_FRAME,x
    lda #$60
    sta OBJ_WORK_E,x
    lda #$07
    sta OBJ_STATE,x
@at0:
    rts

; @original SumXVelocity0EBC 70:BEB7
; WHAT IT DOES: Adds the object's X velocity into a 24-bit sum of its own (Stage 09's overlay), keeping the sum's
; middle byte between -$12 and $18.
; HOW: The velocity sign extended through zTemp00 and added; two compares clamp. OBJ_VX is read as one word (the halves taken with xba: the high byte's N for the sign test, C kept across the halves); the sums are separate byte arrays, added byte by byte; Y kept (SLOT2/YKEEP).
; Entry: X object, D clear. Exit: C from the middle byte's compare with its bound (PlaceByOffsets0EBC
; adds it); X and Y kept.
SumXVelocity0EBC:
.a8
.i8
    SLOT2
    rep #$20
    .a16
    lda OBJ_VX,y
    sep #$20
    .a8
    YKEEP
    stz <zTemp00
    xba
    bpl @at0
    dec <zTemp00
@at0:
    xba
    clc
    adc OBJ_VX_SUM_FRAC,x
    sta OBJ_VX_SUM_FRAC,x
    xba
    adc OBJ_VX_SUM,x
    sta OBJ_VX_SUM,x
    lda <zTemp00
    adc OBJ_VX_SUM_HI,x
    sta OBJ_VX_SUM_HI,x
    lda OBJ_VX_SUM,x
    bmi @at1
    cmp #$18
    bcs @at2
    rts
@at1:
    cmp #$EE
    bcc @at3
    rts
@at2:
    lda #$18
    sta OBJ_VX_SUM,x
    rts
@at3:
    lda #$EE
    sta OBJ_VX_SUM,x
    rts

; @original HitBoxByFrameRow101B 70:B7ED
; WHAT IT DOES: Gives the object the hit box of its animation frame (Stage 0A's overlay): frames from $25 on name a
; row by the table at $B841, and the row's bytes become the box and OBJ_WORK_C and OBJ_WORK_B.
; HOW: The frame less $25, the row, then six table reads and stores.
; Entry: X object. Exit: A the last byte, N and Z from it, Y the row, C and V from the subtract, X kept.
; HitBoxByFrameRow101BRows: the row by frame less $25
; @disc load scene 66
; @disc bytes HitBoxByFrameRow101BRows 70:B841 59
; HitBoxByFrameRow101BDx: the box's X offset by row
; @disc load scene 66
; @disc bytes HitBoxByFrameRow101BDx 70:B81D 6
; HitBoxByFrameRow101BDy: its Y offset by row
; @disc load scene 66
; @disc bytes HitBoxByFrameRow101BDy 70:B823 6
; HitBoxByFrameRow101BHalfWidths: its half width by row
; @disc load scene 66
; @disc bytes HitBoxByFrameRow101BHalfWidths 70:B829 6
; HitBoxByFrameRow101BHalfHeights: its half height by row
; @disc load scene 66
; @disc bytes HitBoxByFrameRow101BHalfHeights 70:B82F 6
; HitBoxByFrameRow101BWorkC: OBJ_WORK_C by row
; @disc load scene 66
; @disc bytes HitBoxByFrameRow101BWorkC 70:B835 6
; HitBoxByFrameRow101BWorkB: OBJ_WORK_B by row
; @disc load scene 66
; @disc bytes HitBoxByFrameRow101BWorkB 70:B83B 6
HitBoxByFrameRow101B:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$25
    tay
    lda HitBoxByFrameRow101BRows,y
    tay
    lda HitBoxByFrameRow101BDx,y
    sta OBJ_HITBOX_DX,x
    lda HitBoxByFrameRow101BDy,y
    sta OBJ_HITBOX_DY,x
    lda HitBoxByFrameRow101BHalfWidths,y
    sta OBJ_HITBOX_HALF_W,x
    lda HitBoxByFrameRow101BHalfHeights,y
    sta OBJ_HITBOX_HALF_H,x
    lda HitBoxByFrameRow101BWorkC,y
    sta OBJ_WORK_C,x
    lda HitBoxByFrameRow101BWorkB,y
    sta OBJ_WORK_B,x
    rts

; @original MoveXWithScrollBand117B 70:B299
; WHAT IT DOES: Takes from the object's X what the scroll is ahead of its band's (Stage 0B's overlay); the Y
; differences are left in zTemp02-03 and the Y fraction's also at ScrollBandYFracStep by band.
; HOW: The band (OBJ_SCROLL_BAND, bits 0 to 6); four subtracts; the X difference, sign extended into zTemp10, off the
; 24-bit position. The scroll differences are low bytes only (byte data, X holds the doubled band while they run); OBJ_X gets the sign-extended difference (zTemp10:zTemp01 built into a word with xba) subtracted as one 16-bit subtract, with the borrow from OBJ_X_FRAC.
; Entry: X object. Exit: X kept; no caller reads more.
MoveXWithScrollBand117B:
.a8
.i8
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    phx
    tya
    asl a
    tax
    lda ScrollXFrac,y
    sec
    sbc ScrollBandFirst,y
    sta <zTemp00
    lda ScrollX,x
    sbc ScrollBgx,x
    sta <zTemp01
    lda ScrollYFrac,y
    sec
    sbc ScrollBandFourth,y
    sta <zTemp02
    sta ScrollBandYFracStep,y
    lda ScrollY,x
    sbc ScrollBgy,x
    sta <zTemp03
    plx
    stz <zTemp10
    lda <zTemp01
    bpl @at0
    dec <zTemp10
@at0:
    txa
    asl a
    tay
    lda OBJ_X_FRAC,x
    sec
    sbc <zTemp00
    sta OBJ_X_FRAC,x
    lda <zTemp10
    xba
    lda <zTemp01
    rep #$20
    .a16
    pha
    lda OBJ_X,y
    sbc 1,s
    sta OBJ_X,y
    pla
    sep #$20
    .a8
    rts

; @original HitBoxByFrameRange161C 70:BB1A
; WHAT IT DOES: Gives the object a low, forward hit box while its frame is 7 to 13, else a tall one (Stage 0E's overlay).
; HOW: Two compares of the frame, four stores.
; Entry: X object. Exit: X kept; no caller reads more (it ends an object's handler).
HitBoxByFrameRange161C:
.a8
.i8
    lda OBJ_FRAME,x
    cmp #$07
    bcc @at0
    cmp #$0E
    bcs @at0
    lda #$F1
    sta OBJ_HITBOX_DX,x
    lda #$0D
    sta OBJ_HITBOX_DY,x
    lda #$10
    sta OBJ_HITBOX_HALF_W,x
    lda #$0B
    sta OBJ_HITBOX_HALF_H,x
    rts
@at0:
    stz OBJ_HITBOX_DX,x
    stz OBJ_HITBOX_DY,x
    lda #$0C
    sta OBJ_HITBOX_HALF_W,x
    lda #$16
    sta OBJ_HITBOX_HALF_H,x
    rts

