; enemies_l8_st22: asm/rondo/object/enemies_l8_st22.s converted for the SA-1, every routine of the original. Conventions: snes/game/CONVENTIONS.md;
; the tables the routines read are the disc's, named by the @disc lines at the end and read when the program is built.
; The object table's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are native 16-bit words reached by the slot doubled in Y (or in X where Y holds a table index).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export StepListThenStartFivePieces, StepListThenRunPhaseTable, OrbitCosineSineThenSettle, ResetOrbitAndAdvance
.export OrbitWithRisingSineThenSettle, ClearAnimationThenStepListByNumber, StepListByNumberTable
.export StartPieceABInFreeSlot, LoadRecordFrameByKindThenFall

.segment "CODE"
.a8
.i8


; @original StepListThenStartFivePieces 70:B45D
; WHAT IT DOES: Runs StepListByNumberTable; when the list ends starts objects of type $A9 in the slots $11 to $15
; (each cleared first) at the object's place, numbered 0 to 4 in OBJ_START_ARG, sets frame 2 and OBJ_WORK_E $C0 and
; goes to the next state.
; HOW: StepListByNumberTable, a loop of ClearObjectInY and StartObjectAtPlace, a counter in zTemp00.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListThenStartFivePieces:
.a8
.i8
    jsr StepListByNumberTable
    bne @LB487
    stz <zTemp00
    ldy #$11
@at0:
    CALL VecClearObjectInY
    lda #$A9
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_START_ARG,y
    inc <zTemp00
    iny
    cpy #$16
    bne @at0
    lda #$02
    sta OBJ_FRAME,x
    lda #$C0
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@LB487:
    rts

; @original StepListThenRunPhaseTable 70:B4C9
; WHAT IT DOES: Runs StepListByNumberTable and counts OBJ_WORK_F down; at zero tries StartPieceABInFreeSlot and, when
; it started one, keeps OBJ_SUBSTATE in OBJ_WORK_P, clears it, sets OBJ_WORK_E $40 and takes OBJ_WORK_F from
; OBJ_WORK_G. Then runs the code the table at $B501 names for OBJ_SUBSTATE (50B, 51C, 52F, 59E, 5B1).
; HOW: Two calls, a table of two bytes to zTemp00-01, a jump through them. The 65816 form: tables read from the disc
; (@disc); the jump through zTemp00 takes a native address from the code table.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: as the code jumped to; A the high byte, Y the doubled
; OBJ_SUBSTATE.
StepListThenRunPhaseTable:
.a8
.i8
    jsr StepListByNumberTable
    lda OBJ_WORK_F,x
    beq @LB4D6
    dec OBJ_WORK_F,x
    bne @at0
@LB4D6:
    jsr StartPieceABInFreeSlot
    bcc @at0
    lda OBJ_SUBSTATE,x
    sta OBJ_WORK_P,x
    stz OBJ_SUBSTATE,x
    lda #$40
    sta OBJ_WORK_E,x
    lda OBJ_WORK_G,x
    sta OBJ_WORK_F,x
@at0:
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda StepListThenRunPhaseTableWords,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original OrbitCosineSineThenSettle 70:B52F
; WHAT IT DOES: Moves the object on an ellipse: X speed from the cosine of OBJ_WORK_M scaled by $0120, Y speed from
; the sine scaled by $0050; turns OBJ_WORK_M on by -$0070 a frame (a 16-bit add with OBJ_WORK_L); when OBJ_WORK_M
; reaches $80 it is placed at Y $0040, X $B0 less the scroll and goes to the next OBJ_SUBSTATE.
; HOW: ScaleByCosine, ScaleBySine, ApplyVelocityX and Y, a 16-bit add in memory, two compares. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: as the last instruction that ran.
OrbitCosineSineThenSettle:
.a8
.i8
    rep #$20
.a16
    lda #$0120
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_M,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
.a16
    lda <SpriteFlipMask
    sta OBJ_VX,y
    sep #$20
.a8
    CALL VecApplyVelocityX
    rep #$20
.a16
    lda #$0050
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_M,x
    CALL VecScaleBySine
    txa
    asl a
    tay
    rep #$20
.a16
    lda <SpriteFlipMask
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocityY
    lda OBJ_WORK_M,x
    sta <zTemp00
    lda #$90
    clc
    adc OBJ_WORK_L,x
    sta OBJ_WORK_L,x
    lda #$FF
    adc OBJ_WORK_M,x
    sta OBJ_WORK_M,x
    cmp <zTemp00
    beq @at0
    cmp #$80
    bne @at0
    lda #$40
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_Y,y
    stz OBJ_Y_FRAC,x
    stz OBJ_WORK_L,x
    lda #$B0
    sec
    sbc ScrollX
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_X,y
    stz OBJ_X_FRAC,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ResetOrbitAndAdvance 70:B59E
; WHAT IT DOES: Clears OBJ_WORK_L, sets OBJ_WORK_M and OBJ_WORK_G $80 and goes to the next OBJ_SUBSTATE.
; HOW: Stores and an INC.
; Entry: X object. Exit: A $80, N and Z from the new OBJ_SUBSTATE.
ResetOrbitAndAdvance:
.a8
.i8
    lda #$00
    sta OBJ_WORK_L,x
    lda #$80
    sta OBJ_WORK_M,x
    lda #$80
    sta OBJ_WORK_G,x
    inc OBJ_SUBSTATE,x
    rts

; @original OrbitWithRisingSineThenSettle 70:B5B1
; WHAT IT DOES: As OrbitCosineSineThenSettle, but the Y speed comes from the sine of OBJ_WORK_N scaled by $0100, which
; turns on by $01C0 a frame; at $80 the object goes to OBJ_SUBSTATE 2.
; HOW: ScaleBySine, ScaleByCosine, ApplyVelocityY and X, two 16-bit adds in memory, two compares. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: as the last instruction that ran.
OrbitWithRisingSineThenSettle:
.a8
.i8
    rep #$20
.a16
    lda #$0100
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_N,x
    CALL VecScaleBySine
    txa
    asl a
    tay
    rep #$20
.a16
    lda <SpriteFlipMask
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocityY
    lda #$C0
    clc
    adc OBJ_WORK_O,x
    sta OBJ_WORK_O,x
    lda #$01
    adc OBJ_WORK_N,x
    sta OBJ_WORK_N,x
    rep #$20
.a16
    lda #$0120
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_M,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
.a16
    lda <SpriteFlipMask
    sta OBJ_VX,y
    sep #$20
.a8
    CALL VecApplyVelocityX
    lda OBJ_WORK_M,x
    sta <zTemp00
    lda #$90
    clc
    adc OBJ_WORK_L,x
    sta OBJ_WORK_L,x
    lda #$FF
    adc OBJ_WORK_M,x
    sta OBJ_WORK_M,x
    cmp <zTemp00
    beq @LB632
    cmp #$80
    bne @LB632
    lda #$40
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_Y,y
    stz OBJ_Y_FRAC,x
    stz OBJ_WORK_L,x
    lda #$B0
    sec
    sbc ScrollX
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_X,y
    stz OBJ_X_FRAC,x
    lda #$02
    sta OBJ_SUBSTATE,x
@LB632:
    rts

; @original ClearAnimationThenStepListByNumber 70:B70B
; WHAT IT DOES: Clears the animation step and timer and runs StepListByNumberTable.
; HOW: Two stores, running into the next routine.
; Entry: X object, Y kept unless the step sets it. Exit: as StepListByNumberTable.
ClearAnimationThenStepListByNumber:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x

; @original StepListByNumberTable 70:B711
; WHAT IT DOES: Steps the animation list that the table at $BA0A names for OBJ_WORK_D.
; HOW: A table read of two bytes into zTemp10-11, a tail jump into StepObjectFrames. The 65816 form: tables read from
; the disc (@disc).
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: the step.
StepListByNumberTable:
.a8
.i8
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
.a16
    lda StepListByNumberTableListPointer,y
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @original StartPieceABInFreeSlot 70:B723
; WHAT IT DOES: Starts an object of type $AB in a free slot of $30 to $3F at the object's place and says yes (C 1);
; with no free slot says no (C 0).
; HOW: FindFreeSlotFrom30, StartObjectAtPlace.
; Entry: X object. Exit: C 1 started, 0 none.
StartPieceABInFreeSlot:
.a8
.i8
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$AB
    CALL VecStartObjectAtPlace
    sec
@at0:
    rts

; @original LoadRecordFrameByKindThenFall 70:B72F
; WHAT IT DOES: In state 0 loads the record, sets sprite set 4 and takes the frame and OBJ_WORK_E from tables at $B76C
; and $B771 by OBJ_START_ARG. Later, while OBJ_WORK_E counts down, kind 4 sets bit 4 of zField8E and plays sound $FE
; at zero; at zero it moves in Y and falls.
; HOW: LoadObjectRecord, table reads, a memory decrement, SoundCommand, ApplyVelocityY, ApplyGravity. The 65816 form:
; tables read from the disc (@disc).
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
LoadRecordFrameByKindThenFall:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$04
    sta OBJ_SPRITE_SET,x
    ldy OBJ_START_ARG,x
    lda LoadRecordFrameByKindThenFallFrame,y
    sta OBJ_FRAME,x
    lda LoadRecordFrameByKindThenFallWorkE,y
    sta OBJ_WORK_E,x
    rts
@at0:
    lda OBJ_WORK_E,x
    beq @LB765
    dec OBJ_WORK_E,x
    bne @at1
    lda OBJ_START_ARG,x
    cmp #$04
    bne @at1
    SMB_KEEP 4, <zField8E
    lda #$FE
    CALL VecSoundCommand
@at1:
    rts
@LB765:
    CALL VecApplyVelocityY
    CALL VecApplyGravity
    rts

; ---- The disc's tables this file reads (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 26
; @disc code StepListThenRunPhaseTableWords 70:B501 5
; @disc ptrs StepListByNumberTableListPointer 70:BA0A 7
; @disc bytes LoadRecordFrameByKindThenFallFrame 70:B76C 10
; @disc bytes LoadRecordFrameByKindThenFallWorkE 70:B771 5
; @disc bytes AnimList_1A_BA18 70:BA18 241
; @disc bytes AnimList_1A_BA90 70:BA90 121
; @disc bytes AnimList_1A_BB09 70:BB09 23
; @disc bytes AnimList_1A_BB20 70:BB20 63
; @disc bytes AnimList_1A_BB5F 70:BB5F 15
; @disc bytes AnimList_1A_BB6E 70:BB6E 27
; @disc bytes AnimList_1A_BB89 70:BB89 19
