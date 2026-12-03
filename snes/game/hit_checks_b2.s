; What objects do on being hit, in the stage overlays' own routines (third part): asm/rondo/object/hit_checks_b2.s converted for the
; SA-1. The tables are the disc's, read at build time.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
; The object-table words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollX, ...) are reached by the slot doubled, 16-bit where the original
; carries or sets both bytes, 8-bit where it reads or sets one byte alone.

.p816
.include "state.inc"

.export ToState6WhenHitOrAway0EBC, HitBecomesKind38_0EBD, KeepNearScreen13FC, ToState4WhenSlot16Marked13FC
.export HitBoxByFrameRange13FC, StartByPlayerSide161D, HitStopToState5_161D, FaceThePlayerEvery8_161D
.export HalveWhenHit161D, HitStopAndClearNext161D, CountStateWhenHit18DB

.segment "CODE"
.a8
.i8




; @original ToState6WhenHitOrAway0EBC 70:BDFF
; WHAT IT DOES: To state 6 once hit, or off the screen's height: Y high positive with Y low from $80, or negative with Y low
; under $80 (Stage 09's overlay).
; HOW: The tests and stores in turn.
; OBJ_Y's high byte (zero, sign) and low byte (sign) are tested one at a time: 8-bit reads by the slot doubled in Y.
; Entry: X object. Exit: as the last test or load left them; X kept.
ToState6WhenHitOrAway0EBC:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    bne @at0
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    beq @at1
    bmi @at2
    lda OBJ_Y,y
    bpl @at1
    bra @at0
@at2:
    lda OBJ_Y,y
    bmi @at1
@at0:
    lda #$06
    sta OBJ_STATE,x
@at1:
    rts

; @original HitBecomesKind38_0EBD 71:C248
; WHAT IT DOES: Once hit (Stage 09's overlay): the slot before records its event and is cleared; this one becomes kind $38 in
; state 6 and goes on at the routine loaded at $C97E.
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the routine at $C97E, or A 0 and Z when not hit; X kept.
HitBecomesKind38_0EBD:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    dex
    CALL VecRecordObjectEvent
    CALL VecClearObject
    inx
    lda #$38
    sta OBJ_KIND,x
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_FRAME,x
    JUMP CheckThenJump0EBE17E
@at0:
    rts

; @original KeepNearScreen13FC 70:B9EA
; WHAT IT DOES: Brings the object back to the screen next to the first one: an X or Y high byte of -2 becomes -1, of 2 becomes 1;
; one at a time (secret stage 0C's overlay).
; HOW: The tests and stores in turn.
; Only the high bytes of OBJ_X and OBJ_Y are compared with $FE and $02 and replaced by $FF and $01 (the low bytes stay): 8-bit accesses by the slot doubled in Y.
; Entry: X object. Exit: A the high byte or its new value, as the last compare; X kept.
KeepNearScreen13FC:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_X+1,y
    cmp #$FE
    bne @at0
    lda #$FF
    sta OBJ_X+1,y
    rts
@at0:
    cmp #$02
    bne @at1
    lda #$01
    sta OBJ_X+1,y
    rts
@at1:
    lda OBJ_Y+1,y
    cmp #$FE
    bne @at2
    lda #$FF
    sta OBJ_Y+1,y
    rts
@at2:
    cmp #$02
    bne @at3
    lda #$01
    sta OBJ_Y+1,y
@at3:
    rts

; @original ToState4WhenSlot16Marked13FC 70:BA18
; WHAT IT DOES: Under state 4, once bit 7 of slot $10's OBJ_HIT_STATUS is set: state 4, substate 0 (secret stage 0C's overlay).
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last test or load left them; X kept.
ToState4WhenSlot16Marked13FC:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$04
    bcs @at0
    lda OBJ_HIT_STATUS+16
    and #$80
    beq @at0
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original HitBoxByFrameRange13FC 70:BA2F
; WHAT IT DOES: A long hit box below the object while its frame is $44 to $47, else a small one (secret stage 0C's overlay).
; HOW: The tests and stores in turn.
; Entry: X object. Exit: A the last value stored, N and Z from it; C set only for frames from $48; X kept.
HitBoxByFrameRange13FC:
.a8
.i8
    lda OBJ_FRAME,x
    cmp #$44
    bcc @at0
    cmp #$48
    bcs @at0
    lda #$50
    sta OBJ_HITBOX_DY,x
    lda #$0C
    sta OBJ_HITBOX_HALF_W,x
    lda #$40
    sta OBJ_HITBOX_HALF_H,x
    rts
@at0:
    stz OBJ_HITBOX_DY,x
    lda #$08
    sta OBJ_HITBOX_HALF_W,x
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original StartByPlayerSide161D 71:C02A
; WHAT IT DOES: When the player is on the object's side (X low from $80 with OBJ_START_ARG 0, under $70 else) and the table at $C058
; allows its state: OBJ_WORK_M counted, the animation restarted, state 3 (Stage 0E's overlay).
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last test or load left them; X kept.
; StartByPlayerSide161DAllowed: by state: 0 leaves the object be
; @disc load scene 81
; @disc bytes StartByPlayerSide161DAllowed 71:C058 8
StartByPlayerSide161D:
.a8
.i8
    lda OBJ_START_ARG,x
    bne @at0
    lda OBJ_X
    cmp #$80
    bcc @at1
@at2:
    ldy OBJ_STATE,x
    lda StartByPlayerSide161DAllowed,y
    beq @at1
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_WORK_M,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts
@at0:
    lda OBJ_X
    cmp #$70
    bcc @at2
    rts

; @original HitStopToState5_161D 71:C060
; WHAT IT DOES: Under state 5, once hit (Stage 0E's overlay): no vertical speed, no hit box, state 5.
; HOW: The tests and stores in turn.
; OBJ_VY is cleared by one 16-bit STZ (X doubled, pushed and pulled back).
; Entry: X object. Exit: as the last test or load left them; X kept.
HitStopToState5_161D:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$05
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    stz OBJ_VY,x
    sep #$20
.a8
    plx
    stz OBJ_HITBOX_ON,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original FaceThePlayerEvery8_161D 71:C5CE
; WHAT IT DOES: Every eighth count of OBJ_WORK_F, in the states the table at $C5E8 marks, turns the object to the player
; (Stage 0E's overlay).
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last test or load left them; X kept.
; FaceThePlayerEvery8_161DTurns: by state: 0 does not turn
; @disc load scene 81
; @disc bytes FaceThePlayerEvery8_161DTurns 71:C5E8 16
FaceThePlayerEvery8_161D:
.a8
.i8
    lda OBJ_WORK_F,x
    and #$07
    bne @at0
    ldy OBJ_STATE,x
    lda FaceThePlayerEvery8_161DTurns,y
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    eor #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @original HalveWhenHit161D 71:C5F8
; WHAT IT DOES: Outside state 4, a hit of 5 or more halves OBJ_WORK_H (Stage 0E's overlay).
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last compare or the shift; X kept.
HalveWhenHit161D:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$04
    beq @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    lsr OBJ_WORK_H,x
@at0:
    rts

; @original HitStopAndClearNext161D 71:C60A
; WHAT IT DOES: Once hit, under state 5 (Stage 0E's overlay): the next slot cleared, the hit box off, the animation restarted,
; state 5.
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last test or load; Y the next slot when taken; X kept.
HitStopAndClearNext161D:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$05
    bcs @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original CountStateWhenHit18DB 70:B2C4
; WHAT IT DOES: Once hit, the object's state is counted on with substate 0 (Stage 10's overlay); C says whether.
; HOW: The tests and stores in turn.
; Entry: X object. Exit: C set when taken; N and Z from the new state, else A 0 and Z; X kept.
CountStateWhenHit18DB:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    sec
    rts
@at0:
    clc
    rts

