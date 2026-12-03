; The enemy routines of asm/rondo/object/enemies_stage0b_temp.s converted for the SA-1: object routines of the stage overlays whose enemy kinds the
; original lists together. Conventions: snes/game/player_input.s's head; macros: huc.inc, slot.inc and the word macros below.
;
; The tables and animation lists the routines read are the disc's own, as the overlay held them, declared by @disc lines (the lists
; the routines hand to StepObjectFrames in zTemp10-11 are local tables of this file: the callee reads them in the data bank it was called
; with). The words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept.

.p816
.include "state.inc"
.include "huc.inc"

.export CountdownThenState4B, ChangeToType9BB, SixteenBitTimerToState8
.export NoOpStateA, SetXSpeedFromFacing, EnterState6WhenHitHard
.export EnterState7IfYHighOrFlagged, NoOpStateB, LaunchHopByFacing
.export CountdownStopThenState2, StepFramesFacingPlayerD, PickSpeedAndTurnFromTable
.export WaitThenState2C, BecomeType9CWhenAnimationEndsB, LoadRecordStartAngle40B
.export FrameOneBWhenFallingElseAnimate, FaceThePlayerInSomeStatesB, AnimateAlongListC3C2
.export SwingOnCosineB, TurnOnRandomBeatWalkC, TurnOnRandomBeatWalkFollowC
.export StartFlyerAtRandom, PlaceAtRandomOnEdge, SwoopOnCosineC
.export FlashFallAnimateThenRemove, StartAndMakeNeighbourB, EnterNextStateWhenHitOrPlayerNear
.export BurstWhenFlaggedHitB, SpawnSixPiecesB, SoundEveryFourthFrameC
.export StartFromScreenEdgeByPlayer, StartPieceInSlotsFrom28, SpawnType2AThenRestartTimer
.export PickStateByPlayerDistanceC, AnimateMoveThenSetUpNextStepB, KnockedUpWhenHitB
.export KnockedUpWhenHit, SetHitboxFromFrameRowsC, FollowPreviousPiece
.export LoadObjectRecordFromTable, SwingOnCosineThenLeapAtPlayer, LaunchWithSoundThenDrift
.export StartAtRandomSpeedAndHeight, ChargeWhenPlayerNearB


.segment "CODE"
.a8
.i8

; The animation lists and records the routines point at (listed before the other tables: a pointer takes the first table that holds it).
; @disc load stage 11
; @disc bytes AnimList_LBBC7 70:BBC7 17
; @disc bytes AnimList_LC3C2 71:C3C2 9
; @disc bytes AnimList_LBE22 70:BE22 49
; @disc bytes AnimList_L9346 6C:9346 9
; @disc bytes AnimList_LB996 70:B996 5
; @disc bytes StepFramesFacingPlayerDLists_LB614 70:B614 13
; @disc bytes StepFramesFacingPlayerDLists_LB621 70:B621 9
; @disc bytes StepFramesFacingPlayerDLists_LB62A 70:B62A 9
; @disc bytes StepFramesFacingPlayerDLists_LB633 70:B633 3
; @disc bytes StepFramesFacingPlayerDLists_LB636 70:B636 7
; @disc bytes ObjectRecords1173Data 70:AA05 1270

; @disc load stage 11
; @disc bytes AnimationSounds_T 70:BE8E 15

; @original CountdownThenState4B 70:B8EA
; WHAT IT DOES: The same as CountdownThenState4, at this overlay's copy of it.
; HOW: The shared body; the f3510 timer is counted down and at zero the object enters state 4.
; Entry, exit: as CountdownThenState4.
CountdownThenState4B:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @original ChangeToType9BB 70:B954
; WHAT IT DOES: The same as ChangeToType9B, at this overlay's copy of it.
; HOW: The shared body.
; Entry, exit: as ChangeToType9B.
ChangeToType9BB:
.a8
.i8
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
@at0:
    rts

; @original SixteenBitTimerToState8 70:B9C7
; WHAT IT DOES: While the object is in state 5, counts its sixteen bit timer (f35c0 low, f3568
; high) down by one a frame; when the whole timer reaches zero the object enters state 8.
; HOW: A subtract of one from the low byte with the borrow carried into the high byte; the two
; are then ORed (the low byte read again) to test for zero.
; OBJ_WORK_F and OBJ_WORK_G are two separate byte arrays (the timer's halves are not adjacent in memory), so the 16-bit countdown stays on its two bytes.
; Entry: X object. Exit: A and N, Z from the last compare, OR or load; C and V from the high
; byte's subtract when it ran; X and Y kept.
SixteenBitTimerToState8:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$05
    bne @at0
    lda OBJ_WORK_G,x
    sec
    sbc #$01
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    sbc #$00
    sta OBJ_WORK_F,x
    ora OBJ_WORK_G,x
    bne @at0
    lda #$08
    sta OBJ_STATE,x
@at0:
    rts

; @original NoOpStateA 70:BC6E
; WHAT IT DOES: A state handler that does nothing.
; HOW: Returns at once.
; Entry: nothing. Exit: everything kept.
NoOpStateA:
.a8
.i8
    rts

; @original SetXSpeedFromFacing 70:BCED
; WHAT IT DOES: Sets the object's X speed from a two byte entry of a table by which way it faces
; (the facing byte times two).
; HOW: The table is at overlay address $BD0F: the low byte first, then the high byte.
; OBJ_VX is one table word copied by 16-bit load and store (X doubled, pushed and pulled back). A, N, Z at the exit (the low byte loaded last) are not read by the dispatch and not reproduced.
; Entry: X object. Exit: A the low speed byte; N, Z from it; C bit 7 of the facing byte; Y the
; entry's offset; X kept.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes SetXSpeedFromFacingSpeeds 70:BD0F 4
SetXSpeedFromFacing:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda SetXSpeedFromFacingSpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    rts

; @original EnterState6WhenHitHard 70:BE9D
; WHAT IT DOES: Sends the object to state 6, step 0, when its f3670 is set, its state is under 6
; and the hit it has taken is 5 or more.
; HOW: The three tests in that order, each stopping at the first that fails. The last arm ran in
; no script: the draft stops there; it waits for coverage (PROCEDURE section 6).
; Entry: X object. Exit: A and N, Z, C from the last load or compare; X and Y kept.
EnterState6WhenHitHard:
.a8
.i8
    lda OBJ_WORK_I,x
    beq @at0
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original EnterState7IfYHighOrFlagged 70:BEB9
; WHAT IT DOES: Sends the object to state 7 when its Y position's high byte is not zero or bit 7
; of its status flags is set.
; HOW: Tests the high byte, then the flag. The arm that enters the state ran in no script: the
; draft stops there; it waits for coverage (PROCEDURE section 6).
; OBJ_Y's high byte alone is tested for zero (8-bit by Y doubled).
; Entry: X object. Exit: A the last value loaded; N, Z from it; X, Y and C kept.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept.
EnterState7IfYHighOrFlagged:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at1
@at0:
    lda #$07
    sta OBJ_STATE,x
@at1:
    rts

; @original NoOpStateB 70:BFC5
; WHAT IT DOES: A state handler that does nothing.
; HOW: Returns at once.
; Entry: nothing. Exit: everything kept.
NoOpStateB:
.a8
.i8
    rts

; @original LaunchHopByFacing 70:BFFC
; WHAT IT DOES: Launches the object in a hop like LaunchHopByF3510, with frame $38, this
; overlay's table of X speeds at $C01E, indexed by which way the object faces.
; HOW: The shared hop body.
; OBJ_VX = the table byte as its high byte, 0 low (XBA, then 16-bit store) and OBJ_VY = $FD00 are 16-bit stores (A, N, Z differ; the next load sets A).
; Entry: X object. Exit: A 8; N, Z from the step byte's new value; Y the facing byte; X and C
; kept.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes LaunchHopByFacingVxHis 71:C01E 2
LaunchHopByFacing:
.a8
.i8
    ldy OBJ_FACING_LEFT,x
    lda LaunchHopByFacingVxHis,y
    pha
    txa
    asl a
    tay
    pla
    xba
    lda #$00
    rep #$20
.a16
    sta OBJ_VX,y
    lda #$FD00
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$38
    sta OBJ_FRAME,x
    lda #$08
    sta OBJ_WORK_G,x
    inc OBJ_SUBSTATE,x
    rts

; @original CountdownStopThenState2 71:C041
; WHAT IT DOES: Counts the object's f35c0 timer down and, when it reaches zero, stops its
; animation and sends it to state 2.
; HOW: One decrement of the timer; the rest only at zero.
; Entry: X object. Exit: A and N, Z from the timer, or A 2 at zero; X, Y and C kept.
CountdownStopThenState2:
.a8
.i8
    dec OBJ_WORK_G,x
    bne @at1
    stz OBJ_ANIM_STEP,x
@at0:
    stz OBJ_ANIM_TIMER,x
    lda #$02
    sta OBJ_STATE,x
@at1:
    rts

; @original StepFramesFacingPlayerD 70:B5F5
; WHAT IT DOES: Turns the object to face the player and steps its animation along the list whose
; pointer is the pair of bytes at overlay address $B60A plus Y (StepFramesFacingPlayerC in this
; stage's overlay).
; HOW: SideOfPlayer, the pointer into zTemp10-11, then StepObjectFrames as a tail jump.
; The list pointer is one table word copied to zTemp10-11 by 16-bit load and store (A, N, Z differ; the callee sets them).
; Entry: X object, Y the list's offset, D clear. Exit: as StepObjectFrames. Clobbers zTemp00,
; zTemp10-11.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc ptrs StepFramesFacingPlayerDLists 70:B60A 5
StepFramesFacingPlayerD:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
.a16
    lda StepFramesFacingPlayerDLists,y
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @original PickSpeedAndTurnFromTable 70:B6B6
; WHAT IT DOES: Sets the object's X and Y speeds from a table of four byte entries by its f3670,
; adds one to f3510, and reverses its X speed when the player is on its left.
; HOW: The table is at overlay address $B6E2 (X low, X high, Y low, Y high; loads run high byte
; first); SideOfPlayer; NegateVelocityX as a tail jump.
; OBJ_VX and OBJ_VY are each one table word copied by 16-bit load and store (X doubled, pushed and pulled back).
; Entry: X object, D clear. Exit: A the side bit (0) or the new X speed's high byte after the
; negate, N, Z, C and V from it; Y the entry's offset; X kept. Clobbers zTemp00.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes PickSpeedAndTurnFromTableVxLos 70:B6E2 64
; @disc bytes PickSpeedAndTurnFromTableVyLos 70:B6E4 62
PickSpeedAndTurnFromTable:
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
    lda PickSpeedAndTurnFromTableVxLos,y
    sta OBJ_VX,x
    lda PickSpeedAndTurnFromTableVyLos,y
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

; @original WaitThenState2C 70:B89D
; WHAT IT DOES: A two-step wait like WaitThenState2: the first pass sets f34b8 to $1C and the step
; to 1; later passes animate the object facing the player (list index 2) and count the timer down;
; at zero the object enters state 2.
; HOW: StepFramesFacingPlayerD with Y 2, then a decrement.
; Entry: X object, D clear. Exit: as WaitThenState2.
WaitThenState2C:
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
    jsr StepFramesFacingPlayerD
    dec OBJ_WORK_D,x
    bne @at1
    lda #$02
    sta OBJ_STATE,x
@at1:
    rts

; @original BecomeType9CWhenAnimationEndsB 70:B8BB
; WHAT IT DOES: Animates the object (list 8, facing the player) and, when the animation list has
; ended, turns it into an object of type $9C in state 0.
; HOW: StepFramesFacingPlayerD with Y 8; the list ending decides.
; Entry: X object, D clear. Exit: as BecomeType9CWhenAnimationEnds.
BecomeType9CWhenAnimationEndsB:
.a8
.i8
    ldy #$08
    jsr StepFramesFacingPlayerD
    bne @at0
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
@at0:
    rts

; @original LoadRecordStartAngle40B 70:B8F5
; WHAT IT DOES: LoadRecordStartAngle40, in this stage's overlay: starts the object from its record,
; moves it by its velocity, and sets its angle's high byte to $40.
; HOW: LoadObjectRecord, ApplyVelocity, one store.
; Entry, exit: as LoadRecordStartAngle40.
LoadRecordStartAngle40B:
.a8
.i8
    CALL VecLoadObjectRecord
    CALL VecApplyVelocity
    lda #$40
    sta OBJ_WORK_F,x
    rts

; @original FrameOneBWhenFallingElseAnimate 70:BBB1
; WHAT IT DOES: An object that is not rising (Y speed high byte positive) takes frame $1B; one
; that is rising animates along the list at overlay address $BBC7.
; HOW: Tests the speed's sign; StepObjectFrames as a tail jump.
; OBJ_VY's sign is one 16-bit load (N as the original, kept by SEP for BMI; Z, A differ and the code after sets A).
; Entry: X object, D clear. Exit: A $1B and N, Z from it when falling; else as StepObjectFrames.
; Clobbers zTemp10-11.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
FrameOneBWhenFallingElseAnimate:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    sep #$20
.a8
    bmi @at0
    lda #$1B
    sta OBJ_FRAME,x
    rts
@at0:
    rep #$20
.a16
    lda #.loword(AnimList_LBBC7)
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @original FaceThePlayerInSomeStatesB 70:BE84
; WHAT IT DOES: FaceThePlayerInSomeStates in this stage's overlay: turns the object to face the
; player when a table at overlay address $BE95 says its state is one that does.
; HOW: As FaceThePlayerInSomeStates.
; Entry, exit: as FaceThePlayerInSomeStates.
FaceThePlayerInSomeStatesB:
.a8
.i8
    ldy OBJ_STATE,x
    lda AnimationSounds_T+7,y
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @original AnimateAlongListC3C2 71:C3B6
; WHAT IT DOES: Steps the object's animation along the list at overlay address $C3C2.
; HOW: The pointer into zTemp10-11, then StepObjectFrames (a call, then a return).
; Entry: X object, D clear. Exit: as StepObjectFrames. Clobbers zTemp10-11.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
AnimateAlongListC3C2:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LC3C2)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rts

; @original SwingOnCosineB 71:C41F
; WHAT IT DOES: Gives the object a Y speed of its life_timer's angle's cosine (speed $00A0),
; moves it, and turns life_timer on by 2.
; HOW: ScaleByCosine with zTemp00-01 set to $00A0, ApplyVelocity.
; The scale $00A0 (zTemp00-01) and the product's upper two bytes (zProduct1-2: the original's SpriteFlipMask and zProduct2) copied to OBJ_VY are 16-bit; A, N, Z differ and the next call or load sets them.
; Entry: X object, D clear. Exit: A the new life_timer, N, Z, C and V from the add of 2; Y 0.
; Clobbers zTemp00-01, zTemp10-12, zProduct0-2, zMultiplierLo-Hi.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept.
SwingOnCosineB:
.a8
.i8
    rep #$20
.a16
    lda #$00A0
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_D,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
.a16
    lda <zProduct1
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocity
    lda OBJ_WORK_D,x
    clc
    adc #$02
    sta OBJ_WORK_D,x
    rts

; @original TurnOnRandomBeatWalkC 70:B84A
; WHAT IT DOES: A walk that turns on a random beat: at its first step it turns to the player's side,
; takes an X speed from a table at overlay address $B87B (two bytes by side), picks life_timer
; at random from eight bytes at $B87F, stops the animation and moves on; after that it runs
; TurnOnRandomBeatWalkFollowC.
; HOW: The shared body; the two tables lie between the two parts and stay data.
; OBJ_VX is one table word whose bytes are high first, so one 16-bit load, XBA (swap) and one 16-bit store (X doubled, pushed and pulled back).
; Entry: X object, D clear. Exit: first step: A the timer, N, Z from the new step, C and V from
; NextRandom, Y its index; later as TurnOnRandomBeatWalkFollowC.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes TurnOnRandomBeatWalkCVxHis 70:B87B 12
; @disc bytes TurnOnRandomBeatWalkCWorkDs 70:B87F 8
TurnOnRandomBeatWalkC:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne TurnOnRandomBeatWalkFollowC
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
    lda TurnOnRandomBeatWalkCVxHis,y
    xba
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    CALL VecNextRandom
    and #$07
    tay
    lda TurnOnRandomBeatWalkCWorkDs,y
    sta OBJ_WORK_D,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
    rts

; @original TurnOnRandomBeatWalkFollowC 70:B887
; WHAT IT DOES: The later steps of TurnOnRandomBeatWalkC: animates the object facing the player (list 2),
; counts life_timer down and moves it along X; at zero it enters state 5 with step 0.
; HOW: StepFramesFacingPlayerD, a decrement, ApplyVelocityX as a tail jump.
; Entry: X object, D clear. Exit: as the animation step, the decrement and ApplyVelocityX leave them
; (A 5 and N, Z clear at zero).
TurnOnRandomBeatWalkFollowC:
.a8
.i8
    ldy #$02
    jsr StepFramesFacingPlayerD
    dec OBJ_WORK_D,x
    beq @done
    JUMP VecApplyVelocityX
@done:
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original StartFlyerAtRandom 70:BA19
; WHAT IT DOES: Starts the object from its record with flash flags $8F, places it at random
; (PlaceAtRandomOnEdge), gives it a random f36c8 and a f35c0 from four bytes at overlay address
; $BA49 by two random bits, turns it to face the player and gives it a Y speed of $FF40.
; HOW: LoadObjectRecord, PlaceAtRandomOnEdge, NextRandom twice, SideOfPlayer.
; OBJ_VY = $FF40 is one 16-bit store (the routine returns; A, N, Z at the exit are not read).
; Entry: X object, D clear. Exit: A $40 and N, Z clear; C from the side compare; V from the
; random numbers; Y the table index.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes StartFlyerAtRandomWaits 70:BA49 8
StartFlyerAtRandom:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$8F
    sta OBJ_SPRITE_ATTR,x
    jsr PlaceAtRandomOnEdge
    CALL VecNextRandom
    sta OBJ_WORK_J,x
    CALL VecNextRandom
    and #$03
    tay
    lda StartFlyerAtRandomWaits,y
    sta OBJ_WORK_G,x
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FF40
    sta OBJ_VY,y
    sep #$20
.a8
    rts

; @original PlaceAtRandomOnEdge 70:BA51
; WHAT IT DOES: Puts the object at a random place chosen from a table of position pairs at overlay
; address $BA8A: the row group depends on which way the scroll moves (zTemp00 $10, $20 moving right,
; 0 moving left), the row on three random bits; its Y low byte comes from four bytes at $BABA by two
; more random bits; its Y high byte is cleared.
; HOW: NextRandom twice.
; OBJ_X is one table word copied by 16-bit load and store (X doubled, pushed and pulled back); OBJ_Y = the table byte zero-extended is one 16-bit store (the original clears the high byte and sets the low one).
; Entry: X object, D clear. Exit: A the Y byte, N, Z from it; C, V from the second NextRandom;
; Y its index. Clobbers zTemp00.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes PlaceAtRandomOnEdgeXs 70:BA8A 52
; @disc bytes PlaceAtRandomOnEdgeYs 70:BABA 4
PlaceAtRandomOnEdge:
.a8
.i8
    lda #$10
    sta <zTemp00
    lda ScrollSpeedX
    beq @at0
    bmi @at1
    lda #$20
    sta <zTemp00
    bra @at0
@at1:
    stz <zTemp00
@at0:
    CALL VecNextRandom
    and #$07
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
    lda PlaceAtRandomOnEdgeXs,y
    sta OBJ_X,x
    sep #$20
.a8
    plx
    CALL VecNextRandom
    and #$03
    tay
    lda PlaceAtRandomOnEdgeYs,y
    pha
    txa
    asl a
    tay
    pla
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y,y
    sep #$20
.a8
    rts

; @original SwoopOnCosineC 70:BABE
; WHAT IT DOES: Unless the object in slot $54 shows frame 4: gives the object an X speed of
; its f36c8's angle's cosine (speed $00A0), moves it along X, advances f36c8, moves it by its
; velocity, and when it is on the first screen down and under $E0 moves it on a state.
; HOW: ScaleByCosine, ApplyVelocityX, ApplyVelocity.
; The scale $00A0 (zTemp00-01) and the product word (zProduct1-2) copied to OBJ_VX are 16-bit; OBJ_Y is tested by its halves (high byte zero, low byte at least $E0): 8-bit.
; Entry: X object, D clear. Exit: as the last test, add or compare left them; Y 0 after the scale.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept.
SwoopOnCosineC:
.a8
.i8
    lda OBJ_FRAME+84
    cmp #$04
    beq SwoopOnCosine_at0
    rep #$20
.a16
    lda #$00A0
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_J,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
.a16
    lda <zProduct1
    sta OBJ_VX,y
    sep #$20
.a8
    CALL VecApplyVelocityX
    inc OBJ_WORK_J,x
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne SwoopOnCosine_at0
    lda OBJ_Y,y
    cmp #$E0
    bcs SwoopOnCosine_at0
    inc OBJ_STATE,x
SwoopOnCosine_at0:
    rts

; @original FlashFallAnimateThenRemove 70:BE09
; WHAT IT DOES: Sets the object's flash flags to $8B, moves it along Y, and animates it along the list
; at overlay address $BE22; when the list has ended the object removes itself.
; HOW: ApplyVelocityY, StepObjectFrames; ClearObject as a tail jump.
; Entry: X object, D clear. Exit: as StepObjectFrames, V from ApplyVelocityY. Clobbers zTemp10-11.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
FlashFallAnimateThenRemove:
.a8
.i8
    lda #$8B
    sta OBJ_SPRITE_ATTR,x
    CALL VecApplyVelocityY
    rep #$20
.a16
    lda #.loword(AnimList_LBE22)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original StartAndMakeNeighbourB 70:BEF1
; WHAT IT DOES: Starts the object from its record, empties the slot after it and starts an object
; of type $2C there at its place, and sets its own life_timer to $50.
; HOW: LoadObjectRecord, ClearObjectInY, StartObjectAtPlace.
; Entry: X object, D clear. Exit: A $50 and N, Z clear; C from the record; Y the neighbour's slot.
StartAndMakeNeighbourB:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$2C
    CALL VecStartObjectAtPlace
    lda #$50
    sta OBJ_WORK_D,x
    rts

; @original EnterNextStateWhenHitOrPlayerNear 70:BF05
; WHAT IT DOES: When the object has taken a hit, or the player is within $68 pixels along X and $18
; along Y, sets f3670 to 1 and moves the object on to its next state.
; HOW: DistanceXToPlayer and DistanceYToPlayer compared.
; Entry: X object, D clear. Exit: A, N, Z, C from the last test; V from the last distance;
; or A 1 and N, Z from the new state.
EnterNextStateWhenHitOrPlayerNear:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    bne @at0
    CALL VecDistanceXToPlayer
    cmp #$68
    bcs @at1
    CALL VecDistanceYToPlayer
    cmp #$18
    bcs @at1
@at0:
    lda #$01
    sta OBJ_WORK_I,x
    inc OBJ_STATE,x
@at1:
    rts

; @original BurstWhenFlaggedHitB 70:B53B
; WHAT IT DOES: When the object is not yet in state 6 and bit 7 of its status flags is set, plays
; sound $8B, spawns its six pieces (SpawnSixPiecesB), stops its f3250 and its animation and enters
; state 6.
; HOW: Two tests, SoundCommand, SpawnSixPiecesB.
; Entry: X object, D clear. Exit: A 6 and N, Z clear, C and V as the piece spawn left them when it
; burst; otherwise A, N, Z, C from the failing test; X kept.
BurstWhenFlaggedHitB:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    beq @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$8B
    CALL VecSoundCommand
    jsr SpawnSixPiecesB
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original SpawnSixPiecesB 70:B560
; WHAT IT DOES: Starts up to six objects of type $24 at the object's place, each from a free slot
; from $30, giving each its life_timer, f3510 and speeds from a four byte entry of a table at
; overlay address $B596.
; HOW: The body SpawnSixPiecesA has, with this type and table.
; Only the high bytes of the new piece's OBJ_VX and OBJ_VY are set (the low bytes stay): 8-bit stores by that slot doubled in X (X is reloaded from zRichterObject afterwards).
; Entry: X object, D clear. Exit: as SpawnSixPiecesA.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes SpawnSixPiecesBPieces 70:B596 24
SpawnSixPiecesB:
.a8
.i8
    CLY_KEEP
@at1:
    sty <zHitSlot
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$24
    CALL VecStartObjectAtPlace
    stx <zRichterObject
    lda <zHitSlot
    asl a
    asl a
    tax
    lda SpawnSixPiecesBPieces,x
    sta OBJ_WORK_D,y
    lda SpawnSixPiecesBPieces+1,x
    sta OBJ_WORK_E,y
    lda SpawnSixPiecesBPieces+3,x
    pha
    lda SpawnSixPiecesBPieces+2,x
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    pla
    sta OBJ_VY+1,x
    ldx <zRichterObject
    ldy <zHitSlot
    iny
    cpy #$06
    bcc @at1
@at0:
    rts

; @original SoundEveryFourthFrameC 70:B801
; WHAT IT DOES: Plays sound $22 on the frames when the low two bits of the object's f3618 are zero.
; HOW: One test and the call.
; Entry: X object. Exit: as SoundEveryFourthFrame.
SoundEveryFourthFrameC:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$03
    bne @at0
    lda #$22
    CALL VecSoundCommand
@at0:
    rts

; @original StartFromScreenEdgeByPlayer 71:C3CB
; WHAT IT DOES: Loads the record, then puts the object at one edge of the screen heading across it:
; when the player's X low byte is $C0 or more, or between $40 and $BF while the player faces
; left, on the left edge (X $FFE0, speed $0140, facing left set); otherwise on the right (X $0120,
; speed -$0140). Its Y is the player's less 4.
; HOW: LoadObjectRecord, two compares, stores, a 16-bit subtract.
; OBJ_X and OBJ_VX are set by 16-bit stores ($FFE0/$0140 or $0120/$FEC0); the object's OBJ_Y is the player's word less 4 by one 16-bit subtract (the routine returns; flags, A not read).
; Entry: X object, D clear. Exit: A the high byte of the new Y, N, Z, C, V from its subtract; Y 11.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept.
StartFromScreenEdgeByPlayer:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_X
    cmp #$40
    bcc @at0
    cmp #$C0
    bcs @at1
    lda OBJ_FACING_LEFT
    beq @at0
@at1:
    lda #$01
    sta OBJ_FACING_LEFT,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FFE0
    sta OBJ_X,y
    lda #$0140
    sta OBJ_VX,y
    sep #$20
.a8
    bra @at2
@at0:
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0120
    sta OBJ_X,y
    lda #$FEC0
    sta OBJ_VX,y
    sep #$20
.a8
@at2:
    rep #$20
.a16
    sec
    lda OBJ_Y
    sbc #$0004
    sta OBJ_Y,y
    sep #$20
.a8
    rts

; @original StartPieceInSlotsFrom28 6C:91D6
; WHAT IT DOES: When the player's Y low byte is below $70, it advances its f3568 and starts an
; object at its place in the first free slot of $28 to $2F, of the type a table at overlay
; address $9204 gives by the low three bits of f3568; nothing happens when the eight slots are
; taken. Then (and when the player is low) it sets its f3510 to $A0.
; HOW: A search for a slot of type 0, ClearObjectInY, StartObjectAtPlace. When no slot is free the
; routine ends at once, without the timer: that arm ran in no script, so the draft stops there and
; liftcmp does not judge it.
; Entry: X object, D clear. Exit: A $A0, N set, Z clear, C and V as StartObjectAtPlace left them,
; Y the slot; when the player is low, A $A0 and C, N, Z from the compare of the player's Y with $70.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes PieceTypes1173 6C:9204 8
StartPieceInSlotsFrom28:
.a8
.i8
    lda OBJ_Y
    cmp #$70
    bcs @at0
    inc OBJ_WORK_F,x
    ldy #$28
@at2:
    lda OBJ_KIND,y
    beq @at1
    iny
    cpy #$30
    bcc @at2
    rts
@at1:
    CALL VecClearObjectInY
    phy
    lda OBJ_WORK_F,x
    and #$07
    tay
    lda PieceTypes1173,y
    ply
    CALL VecStartObjectAtPlace
@at0:
    lda #$A0
    sta OBJ_WORK_E,x
    rts

; @original SpawnType2AThenRestartTimer 6C:920C
; WHAT IT DOES: When its next_kind is 4, or the player's Y low byte is $70 or more, it starts an
; object of type $2A at its place from a free slot from $30 (and does nothing more when there is
; none). Then, and when neither held, it sets its f3510 to $C0.
; HOW: Two tests, FindFreeSlotFrom30, StartObjectAtPlace.
; Entry: X object, D clear. Exit: A $C0 and N set, Z clear, C and Y as the last call left them;
; with no free slot, as FindFreeSlotFrom30 left them.
SpawnType2AThenRestartTimer:
.a8
.i8
    lda OBJ_START_ARG,x
    cmp #$04
    beq @at0
    lda OBJ_Y
    cmp #$70
    bcc @at1
@at0:
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$2A
    CALL VecStartObjectAtPlace
@at1:
    lda #$C0
    sta OBJ_WORK_E,x
@at2:
    rts

; @original PickStateByPlayerDistanceC 70:B63D
; WHAT IT DOES: PickStateByPlayerDistance in this stage's overlay, with its state table at
; overlay address $B663.
; HOW: The shared body. The two early arms (an object off the screen across, or down) ran in no
; script: the draft stops there, so liftcmp does not judge them.
; The high bytes of OBJ_X and OBJ_Y are tested for zero one at a time: 8-bit reads by Y doubled.
; Entry, exit: as PickStateByPlayerDistance.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes PickStateByPlayerDistanceCStates 70:B663 16
PickStateByPlayerDistanceC:
.a8
.i8
    stz OBJ_SUBSTATE,x
    txa
    asl a
    tay
    lda OBJ_X+1,y
    beq @at0
    lda #$03
    sta OBJ_STATE,x
    rts
@at0:
    lda OBJ_Y+1,y
    beq @at1
    lda #$04
    sta OBJ_STATE,x
    rts
@at1:
    CALL VecPlayerDistanceSum
    and #$0F
    tay
    lda PickStateByPlayerDistanceCStates,y
    sta OBJ_STATE,x
    rts

; @original AnimateMoveThenSetUpNextStepB 70:B737
; WHAT IT DOES: Animates the object facing the player (list 4), moves it, and counts life_timer
; down; at zero it plays sound $8B, picks a speed and turn (PickSpeedAndTurnFromTable), sets f36c8
; to $58 plus six bits of PlayerDistanceSum, stops its animation and advances its step.
; HOW: StepFramesFacingPlayerD, ApplyVelocity, a decrement, then the calls named.
; Entry: X object, C in (kept to the sum), D clear. Exit: as AnimateMoveThenSetUpNextStep.
AnimateMoveThenSetUpNextStepB:
.a8
.i8
    ldy #$04
    jsr StepFramesFacingPlayerD
    CALL VecApplyVelocity
    dec OBJ_WORK_D,x
    bne AnimateMoveThenSetUpNextStepB_E29
    lda #$8B
    CALL VecSoundCommand
    jsr PickSpeedAndTurnFromTable
    CALL VecPlayerDistanceSum
    and #$3F
    clc
    adc #$58
    sta OBJ_WORK_J,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
AnimateMoveThenSetUpNextStepB_E29:
    rts

; @original KnockedUpWhenHitB 6C:926A
; WHAT IT DOES: KnockedUpWhenHit for a state below 3, entering state 3.
; HOW: The shared body. Only the first test ran in a script: the draft stops after it, so liftcmp
; does not judge the rest.
; OBJ_VY = $FEFE is one 16-bit store (A, N, Z differ; the next load sets A).
; Entry, exit: as KnockedUpWhenHit.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept.
KnockedUpWhenHitB:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$03
    bcs @at0
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_SPRITE_SET,x
    stz OBJ_FRAME,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FEFE
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original KnockedUpWhenHit 70:B9EA
; WHAT IT DOES: When bit 7 of the object's status flags is set and its state is below 9, it stops its
; f3250 and its animation, takes sprite set 3 and frame 0, a Y speed of -$0102 and enters state 9.
; HOW: Two tests and the stores.
; OBJ_VY = $FEFE is one 16-bit store (A, N, Z differ; the next load sets A).
; Entry: X object, D clear. Exit: A 9 and N, Z clear when it was knocked up; otherwise A, N, Z, C from
; the failing test. X, Y, V kept.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept.
KnockedUpWhenHit:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$09
    bcs @at0
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_SPRITE_SET,x
    stz OBJ_FRAME,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FEFE
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$09
    sta OBJ_STATE,x
@at0:
    rts

; @original SetHitboxFromFrameRowsC 70:BECB
; WHAT IT DOES: Gives the object a hit rectangle from a table: the row is picked by its frame less $29 through a
; byte table at overlay address $C2B9, and the row's four bytes (at $C2D2, four to a row) are its X offset, Y
; offset, half width and half height.
; HOW: Two table reads, four stores.
; Entry: X object, D clear. Exit: A the half height, N, Z from it, C from the row's shift, V from the subtract
; of $29, Y the row's offset.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes SetHitboxFromFrameRowsCRows 71:C2B9 133
; @disc bytes SetHitboxFromFrameRowsCDxs 71:C2D2 108
; @disc bytes SetHitboxFromFrameRowsCHalfWs 71:C2D4 106
SetHitboxFromFrameRowsC:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$29
    tay
    lda SetHitboxFromFrameRowsCRows,y
    asl a
    asl a
    tay
    lda SetHitboxFromFrameRowsCDxs,y
    sta OBJ_HITBOX_DX,x
    lda SetHitboxFromFrameRowsCDxs+1,y
    sta OBJ_HITBOX_DY,x
    lda SetHitboxFromFrameRowsCHalfWs,y
    sta OBJ_HITBOX_HALF_W,x
    lda SetHitboxFromFrameRowsCHalfWs+1,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original FollowPreviousPiece 71:C277
; WHAT IT DOES: In state 0 it loads its record. Later it takes the place of the object one slot before it,
; that object's f3250 and facing, and a hit rectangle from a table of four byte rows at overlay address $C2EE
; picked by that object's frame less $29 (a row beyond 18 is the 18th).
; HOW: CopyObjectPlaceBack and table reads. The row past the table's end ran in no script: the draft
; stops there, so liftcmp does not judge it.
; Entry: X object, D clear. Exit: state 0: as LoadObjectRecord; otherwise A the facing, N, Z from it, C 0, V from
; the subtract of $29, Y the row's offset.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes FollowPreviousPieceDxs 71:C2EE 80
; @disc bytes FollowPreviousPieceHalfWs 71:C2F0 78
FollowPreviousPiece:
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
    lda OBJ_FRAME-1,x
    sec
    sbc #$29
    cmp #$13
    bcc @at1
    lda #$13
@at1:
    asl a
    asl a
    tay
    lda FollowPreviousPieceDxs,y
    sta OBJ_HITBOX_DX,x
    lda FollowPreviousPieceDxs+1,y
    sta OBJ_HITBOX_DY,x
    lda FollowPreviousPieceHalfWs,y
    sta OBJ_HITBOX_HALF_W,x
    lda FollowPreviousPieceHalfWs+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda OBJ_FRAME+87,x
    sta OBJ_FACING_LEFT,x
    rts

; @original LoadObjectRecordFromTable 6C:912C
; WHAT IT DOES: LoadObjectRecord for the objects of this overlay: the twelve byte record of the object's kind is found
; through a table of addresses at overlay address $AD37 (kind 1 first) and copied into the object's fields; its hit
; rectangle offsets are cleared and its state advanced.
; HOW: The pointer into zTemp10-11 and twelve reads through it, as LoadObjectRecord does; the table is the
; overlay's own, not the one at the record pointer.
; The record pointer is one table word copied to zTemp10-11 by 16-bit load and store (the (zTemp10),y reads stay as they are; A, N, Z differ and LDY, LDA set them).
; Entry: X object, D clear. Exit: A the record's last byte, Y 11, N and Z from the new state, C bit 3 of the
; packed byte; X, V kept.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc ptrs ObjectRecords1173 70:AD37 64
LoadObjectRecordFromTable:
.a8
.i8
    lda OBJ_KIND,x
    dec a
    asl a
    tay
    rep #$20
.a16
    lda ObjectRecords1173,y
    sta <zTemp10
    sep #$20
.a8
    ldy #$00
    lda (<zTemp10),y
    sta OBJ_WORK_C,x
    iny
    lda (<zTemp10),y
    sta OBJ_WORK_B,x
    iny
    lda (<zTemp10),y
    sta OBJ_HEALTH,x
    iny
    lda (<zTemp10),y
    and #$0F
    sta OBJ_HITBOX_ON,x
    lda (<zTemp10),y
    lsr a
    lsr a
    lsr a
    lsr a
    sta OBJ_WORK_A,x
    iny
    lda (<zTemp10),y
    sta OBJ_HITBOX_HALF_W,x
    iny
    lda (<zTemp10),y
    sta OBJ_HITBOX_HALF_H,x
    iny
    lda (<zTemp10),y
    sta OBJ_SPRITE_SET,x
    iny
    lda (<zTemp10),y
    sta OBJ_FRAME,x
    iny
    lda (<zTemp10),y
    sta OBJ_LOOP_FLAGS,x
    iny
    lda (<zTemp10),y
    sta OBJ_PACE,x
    iny
    lda (<zTemp10),y
    sta OBJ_HIT_STATUS,x
    iny
    lda (<zTemp10),y
    sta OBJ_HIT_REACTION,x
    stz OBJ_HITBOX_DX,x
    stz OBJ_HITBOX_DY,x
    inc OBJ_STATE,x
    rts

; @original SwingOnCosineThenLeapAtPlayer 6C:92E0
; WHAT IT DOES: Steps the frame list at overlay address $9346, gives itself a Y speed of the cosine of its life_timer
; angle (speed $0040), moves along Y, counts the angle up and moves along X. When the player is nearer than $60
; along X, one time in 128 (a random byte below 2) it picks a leap from a table of four byte rows at overlay address
; $934F by three random bits (X low, X high, Y low, Y high), reverses the X speed when it faces left and moves on
; a state.
; HOW: StepObjectFrames, ScaleByCosine, ApplyVelocityY, ApplyVelocityX, DistanceXToPlayer, NextRandom twice,
; NegateVelocityX.
; The scale $0040 (zTemp00-01) and the product word copied to OBJ_VY are 16-bit; the leap speeds OBJ_VX and OBJ_VY are each one table word copied by 16-bit load and store (X doubled, pushed and pulled back).
; Entry: X object, Y kept to the frame step, D clear. Exit: as the last test, add or call left them: after a leap
; A, N, Z from the new state.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; the list handed to StepObjectFrames in zTemp10-11 is a table of this file; its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes LeapSpeeds1173 6C:934F 32
SwingOnCosineThenLeapAtPlayer:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_L9346)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rep #$20
.a16
    lda #$0040
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_D,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
.a16
    lda <zProduct1
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocityY
    inc OBJ_WORK_D,x
    CALL VecApplyVelocityX
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs @at0
    CALL VecNextRandom
    cmp #$02
    bcs @at0
    CALL VecNextRandom
    and #$07
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda LeapSpeeds1173,y
    sta OBJ_VX,x
    lda LeapSpeeds1173+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda OBJ_FACING_LEFT,x
    beq @at1
    CALL VecNegateVelocityX
@at1:
    inc OBJ_STATE,x
@at0:
    rts

; @original LaunchWithSoundThenDrift 70:B95D
; WHAT IT DOES: In state 0 it plays sound $25, loads its record, sets its Y speed (high byte) to $F5, moves along Y
; and takes an X speed from a table of two words at overlay address $B992 by its facing. In any other state it steps
; the frame list at overlay address $B996 and moves along X.
; HOW: SoundCommand, LoadObjectRecord, ApplyVelocityY; or StepObjectFrames and ApplyVelocityX as a tail jump.
; OBJ_VY's high byte alone is set to $F5 (8-bit); OBJ_VX is one table word copied by 16-bit load and store (X doubled, pushed and pulled back).
; Entry: X object, Y kept to the frame step, D clear. Exit: state 0: A the X speed's low byte, N, Z from it, C 0,
; V from ApplyVelocityY, Y the facing index; later A, N, Z, C, V from ApplyVelocityX, Y the step's.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; the list handed to StepObjectFrames in zTemp10-11 is a table of this file; its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes LaunchWithSoundThenDriftSpeeds 70:B992 9
LaunchWithSoundThenDrift:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$25
    CALL VecSoundCommand
    CALL VecLoadObjectRecord
    lda #$F5
    txa
    asl a
    tay
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda LaunchWithSoundThenDriftSpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    rts
@at0:
    rep #$20
.a16
    lda #.loword(AnimList_LB996)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    JUMP VecApplyVelocityX

; @original StartAtRandomSpeedAndHeight 6C:9299
; WHAT IT DOES: Loads the record (LoadObjectRecordFromTable), takes a random life_timer, an X speed and X position
; from a table of four byte rows at overlay address $92D4 by one random bit, a Y low byte from a table at $92DC by
; two more random bits, and its facing from the side of the player.
; HOW: NextRandom twice, SideOfPlayer.
; OBJ_VX and OBJ_X are each one table word copied by 16-bit load and store (X doubled, pushed and pulled back); OBJ_Y's low byte alone is set (8-bit).
; Entry: X object, D clear. Exit: A the side bit and N, Z from it, C from SideOfPlayer's compare (or the second
; random's add), V from the random; Y the table index of the Y low byte.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes RandomStarts1173 6C:92D4 12
; @disc bytes RandomStartY1173 6C:92DC 4
StartAtRandomSpeedAndHeight:
.a8
.i8
    jsr LoadObjectRecordFromTable
    CALL VecNextRandom
    sta OBJ_WORK_D,x
    and #$01
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda RandomStarts1173,y
    sta OBJ_VX,x
    lda RandomStarts1173+2,y
    sta OBJ_X,x
    sep #$20
.a8
    plx
    CALL VecNextRandom
    and #$03
    tay
    lda RandomStartY1173,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_Y,y
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rts

; @original ChargeWhenPlayerNearB 70:B5AE
; WHAT IT DOES: Animates the object facing the player (list 0). On the first screen across and down, when the player
; is under $78 pixels away along X it stops its animation, keeps bit 7 of its flags, takes an X speed (high byte) from
; a table at overlay address $B5F3 by its facing, a Y speed of 2, sets f36c8 to $48 plus five bits of PlayerDistanceSum
; and enters state 4 with step 2.
; HOW: StepFramesFacingPlayerD, DistanceXToPlayer, PlayerDistanceSum.
; The high bytes of OBJ_X and OBJ_Y are tested together, and only the high bytes of OBJ_VX and OBJ_VY are set (the low bytes stay): 8-bit accesses by Y doubled.
; Entry: X object, D clear. Exit: A 2 and N, Z clear, C and V from the add of $48 when it charged; else as the
; animation step, the position test or the distance compare left them.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; its tables are read from the disc into this file (@disc).
; @disc load stage 11
; @disc bytes ChargeWhenPlayerNearBVxHis 70:B5F3 2
ChargeWhenPlayerNearB:
.a8
.i8
    ldy #$00
    jsr StepFramesFacingPlayerD
    txa
    asl a
    tay
    lda OBJ_X+1,y
    ora OBJ_Y+1,y
    bne @at0
    CALL VecDistanceXToPlayer
    cmp #$78
    bcs @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_SCROLL_BAND,x
    and #$80
    sta OBJ_SCROLL_BAND,x
    ldy OBJ_FACING_LEFT,x
    lda ChargeWhenPlayerNearBVxHis,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    lda #$02
    sta OBJ_VY+1,y
    CALL VecPlayerDistanceSum
    and #$1F
    clc
    adc #$48
    sta OBJ_WORK_J,x
    lda #$04
    sta OBJ_STATE,x
    lda #$02
    sta OBJ_SUBSTATE,x
@at0:
    rts

