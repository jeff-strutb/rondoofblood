; @routine 0EBE:768 StepListByPhaseThenLand
; @run 71:CF68
; WHAT IT DOES: Steps the animation list that the table at $CFA7 names for OBJ_WORK_F and asks StopOnLanding with a probe height of 8; while it falls the Y speed loses $0014 a frame; on landing it clears the animation, sets frame $45 and OBJ_WORK_E 8 and goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, StopOnLanding, a 16-bit subtract in memory, stores, an INC.
; WAITS: no.
; Entry: X object, Y the probe's column unless the step sets it, C passed on. Exit: the mover's registers, then the landing's or the subtract's.
StepListByPhaseThenLandListPointer = $CFA7 ; a table of the loaded overlay, read here
StepListByPhaseThenLand:
    lda a:OBJ_WORK_F,x
    asl a
    tay
    lda a:StepListByPhaseThenLandListPointer,y
    sta z:zTemp10
    lda a:StepListByPhaseThenLandListPointer+1,y
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda #$08
    jsr VecStopOnLanding
    bcs StepListByPhaseThenLand_at0
    lda a:OBJ_VY_LO,x
    sec
    sbc #$14
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    sbc #$00
    sta a:OBJ_VY_HI,x
    rts
StepListByPhaseThenLand_at0:
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$45
    sta a:OBJ_FRAME,x
    lda #$08
    sta a:OBJ_WORK_E,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 0F6C:0D5 SpawnFlashingPieceWhenRising
; @run 70:B8D5
; WHAT IT DOES: A rising object (Y speed high bit clear) shows flash flags $10; every fourth frame it starts an object of type $9B in a free slot of $20 to $3F, with Y speed $0800 (moved once) and an X speed from the table at $B90D by its own OBJ_START_ARG (moved once) and flash flags $10.
; HOW: A test, TST of the wave counter, FindFreeSlotFrom20, StartObjectAtPlace, ApplyVelocityY and X with X and Y swapped.
; WAITS: no.
; Entry: X object. Exit: as the last instruction that ran.
SpawnFlashingPieceWhenRisingVxHi = $B90D ; a table of the loaded overlay, read here
SpawnFlashingPieceWhenRising:
    lda a:OBJ_VY_HI,x
    bmi SpawnFlashingPieceWhenRising_at0
    lda #$10
    sta a:OBJ_SPRITE_ATTR,x
    tst #$03,z:zWaveCounter
    bne SpawnFlashingPieceWhenRising_at0
    jsr VecFindFreeSlotFrom20
    bcc SpawnFlashingPieceWhenRising_at0
    lda #$9B
    jsr VecStartObjectAtPlace
    sxy
    lda #$08
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    phy
    lda a:OBJ_START_ARG,y
    tay
    lda a:SpawnFlashingPieceWhenRisingVxHi,y
    sta a:OBJ_VX_HI,x
    jsr VecApplyVelocityX
    ply
    lda #$10
    sta a:OBJ_SPRITE_ATTR,x
    sxy
SpawnFlashingPieceWhenRising_at0:
    rts

; @routine 0F6C:111 CountDownThenClearOnTimer
; @run 70:B911
; WHAT IT DOES: Counts OBJ_WORK_E down; at zero clears the object.
; HOW: A memory decrement and a tail jump into ClearObject.
; WAITS: no.
; Entry: X object. Exit: the decrement's N and Z.
CountDownThenClearOnTimer:
    dec a:OBJ_WORK_E,x
    bne DroppingPieceStep+$B0
    jmp VecClearObject

; @routine 0F6C:3F0 FlashWhenHurtThenSound
; @run 70:BBF0
; WHAT IT DOES: Unless bit 7 of OBJ_HIT_STATUS is set, in the states the table at $BBB0 marks it clears its flash flags, sets them $10 when OBJ_INVULN_TIMER is not 0, copies OBJ_HEALTH to slot $10's, and at 5 hits plays sound $D6, doubles OBJ_INVULN_TIMER twice, goes to state $0D and clears OBJ_SUBSTATE.
; HOW: Tests, a table read by the state, stores, SoundCommand, two ASLs in memory.
; WAITS: no.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran. The arm past the table test ran in no script; the draft stops there.
FlashWhenHurtThenSoundTable = $BBB0 ; a table of the loaded overlay, read here
FlashWhenHurtThenSound:
    lda a:OBJ_HIT_STATUS,x
    and #$80
    bne FlashWhenHurtThenSound_at0
    ldy a:OBJ_STATE,x
    lda a:FlashWhenHurtThenSoundTable,y
    beq FlashWhenHurtThenSound_at0
    stz a:OBJ_SPRITE_ATTR,x
    lda a:OBJ_INVULN_TIMER,x
    beq LoadThenRandomPlace
    lda #$10
    sta a:OBJ_SPRITE_ATTR,x
    lda a:OBJ_HEALTH,x
    sta a:OBJ_HEALTH+16
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcc FlashWhenHurtThenSound_at0
    lda #$D6
    jsr VecSoundCommand
    asl a:OBJ_INVULN_TIMER,x
    asl a:OBJ_INVULN_TIMER,x
    lda #$0D
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
FlashWhenHurtThenSound_at0:
    rts

; @routine 0F6C:42D EnterState0EWhenFlagged
; @run 70:BC2D
; WHAT IT DOES: When bit 7 of OBJ_HIT_STATUS is set and the state is not $0E, copies OBJ_HEALTH to slot $10's, clears OBJ_HITBOX_ON, goes to state $0E and clears OBJ_SUBSTATE.
; HOW: Two tests, stores.
; WAITS: no.
; Entry: X object. Exit: as the last instruction that ran. The arm past the flag test ran in no script; the draft stops there.
EnterState0EWhenFlagged:
    lda a:OBJ_HIT_STATUS,x
    and #$80
    beq EnterState0EWhenFlagged_at0
    lda a:OBJ_STATE,x
    cmp #$0E
    beq EnterState0EWhenFlagged_at0
    lda a:OBJ_HEALTH,x
    sta a:OBJ_HEALTH+16
    stz a:OBJ_HITBOX_ON,x
    lda #$0E
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
EnterState0EWhenFlagged_at0:
    rts

; @routine 0F6C:44D LoadRecordFrame24
; @run 70:BC4D
; WHAT IT DOES: Loads the object's record, sets its frame $24 and clears OBJ_HITBOX_ON.
; HOW: LoadObjectRecord and two stores.
; WAITS: no.
; Entry: X object. Exit: A $24, Y 11, C from the record.
LoadRecordFrame24:
    jsr VecLoadObjectRecord
    lda #$24
    sta a:OBJ_FRAME,x
    stz a:OBJ_HITBOX_ON,x
    rts

; @routine 0F6C:459 StartTimerWhenSlot10Ready
; @run 70:BC59
; WHAT IT DOES: When the state of slot $10 is 5 or more and its OBJ_HEALTH is not $5C, sets OBJ_WORK_D $0A and goes to the next state.
; HOW: Two compares, a store, an INC.
; WAITS: no.
; Entry: X object. Exit: as the last instruction that ran.
StartTimerWhenSlot10Ready:
    lda a:OBJ_STATE+16
    cmp #$05
    bcc StepListFallThenCountLandings
    lda a:OBJ_HEALTH+16
    cmp #$5C
    beq StepListFallThenCountLandings
    lda #$0A
    sta a:OBJ_WORK_D,x
    inc a:OBJ_STATE,x
    rts

; @routine 0F6C:470 StepListThenStartPieceAndWalk
; @run 70:BC70
; WHAT IT DOES: Runs StepListByNumberTableC585; when the list ends clears slot $51 and starts an object of type $AD there at the object's place, sets OBJ_HITBOX_ON 2, state 3 and OBJ_WORK_D 0, restarts the animation, sets the X speed -$00A0 and, facing left, reverses it.
; HOW: Two calls, ClearObjectInY, StartObjectAtPlace, stores, a tail jump into NegateVelocityX.
; WAITS: no.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran. Reversing the speed ran in no script; the draft stops there.
StepListThenStartPieceAndWalk:
    jsr StepListByNumberTableC585
    bne AnimateMoveAndSag
    ldy #$51
    jsr VecClearObjectInY
    lda #$AD
    jsr VecStartObjectAtPlace
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    lda #$03
    sta a:OBJ_STATE,x
    lda #$00
    sta a:OBJ_WORK_D,x
    jsr ClearAnimationThenStepListC585
    lda #$60
    sta a:OBJ_VX_LO,x
    lda #$FF
    sta a:OBJ_VX_HI,x
    lda a:OBJ_FACING_LEFT,x
    beq AnimateMoveAndSag
    jmp VecNegateVelocityX
    rts

; @routine 0F6C:580 HurtOnceThenAnswerYes
; @run 70:BD80
; WHAT IT DOES: Says yes (C 1) when the object has taken exactly 1 hit, the player's Y low byte is not $9A and slot 0's state is below $10: it then clears its hits and OBJ_HITBOX_ON, sets slot 0's OBJ_WORK_E $40 and OBJ_WORK_F $10, OBJ_WORK_D $0B, restarts its animation (ClearAnimationThenStepListC585), goes to state 8. Otherwise says no (C 0).
; HOW: Compares, stores, a call.
; WAITS: no.
; Entry: X object, Y kept for the call. Exit: C 1 yes, 0 no. The yes arm ran in no script; the draft stops there.
HurtOnceThenAnswerYes:
    lda a:OBJ_HIT_TAKEN,x
    cmp #$01
    bne HurtOnceThenAnswerYes_at0
    lda a:OBJ_Y_LO
    cmp #$9A
    beq HurtOnceThenAnswerYes_at0
    lda a:OBJ_STATE
    cmp #$10
    bcs HurtOnceThenAnswerYes_at0
    stz a:OBJ_HIT_TAKEN,x
    stz a:OBJ_HITBOX_ON,x
    lda #$40
    sta a:OBJ_WORK_E
    lda #$10
    sta a:OBJ_WORK_F
    lda #$0B
    sta a:OBJ_WORK_D,x
    jsr ClearAnimationThenStepListC585
    lda #$08
    sta a:OBJ_STATE,x
    sec
    rts
HurtOnceThenAnswerYes_at0:
    clc
    rts

; @routine 0F6C:6F7 StartLeapWhenHurtAnswerYes
; @run 70:BEF7
; WHAT IT DOES: Says no (C 0) when OBJ_WORK_G is 0 or the object has taken fewer than 5 hits. Otherwise clears slot $11, starts an object of type $B0 there at its place, gives it the Y speed -$0800 (moved once), clears its hits and OBJ_HITBOX_ON, sets OBJ_WORK_D $0E, restarts the animation, sets the speed X $0140 and Y -$0380 (reversing X when facing left), goes to state 9 and says yes (C 1).
; HOW: Tests, ClearObjectInY, StartObjectAtPlace, ApplyVelocityY, ClearAnimationThenStepListC585, NegateVelocityX.
; WAITS: no.
; Entry: X object, Y kept unless the step sets it. Exit: C 1 yes, 0 no. The yes arm ran in no script; the draft stops there.
StartLeapWhenHurtAnswerYes:
    lda a:OBJ_WORK_G,x
    beq StartLeapWhenHurtAnswerYes_at0
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcc StartLeapWhenHurtAnswerYes_at0
    ldy #$11
    jsr VecClearObjectInY
    lda #$B0
    jsr VecStartObjectAtPlace
    lda #$F8
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    stz a:OBJ_HIT_TAKEN,x
    stz a:OBJ_HITBOX_ON,x
    lda #$0E
    sta a:OBJ_WORK_D,x
    jsr ClearAnimationThenStepListC585
    lda #$80
    sta a:OBJ_VY_LO,x
    lda #$FC
    sta a:OBJ_VY_HI,x
    lda #$40
    sta a:OBJ_VX_LO,x
    lda #$01
    sta a:OBJ_VX_HI,x
    lda a:OBJ_FACING_LEFT,x
    beq StartLeapWhenHurtAnswerYes_at1
    jsr VecNegateVelocityX
StartLeapWhenHurtAnswerYes_at1:
    lda #$09
    sta a:OBJ_STATE,x
    sec
    rts
StartLeapWhenHurtAnswerYes_at0:
    clc
    rts

; @routine 0F6D:35F ClearAnimationThenStepListC585
; @run 71:C35F
; WHAT IT DOES: Clears the animation step and timer and runs StepListByNumberTableC585.
; HOW: Two stores, running into the next routine.
; WAITS: no.
; Entry: X object, Y kept unless the step sets it. Exit: as StepListByNumberTableC585.
ClearAnimationThenStepListC585:
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x

; @routine 0F6D:365 StepListByNumberTableC585
; @run 71:C365
; WHAT IT DOES: Steps the animation list that the table at $C585 names for OBJ_WORK_D.
; HOW: A table read of two bytes into zTemp10-11, a tail jump into StepObjectFrames.
; WAITS: no.
; Entry: X object, Y kept unless the step sets it. Exit: the step.
StepListByNumberTableC585ListPointer = $C585 ; a table of the loaded overlay, read here
StepListByNumberTableC585:
    lda a:OBJ_WORK_D,x
    asl a
    tay
    lda a:StepListByNumberTableC585ListPointer,y
    sta z:zTemp10
    lda a:StepListByNumberTableC585ListPointer+1,y
    sta z:zTemp11
    jmp VecStepObjectFrames

; @routine 0F6D:377 ToggleFacing
; @run 71:C377
; WHAT IT DOES: Turns the object round.
; HOW: An EOR of bit 0 and a store.
; WAITS: no.
; Entry: X object. Exit: A the new facing, N and Z from it.
ToggleFacing:
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    and #$01
    sta a:OBJ_FACING_LEFT,x
    rts

; @routine 0F6D:3F3 LoadRecordOrBurstWhenFlagged
; @run 71:C3F3
; WHAT IT DOES: In state 0 loads the record. Later, when bit 7 of OBJ_HIT_STATUS is set, plays sound $16, clears slots $52 to $54 and starts objects of type $AE in $52 and $53 (the second with OBJ_START_ARG 1) and of type $9C in $54 at its place, then clears itself.
; HOW: LoadObjectRecord, SoundCommand, ClearObjectInY and StartObjectAtPlace three times, a tail jump into ClearObject.
; WAITS: no.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran. The burst ran in no script; the draft stops there.
LoadRecordOrBurstWhenFlagged:
    lda a:OBJ_STATE,x
    bne LoadRecordOrBurstWhenFlagged_at0
    jsr VecLoadObjectRecord
    rts
LoadRecordOrBurstWhenFlagged_at0:
    lda a:OBJ_HIT_STATUS,x
    and #$80
    beq LoadRecordOrBurstWhenFlagged_at1
    lda #$16
    jsr VecSoundCommand
    ldy #$52
    jsr VecClearObjectInY
    lda #$AE
    jsr VecStartObjectAtPlace
    iny
    jsr VecClearObjectInY
    lda #$AE
    jsr VecStartObjectAtPlace
    lda #$01
    sta a:OBJ_START_ARG,y
    iny
    jsr VecClearObjectInY
    lda #$9C
    jsr VecStartObjectAtPlace
    jmp VecClearObject
LoadRecordOrBurstWhenFlagged_at1:
    rts
