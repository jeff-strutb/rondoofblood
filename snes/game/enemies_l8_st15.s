; enemies_l8_st15: asm/rondo/object/enemies_l8_st15.s converted for the SA-1, every routine of the original. Conventions: snes/game/CONVENTIONS.md;
; the tables the routines read are the disc's, named by the @disc lines at the end and read when the program is built.
; The object table's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are 16-bit, reached by the slot doubled (Y, or X pushed and pulled back).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export LoadRecordThenRecordEventAtFifth, FlagThenHitsCompare, EnterState5WhenFlagged, LoadRecordStartTwoPieces
.export SetUpEntryFromLeft, StepListMoveXThenTurnUp, WaitForScreenByte2, CountDownThenSound84AndAppear
.export StepListFallAndSwing, CountDownThenLeaveRight, StepListFallThenMusicAgain, TurnTowardCenterOrWait
.export InsideCenterBand, FacingByX, StepListThenTurnAround, StepSideToSideWithCenterCheck, EdgeCodeByDirection
.export StepListThenCountDownToState4, PickNextPhaseFromTable, StepListThenLeapWithSound, FlyAndSagWithTwoLists
.export SoundEvery32Frames, StepListSlowDownThenPickRandom, PickRandomThenState3, StepListThenSoundAndSpawn
.export StepListThenBurstAtFrame14

.segment "CODE"
.a8
.i8


; @original LoadRecordThenRecordEventAtFifth 70:B0E3
; WHAT IT DOES: In state 0 loads the record and sets sprite set 7, frame $12 and the hit height $14. Later it steps
; the animation list at $B136; once the object has taken 5 hits it records its event, takes the kind of OBJ_START_ARG,
; sets OBJ_INVULN_TIMER $10, goes to state 0 and starts an object of type $9C from a free slot of $50 to $53 with the
; Y speed -$0600, moved once.
; HOW: LoadObjectRecord, StepObjectFrames, RecordObjectEvent, FindFreeSlotFrom50, StartObjectAtPlace, ApplyVelocityY
; with X and Y swapped. The 65816 form: the object's word fields by the slot doubled (16-bit accesses); animation lists are
; tables of this file, their pointers native addresses.
; The started object's OBJ_VY high byte alone is set to $FA and cleared again after the move (the low byte stays): 8-bit stores by that slot doubled (X pushed and pulled back; flags kept).
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
LoadRecordThenRecordEventAtFifth:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$07
    sta OBJ_SPRITE_SET,x
    lda #$12
    sta OBJ_FRAME,x
    lda #$14
    sta OBJ_HITBOX_HALF_H,x
    rts
@at0:
    rep #$20
.a16
    lda #.loword(AnimList_13_B136)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @LB135
    CALL VecRecordObjectEvent
    lda OBJ_START_ARG,x
    sta OBJ_KIND,x
    lda #$10
    sta OBJ_INVULN_TIMER,x
    stz OBJ_STATE,x
    CALL VecFindFreeSlotFrom50
    bcc @LB135
    lda #$9C
    CALL VecStartObjectAtPlace
    lda #$FA
    phx
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VY+1,x
    plx
    SXY_KEEP
    CALL VecApplyVelocityY
    php
    phx
    txa
    asl a
    tax
    stz OBJ_VY+1,x
    plx
    plp
    SXY_KEEP
@LB135:
    rts

; @original FlagThenHitsCompare 70:B1A9
; WHAT IT DOES: Tests bit 7 of OBJ_HIT_STATUS and, when it is clear, compares the hits taken with 5; nothing is
; stored.
; HOW: An AND and a compare.
; Entry: X object. Exit: the AND, or the compare.
FlagThenHitsCompare:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    bne @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
@at0:
    rts

; @original EnterState5WhenFlagged 70:B1B8
; WHAT IT DOES: When bit 7 of OBJ_HIT_STATUS is set and the state is below 5, sets the state 5 and OBJ_SUBSTATE 0.
; HOW: Two tests, two stores.
; Entry: X object. Exit: as the last instruction that ran. The stores ran in no script; the draft stops there.
EnterState5WhenFlagged:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @LB1CE
    lda OBJ_STATE,x
    cmp #$05
    bcs @LB1CE
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@LB1CE:
    rts

; @original LoadRecordStartTwoPieces 70:B1ED
; WHAT IT DOES: Loads the object's record, clears slots $11 and $12 and starts an object of type $26 in each at the
; object's place; OBJ_WORK_E $40.
; HOW: LoadObjectRecord, ClearObjectInY and StartObjectAtPlace twice, a store.
; Entry: X object. Exit: A $40, Y $12, C from the record.
LoadRecordStartTwoPieces:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy #$11
    CALL VecClearObjectInY
    lda #$26
    CALL VecStartObjectAtPlace
    iny
    CALL VecClearObjectInY
    lda #$26
    CALL VecStartObjectAtPlace
    lda #$40
    sta OBJ_WORK_E,x
    rts

; @original SetUpEntryFromLeft 70:B232
; WHAT IT DOES: Places the object at X $FFF0, Y $0030 with the speed X $00C0 and goes to the next OBJ_SUBSTATE.
; HOW: Stores and an INC. The 65816 form: the object's word fields by the slot doubled (16-bit accesses).
; OBJ_X, OBJ_Y and OBJ_VX are set by 16-bit stores ($FFF0, $0030, $00C0); A ends $C0 as the original's, N and Z are the INC's.
; Entry: X object. Exit: A $C0, N and Z from the new OBJ_SUBSTATE.
SetUpEntryFromLeft:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FFF0
    sta OBJ_X,y
    lda #$0030
    sta OBJ_Y,y
    lda #$00C0
    sta OBJ_VX,y
    sep #$20
.a8
    inc OBJ_SUBSTATE,x
    rts

; @original StepListMoveXThenTurnUp 70:B250
; WHAT IT DOES: Steps the animation list at $B289 and moves the object along X; once it is at X $0120 or more it takes
; frame 0, the speed X -$0400 and Y $0500, clears the animation and goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, ApplyVelocityX, two compares, stores, an INC. The 65816 form: the object's word fields by the
; slot doubled (16-bit accesses); animation lists are tables of this file, their pointers native addresses.
; OBJ_X is tested by its halves (high byte 1, low byte at least $20): 8-bit reads; OBJ_VX = $FC00 and OBJ_VY = $0500 are 16-bit stores (A, N, Z differ; INC sets N, Z and nothing reads A).
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListMoveXThenTurnUp:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_13_B289)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocityX
    txa
    asl a
    tay
    lda OBJ_X+1,y
    cmp #$01
    bne @at0
    lda OBJ_X,y
    cmp #$20
    bcc @at0
    stz OBJ_FRAME,x
    rep #$20
.a16
    lda #$FC00
    sta OBJ_VX,y
    lda #$0500
    sta OBJ_VY,y
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original WaitForScreenByte2 70:B296
; WHAT IT DOES: When the scroll byte ScrollXHiScreen is 2 sets OBJ_WORK_E $60 and goes to the next OBJ_SUBSTATE.
; HOW: A compare, a store, an INC.
; Entry: X object. Exit: the compare, or the new OBJ_SUBSTATE's N and Z (A $60).
WaitForScreenByte2:
.a8
.i8
    lda ScrollXHiScreen
    cmp #$02
    bne @at0
    lda #$60
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original CountDownThenSound84AndAppear 70:B2A6
; WHAT IT DOES: Counts OBJ_WORK_E down; at zero plays sound $84, places the object at X $0110, Y $0010 and goes to the
; next OBJ_SUBSTATE.
; HOW: A memory decrement, SoundCommand, stores, an INC. The 65816 form: the object's word fields by the slot doubled
; (16-bit accesses).
; OBJ_X = $0110 and OBJ_Y = $0010 are 16-bit stores (A differs, N and Z are the INC's).
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
CountDownThenSound84AndAppear:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$84
    CALL VecSoundCommand
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0110
    sta OBJ_X,y
    lda #$0010
    sta OBJ_Y,y
    sep #$20
.a8
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepListFallAndSwing 70:B2C6
; WHAT IT DOES: Steps the animation list at $B30B and moves the object; its X speed gains $0010 and its Y speed loses
; $0020 a frame; once its Y high byte is not 0 and its Y low byte is below $C0 it sets OBJ_WORK_E $40 and goes to the
; next OBJ_SUBSTATE.
; HOW: StepObjectFrames, ApplyVelocity, two 16-bit adds in memory, two tests. The 65816 form: the object's word fields
; by the slot doubled (16-bit accesses); animation lists are tables of this file, their pointers native addresses.
; OBJ_VX += $0010 and OBJ_VY -= $0020 are 16-bit add and subtract (nothing reads their flags: the next load sets N, Z, and C is set again by the CMP); OBJ_Y is tested by its halves: 8-bit.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListFallAndSwing:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_13_B30B)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    txa
    asl a
    tay
    rep #$20
.a16
    clc
    lda OBJ_VX,y
    adc #$0010
    sta OBJ_VX,y
    sec
    lda OBJ_VY,y
    sbc #$0020
    sta OBJ_VY,y
    sep #$20
.a8
    lda OBJ_Y+1,y
    beq @at0
    lda OBJ_Y,y
    cmp #$C0
    bcs @at0
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original CountDownThenLeaveRight 70:B316
; WHAT IT DOES: Counts OBJ_WORK_E down; at zero sets OBJ_HITBOX_ON 2, places the object at X $00F0, gives it the speed
; X -$00E0 and Y $0200, clears the animation and goes to the next OBJ_SUBSTATE.
; HOW: A memory decrement, stores, an INC. The 65816 form: the object's word fields by the slot doubled (16-bit accesses).
; OBJ_X = $00F0, OBJ_VX = $FF20 and OBJ_VY = $0200 are 16-bit stores (A, N, Z differ; INC sets N, Z, nothing reads A).
; Entry: X object. Exit: as the last instruction that ran.
CountDownThenLeaveRight:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$00F0
    sta OBJ_X,y
    lda #$FF20
    sta OBJ_VX,y
    lda #$0200
    sta OBJ_VY,y
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepListFallThenMusicAgain 70:B344
; WHAT IT DOES: Plays the sound every 32 frames (SoundEvery32Frames), steps the animation list at $B375 and moves;
; once the Y high byte is 0 and the Y low byte is $40 or more it clears bits 3 and 4 of zField8E, plays the track
; again (CdPlayAgain), sets bit 2 of zField8E, goes to the next state and clears OBJ_SUBSTATE.
; HOW: SoundEvery32Frames, StepObjectFrames, ApplyVelocity, RMW of zField8E, CdPlayAgain. The 65816 form: the object's
; word fields by the slot doubled (16-bit accesses); animation lists are tables of this file, their pointers native
; addresses.
; OBJ_Y is tested by its halves (high byte zero, low byte at least $40): 8-bit reads.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListFallThenMusicAgain:
.a8
.i8
    jsr SoundEvery32Frames
    rep #$20
.a16
    lda #.loword(AnimList_13_B375)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @at0
    lda OBJ_Y,y
    cmp #$40
    bcc @at0
    RMB_KEEP 3, <zField8E
    RMB_KEEP 4, <zField8E
    CALL VecCdPlayAgain
    lda <zField8E
    ora #$04
    sta <zField8E
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original TurnTowardCenterOrWait 70:B3A1
; WHAT IT DOES: Clears the animation, goes to the next OBJ_SUBSTATE, sets OBJ_WORK_E to 2 to 5 at random and
; OBJ_WORK_H to 0 or 1 by whether it is outside the center band; when the object's facing already matches FacingByX
; goes on once more.
; HOW: NextRandom, InsideCenterBand, FacingByX, a ROL, a compare.
; Entry: X object. Exit: as the last instruction that ran.
TurnTowardCenterOrWait:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    CALL VecNextRandom
    and #$03
    clc
    adc #$02
    sta OBJ_WORK_E,x
    jsr InsideCenterBand
    rol a
    and #$01
    sta OBJ_WORK_H,x
    jsr FacingByX
    cmp OBJ_FACING_LEFT,x
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original InsideCenterBand 70:B3CA
; WHAT IT DOES: Says whether the object's X is inside the band from $0038 to $00C7 on the first screen: C 0 when it
; is, C 1 when not.
; HOW: A test of the high byte and two compares. The 65816 form: the object's word fields by the slot doubled (16-bit accesses).
; OBJ_X is tested by its halves (high byte zero, low byte $38 to $C7): 8-bit reads by the slot doubled in Y (Y kept). A, N, Z are not read by the two callers (only C), so the PLY's N, Z are not undone.
; Entry: X object. Exit: C 0 inside, 1 outside; A and N, Z from the last load or compare.
InsideCenterBand:
.a8
.i8
    phy
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne @LB3DC
    lda OBJ_X,y
    cmp #$38
    bcc @LB3DC
    cmp #$C8
    bcs @LB3DC
    ply
    clc
    rts
@LB3DC:
    ply
    sec
    rts

; @original FacingByX 70:B3DE
; WHAT IT DOES: A 1 when the object's X (first screen) is below $80, a 0 when it is $80 or more; off the first screen
; it gives the side of the player's bit 0 instead.
; HOW: Two ROLs and an EOR on the X low byte, or SideOfPlayer and an AND. The 65816 form: the object's word fields by
; the slot doubled (16-bit accesses).
; OBJ_X's high byte is tested for zero and its low byte rotated for bit 6: 8-bit reads by the slot doubled in Y (Y kept; C after the two ROLs is bit 6, as the original).
; Entry: X object, C kept into the first ROL. Exit: A the answer; C bit 6 of the X low byte on the first screen.
FacingByX:
.a8
.i8
    phy
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne @LB3ED
    lda OBJ_X,y
    ply
    rol a
    rol a
    and #$01
    eor #$01
    rts
@LB3ED:
    ply
    CALL VecSideOfPlayer
    and #$01
    rts

; @original StepListThenTurnAround 70:B3F3
; WHAT IT DOES: Steps the animation list at $B411; when it ends sets frame 5, turns the object round and goes to the
; next OBJ_SUBSTATE.
; HOW: StepObjectFrames, a store, an EOR, an INC. The 65816 form: animation lists are tables of this file, their
; pointers native addresses.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListThenTurnAround:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_13_B411)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_FACING_LEFT,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepSideToSideWithCenterCheck 70:B41C
; WHAT IT DOES: Sets the X speed from a table at $B462 by the object's facing and moves along X while it steps the
; animation list at $B375; when the list ends it asks EdgeCodeByDirection: 0 leaves it, 1 sets OBJ_WORK_E 1 and
; advances OBJ_SUBSTATE (and once more when the side of the player matches the facing), 2 counts OBJ_WORK_E down
; first.
; HOW: Table reads, ApplyVelocityX, StepObjectFrames, EdgeCodeByDirection, SideOfPlayer. The 65816 form: the object's
; word fields by the slot doubled (16-bit accesses); animation lists are tables of this file, their pointers native
; addresses; tables read from the disc (@disc).
; OBJ_VX gets the one table byte in both halves (as the original) by one 16-bit store: XBA puts the byte in A's high half; the slot doubled by LDY SlotDoubled,X leaves A alone.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepSideToSideWithCenterCheck:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    lda StepSideToSideWithCenterCheckVxHi,y
    xba
    lda StepSideToSideWithCenterCheckVxHi,y
    ldy SlotDoubled,x
    rep #$20
.a16
    sta OBJ_VX,y
    sep #$20
.a8
    CALL VecApplyVelocityX
    rep #$20
.a16
    lda #.loword(AnimList_13_B375)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    jsr EdgeCodeByDirection
    beq @at0
    cmp #$01
    beq @at1
    dec OBJ_WORK_E,x
    bne @at0
@at1:
    lda #$01
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
    CALL VecSideOfPlayer
    and #$01
    cmp OBJ_FACING_LEFT,x
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original EdgeCodeByDirection 70:B465
; WHAT IT DOES: Gives 2 when the object is inside the center band (InsideCenterBand says C 0), else 1 when OBJ_WORK_H
; is 0 and 0 when it is not.
; HOW: A load and a call to InsideCenterBand, a load of the answer.
; Entry: X object. Exit: A the answer, N and Z as the load. The arm for OBJ_WORK_H not 0 outside the band ran in no
; script.
EdgeCodeByDirection:
.a8
.i8
    lda OBJ_WORK_H,x
    beq @at0
    jsr InsideCenterBand
    bcs @at1
    lda #$02
    rts
@at1:
    CLA_KEEP
    rts
@at0:
    jsr InsideCenterBand
    bcs @at2
    lda #$02
    rts
@at2:
    lda #$01
    rts

; @original StepListThenCountDownToState4 70:B49D
; WHAT IT DOES: Steps the animation list at $B375; when it ends counts OBJ_WORK_E down and at zero goes to state 4
; with OBJ_SUBSTATE 0.
; HOW: StepObjectFrames, a memory decrement, two stores. The 65816 form: animation lists are tables of this file,
; their pointers native addresses.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListThenCountDownToState4:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_13_B375)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    dec OBJ_WORK_E,x
    bne @at0
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original PickNextPhaseFromTable 70:B4D6
; WHAT IT DOES: Clears the animation and sets OBJ_SUBSTATE from the table at $B4EC by the low three bits of
; OBJ_WORK_F, then advances OBJ_WORK_F.
; HOW: Stores, a table read, an INC. The 65816 form: tables read from the disc (@disc).
; Entry: X object. Exit: A the table byte, Y the index, N and Z from the new OBJ_WORK_F.
PickNextPhaseFromTable:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_WORK_F,x
    and #$07
    tay
    lda PickNextPhaseFromTableSubstate,y
    sta OBJ_SUBSTATE,x
    inc OBJ_WORK_F,x
    rts

; @original StepListThenLeapWithSound 70:B4F4
; WHAT IT DOES: Steps the animation list at $B525; when it ends plays sound $85 and gives the object a leap: the X
; speed from the table at $B532 by its facing and the Y speed $0600; goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, SoundCommand, table reads, stores, an INC. The 65816 form: the object's word fields by the
; slot doubled (16-bit accesses); animation lists are tables of this file, their pointers native addresses; tables read
; from the disc (@disc).
; OBJ_VX is one table word copied by 16-bit load and store, OBJ_VY = $0600 one 16-bit store (X doubled, pushed and pulled back).
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListThenLeapWithSound:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_13_B525)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$85
    CALL VecSoundCommand
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda StepListThenLeapWithSoundVxLo,y
    sta OBJ_VX,x
    lda #$0600
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original FlyAndSagWithTwoLists 70:B536
; WHAT IT DOES: Clears OBJ_WORK_C and steps one of two animation lists (at $B575, by the sign of the Y speed) while
; moving; the Y speed loses $0030 a frame; when it is negative and the Y low byte is below $78 sets OBJ_WORK_C 2 and
; goes to the next OBJ_SUBSTATE.
; HOW: A store, two ROLs, a table read, StepObjectFrames, ApplyVelocity, a 16-bit subtract in memory, a compare. The
; 65816 form: the object's word fields by the slot doubled (16-bit accesses); tables read from the disc (@disc).
; OBJ_VY's sign bit (two ROLs of the word) picks the list, whose pointer is one table word copied to zTemp10-11; OBJ_VY -= $0030 is one 16-bit subtract (N as the original, kept by SEP for BPL; Z, A differ and are not read); OBJ_Y's low byte alone is compared: 8-bit.
; Entry: X object. Exit: as the last instruction that ran.
FlyAndSagWithTwoLists:
.a8
.i8
    stz OBJ_WORK_C,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    rol a
    rol a
    and #$0001
    asl a
    tay
    lda FlyAndSagWithTwoListsListPointer,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    txa
    asl a
    tay
    rep #$20
.a16
    sec
    lda OBJ_VY,y
    sbc #$0030
    sta OBJ_VY,y
    sep #$20
.a8
    bpl @at0
    lda OBJ_Y,y
    cmp #$78
    bcs @at0
    lda #$02
    sta OBJ_WORK_C,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SoundEvery32Frames 70:B58D
; WHAT IT DOES: When the low five bits of OBJ_WORK_D are 0 plays sound $29.
; HOW: An AND, SoundCommand.
; Entry: X object, Y kept for the sound. Exit: the AND, or the sound call's.
SoundEvery32Frames:
.a8
.i8
    lda OBJ_WORK_D,x
    and #$1F
    bne @at0
    lda #$29
    CALL VecSoundCommand
@at0:
    rts

; @original StepListSlowDownThenPickRandom 70:B59A
; WHAT IT DOES: Steps the animation list at $B580 and moves the object; every eighth frame of OBJ_WORK_D halves its
; speed and, once both speed bytes are 0 or both $FF, goes on to PickRandomThenState3.
; HOW: StepObjectFrames, ApplyVelocity, HalveObjectVelocity, tests of OBJ_VY_HI and OBJ_VY_LO. The 65816 form: the
; object's word fields by the slot doubled (16-bit accesses); animation lists are tables of this file, their pointers
; native addresses.
; OBJ_VY is tested as a word: zero (one 16-bit load, Z the whole word's, kept by SEP for BEQ) and $FFFF (16-bit compare, equality: the same branch). A differs (the original's is the AND of the two bytes); nothing reads it.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListSlowDownThenPickRandom:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_13_B580)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    lda OBJ_WORK_D,x
    and #$07
    beq :+
    rts
:
    CALL HalveObjectVelocity
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    sep #$20
.a8
    beq PickRandomThenState3
    rep #$20
.a16
    lda OBJ_VY,y
    cmp #$FFFF
    sep #$20
.a8
    beq :+
    rts
:

; @original PickRandomThenState3 70:B5C4
; WHAT IT DOES: Takes a random number (kept in Y as 0 to 3), clears OBJ_SUBSTATE and the animation and goes to state
; 3.
; HOW: NextRandom, an AND, stores.
; Entry: X object. Exit: A 3, Y the random number masked, C and V from NextRandom.
PickRandomThenState3:
.a8
.i8
    CALL VecNextRandom
    and #$03
    tay
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    rts

; @original StepListThenSoundAndSpawn 70:B5EE
; WHAT IT DOES: Steps the animation list at $B62B; when it ends goes to PickRandomThenState3; when the graphic changes
; at animation step $0A plays sound $2A; from step $0A on, every fourth frame of OBJ_WORK_D, starts an object of type
; $25 in a free slot of $20 to $3F facing as this one.
; HOW: StepObjectFrames, SoundCommand, FindFreeSlotFrom20, StartObjectAtPlace. The 65816 form: animation lists are
; tables of this file, their pointers native addresses.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListThenSoundAndSpawn:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_13_B62B)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    jmp PickRandomThenState3
@at0:
    bcc @at1
    lda OBJ_ANIM_STEP,x
    cmp #$0A
    bne @at1
    lda #$2A
    CALL VecSoundCommand
@at1:
    lda OBJ_ANIM_STEP,x
    cmp #$0A
    bcc @at2
    lda OBJ_WORK_D,x
    and #$03
    bne @at2
    CALL VecFindFreeSlotFrom20
    bcc @at2
    lda #$25
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
@at2:
    rts

; @original StepListThenBurstAtFrame14 70:B648
; WHAT IT DOES: Steps the animation list at $B675; when it ends goes to PickRandomThenState3; when the graphic changes
; and the frame is $14 plays sound $86 and starts an object of type $28 in slot $13 facing as this one.
; HOW: StepObjectFrames, SoundCommand, StartObjectAtPlace. The 65816 form: animation lists are tables of this file,
; their pointers native addresses.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListThenBurstAtFrame14:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_13_B675)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$14
    bne @at1
    lda #$86
    CALL VecSoundCommand
    ldy #$13
    lda #$28
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    rts
@at0:
    jmp PickRandomThenState3
@at1:
    rts

; ---- The disc's tables this file reads (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 19
; @disc bytes StepSideToSideWithCenterCheckVxHi 70:B462 3
; @disc bytes PickNextPhaseFromTableSubstate 70:B4EC 8
; @disc bytes StepListThenLeapWithSoundVxLo 70:B532 4
; @disc ptrs FlyAndSagWithTwoListsListPointer 70:B575 2
; @disc bytes AnimList_13_B136 70:B136 9
; @disc bytes AnimList_13_B289 70:B289 13
; @disc bytes AnimList_13_B30B 70:B30B 11
; @disc bytes AnimList_13_B375 70:B375 13
; @disc bytes AnimList_13_B411 70:B411 11
; @disc bytes AnimList_13_B525 70:B525 13
; @disc bytes AnimList_13_B580 70:B580 13
; @disc bytes AnimList_13_B62B 70:B62B 29
; @disc bytes AnimList_13_B675 70:B675 11
; @disc bytes AnimList_13_B579 70:B579 7

; Twice the slot, for the word fields of the object table where A and C must stay (LDY SlotDoubled,X).
SlotDoubled:
    .byte $00,$02,$04,$06,$08,$0A,$0C,$0E,$10,$12,$14,$16,$18,$1A,$1C,$1E
    .byte $20,$22,$24,$26,$28,$2A,$2C,$2E,$30,$32,$34,$36,$38,$3A,$3C,$3E
    .byte $40,$42,$44,$46,$48,$4A,$4C,$4E,$50,$52,$54,$56,$58,$5A,$5C,$5E
    .byte $60,$62,$64,$66,$68,$6A,$6C,$6E,$70,$72,$74,$76,$78,$7A,$7C,$7E
    .byte $80,$82,$84,$86,$88,$8A,$8C,$8E,$90,$92,$94,$96,$98,$9A,$9C,$9E
    .byte $A0,$A2,$A4,$A6,$A8,$AA,$AC,$AE
