; enemies_l8_st25: asm/rondo/object/enemies_l8_st25.s converted for the SA-1, every routine of the original. Conventions: snes/game/CONVENTIONS.md;
; the tables the routines read are the disc's, named by the @disc lines at the end and read when the program is built.
; The object table's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are native 16-bit words reached by the slot doubled in Y (or in X where Y holds a table index).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export StepListByPhaseThenLand, SpawnFlashingPieceWhenRising, CountDownThenClearOnTimer, FlashWhenHurtThenSound
.export EnterState0EWhenFlagged, LoadRecordFrame24, StartTimerWhenSlot10Ready, StepListThenStartPieceAndWalk
.export HurtOnceThenAnswerYes, StartLeapWhenHurtAnswerYes, ClearAnimationThenStepListC585, StepListByNumberTableC585
.export ToggleFacing, LoadRecordOrBurstWhenFlagged

.segment "CODE"
.a8
.i8


; @original StepListByPhaseThenLand 71:CF68
; WHAT IT DOES: Steps the animation list that the table at $CFA7 names for OBJ_WORK_F and asks StopOnLanding with a
; probe height of 8; while it falls the Y speed loses $0014 a frame; on landing it clears the animation, sets frame
; $45 and OBJ_WORK_E 8 and goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, StopOnLanding, a 16-bit subtract in memory, stores, an INC.; tables read from the disc (@disc).
; Entry: X object, Y the probe's column unless the step sets it, C passed on. Exit: the mover's registers, then the
; landing's or the subtract's.
StepListByPhaseThenLand:
.a8
.i8
    lda OBJ_WORK_F,x
    asl a
    tay
    rep #$20
.a16
    lda StepListByPhaseThenLandListPointer,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda #$08
    CALL VecStopOnLanding
    bcs @at0
    txa
    asl a
    tay
    rep #$20
.a16
    sec
    lda OBJ_VY,y
    sbc #$0014
    sta OBJ_VY,y
    sep #$20
.a8
    rts
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$45
    sta OBJ_FRAME,x
    lda #$08
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
    rts

; @original SpawnFlashingPieceWhenRising 70:B8D5
; WHAT IT DOES: A rising object (Y speed high bit clear) shows flash flags $10; every fourth frame it starts an object
; of type $9B in a free slot of $20 to $3F, with Y speed $0800 (moved once) and an X speed from the table at $B90D by
; its own OBJ_START_ARG (moved once) and flash flags $10.
; HOW: A test, TST of the wave counter, FindFreeSlotFrom20, StartObjectAtPlace, ApplyVelocityY and X with X and Y
; swapped.; tables read from the disc
; (@disc).
; Entry: X object. Exit: as the last instruction that ran.
SpawnFlashingPieceWhenRising:
.a8
.i8
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_VY+1,y
    YKEEP
    bmi @at0
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    TST_KEEP $03, <zWaveCounter
    bne @at0
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$9B
    CALL VecStartObjectAtPlace
    SXY_KEEP
    lda #$08
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocityY
    phy
    lda OBJ_START_ARG,y
    tay
    lda SpawnFlashingPieceWhenRisingVxHi,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    CALL VecApplyVelocityX
    ply
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    SXY_KEEP
@at0:
    rts

; @original CountDownThenClearOnTimer 70:B911
; WHAT IT DOES: Counts OBJ_WORK_E down; at zero clears the object.
; HOW: A memory decrement and a tail jump into ClearObject.
; Entry: X object. Exit: the decrement's N and Z.
CountDownThenClearOnTimer:
.a8
.i8
    dec OBJ_WORK_E,x
    beq :+
    rts
:
    JUMP VecClearObject

; @original FlashWhenHurtThenSound 70:BBF0
; WHAT IT DOES: Unless bit 7 of OBJ_HIT_STATUS is set, in the states the table at $BBB0 marks it clears its flash
; flags, sets them $10 when OBJ_INVULN_TIMER is not 0, copies OBJ_HEALTH to slot $10's, and at 5 hits plays sound $D6,
; doubles OBJ_INVULN_TIMER twice, goes to state $0D and clears OBJ_SUBSTATE.
; HOW: Tests, a table read by the state, stores, SoundCommand, two ASLs in memory. The 65816 form: tables read from
; the disc (@disc).
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran. The arm past the table test ran in no
; script; the draft stops there.
FlashWhenHurtThenSound:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    bne @at0
    ldy OBJ_STATE,x
    lda FlashWhenHurtThenSoundTable,y
    beq @at0
    stz OBJ_SPRITE_ATTR,x
    lda OBJ_INVULN_TIMER,x
    beq @LBC0C
    lda #$10
    sta OBJ_SPRITE_ATTR,x
@LBC0C:
    lda OBJ_HEALTH,x
    sta OBJ_HEALTH+16
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    lda #$D6
    CALL VecSoundCommand
    asl OBJ_INVULN_TIMER,x
    asl OBJ_INVULN_TIMER,x
    lda #$0D
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original EnterState0EWhenFlagged 70:BC2D
; WHAT IT DOES: When bit 7 of OBJ_HIT_STATUS is set and the state is not $0E, copies OBJ_HEALTH to slot $10's, clears
; OBJ_HITBOX_ON, goes to state $0E and clears OBJ_SUBSTATE.
; HOW: Two tests, stores.
; Entry: X object. Exit: as the last instruction that ran. The arm past the flag test ran in no script; the draft
; stops there.
EnterState0EWhenFlagged:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$0E
    beq @at0
    lda OBJ_HEALTH,x
    sta OBJ_HEALTH+16
    stz OBJ_HITBOX_ON,x
    lda #$0E
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original LoadRecordFrame24 70:BC4D
; WHAT IT DOES: Loads the object's record, sets its frame $24 and clears OBJ_HITBOX_ON.
; HOW: LoadObjectRecord and two stores.
; Entry: X object. Exit: A $24, Y 11, C from the record.
LoadRecordFrame24:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$24
    sta OBJ_FRAME,x
    stz OBJ_HITBOX_ON,x
    rts

; @original StartTimerWhenSlot10Ready 70:BC59
; WHAT IT DOES: When the state of slot $10 is 5 or more and its OBJ_HEALTH is not $5C, sets OBJ_WORK_D $0A and goes to
; the next state.
; HOW: Two compares, a store, an INC.
; Entry: X object. Exit: as the last instruction that ran.
StartTimerWhenSlot10Ready:
.a8
.i8
    lda OBJ_STATE+16
    cmp #$05
    bcc @LBC6F
    lda OBJ_HEALTH+16
    cmp #$5C
    beq @LBC6F
    lda #$0A
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@LBC6F:
    rts

; @original StepListThenStartPieceAndWalk 70:BC70
; WHAT IT DOES: Runs StepListByNumberTableC585; when the list ends clears slot $51 and starts an object of type $AD
; there at the object's place, sets OBJ_HITBOX_ON 2, state 3 and OBJ_WORK_D 0, restarts the animation, sets the X
; speed -$00A0 and, facing left, reverses it.
; HOW: Two calls, ClearObjectInY, StartObjectAtPlace, stores, a tail jump into NegateVelocityX. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran. Reversing the speed ran in
; no script; the draft stops there.
StepListThenStartPieceAndWalk:
.a8
.i8
    jsr StepListByNumberTableC585
    bne @LBCA3
    ldy #$51
    CALL VecClearObjectInY
    lda #$AD
    CALL VecStartObjectAtPlace
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda #$03
    sta OBJ_STATE,x
    lda #$00
    sta OBJ_WORK_D,x
    jsr ClearAnimationThenStepListC585
    SLOT2X
    rep #$20
.a16
    lda #$FF60
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    lda OBJ_FACING_LEFT,x
    beq @LBCA3
    JUMP VecNegateVelocityX
@LBCA3:
    rts

; @original HurtOnceThenAnswerYes 70:BD80
; WHAT IT DOES: Says yes (C 1) when the object has taken exactly 1 hit, the player's Y low byte is not $9A and slot
; 0's state is below $10: it then clears its hits and OBJ_HITBOX_ON, sets slot 0's OBJ_WORK_E $40 and OBJ_WORK_F $10,
; OBJ_WORK_D $0B, restarts its animation (ClearAnimationThenStepListC585), goes to state 8. Otherwise says no (C 0).
; HOW: Compares, stores, a call. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object, Y kept for the call. Exit: C 1 yes, 0 no. The yes arm ran in no script; the draft stops there.
HurtOnceThenAnswerYes:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$01
    bne @at0
    lda OBJ_Y
    cmp #$9A
    beq @at0
    lda OBJ_STATE
    cmp #$10
    bcs @at0
    stz OBJ_HIT_TAKEN,x
    stz OBJ_HITBOX_ON,x
    lda #$40
    sta OBJ_WORK_E
    lda #$10
    sta OBJ_WORK_F
    lda #$0B
    sta OBJ_WORK_D,x
    jsr ClearAnimationThenStepListC585
    lda #$08
    sta OBJ_STATE,x
    sec
    rts
@at0:
    clc
    rts

; @original StartLeapWhenHurtAnswerYes 70:BEF7
; WHAT IT DOES: Says no (C 0) when OBJ_WORK_G is 0 or the object has taken fewer than 5 hits. Otherwise clears slot
; $11, starts an object of type $B0 there at its place, gives it the Y speed -$0800 (moved once), clears its hits and
; OBJ_HITBOX_ON, sets OBJ_WORK_D $0E, restarts the animation, sets the speed X $0140 and Y -$0380 (reversing X when
; facing left), goes to state 9 and says yes (C 1).
; HOW: Tests, ClearObjectInY, StartObjectAtPlace, ApplyVelocityY, ClearAnimationThenStepListC585, NegateVelocityX. The.
; 16-bit: OBJ_VY, OBJ_VX as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: C 1 yes, 0 no. The yes arm ran in no script; the draft stops
; there.
StartLeapWhenHurtAnswerYes:
.a8
.i8
    lda OBJ_WORK_G,x
    beq @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    ldy #$11
    CALL VecClearObjectInY
    lda #$B0
    CALL VecStartObjectAtPlace
    lda #$F8
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocityY
    stz OBJ_HIT_TAKEN,x
    stz OBJ_HITBOX_ON,x
    lda #$0E
    sta OBJ_WORK_D,x
    jsr ClearAnimationThenStepListC585
    SLOT2X
    rep #$20
.a16
    lda #$FC80
    sta OBJ_VY,x
    lda #$0140
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    lda OBJ_FACING_LEFT,x
    beq @at1
    CALL VecNegateVelocityX
@at1:
    lda #$09
    sta OBJ_STATE,x
    sec
    rts
@at0:
    clc
    rts

; @original ClearAnimationThenStepListC585 71:C35F
; WHAT IT DOES: Clears the animation step and timer and runs StepListByNumberTableC585.
; HOW: Two stores, running into the next routine.
; Entry: X object, Y kept unless the step sets it. Exit: as StepListByNumberTableC585.
ClearAnimationThenStepListC585:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x

; @original StepListByNumberTableC585 71:C365
; WHAT IT DOES: Steps the animation list that the table at $C585 names for OBJ_WORK_D.
; HOW: A table read of two bytes into zTemp10-11, a tail jump into StepObjectFrames. The 65816 form: tables read from
; the disc (@disc).
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: the step.
StepListByNumberTableC585:
.a8
.i8
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
.a16
    lda StepListByNumberTableC585ListPointer,y
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @original ToggleFacing 71:C377
; WHAT IT DOES: Turns the object round.
; HOW: An EOR of bit 0 and a store.
; Entry: X object. Exit: A the new facing, N and Z from it.
ToggleFacing:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    eor #$01
    and #$01
    sta OBJ_FACING_LEFT,x
    rts

; @original LoadRecordOrBurstWhenFlagged 71:C3F3
; WHAT IT DOES: In state 0 loads the record. Later, when bit 7 of OBJ_HIT_STATUS is set, plays sound $16, clears slots
; $52 to $54 and starts objects of type $AE in $52 and $53 (the second with OBJ_START_ARG 1) and of type $9C in $54 at
; its place, then clears itself.
; HOW: LoadObjectRecord, SoundCommand, ClearObjectInY and StartObjectAtPlace three times, a tail jump into
; ClearObject.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran. The burst ran in no script; the draft
; stops there.
LoadRecordOrBurstWhenFlagged:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    rts
@at0:
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at1
    lda #$16
    CALL VecSoundCommand
    ldy #$52
    CALL VecClearObjectInY
    lda #$AE
    CALL VecStartObjectAtPlace
    iny
    CALL VecClearObjectInY
    lda #$AE
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_START_ARG,y
    iny
    CALL VecClearObjectInY
    lda #$9C
    CALL VecStartObjectAtPlace
    JUMP VecClearObject
@at1:
    rts

; ---- The disc's tables this file reads (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 9
; @disc ptrs StepListByPhaseThenLandListPointer 71:CFA7 2
; @disc bytes AnimList_09_CFAB 71:CFAB 5
; @disc bytes AnimList_09_CFB0 71:CFB0 9
; @disc load stage 26
; @disc bytes SpawnFlashingPieceWhenRisingVxHi 70:B90D 4
; @disc bytes FlashWhenHurtThenSoundTable 70:BBB0 16
; @disc ptrs StepListByNumberTableC585ListPointer 71:C585 16
; @disc bytes AnimList_1A_C5A5 71:C5A5 5
; @disc bytes AnimList_1A_C5F5 71:C5F5 17
; @disc bytes AnimList_1A_C606 71:C606 27
; @disc bytes AnimList_1A_C621 71:C621 17
; @disc bytes AnimList_1A_C632 71:C632 5
; @disc bytes AnimList_1A_C637 71:C637 5
; @disc bytes AnimList_1A_C63C 71:C63C 9
; @disc bytes AnimList_1A_C645 71:C645 11
; @disc bytes AnimList_1A_C650 71:C650 7
; @disc bytes AnimList_1A_C657 71:C657 13
; @disc bytes AnimList_1A_C664 71:C664 9
; @disc bytes AnimList_1A_C5BA 71:C5BA 5
; @disc bytes AnimList_1A_C5C4 71:C5C4 49
; @disc bytes AnimList_1A_C5BF 71:C5BF 5
; @disc bytes AnimList_1A_C5AD 71:C5AD 13
; @disc bytes AnimList_1A_C5AA 71:C5AA 3
