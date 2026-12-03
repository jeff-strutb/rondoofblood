; enemies_stage05_temp: asm/rondo/object/enemies_stage05_temp.s converted for the SA-1, every routine of the original. Conventions: snes/game/CONVENTIONS.md;
; the tables the routines read are the disc's, named by the @disc lines at the end and read when the program is built.
; The object table's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are one word a slot, reached by the slot doubled (SLOT2/YKEEP of slot.inc).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export SelectRasterStage1, SetHitboxDxFromFrame, PhaseTimerToState1, SetHitboxFromFrameRows
.export EnterState7OnFlagOrYSignChange, SetHitboxFromFrameRowsIndirect, LaunchHopByF3510, CountdownStopThenState3
.export StartWithFrame1A, ThrowByNextKind, AnimateThenState1, AnimateThenNextStep, FollowParentYAndLeave
.export AnimateThenNextStepB, CountdownThenFallOrBecomeType9B, PickTimersAtRandom, PickAngleAtRandom
.export AnimateMoveAndSag, StepFramesFacingPlayerC, FaceThePlayerInSomeStates, NextPhaseAtRandom, ShowOnScreenAndWrapX
.export ChooseNextMoveWhenFacingAway, StartChargeWhenPlayerNear, WaitThenState2B, CountTimerPairDownOrRepick
.export CountAnglePairDownOrRepick, AnimateHitboxThenExpire, WalkWhileFrameChangesB, LeapAwayFromPlayerTable
.export StartThenBlinkAndExpire, PickStateByPlayerDistanceB, PickSpeedAndTurnFromTableC, TurnOnRandomBeatWalkB
.export TurnOnRandomBeatWalkFollowB, StartThenAnimateAndExpire, StartAndMakeNeighbour, SpawnShotFromFrame
.export StartWithFrameAndFace, CountdownSoundThenNextState, SoundEveryFourthFrame, CountdownSoundThenFollowParent
.export AnimateThenNumberGroupAndLeave, AnimateMoveThenSetUpAtRandom, FollowPreviousPieceB, StartSidewaysAndSpawn29
.export StartSidewaysAndSpawn29B, BurstIntoEightPieces, StartGroupThenThrow, ContactWithPlayerBox14By20

.segment "CODE"
.a8
.i8

; @original SelectRasterStage1 6F:BFF2
; WHAT IT DOES: Sets the stage value the raster effect tests to 1.
; HOW: One store into zRasterStage.
; Entry: nothing. Exit: A 1, N and Z clear; X, Y, C and V kept.
SelectRasterStage1:
.a8
.i8
    lda #$01
    sta <zRasterStage
    rts

; @original SetHitboxDxFromFrame 70:B90A
; WHAT IT DOES: Sets the object's f3250 to 2 and its hit rectangle's X offset from a table by
; HOW: The table is the byte list at overlay address $B928, indexed by frame minus one. Frame 0 The 65816 form: tables
; read from the disc (@disc).
; Entry: X object. Exit: A the table byte, or the frame; N, Z, C from the last compare or
; its frame, for frames 1 to 6; any other frame clears both.
; is not in range of the first test's subtract and reads the table at index $FF.
; subtract; Y the table index when read; X kept.
SetHitboxDxFromFrame:
.a8
.i8
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda OBJ_FRAME,x
    cmp #$07
    bcs @at0
    sec
    sbc #$01
    tay
    lda SetHitboxDxFromFrameHitboxDxs,y
    sta OBJ_HITBOX_DX,x
    rts
@at0:
    stz OBJ_HITBOX_ON,x
    stz OBJ_HITBOX_DX,x
    rts

; @original PhaseTimerToState1 70:BB74
; WHAT IT DOES: Counts the object's f3720 down. While it runs, the object's animation is held
; HOW: One decrement; each branch then stores its constants. The 65816 form: a branch past another file's routine is
; the inverse branch round a JUMP.
; Entry: X object. Exit: A and N, Z from the last value loaded; X, Y, C and V kept.
; at its start and its step byte is 1; at zero the object enters state 1 with frame 1, or
; frame 4 when its f36c8 is set.
PhaseTimerToState1:
.a8
.i8
    dec OBJ_WORK_K,x
    bne :+
    JUMP State1ByWorkJ093C
:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$01
    sta OBJ_SUBSTATE,x
    rts

; @original SetHitboxFromFrameRows 70:BD86
; WHAT IT DOES: Sets the object's whole hit rectangle (X offset, Y offset, half width, half
; HOW: The table is at overlay address $BDA8. The 65816 form: tables read from the disc (@disc).
; Entry: X object. Exit: A the last byte loaded; N, Z from it; C bit 6 of the frame minus $13
; height) from a four byte row of a table, the row chosen by the frame minus $13.
; (the last shift); Y the row's offset; X kept.
SetHitboxFromFrameRows:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$13
    asl a
    asl a
    tay
    lda SetHitboxFromFrameRowsHitboxDxs,y
    sta OBJ_HITBOX_DX,x
    lda SetHitboxFromFrameRowsHitboxDxs+1,y
    sta OBJ_HITBOX_DY,x
    lda SetHitboxFromFrameRowsHitboxHalfWs,y
    sta OBJ_HITBOX_HALF_W,x
    lda SetHitboxFromFrameRowsHitboxHalfWs+1,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original EnterState7OnFlagOrYSignChange 71:C2B7
; WHAT IT DOES: Sends the object to state 7 when bit 7 of its status flags is set, or when its
; HOW: Tests the flag, then the high byte, then the middle byte against it. The arms past a The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label.
; Entry: X object. Exit: A and N, Z from the last load; X, Y, C and V kept.
; Y position's high byte is not zero and the sign of the next byte (the middle byte) is the
; opposite of the high byte's.
; non-zero high byte ran in no script: the draft stops there and liftcmp judges only the flag
; and zero tests; the rest waits for coverage (PROCEDURE section 6).
; 16-BIT: no 16-bit run: the original tests the HIGH byte of OBJ_Y for zero and sign, then its LOW byte's sign (two separate byte tests), 8-bit accesses at the doubled slot; Y and C put back.
EnterState7OnFlagOrYSignChange:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    bne @at0
    SLOT2F
    lda OBJ_Y+1,y
    beq @at1
    bmi @at2
    lda OBJ_Y,y
    bpl @at1
    bra @set
@at2:
    lda OBJ_Y,y
    bmi @at1
@set:
    YKEEP
@at0:
    lda #$07
    sta OBJ_STATE,x
    rts
@at1:
    YKEEP
    rts

; @original SetHitboxFromFrameRowsIndirect 71:C2D7
; WHAT IT DOES: Sets the object's whole hit rectangle from a four byte row of a table, the row
; HOW: The index table is at overlay address $C6E6, the rows at $C6FF. The 65816 form: tables read from the disc
; (@disc).
; Entry: X object. Exit: A the last byte loaded; N, Z from it; C bit 6 of the row number; Y the
; named by a second table indexed by the frame minus $27.
; row's offset; X kept.
SetHitboxFromFrameRowsIndirect:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$27
    tay
    lda SetHitboxFromFrameRowsIndirectHitboxDxs,y
    asl a
    asl a
    tay
    lda SetHitboxFromFrameRowsIndirectHitboxDxs2,y
    sta OBJ_HITBOX_DX,x
    lda SetHitboxFromFrameRowsIndirectHitboxDxs2+1,y
    sta OBJ_HITBOX_DY,x
    lda SetHitboxFromFrameRowsIndirectHitboxHalfWs,y
    sta OBJ_HITBOX_HALF_W,x
    lda SetHitboxFromFrameRowsIndirectHitboxHalfWs+1,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original LaunchHopByF3510 71:C43A
; WHAT IT DOES: Launches the object in a hop: X speed from a two byte table by the object's f3510,
; HOW: The table is at overlay address $C45C, indexed by f3510 (0 or 1). The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object. Exit: A 8; N, Z from the step byte's new value; Y the f3510 byte; X and C
; Y speed -3.00 (up), frame $36, f35c0 set to 8, and its step byte advanced.
; kept.
; 16-BIT: OBJ_VX (table byte as its high byte, low byte 0) and OBJ_VY ($FD00) are each one 16-bit store; C and X kept.
LaunchHopByF3510:
.a8
.i8
    ldy OBJ_WORK_E,x
    lda LaunchHopByF3510VxHis,y
    php
    phx
    pha
    txa
    asl a
    tax
    pla
    rep #$20
    .a16
    and #$00FF
    xba
    sta OBJ_VX,x
    lda #$FD00
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    plp
    lda #$36
    sta OBJ_FRAME,x
    lda #$08
    sta OBJ_WORK_G,x
    inc OBJ_SUBSTATE,x
    rts

; @original CountdownStopThenState3 71:C5C3
; WHAT IT DOES: Counts the object's f35c0 timer down and, when it reaches zero, stops its
; HOW: One decrement of the timer; the rest only at zero.
; Entry: X object. Exit: A and N, Z from the timer, or A 3 at zero; X, Y and C kept.
; animation and sends it to state 3.
CountdownStopThenState3:
.a8
.i8
    dec OBJ_WORK_G,x
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original StartWithFrame1A 70:B0F6
; WHAT IT DOES: The first time the object runs (state 0), starts it from its record and gives it
; HOW: Tests the state, then LoadObjectRecord and one store.
; Entry: X object. Exit: A the state, or $1A after the start; N, Z from it; C and Y from the
; frame $1A; later states leave it alone.
; record load when it ran; X and V kept.
StartWithFrame1A:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$1A
    sta OBJ_FRAME,x
@at0:
    rts

; @original ThrowByNextKind 70:B980
; WHAT IT DOES: Moves the object one step along a velocity built from its f3040 byte (bit 0 picks
; HOW: The table is at overlay address $B9A3. ApplyVelocity moves it between the two sets of The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object. Exit: A, N, Z, C and V from ApplyVelocity's add; Y bit 0 of f3040; X kept.
; the X speed from a two byte table, the low nibble times $10, negated, is the Y speed), then
; clears both speeds again.
; stores.
; Clobbers zTemp10.
; 16-BIT: no 16-bit run: the original stores and clears only the HIGH bytes of OBJ_VX and OBJ_VY, 8-bit accesses at the doubled slot; A and every flag of ApplyVelocity kept to the exit.
ThrowByNextKind:
.a8
.i8
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda ThrowByNextKindVxHis,y
    pha
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    eor #$FF
    inc a
    pha
    phx
    txa
    asl a
    tax
    lda 3,s
    sta OBJ_VX+1,x
    lda 2,s
    sta OBJ_VY+1,x
    plx
    pla
    pla
    CALL VecApplyVelocity
    php
    phx
    pha
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    pla
    plx
    plp
    rts

; @original AnimateThenState1 70:BA3E
; WHAT IT DOES: Steps the object's animation along one of two lists picked by bit 0 of its f3618;
; HOW: The two list pointers are at overlay address $BA5D. StepObjectFrames's result says whether The 65816 form:
; tables read from the disc (@disc).
; Entry: X object. Exit: as StepObjectFrames (Y the list's offset when the step did not change
; when the list has ended, adds one to f3618 and sends the object to state 1.
; the list ended.
; it); when the list ended, A 1, N clear, Z clear. X and V kept. Clobbers zTemp10-11.
; 16-BIT: the list pointer in zTemp10-11 is one 16-bit copy from the table.
AnimateThenState1:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$01
    asl a
    tay
    rep #$20
    .a16
    lda AnimateThenState1Lists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    inc OBJ_WORK_H,x
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original AnimateThenNextStep 70:BB38
; WHAT IT DOES: Steps the object's animation along the list that its f3670 and f36c8 pick (two
; HOW: The pointers are at overlay address $BB54. V is left by the offset's add. The 65816 form: tables read from the
; disc (@disc).
; Entry: X object. Exit: as StepObjectFrames, and when the list ended N, Z from the new step byte
; pointers a table row, f3670 times two plus f36c8 as the byte offset); when the list has ended
; the step byte goes up by one.
; with A 0; V from the offset's add; Y the offset when the step did not change it. Clobbers
; zTemp10-11.
; 16-BIT: the list pointer in zTemp10-11 is one 16-bit copy from the table; V of the offset's add is untouched by it.
AnimateThenNextStep:
.a8
.i8
    lda OBJ_WORK_I,x
    asl a
    clc
    adc OBJ_WORK_J,x
    tay
    rep #$20
    .a16
    lda RichterColumnOffsets+7,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original FollowParentYAndLeave 70:BC8F
; WHAT IT DOES: Copies the Y position's middle byte of the object whose slot is in this object's
; HOW: ClearObject as a tail jump. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label
; Entry: X object. Exit: A the parent's state, N, Z, C from its compare with 4; Y the parent's
; f3568 (its parent) into this object's, and removes this object when the parent is in state 4.
; slot; X and V kept.
; 16-BIT: no 16-bit run: only the LOW byte of the parent's OBJ_Y is copied to this object's (the original copies OBJ_Y_LO alone), 8-bit accesses at the doubled slots.
FollowParentYAndLeave:
.a8
.i8
    ldy OBJ_WORK_F,x
    phx
    tya
    asl a
    tax
    lda OBJ_Y,x
    plx
    phy
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_Y,y
    ply
    lda OBJ_STATE,y
    cmp #$04
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original AnimateThenNextStepB 71:C579
; WHAT IT DOES: Steps the object's animation along the list at overlay address $C590; when the list
; HOW: The list pointer goes into zTemp10-11; StepObjectFrames says whether the list ended. The 65816 form: animation
; lists are tables of this file, their pointers native addresses.
; Entry: X object. Exit: as StepObjectFrames, and at the end N, Z from the new step byte; A 0;
; has ended, restarts it and adds one to the step byte.
; X and V kept. Clobbers zTemp10-11.
; 16-BIT: the list pointer in zTemp10-11 is one 16-bit store.
AnimateThenNextStepB:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_05_C590)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original CountdownThenFallOrBecomeType9B 71:C78C
; WHAT IT DOES: Counts the object's f3510 down; while it runs, pulls the object down with gravity
; HOW: ApplyGravityUnlimited, then ApplyVelocity as a tail jump.
; Entry: X object. Exit: as ApplyVelocity while counting; at zero A $9B, N set, Z clear (C, V
; and moves it by its velocity; at zero it turns into an object of type $9B in state 0.
; kept); X and Y kept. Clobbers zTemp10.
CountdownThenFallOrBecomeType9B:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
@at0:
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original PickTimersAtRandom 70:B9A5
; WHAT IT DOES: Gives the object a pair of timers (f3510 and life_timer) from a table of four
; HOW: NextRandom, two bits of it doubled into an index into the table at overlay address $B9B9. The 65816 form:
; tables read from the disc (@disc).
; Entry: X object, D clear. Exit: A the second timer, N and Z from it; C 0 (the doubling); V as
; pairs, the pair picked by a random number.
; NextRandom's last add left it; Y the table offset; X kept.
PickTimersAtRandom:
.a8
.i8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    lda PickTimersAtRandomWorkEs,y
    sta OBJ_WORK_E,x
    lda PickTimersAtRandomWorkEs+1,y
    sta OBJ_WORK_D,x
    rts

; @original PickAngleAtRandom 70:B9C1
; WHAT IT DOES: Gives the object an angle (f35c0 and f3568) from a table of four pairs, the pair
; HOW: As PickTimersAtRandom, with the table at overlay address $B9D5. The 65816 form: tables read from the disc
; (@disc).
; Entry: X object, D clear. Exit: as PickTimersAtRandom.
; picked by a random number.
PickAngleAtRandom:
.a8
.i8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    lda PickAngleAtRandomWorkGs,y
    sta OBJ_WORK_G,x
    lda PickAngleAtRandomWorkGs+1,y
    sta OBJ_WORK_F,x
    rts

; @original AnimateMoveAndSag 70:BCA3
; WHAT IT DOES: Steps the object's animation along the list its life_timer picks (a table of
; HOW: StepObjectFrames, ApplyVelocity, then a 16-bit add through the Y speed bytes. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object, D clear. Exit: A, N, Z, C from the compare with 1, or from the last add
; pointers at overlay address $BCD1), moves it by its velocity, and while life_timer is 1 adds
; $18/256 to its Y speed.
; (the Y speed's high byte); V from ApplyVelocity or that add; Y the list's offset unless the
; animation step changed it; X kept. Clobbers zTemp10-11.
; 16-BIT: the list pointer in zTemp10-11 is one 16-bit copy; OBJ_VY plus $0018 is one 16-bit add (C V N as the original's; A and Z are the word's, not the high byte's: the handler's caller, the object dispatch, reads neither). Y put back.
AnimateMoveAndSag:
.a8
.i8
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda AnimateMoveAndSagLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    lda OBJ_WORK_D,x
    cmp #$01
    bne @at0
    SLOT2
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0018
    sta OBJ_VY,y
    sep #$20
    .a8
    YKEEP
@at0:
    rts

; @original StepFramesFacingPlayerC 70:BEE9
; WHAT IT DOES: Turns the object to face the player and steps its animation along the list whose
; HOW: SideOfPlayer, the pointer into zTemp10-11, then StepObjectFrames as a tail jump. The 65816 form: tables read
; from the disc (@disc).
; Entry: X object, Y the list's offset, D clear. Exit: as StepObjectFrames. Clobbers zTemp00,
; pointer is the pair of bytes at overlay address $BEFE plus Y.
; zTemp10-11.
; 16-BIT: the list pointer in zTemp10-11 is one 16-bit copy from the table; A is not read by StepObjectFrames.
StepFramesFacingPlayerC:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
    .a16
    lda StepFramesFacingPlayerCLists,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original FaceThePlayerInSomeStates 71:C282
; WHAT IT DOES: Turns the object to face the player when a table at overlay address $C293 says its
; HOW: Reads the table by the state byte; non-zero runs SideOfPlayer into the facing byte. The 65816 form: tables read
; from the disc (@disc).
; Entry: X object, D clear. Exit: A the table byte or the side bit; N, Z from it; C from
; state is one that does.
; SideOfPlayer's last compare when it ran; Y the state; X kept. Clobbers zTemp00.
FaceThePlayerInSomeStates:
.a8
.i8
    ldy OBJ_STATE,x
    lda FaceThePlayerInSomeStatesFacingLefts,y
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @original NextPhaseAtRandom 71:C4AB
; WHAT IT DOES: Steps the object to its next phase: counts f3568 up, sets life_timer from a four
; HOW: A table at overlay address $C4CE, SideOfPlayer, NextRandom. The 65816 form: tables read from the disc (@disc).
; Entry: X object, D clear. Exit: A the new step byte, N and Z from it, C and V clear; Y the table
; byte table by it, turns f3510 to the side the player is on, and picks a step byte of 1 or 2 at
; random.
; offset; X kept. Clobbers zTemp00.
NextPhaseAtRandom:
.a8
.i8
    inc OBJ_WORK_F,x
    lda OBJ_WORK_F,x
    and #$03
    tay
    lda NextPhaseAtRandomWorkDs,y
    sta OBJ_WORK_D,x
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_WORK_E,x
    CALL VecNextRandom
    and #$01
    clc
    adc #$01
    sta OBJ_SUBSTATE,x
    rts

; @original ShowOnScreenAndWrapX 70:B4C3
; WHAT IT DOES: The first time the object runs (state 0) starts it from its record. After that
; HOW: Adds the scroll's X low and screen to the object's X; tests ScrollSpeedX's sign. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label.
; Entry: X object, D clear. Exit: as LoadObjectRecord in state 0; otherwise A, N, Z, C and V
; it sets frame 2, hides it (frame 0) when its screen X is past the first seven screens and
; the low sum is negative, and, while the scroll moves, wraps the object's X by $80 across the
; page boundary at either end of the level (X high $FF with low under $E0 to high 1, or high 1
; with low from $20 up to high $FF), by the scroll's direction.
; from the last compare, load or add; X, Y kept. Clobbers zTemp00 (in states but 0).
; 16-BIT: the first sum (OBJ_X plus the scroll's low byte and screen byte, joined in A through B) is one 16-bit add: its low byte goes to zTemp00 and its high byte is compared with 7 (C and V as the original's add and compare left them). The wrap tests and stores touch the LOW or HIGH byte of OBJ_X alone ($80 added to the low byte without carry, high byte set to $01 or $FF), so they stay 8-bit at the doubled slot. Y put back at every exit with the flags kept.
ShowOnScreenAndWrapX:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda #$02
    sta OBJ_FRAME,x
    SLOT2
    lda ScrollXHiScreen
    xba
    lda ScrollX
    rep #$20
    .a16
    clc
    adc OBJ_X,y
    sep #$20
    .a8
    sta <zTemp00
    xba
    cmp #$07
    bcc @at1
    lda <zTemp00
    bpl @at1
    stz OBJ_FRAME,x
@at1:
    lda ScrollSpeedX
    beq @at2
    bmi @at3
    lda OBJ_X+1,y
    cmp #$FF
    bne @at2
    lda OBJ_X,y
    cmp #$E0
    bcs @at2
    clc
    adc #$80
    sta OBJ_X,y
    lda #$01
    sta OBJ_X+1,y
@at2:
    YKEEP
    rts
@at3:
    lda OBJ_X+1,y
    cmp #$01
    bne @at2
    lda OBJ_X,y
    cmp #$20
    bcc @at2
    clc
    adc #$80
    sta OBJ_X,y
    lda #$FF
    sta OBJ_X+1,y
    bra @at2

; @original ChooseNextMoveWhenFacingAway 70:BA8D
; WHAT IT DOES: When the side the player is on matches the object's facing (compared with bit 0
; HOW: SideOfPlayer; NextRandom twice; tables at overlay addresses $BAD5, $BAE5 and $BAF1. The 65816 form: tables read
; from the disc (@disc).
; Entry: X object, D clear. Exit: A the last byte loaded, N and Z from the step byte's new
; of f3618), picks a phase and timer at random from two tables and advances the step; otherwise it
; enters state 1.
; value (when picking); C and V from the second add; Y the last table index; X kept. Clobbers
; zTemp00, zTemp08.
ChooseNextMoveWhenFacingAway:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    eor OBJ_WORK_H,x
    and #$01
    sta <zTemp08
    CALL VecSideOfPlayer
    and #$01
    cmp <zTemp08
    beq @at0
    lda #$01
    sta OBJ_STATE,x
    rts
@at0:
    CALL VecNextRandom
    and #$0F
    tay
    lda ChooseNextMoveWhenFacingAwayWorkIs,y
    sta OBJ_WORK_I,x
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    and #$03
    clc
    adc <zTemp00
    tay
    lda ChooseNextMoveWhenFacingAwayWorkKs,y
    sta OBJ_WORK_K,x
    lda OBJ_WORK_H,x
    and #$01
    tay
    lda ChooseNextMoveWhenFacingAwayWorkJs,y
    sta OBJ_WORK_J,x
    inc OBJ_SUBSTATE,x
    rts

; @original StartChargeWhenPlayerNear 70:BEAB
; WHAT IT DOES: Animates the object facing the player; while the object is on the first screen
; HOW: StepFramesFacingPlayerC (Y 0), the high bytes ORed, DistanceXToPlayer, NextRandom. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label.
; Entry: X object, D clear. Exit: A 2 and N, Z clear, C 0, V from the add of the timer when it
; and under $78 pixels from the player along X, it stops its animation, keeps only bit 7 of its
; flags, sets its Y speed's high byte to 3, picks a timer ($44 plus 7 random bits) in f36c8 and
; enters state 4 with step 2.
; started; otherwise as the last compare, OR or animation step left them; Y 0 or as the step
; left it; X kept.
; 16-BIT: no 16-bit run: the original ORs the HIGH bytes of OBJ_X and OBJ_Y (two bytes of different words) and stores OBJ_VY_HI alone, 8-bit accesses at the doubled slot.
StartChargeWhenPlayerNear:
.a8
.i8
    CLY_KEEP
    jsr StepFramesFacingPlayerC
    SLOT2
    lda OBJ_X+1,y
    ora OBJ_Y+1,y
    YKEEP
    bne @at0
    CALL VecDistanceXToPlayer
    cmp #$78
    bcs @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_SCROLL_BAND,x
    and #$80
    sta OBJ_SCROLL_BAND,x
    SLOT2
    lda #$03
    sta OBJ_VY+1,y
    YKEEP
    CALL VecNextRandom
    and #$7F
    clc
    adc #$44
    sta OBJ_WORK_J,x
    lda #$04
    sta OBJ_STATE,x
    lda #$02
    sta OBJ_SUBSTATE,x
@at0:
    rts

; @original WaitThenState2B 71:C191
; WHAT IT DOES: A two-step wait like WaitThenState2: the first pass sets f34b8 to $1C and the step
; HOW: StepFramesFacingPlayerC with Y 2, then a decrement.
; Entry: X object, D clear. Exit: as WaitThenState2.
; to 1; later passes animate the object facing the player (list index 2) and count the timer down;
; at zero the object enters state 2.
WaitThenState2B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    lda #$1C
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
    rts
@at0:
    ldy #$02
    jsr StepFramesFacingPlayerC
    dec OBJ_WORK_D,x
    bne @at1
    lda #$02
    sta OBJ_STATE,x
@at1:
    rts

; @original CountTimerPairDownOrRepick 70:B9E4
; WHAT IT DOES: Counts the sixteen bit timer (f3510 low, life_timer high) down by one; when it is
; HOW: The two bytes are ORed to test for zero; the decrement is a subtract with the borrow carried.
; Entry: X object, D clear. Exit: A the new high byte and N, Z from it, C and V from the borrow
; already zero, picks new timers at random (PickTimersAtRandom), stops the animation and enters
; state 2.
; subtract; or A 2 and N, Z clear with C, V and Y as the random pick left them.
; 16-BIT: no 16-bit run: the pair f3510/life_timer (OBJ_WORK_E, OBJ_WORK_D) is two separate byte arrays, not adjacent bytes, so its borrow chain stays 8-bit.
CountTimerPairDownOrRepick:
.a8
.i8
    lda OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    bne @at0
    jsr PickTimersAtRandom
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$02
    sta OBJ_STATE,x
    rts
@at0:
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
    rts

; @original CountAnglePairDownOrRepick 70:BA0D
; WHAT IT DOES: On the first screen across only: counts the sixteen bit value f35c0 (low) and
; HOW: As CountTimerPairDownOrRepick. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label
; Entry: X object, D clear. Exit: as CountTimerPairDownOrRepick, or A the X high byte and N, Z from
; f3568 (high) down by one; when it is already zero, picks a new angle at random
; (PickAngleAtRandom), stops the animation, clears the step and enters state 3.
; it when off the first screen.
; 16-BIT: no 16-bit run: the OBJ_X test is of the HIGH byte alone (8-bit at the doubled slot); the pair f35c0/f3568 (OBJ_WORK_G, OBJ_WORK_F) is two separate byte arrays, not adjacent bytes, so its borrow chain stays 8-bit.
CountAnglePairDownOrRepick:
.a8
.i8
    SLOT2F
    lda OBJ_X+1,y
    YKEEP
    bne @at0
    lda OBJ_WORK_F,x
    ora OBJ_WORK_G,x
    bne @at1
    jsr PickAngleAtRandom
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    lda #$03
    sta OBJ_STATE,x
    rts
@at1:
    lda OBJ_WORK_G,x
    sec
    sbc #$01
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    sbc #$00
    sta OBJ_WORK_F,x
@at0:
    rts

; @original AnimateHitboxThenExpire 70:BD4C
; WHAT IT DOES: Animates the object along the list at overlay address $BD63, sets its hit
; HOW: StepObjectFrames, SetHitboxFromFrameRows, a decrement, ClearObject as a tail jump. The 65816 form: animation
; lists are tables of this file, their pointers native addresses.
; Entry: X object, D clear. Exit: N, Z from the timer; A, C, V, Y as SetHitboxFromFrameRows left
; rectangle from the frame (SetHitboxFromFrameRows), and counts f3510 down; at zero the object
; removes itself.
; them; X kept. Clobbers zTemp10-11.
; 16-BIT: the list pointer in zTemp10-11 is one 16-bit store.
AnimateHitboxThenExpire:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_05_BD63)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    jsr SetHitboxFromFrameRows
    dec OBJ_WORK_E,x
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original WalkWhileFrameChangesB 71:C33A
; WHAT IT DOES: Animates the object along the list whose pointer is the pair of bytes at overlay
; HOW: StepObjectFrames, then ApplyVelocityX. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object, Y the list's offset, D clear. Exit: after a change as ApplyVelocityX, Y f3510;
; address $C356 plus Y and, on the frames where the picture changed, gives it an X speed from a
; table at $C35A by its f3510 and moves it along X.
; otherwise as StepObjectFrames; X kept. Clobbers zTemp10-11.
; 16-BIT: the list pointer in zTemp10-11 is one 16-bit copy; OBJ_VX gets only its HIGH byte (the original's _HI alone), 8-bit.
WalkWhileFrameChangesB:
.a8
.i8
    rep #$20
    .a16
    lda WalkWhileFrameChangesBLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at0
    ldy OBJ_WORK_E,x
    lda WalkWhileFrameChangesBVxHis,y
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    plx
    CALL VecApplyVelocityX
@at0:
    rts

; @original LeapAwayFromPlayerTable 71:C53D
; WHAT IT DOES: Advances the step and launches the object: its X speed from a table at overlay
; HOW: DistanceXToPlayer shifted to five bits and doubled, NegateVelocityX. The 65816 form: the object's word fields
; see the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object, D clear. Exit: A, N, Z from f3510 (when zero) or the negated speed's high byte
; address $C569 by the player's distance in 32 pixel steps, Y speed -4.5 ($FB80); when its
; f3510 is not zero the X speed is then reversed.
; with C and V from its add; Y the table offset.
; 16-BIT: OBJ_VX is one 16-bit copy from the table's word and OBJ_VY one 16-bit store of $FB80.
LeapAwayFromPlayerTable:
.a8
.i8
    inc OBJ_SUBSTATE,x
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LeapAwayFromPlayerTableVxLos,y
    sta OBJ_VX,x
    lda #$FB80
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda OBJ_WORK_E,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original StartThenBlinkAndExpire 71:C7A0
; WHAT IT DOES: The first time (state 0) starts the object from its record and sets f3510 to
; HOW: LoadObjectRecord; a decrement; ClearObject as a tail jump.
; Entry: X object, D clear. Exit: as the last store, load, AND or decrement left them; Y 11 after
; $10. After that it counts f3510 down, removing the object at zero; otherwise it shows frame 0,
; or its life_timer as the frame on every fourth count.
; the record start.
StartThenBlinkAndExpire:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$10
    sta OBJ_WORK_E,x
    rts
@at0:
    dec OBJ_WORK_E,x
    bne @at1
    JUMP VecClearObject
@at1:
    stz OBJ_FRAME,x
    lda OBJ_WORK_E,x
    and #$03
    bne @at2
    lda OBJ_WORK_D,x
    sta OBJ_FRAME,x
@at2:
    rts

; @original PickStateByPlayerDistanceB 70:BF31
; WHAT IT DOES: PickStateByPlayerDistance in this stage's overlay, with its state table at
; HOW: The shared body. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from
; the disc (@disc).
; overlay address $BF57.
; Entry, exit: as PickStateByPlayerDistance.
; 16-BIT: no 16-bit run: the original tests the HIGH bytes of OBJ_X and OBJ_Y alone, 8-bit accesses at the doubled slot (C kept).
PickStateByPlayerDistanceB:
.a8
.i8
    stz OBJ_SUBSTATE,x
    SLOT2F
    lda OBJ_X+1,y
    YKEEP
    beq @at0
    lda #$03
    sta OBJ_STATE,x
    rts
@at0:
    SLOT2F
    lda OBJ_Y+1,y
    YKEEP
    beq @at1
    lda #$04
    sta OBJ_STATE,x
    rts
@at1:
    CALL VecPlayerDistanceSum
    and #$0F
    tay
    lda PickStateByPlayerDistanceBStates,y
    sta OBJ_STATE,x
    rts

; @original PickSpeedAndTurnFromTableC 70:BFAA
; WHAT IT DOES: PickSpeedAndTurnFromTable in this stage's overlay, with its table at overlay
; HOW: The shared body. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from
; the disc (@disc).
; address $BFD6.
; Entry, exit: as PickSpeedAndTurnFromTable.
; 16-BIT: OBJ_VX and OBJ_VY are each one 16-bit copy from the table's word.
PickSpeedAndTurnFromTableC:
.a8
.i8
    lda OBJ_WORK_I,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda PickSpeedAndTurnFromTableCVxLos,y
    sta OBJ_VX,x
    lda PickSpeedAndTurnFromTableCVyLos,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_WORK_E,x
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    JUMP VecNegateVelocityX
@at0:
    rts

; @original TurnOnRandomBeatWalkB 71:C13E
; WHAT IT DOES: A walk that turns on a random beat: at its first step it turns to the player's side,
; HOW: The shared body; the two tables lie between the two parts and stay data. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object, D clear. Exit: first step: A the timer, N, Z from the new step, C and V from
; takes an X speed from a table at overlay address $C16F (two bytes by side), picks life_timer
; at random from eight bytes at $C173, stops the animation and moves on; after that it runs
; TurnOnRandomBeatWalkFollowB.
; NextRandom, Y its index; later as TurnOnRandomBeatWalkFollowB.
; 16-BIT: OBJ_VX is one 16-bit store of the table's two bytes swapped (the table holds the high byte first).
TurnOnRandomBeatWalkB:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne TurnOnRandomBeatWalkFollowB
    CALL VecSideOfPlayer
    and #$01
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda TurnOnRandomBeatWalkBVxHis,y
    xba
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecNextRandom
    and #$07
    tay
    lda TurnOnRandomBeatWalkBWorkDs,y
    sta OBJ_WORK_D,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
    rts

; @original TurnOnRandomBeatWalkFollowB 71:C17B
; WHAT IT DOES: The later steps of TurnOnRandomBeatWalkB: animates the object facing the player (list 2),
; HOW: StepFramesFacingPlayerC, a decrement, ApplyVelocityX as a tail jump.
; Entry: X object, D clear. Exit: as the animation step, the decrement and ApplyVelocityX leave them
; counts life_timer down and moves it along X; at zero it enters state 5 with step 0.
; (A 5 and N, Z clear at zero).
TurnOnRandomBeatWalkFollowB:
.a8
.i8
    ldy #$02
    jsr StepFramesFacingPlayerC
    dec OBJ_WORK_D,x
    beq @done
    JUMP VecApplyVelocityX
@done:
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original StartThenAnimateAndExpire 70:BDC4
; WHAT IT DOES: The first time (state 0) starts the object from its record, sets f2a10 to its
; HOW: LoadObjectRecord; StepObjectFrames; the last two as tail jumps. The 65816 form: tables read from the disc
; (@disc).
; Entry: X object, D clear. Exit: as the last step that ran left them.
; life_timer plus 3 and f3510 to $28. After that it animates along the list whose pointer its
; life_timer picks (a table at overlay address $BDF8) and counts f3510 down; at zero the object
; removes itself, otherwise it goes on as FollowParentYAndLeave.
; 16-BIT: the list pointer in zTemp10-11 is one 16-bit copy from the table.
StartThenAnimateAndExpire:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_WORK_D,x
    clc
    adc #$03
    sta OBJ_SPRITE_SET,x
    lda #$28
    sta OBJ_WORK_E,x
    rts
@at0:
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda StartThenAnimateAndExpireLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @at1
    JUMP VecClearObject
@at1:
    jmp FollowParentYAndLeave

; @original StartAndMakeNeighbour 71:C2FD
; WHAT IT DOES: Starts the object from its record, empties the slot after it and starts an object
; HOW: LoadObjectRecord, ClearObjectInY, StartObjectAtPlace.
; Entry: X object, D clear. Exit: A $50 and N, Z clear; C from the record; Y the neighbour's slot;
; of type $2D there at its place, sets its own f3670 to 1 and its life_timer to $50.
; X kept.
StartAndMakeNeighbour:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$2D
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_I,x
    lda #$50
    sta OBJ_WORK_D,x
    rts

; @original SpawnShotFromFrame 71:C51F
; WHAT IT DOES: When the object's frame is $2B or more, starts an object of type $35 at its place
; HOW: FindFreeSlotFrom30, StartObjectAtPlace, three copies.
; Entry: X object, D clear. Exit: A the frame (the last byte copied), N, Z from it; C as the slot
; in a free slot from $30, facing as this one does, with this frame in its life_timer.
; search left it; Y the slot; X kept.
SpawnShotFromFrame:
.a8
.i8
    lda OBJ_FRAME,x
    cmp #$2B
    bcc @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$35
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda OBJ_FRAME,x
    sta OBJ_WORK_D,y
@at0:
    rts

; @original StartWithFrameAndFace 71:C76B
; WHAT IT DOES: The first time (state 0) starts the object from its record, gives it a frame from
; HOW: LoadObjectRecord, SideOfPlayer, NegateVelocityX. The 65816 form: tables read from the disc (@disc).
; Entry: X object, D clear. Exit: as the last call or test left them; Y the life_timer used as the
; a table at overlay address $C787 by its life_timer, and turns its X speed round when the player is
; on its left; later states go on as CountdownThenFallOrBecomeType9B.
; table index.
StartWithFrameAndFace:
.a8
.i8
    lda OBJ_STATE,x
    beq :+
    jmp CountdownThenFallOrBecomeType9B
:
    CALL VecLoadObjectRecord
    ldy OBJ_WORK_D,x
    lda StartWithFrameAndFaceFrames,y
    sta OBJ_FRAME,x
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original CountdownSoundThenNextState 70:BD34
; WHAT IT DOES: Counts the object's f3510 down; at zero plays sound $26, sets f3510 to $40 and
; HOW: A decrement; the rest only at zero.
; Entry: X object. Exit: N, Z from the timer, or A 2 and N, Z from the new state; C, V and Y as
; f3250 to 2, and moves the object on to its next state.
; the sound call left them at zero; X kept.
CountdownSoundThenNextState:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$26
    CALL VecSoundCommand
    lda #$40
    sta OBJ_WORK_E,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SoundEveryFourthFrame 71:C0F5
; WHAT IT DOES: Plays sound $22 on the frames when the low two bits of the object's f3618 are zero.
; HOW: One test and the call.
; Entry: X object. Exit: A the masked bits and N, Z from them when no sound; else as the sound
; call left them.
SoundEveryFourthFrame:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$03
    bne @at0
    lda #$22
    CALL VecSoundCommand
@at0:
    rts

; @original CountdownSoundThenFollowParent 70:BC74
; WHAT IT DOES: Counts f3510 down; at zero it plays sound $25, sets f3250 to 2, stops its
; HOW: A decrement, SoundCommand, FollowParentYAndLeave as a tail jump.
; Entry: X object, D clear. Exit: as FollowParentYAndLeave.
; animation and advances its step. Then, every frame, it goes on as FollowParentYAndLeave.
CountdownSoundThenFollowParent:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$25
    CALL VecSoundCommand
    lda #$02
    sta OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    jmp FollowParentYAndLeave

; @original AnimateThenNumberGroupAndLeave 70:BB9A
; WHAT IT DOES: Steps the frame list picked by bit 0 of f3618 (two pointers at overlay address
; HOW: StepObjectFrames, a loop over the slots, ClearObject. The 65816 form: tables read from the disc (@disc).
; Entry: X object, D clear. Exit: when the list went on, as StepObjectFrames; when it ended, A, N, Z,
; $BBE5). When the list has ended it numbers the group it belongs to: from the slot in f37d0 up to
; f3828, each object of kind $26 below state 4 gets its place in the group in next_kind and the
; group's first slot in f37d0. Then it removes itself.
; C from the loop's last compare and Y the end slot (X kept); clobbers zTemp00, zTemp01, zTemp03.
; 16-BIT: the list pointer in zTemp10-11 is one 16-bit copy from the table.
AnimateThenNumberGroupAndLeave:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$01
    asl a
    tay
    rep #$20
    .a16
    lda AnimateThenNumberGroupAndLeaveLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    ldy OBJ_WORK_M,x
    stz <zTemp00
    lda OBJ_WORK_N,x
    sta <zTemp01
    inc <zTemp01
@LBBBC:
    lda OBJ_KIND,y
    cmp #$26
    bne @at1
    lda OBJ_STATE,y
    cmp #$04
    bcs @at1
    lda <zTemp00
    bne @at2
    sty <zTemp03
@at2:
    lda <zTemp00
    sta OBJ_START_ARG,y
    lda <zTemp03
    sta OBJ_WORK_M,y
    inc <zTemp00
@at1:
    iny
    cpy <zTemp01
    bcc @LBBBC
    CALL VecClearObject
@at0:
    rts

; @original AnimateMoveThenSetUpAtRandom 71:C02B
; WHAT IT DOES: Animates the object facing the player (list 4), moves it, and counts life_timer
; HOW: StepFramesFacingPlayerC, ApplyVelocity, a decrement, then the calls named.
; Entry: X object, D clear. Exit: while counting, N, Z from the timer, C and V from ApplyVelocity,
; down; at zero it plays sound $93, picks a speed and turn (PickSpeedAndTurnFromTableC), sets
; f36c8 to $18 plus seven random bits, stops its animation and advances its step.
; Y as the animation step left it; at zero A the timer value, N, Z from the new step, C and V from
; the add of $18.
AnimateMoveThenSetUpAtRandom:
.a8
.i8
    ldy #$04
    jsr StepFramesFacingPlayerC
    CALL VecApplyVelocity
    dec OBJ_WORK_D,x
    bne @at0
    lda #$93
    CALL VecSoundCommand
    jsr PickSpeedAndTurnFromTableC
    CALL VecNextRandom
    and #$7F
    clc
    adc #$18
    sta OBJ_WORK_J,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original FollowPreviousPieceB 71:C6A4
; WHAT IT DOES: FollowPreviousPiece with the frame base $27 and its row table at overlay address $C71B.
; HOW: The shared body. The 65816 form: tables read from the disc (@disc).
; Entry, exit: as FollowPreviousPiece.
FollowPreviousPieceB:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    lda OBJ_HIT_REACTION+87,x
    sta OBJ_HITBOX_ON,x
    lda OBJ_SPRITE_SET+87,x
    sec
    sbc #$27
    cmp #$13
    bcc @at1
    lda #$13
@at1:
    asl a
    asl a
    tay
    lda FollowPreviousPieceBHitboxDxs,y
    sta OBJ_HITBOX_DX,x
    lda FollowPreviousPieceBHitboxDxs+1,y
    sta OBJ_HITBOX_DY,x
    lda FollowPreviousPieceBHitboxHalfWs,y
    sta OBJ_HITBOX_HALF_W,x
    lda FollowPreviousPieceBHitboxHalfWs+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda OBJ_FRAME+87,x
    sta OBJ_FACING_LEFT,x
    rts

; @original StartSidewaysAndSpawn29 70:BC17
; WHAT IT DOES: Loads the record, sets f3510 to $28, reverses its X speed when it faces left, moves along X
; HOW: LoadObjectRecord, NegateVelocityX, ApplyVelocityX, FindFreeSlotFrom50, StartObjectAtPlace. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object, D clear. Exit: A the copied f3568 and N, Z from it, C 1, Y the new slot, V from the table
; and takes its speeds from a table of eight-byte rows at overlay address $BC64 (X high, X low, Y high, Y low
; pairs by facing) picked by life_timer; then starts an object of type $29 at its place from a free slot from
; $50, which takes its f3568.
; index add; with no free slot, as FindFreeSlotFrom50 left them.
; 16-BIT: OBJ_VX and OBJ_VY are each one 16-bit copy from the table's word.
StartSidewaysAndSpawn29:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$28
    sta OBJ_WORK_E,x
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    CALL VecApplyVelocityX
    lda OBJ_WORK_D,x
    asl a
    asl a
    asl a
    sta <zTemp00
    lda OBJ_FACING_LEFT,x
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StartSidewaysAndSpawn29VxLos,y
    sta OBJ_VX,x
    lda StartSidewaysAndSpawn29VyLos,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecFindFreeSlotFrom50
    bcc @at1
    lda #$29
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_F,x
    sta OBJ_WORK_F,y
@at1:
    rts

; @original StartSidewaysAndSpawn29B 70:BCFD
; WHAT IT DOES: Loads the record, sets f3510 to $40, reverses its X speed when it faces left and moves along X;
; HOW: LoadObjectRecord, NegateVelocityX, ApplyVelocityX, FindFreeSlotFrom50, StartObjectAtPlace, ApplyVelocityX. The
; 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last ApplyVelocityX; Y the facing.
; starts an object of type $29 at its place from a free slot from $50 (when there is one), with life_timer 1 and
; this object's f3568; then takes an X speed (high byte) from a table at overlay address $BD32 by its facing and
; moves along X again.
; The reversal ran in no script: the draft stops there, so liftcmp does not judge it.
; 16-BIT: no 16-bit run: only the HIGH byte of OBJ_VX is stored (the original's _HI alone), 8-bit at the doubled slot.
StartSidewaysAndSpawn29B:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$40
    sta OBJ_WORK_E,x
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    CALL VecApplyVelocityX
    CALL VecFindFreeSlotFrom50
    bcc @at1
    lda #$29
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_D,y
    lda OBJ_WORK_F,x
    sta OBJ_WORK_F,y
@at1:
    ldy OBJ_FACING_LEFT,x
    lda StartSidewaysAndSpawn29BVxHis,y
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    plx
    CALL VecApplyVelocityX
    rts

; @original BurstIntoEightPieces 71:C619
; WHAT IT DOES: Empties the slot after its own, then starts up to eight objects of type $34 at its place, each from
; HOW: ClearObjectInY, a loop of FindFreeSlotFrom30 and StartObjectAtPlace; the piece number is kept in zHitSlot and
; The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object, D clear. Exit: A $9C, N set, Z clear; C and Y from the last compare or slot search.
; a free slot from $30, with its facing and, from a table of six-byte rows at overlay address $C674 by the piece
; number, its life_timer, f3510, X speed and Y speed; it stops at the first piece that finds no slot. Then it becomes
; kind $9C in state 0.
; the object in zRichterObject while the table is read.
; 16-BIT: OBJ_VX and OBJ_VY are each one 16-bit store; the table holds the high byte first, so each word is the table's two bytes swapped (XBA).
BurstIntoEightPieces:
.a8
.i8
    txa
    tay
    iny
    CALL VecClearObjectInY
    CLY_KEEP
@at1:
    sty <zHitSlot
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$34
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    stx <zRichterObject
    lda <zHitSlot
    asl a
    sta <zTemp00
    asl a
    clc
    adc <zTemp00
    tax
    lda BurstIntoEightPiecesWorkDs,x
    sta OBJ_WORK_D,y
    lda BurstIntoEightPiecesWorkDs+1,x
    sta OBJ_WORK_E,y
    rep #$20
    .a16
    lda BurstIntoEightPiecesVxHis,x
    xba
    pha
    lda BurstIntoEightPiecesVyHis,x
    xba
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VY,x
    pla
    sta OBJ_VX,x
    sep #$20
    .a8
    ldx <zRichterObject
    ldy <zHitSlot
    iny
    cpy #$08
    bcc @at1
@at0:
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @original StartGroupThenThrow 70:B92E
; WHAT IT DOES: Loads the record. When bit 7 of next_kind is clear, next_kind is the number of followers: it
; HOW: LoadObjectRecord, a loop of ClearObjectInY and StartObjectAtPlace, then the three calls.
; Entry: X object, D clear. Exit: as PickAngleAtRandom.
; starts that many objects of type $26 in the slots after its own, each numbered from $81 in next_kind and
; given this object's slot in f37d0 and the group's last slot in f3828 (this object's f37d0 is its own slot,
; f3828 its slot plus the count). Then it clears bit 7 of next_kind, faces opposite to bit 0 of it, and runs
; ThrowByNextKind, PickTimersAtRandom and PickAngleAtRandom.
StartGroupThenThrow:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    bmi @at0
    txa
    sta OBJ_WORK_M,x
    clc
    adc OBJ_START_ARG,x
    sta OBJ_WORK_N,x
    txa
    tay
    iny
    lda #$81
    sta <zTemp00
@at1:
    CALL VecClearObjectInY
    lda #$26
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_START_ARG,y
    txa
    sta OBJ_WORK_M,y
    lda OBJ_WORK_N,x
    sta OBJ_WORK_N,y
    inc <zTemp00
    iny
    dec OBJ_START_ARG,x
    bne @at1
@at0:
    lda OBJ_START_ARG,x
    and #$7F
    sta OBJ_START_ARG,x
    and #$01
    eor #$01
    sta OBJ_FACING_LEFT,x
    jsr ThrowByNextKind
    jsr PickTimersAtRandom
    jsr PickAngleAtRandom
    rts

; @original ContactWithPlayerBox14By20 70:B85D
; WHAT IT DOES: Tests whether the object, as a block of width $14 and height $20, touches the player: sets those
; HOW: Two stores and ContactWithPlayer as a tail jump.
; Entry: X object. Exit: as ContactWithPlayer.
; two sizes and runs ContactWithPlayer.
ContactWithPlayerBox14By20:
.a8
.i8
    lda #$14
    sta <zTemp08
    lda #$20
    sta <zTemp09
    JUMP ContactWithPlayer

; ---- The disc's tables this file reads (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 5
; @disc bytes SetHitboxDxFromFrameHitboxDxs 70:B928 6
; @disc bytes SetHitboxFromFrameRowsHitboxDxs 70:BDA8 28
; @disc bytes SetHitboxFromFrameRowsHitboxHalfWs 70:BDAA 26
; @disc bytes SetHitboxFromFrameRowsIndirectHitboxDxs 71:C6E6 25
; @disc bytes SetHitboxFromFrameRowsIndirectHitboxDxs2 71:C6FF 28
; @disc bytes SetHitboxFromFrameRowsIndirectHitboxHalfWs 71:C701 26
; @disc bytes LaunchHopByF3510VxHis 71:C45C 2
; @disc bytes ThrowByNextKindVxHis 70:B9A3 2
; @disc ptrs AnimateThenState1Lists 70:BA5D 2
; @disc ptrs RichterColumnOffsets 70:BB4D 2
; @disc bytes PickTimersAtRandomWorkEs 70:B9B9 8
; @disc bytes PickAngleAtRandomWorkGs 70:B9D5 8
; @disc ptrs AnimateMoveAndSagLists 70:BCD1 2
; @disc ptrs StepFramesFacingPlayerCLists 70:BEFE 5
; @disc bytes FaceThePlayerInSomeStatesFacingLefts 71:C293 8
; @disc bytes NextPhaseAtRandomWorkDs 71:C4CE 4
; @disc bytes ChooseNextMoveWhenFacingAwayWorkIs 70:BAD5 16
; @disc bytes ChooseNextMoveWhenFacingAwayWorkKs 70:BAE5 12
; @disc bytes ChooseNextMoveWhenFacingAwayWorkJs 70:BAF1 2
; @disc ptrs WalkWhileFrameChangesBLists 71:C356 2
; @disc bytes WalkWhileFrameChangesBVxHis 71:C35A 20
; @disc bytes LeapAwayFromPlayerTableVxLos 71:C569 16
; @disc bytes PickStateByPlayerDistanceBStates 70:BF57 16
; @disc bytes PickSpeedAndTurnFromTableCVxLos 70:BFD6 64
; @disc bytes PickSpeedAndTurnFromTableCVyLos 70:BFD8 62
; @disc bytes TurnOnRandomBeatWalkBVxHis 71:C16F 12
; @disc bytes TurnOnRandomBeatWalkBWorkDs 71:C173 8
; @disc ptrs StartThenAnimateAndExpireLists 70:BDF8 2
; @disc bytes StartWithFrameAndFaceFrames 71:C787 5
; @disc ptrs AnimateThenNumberGroupAndLeaveLists 70:BBE5 2
; @disc bytes FollowPreviousPieceBHitboxDxs 71:C71B 80
; @disc bytes FollowPreviousPieceBHitboxHalfWs 71:C71D 78
; @disc bytes StartSidewaysAndSpawn29VxLos 70:BC64 16
; @disc bytes StartSidewaysAndSpawn29VyLos 70:BC66 14
; @disc bytes StartSidewaysAndSpawn29BVxHis 70:BD32 2
; @disc bytes BurstIntoEightPiecesWorkDs 71:C674 48
; @disc bytes BurstIntoEightPiecesVxHis 71:C676 46
; @disc bytes BurstIntoEightPiecesVyHis 71:C678 44
; @disc bytes AnimList_05_C590 71:C590 5
; @disc bytes AnimList_05_BD63 70:BD63 35
; @disc bytes AnimList_05_BA61 70:BA61 9
; @disc bytes AnimList_05_BA6A 70:BA6A 9
; @disc bytes AnimList_05_D040 71:D040 295
; @disc bytes AnimList_05_FE03 72:FE03 1
; @disc bytes AnimList_05_BCD5 70:BCD5 5
; @disc bytes AnimList_05_BCDA 70:BCDA 5
; @disc bytes AnimList_05_BF08 70:BF08 13
; @disc bytes AnimList_05_BF15 70:BF15 9
; @disc bytes AnimList_05_BF1E 70:BF1E 9
; @disc bytes AnimList_05_BF27 70:BF27 3
; @disc bytes AnimList_05_BF2A 70:BF2A 7
; @disc bytes AnimList_05_C35C 71:C35C 9
; @disc bytes AnimList_05_C365 71:C365 9
; @disc bytes AnimList_05_BDFC 70:BDFC 17
; @disc bytes AnimList_05_BE0D 70:BE0D 5
; @disc bytes AnimList_05_BBE9 70:BBE9 11
; @disc bytes AnimList_05_BBF4 70:BBF4 11
