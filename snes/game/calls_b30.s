; Object calls, calls_b30: asm/rondo/object/calls_b30.s converted for the SA-1 (7 routines).
.p816
.include "state.inc"
.export OpenArenaWithRaster0E0B, WeightPlatform0EBA, BellStruck0EBB, HoldAndSwallow101D, ArmedPace10CC, SinkThenTurn18DB
.export BubbleAtRandom18DD

.segment "CODE"
.a8
.i8




; @original OpenArenaWithRaster0E0B 70:B11E
; WHAT IT DOES: OpenArena0E0B with raster effect $0B in A: the entry two bytes before it.
; HOW: The calls in turn.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
OpenArenaWithRaster0E0B:
.a8
.i8
    lda #$0B

; @original WeightPlatform0EBA 70:AF5C
; WHAT IT DOES: Falls to the line its argument gives; stepped on there, dips.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; OBJ_Y's low byte alone is copied and compared (8-bit); OBJ_VY = $01C0 is one 16-bit store; Y is doubled where used (the calls in between may change it).
; Entry: X object. Exit: no caller reads a register after it.
WeightPlatform0EBA:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$06
    sta OBJ_FRAME,x
    txa
    asl a
    tay
    lda OBJ_Y,y
    sta OBJ_WORK_E,x
    rts
@at0:
    lda OBJ_START_ARG,x
    CALL FallToLineInA0EBA
    lda #$18
    sta <zTemp08
    lda #$1D
    sta <zTemp09
    CALL ContactWithPlayer
    bcc @at1
    lda OBJ_WORK_D,x
    bne @at2
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp OBJ_START_ARG,x
    bne @at2
    rep #$20
.a16
    lda #$01C0
    sta OBJ_VY,y
    sep #$20
.a8
@at2:
    lda #$01
    sta OBJ_WORK_D,x
    rts
@at1:
    stz OBJ_WORK_D,x
    rts

; @original BellStruck0EBB 70:B014
; WHAT IT DOES: A bell: a hard hit rings it (sound $3A) and records it; $C0 counts on, the state counts on.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Only OBJ_VY's low byte is set (the high byte stays), so it is an 8-bit store by the slot doubled in Y.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
BellStruck0EBB:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$20
    sta OBJ_VY,y
    rts
@at0:
    dec a
    bne @at1
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at2
    lda #$3A
    CALL VecSoundCommand
    CALL VecRecordObjectEvent
    lda #$C0
    sta OBJ_WORK_D,x
    ldy OBJ_START_ARG,x
    lda OBJ_KIND,y
    cmp #$A1
    bne @at3
    lda OBJ_STATE,y
    cmp #$02
    bcc @at3
    lda #$14
    sta StageVramBuffer+2
    lda #$CC
    CALL VecSoundCommand
@at3:
    inc OBJ_STATE,x
@at2:
    rts
@at1:
    dec a
    bne @at2
    dec OBJ_WORK_D,x
    beq @at3
    JUMP VecApplyVelocityY

; @original HoldAndSwallow101D 71:C647
; WHAT IT DOES: Holds the player hidden at its place; at step 19 starts nine kind $BE objects and drops the player below.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Slot 0's OBJ_Y = $0180 is one 16-bit store (A, N, Z differ; the routine returns).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 10
; @disc bytes Frames101D_695 71:C695 66
HoldAndSwallow101D:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    stz OBJ_FRAME
    lda #$02
    sta PlayerStartPose
    lda #$03
    sta OBJ_WORK_E
    stz OBJ_WORK_F
    ldy #$00
    CALL VecCopyObjectPlace
    rep #$20
.a16
    lda #.loword(Frames101D_695)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at1
    bcc @at0
    lda OBJ_ANIM_STEP,x
    cmp #$13
    bne @at0
    ldy #$10
@at2:
    CALL VecClearObjectInY
    lda #$BE
    CALL VecStartObjectAtPlace
    iny
    cpy #$19
    bcc @at2
    rep #$20
.a16
    lda #$0180
    sta OBJ_Y
    sep #$20
.a8
    rts
@at1:
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ArmedPace10CC 70:BA1C
; WHAT IT DOES: Paces toward the player, readying an attack when it can (sound $46) or every $60 counts.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc load scene 5 0 67 69
; @disc bytes Frames10CC_26A 70:BA6A 10
ArmedPace10CC:
.a8
.i8
    lda OBJ_WORK_F,x
    bne @at0
    lda #$60
    sta OBJ_WORK_F,x
    lda #$08
    sta OBJ_SUBSTATE,x
    rts
@at0:
    dec OBJ_WORK_F,x
    CALL Slot18HitIs6Or9_10CC
    bcc @at1
    lda #$46
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$07
    sta OBJ_SUBSTATE,x
    rts
@at1:
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at2
    inc OBJ_SUBSTATE,x
    rts
@at2:
    CALL SpawnEvery48_10CC
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
.a16
    lda #.loword(Frames10CC_26A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL SlideWithCosine10CC
    rts

; @original SinkThenTurn18DB 70:B648
; WHAT IT DOES: Sinks to Y $78 while its list runs; then allows the player to be, faces the player and goes on.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; OBJ_VY += $000C is one 16-bit add; OBJ_Y is tested and set by its halves (high byte zero, low byte at least $78, then $78): 8-bit.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 16
; @disc bytes Frames18DB_695 70:B695 22
SinkThenTurn18DB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames18DB_695)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at0
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    rep #$20
.a16
    clc
    lda OBJ_VY,y
    adc #$000C
    sta OBJ_VY,y
    sep #$20
.a8
    lda OBJ_Y+1,y
    bne @at1
    lda OBJ_Y,y
    cmp #$78
    bcc @at1
    lda #$78
    sta OBJ_Y,y
@at1:
    rts
@at0:
    lda <zField8E
    ora #$04
    sta <zField8E
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda #$20
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original BubbleAtRandom18DD 71:C0D1
; WHAT IT DOES: A bubble at a random spot with one of four lists, gone when it ends.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; OBJ_Y = $0078 and OBJ_X = the random byte (zero-extended, high byte zero as the original's clear) are 16-bit stores; the list pointer is one table word copied to zTemp10-11 (16-bit).
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames18DD_125 71:C125 6
; @disc bytes Frames18DD_12A 71:C12A 6
; @disc bytes Frames18DD_12F 71:C12F 6
BubbleAtRandom18DD:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    CALL VecNextRandom
    and #$03
    sta OBJ_START_ARG,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0078
    sta OBJ_Y,y
    sep #$20
.a8
    CALL VecNextRandom
    and #$1F
    sta <zTemp00
    CALL VecNextRandom
    sec
    sbc <zTemp00
    clc
    adc #$10
    txa
    asl a
    tay
    rep #$20
.a16
    and #$00FF
    sta OBJ_X,y
    sep #$20
.a8
    rts
@at0:
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
.a16
    lda BubbleAtRandom18DDLists,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at1
    JUMP VecClearObject
@at1:
    rts

; Tables written from the disc (pointers to routines and lists of this file).
BubbleAtRandom18DDLists:                    ; 71:C11D, 4 pointers, written from the disc
    .addr Frames18DD_125
    .addr Frames18DD_12A
    .addr Frames18DD_12A
    .addr Frames18DD_12F
