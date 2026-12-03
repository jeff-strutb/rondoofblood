; Object calls, calls_b28: asm/rondo/object/calls_b28.s converted for the SA-1 (7 routines).
.p816
.include "state.inc"
.export SparkPop0CAD, WalkByStateTurning0E0B, LungeFromList0E0B, BurstRow10CC, ListByWorkIStomp117E, FlickerIn12DB
.export SpitWhileList12DC, SpitWhileList12DC_03A

.segment "CODE"
.a8
.i8

; @original SparkPop0CAD 71:C066
; WHAT IT DOES: A spark thrown at random, rising until its list ends.
; HOW: The calls in turn. Converted: the words OBJ_VX/OBJ_VY the routine writes whole and the list pointer zTemp10-11 as 16-bit; a velocity's high byte stored alone as an 8-bit access by the slot doubled in Y or X; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 49 51
; @disc bytes Frames0CAD_0A3 71:C0A3 26
SparkPop0CAD:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FE00
    sta OBJ_VY,y
    sep #$20
    .a8
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(Frames0CAD_0A3)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at1
    JUMP VecClearObject
@at1:
    JUMP VecApplyVelocityY

; @original WalkByStateTurning0E0B 70:B29F
; WHAT IT DOES: Walks the state's list at OBJ_WORK_E's speed; on turning at a wall takes the next state from a table.
; HOW: The calls in turn. Converted: the words OBJ_VX/OBJ_VY the routine writes whole and the list pointer zTemp10-11 as 16-bit; a velocity's high byte stored alone as an 8-bit access by the slot doubled in Y or X; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 55 57
; @disc bytes Frames0E0B_2DE 70:B2DE 16
; @disc bytes Frames0E0B_2ED 70:B2ED 16
; @disc bytes WalkByStateTurning0E0BTurns 70:B2FC 6
; @disc bytes WalkByStateTurning0E0BSpeeds 70:B2FE 4
WalkByStateTurning0E0B:
.a8
.i8
    lda OBJ_STATE,x
    sec
    sbc #$04
    asl a
    tay
    rep #$20
    .a16
    lda WalkByStateTurning0E0BLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at0
    lda OBJ_WORK_E,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda WalkByStateTurning0E0BSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL WalkTurnOrStop0E0B
    bcc @at0
    lda OBJ_STATE,x
    sec
    sbc #$04
    tay
    lda WalkByStateTurning0E0BTurns,y
    sta OBJ_STATE,x
@at0:
    rts

; @original LungeFromList0E0B 70:B42E
; WHAT IT DOES: At frame $17 lunges (sounds $CD, $1F); at the list's end state 5.
; HOW: The calls in turn. Converted: the words OBJ_VX/OBJ_VY the routine writes whole and the list pointer zTemp10-11 as 16-bit; a velocity's high byte stored alone as an 8-bit access by the slot doubled in Y or X; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes LungeFromList0E0BSpeeds 70:B470 2
; @disc bytes Frames0E0B_463 70:B463 14
LungeFromList0E0B:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames0E0B_463)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$17
    bne @at1
    lda #$CD
    CALL VecSoundCommand
    lda #$1F
    CALL VecSoundCommand
    ldy OBJ_FACING_LEFT,x
    lda LungeFromList0E0BSpeeds,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    JUMP WalkTurnOrStop0E0B
@at0:
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original BurstRow10CC 70:BC99
; WHAT IT DOES: At step 2 shakes (raster stage 3) and starts six kind $2E objects; at the list's end substate 1.
; HOW: The calls in turn. Converted: the list pointer zTemp10-11 as one 16-bit store; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 67 69
; @disc bytes Frames10CC_4D6 70:BCD6 12
BurstRow10CC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames10CC_4D6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_ANIM_STEP,x
    cmp #$02
    bne @at1
    lda #$03
    sta <zRasterStage
    ldy #$13
@at2:
    CALL VecClearObjectInY
    lda #$2E
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda #$E5
    CALL VecSoundCommand
    iny
    cpy #$19
    bcc @at2
    rts
@at0:
    stz <zRasterStage
    lda #$01
    sta OBJ_SUBSTATE,x
@at1:
    rts

; @original ListByWorkIStomp117E 71:CC5E
; WHAT IT DOES: Runs the list OBJ_WORK_I picks, stomping (sound $1F) at two frames; at its end state 7 with a random wait.
; HOW: The calls in turn. Converted: the list pointer zTemp10-11 as one 16-bit store; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 11
; @disc bytes ListByWorkIStomp117EWaits 71:CC9B 62
; @disc bytes Frames117E_4BC 71:CCBC 30
; @disc bytes Frames117E_4A3 71:CCA3 26
ListByWorkIStomp117E:
.a8
.i8
    lda OBJ_WORK_I,x
    asl a
    tay
    rep #$20
    .a16
    lda ListByWorkIStomp117ELists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$26
    beq @at2
    cmp #$2D
    bne @at1
@at2:
    lda #$1F
    JUMP VecSoundCommand
@at0:
    lda OBJ_START_ARG,x
    bne @at1
    lda #$07
    sta OBJ_STATE,x
    CALL VecPlayerDistanceSum
    and #$03
    tay
    lda ListByWorkIStomp117EWaits,y
    sta OBJ_WORK_F,x
@at1:
    rts

; @original FlickerIn12DB 70:B45F
; WHAT IT DOES: Flickers in, showing more often as OBJ_WORK_E runs down; then hit-tested.
; HOW: The calls in turn. Converted: the list pointer zTemp10-11 as one 16-bit store; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 12
; @disc bytes FlickerIn12DBMasks 70:B49B 23
; @disc bytes Frames12DB_4A3 70:B4A3 16
FlickerIn12DB:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames12DB_4A3)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    beq @at0
    sta OBJ_WORK_G,x
@at0:
    stz OBJ_FRAME,x
    lda OBJ_WORK_E,x
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda OBJ_WORK_F,x
    and #$07
    and FlickerIn12DBMasks,y
    beq @at1
    lda OBJ_WORK_G,x
    sta OBJ_FRAME,x
@at1:
    dec OBJ_WORK_E,x
    bne @at2
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at2:
    rts

; @original SpitWhileList12DC 70:BD69
; WHAT IT DOES: Steers and runs the list, spitting kind $2F at frame $25; at its end state 2.
; HOW: The calls in turn. Converted: the list pointer zTemp10-11 as one 16-bit store; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames12DC_5A4 70:BDA4 12
SpitWhileList12DC:
.a8
.i8
    CALL SteerAndBob12DC
    CALL SpawnWhileEarly12DC
    rep #$20
    .a16
    lda #.loword(Frames12DC_5A4)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq SpitWhileList12DC_at0
    bcc SpitWhileList12DC_at1
    lda OBJ_FRAME,x
    cmp #$25
    bne SpitWhileList12DC_at1
    lda #$2E
    CALL VecSoundCommand
    ldy #$50
    CALL VecClearObjectInY
    lda #$2F
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    rts
SpitWhileList12DC_at0:
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
SpitWhileList12DC_at1:
SpitWhileList12DC_03A:
    rts

; Tables written from the disc (pointers to routines and lists of this file).
WalkByStateTurning0E0BLists:                    ; 70:B2DA, 2 pointers, written from the disc
    .addr Frames0E0B_2DE
    .addr Frames0E0B_2ED
ListByWorkIStomp117ELists:                    ; 71:CC9F, 2 pointers, written from the disc
    .addr Frames117E_4BC
    .addr Frames117E_4A3
