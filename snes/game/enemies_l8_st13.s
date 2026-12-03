; Stage 0's enemies of the level 8 group: asm/rondo/object/enemies_l8_st13.s converted for the SA-1 (the routines
; Stage 0 runs). Conventions: snes/game/player_input.s's head; macros: snes/game/slot.inc.
;
; The animation lists the routines hand to StepObjectFrames (zTemp10-11) and the tables they read are the SNES's own
; copies of the overlay's (batch2_data.s); a list's pointer is compared by the proof as the pointer to that list.
; Words of a slot (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached with the slot doubled in Y; Y is kept as the original
; keeps it (slot.inc). The original's OBJ_SPRITE_SET+87,x (the frame of the slot before X) is OBJ_FRAME-1,x.

.p816
.include "state.inc"
.include "slot.inc"

.export StepListThenStartChannel85, StepListThenStopAnimation, StepListB995ThenWait, StepListThenStartType2D
.export StepListThenClearAnimation, StepListThenStartType2E, StepListThenSoundAndStartChannel86
.export SpiralOutWhileStepping, MoveXUntilPastLeftEdge, CountDownThenClearAndAdvanceSlot10
.export SoundWhenHurtInStatesOneToThree, LoadRecordAimAtPlayer, StepListThenCountdownNextState
.export StepListThenSound43AtZero, SeekObject19ThenHitAndClear, NearObject19, StartRiseAndSpawnRing
.export SpawnRingOfSeven, FallAlongListUntilGround, StepListCCThenMoveOrClear, LoadRecordThrowByNumber
.export FallThenTurnAtTimerEnd, StepListCBThenMoveOrClear, FollowObject19ThenStepListByMode
.export StartScriptByWaveBit, LoadRecordWithSound1C, FollowObject19ThenLaunch, StepListThenSpawnUntilHurt
.export SpawnType30EveryFourthFrame
.import VecStepObjectFrames, VecApplyVelocity, VecApplyVelocityX, VecApplyVelocityY, VecSetVelocityFromAngle
.import VecAngleToPoint, VecAngleToPlayerOffset, VecNextRandom, VecLoadObjectRecord, VecStartObjectAtPlace
.import VecClearObject, VecClearObjectInY, VecCopyObjectPlaceBack, VecFindFreeSlotFrom20
.import VecApplyGravityUnlimited, VecStartListChannelKind2, VecStartScriptSlotKind1, VecSoundCommand
.import AnimList_B6DA, AnimList_B995, AnimList_BA0E, AnimList_BA9A, AnimList_BB69, AnimList_BC98
.import AnimList_BCCC, AnimList_BDCB, AnimList_BF16, AnimList_BE46, AnimList_BE69, AnimList_BE84
.import AnimList_BE9D, AnimList_BEA4
.import SeekObject19ThenHitAndClearTables, LoadRecordThrowByNumberVxLos, LoadRecordThrowByNumberWorkEs
.import FollowObject19ThenStepListByModeFrames, FollowObject19ThenStepListByModeLists
.import AnimList_BF8E

LoadRecordThrowByNumberVyLos = LoadRecordThrowByNumberVxLos + 2

; zTemp10-11 the animation list (a list's address on the SNES)
.macro SETLIST list
    lda #<list
    sta <zTemp10
    lda #>list
    sta <zTemp11
.endmacro

.segment "CODE"
.a8
.i8
; @original StepListThenStartChannel85 70:B931
; WHAT IT DOES: Steps the animation list at $B6DA; when OBJ_WORK_E counts down to zero starts list $85 on
; channel 5, sets OBJ_WORK_I 5, OBJ_WORK_E $7B, the byte before the frame $2F and goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, a memory decrement, StartListChannelKind2 between a PHX and a PLX, stores. The byte
; before the frame (the original's OBJ_SPRITE_SET+87,x) is OBJ_FRAME-1,x.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_B6DA
StepListThenStartChannel85:
    .a8
    .i8
    SETLIST AnimList_B6DA
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @done
    phx
    lda #$85
    ldx #$05
    CALL VecStartListChannelKind2
    plx
    lda #$05
    sta OBJ_WORK_I,x
    lda #$7B
    sta OBJ_WORK_E,x
    lda #$2F
    sta OBJ_FRAME-1,x
    inc OBJ_SUBSTATE,x
@done:
    rts

; @original StepListThenStopAnimation 70:B95D
; WHAT IT DOES: Steps the animation list at $B6DA; when OBJ_WORK_E counts down to zero clears OBJ_WORK_I and the
; animation step and timer and goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, a memory decrement, stores, an INC.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_B6DA
StepListThenStopAnimation:
    .a8
    .i8
    SETLIST AnimList_B6DA
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @done
    stz OBJ_WORK_I,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@done:
    rts

; @original StepListB995ThenWait 70:B97A
; WHAT IT DOES: Steps the animation list at $B995; when it ends sets OBJ_WORK_I 6 and OBJ_WORK_E $3A and goes to
; the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, stores, an INC.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_B995
StepListB995ThenWait:
    .a8
    .i8
    SETLIST AnimList_B995
    CALL VecStepObjectFrames
    bne @done
    lda #$06
    sta OBJ_WORK_I,x
    lda #$3A
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@done:
    rts

; @original StepListThenStartType2D 70:B99C
; WHAT IT DOES: Steps the animation list at $B6DA; when OBJ_WORK_E counts down to zero clears slot $50, starts
; an object of type $2D there at the object's place, sets OBJ_WORK_I 7 and OBJ_WORK_E $83 and goes to the next
; OBJ_SUBSTATE.
; HOW: StepObjectFrames, a memory decrement, ClearObjectInY, StartObjectAtPlace, stores, an INC.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_B6DA
StepListThenStartType2D:
    .a8
    .i8
    SETLIST AnimList_B6DA
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @done
    ldy #$50
    CALL VecClearObjectInY
    lda #$2D
    CALL VecStartObjectAtPlace
    lda #$07
    sta OBJ_WORK_I,x
    lda #$83
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@done:
    rts

; @original StepListThenClearAnimation 70:B9C4
; WHAT IT DOES: Steps the animation list at $B6DA; when OBJ_WORK_E counts down to zero clears the animation step
; and timer and OBJ_WORK_I and goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, a memory decrement, stores, an INC.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_B6DA
StepListThenClearAnimation:
    .a8
    .i8
    SETLIST AnimList_B6DA
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @done
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
@done:
    rts

; @original StepListThenStartType2E 70:B9E1
; WHAT IT DOES: Steps the animation list at $BA0E; when it ends clears OBJ_WORK_K, sets OBJ_WORK_I 8, OBJ_WORK_D
; 1 and OBJ_WORK_E $80, goes to the next OBJ_SUBSTATE, clears slot $30 and starts an object of type $2E there at
; the object's place.
; HOW: StepObjectFrames, stores, an INC, ClearObjectInY, StartObjectAtPlace.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_BA0E
StepListThenStartType2E:
    .a8
    .i8
    SETLIST AnimList_BA0E
    CALL VecStepObjectFrames
    bne @done
    stz OBJ_WORK_K,x
    lda #$08
    sta OBJ_WORK_I,x
    lda #$01
    sta OBJ_WORK_D,x
    lda #$80
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
    ldy #$30
    CALL VecClearObjectInY
    lda #$2E
    CALL VecStartObjectAtPlace
@done:
    rts

; @original StepListThenSoundAndStartChannel86 70:BA15
; WHAT IT DOES: Steps the animation list at $B6DA; when the 16-bit timer OBJ_WORK_D:OBJ_WORK_E counts down to
; zero starts list $86 on channel 5, plays sound $76, clears the animation, OBJ_WORK_G, OBJ_WORK_P and
; OBJ_WORK_I, sets OBJ_WORK_O 2 and goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, StartListChannelKind2 between a PHX and a PLX, SoundCommand, stores. 16-bit: the timer
; (OBJ_WORK_D high, OBJ_WORK_E low, two byte arrays) is built in A with XBA, decremented as one word and stored back; Z for the
; BNE is the original's (the ORA of the two bytes after the store).
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_B6DA
StepListThenSoundAndStartChannel86:
    .a8
    .i8
    SETLIST AnimList_B6DA
    CALL VecStepObjectFrames
    lda OBJ_WORK_D,x
    xba
    lda OBJ_WORK_E,x
    rep #$20
    .a16
    dec a
    sep #$20
    .a8
    sta OBJ_WORK_E,x
    xba
    sta OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    bne @done
    phx
    lda #$86
    ldx #$05
    CALL VecStartListChannelKind2
    plx
    lda #$76
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_WORK_G,x
    lda #$02
    sta OBJ_WORK_O,x
    stz OBJ_WORK_P,x
    stz OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
@done:
    rts

; @original SpiralOutWhileStepping 70:BA5C
; WHAT IT DOES: Steps the animation list at $BA9A while moving the object by the speed made from OBJ_WORK_G and
; the radius OBJ_WORK_O:OBJ_WORK_P; the radius shrinks by one and OBJ_WORK_G turns on by 4; when OBJ_WORK_G
; wraps it goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, SetVelocityFromAngle, ApplyVelocity, an add. 16-bit: the radius (OBJ_WORK_O high, OBJ_WORK_P low) goes
; to zTemp00-01 in one store and is decremented as one word; the next instruction that reads a flag is the CLC / ADC.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_BA9A
SpiralOutWhileStepping:
    .a8
    .i8
    SETLIST AnimList_BA9A
    CALL VecStepObjectFrames
    lda OBJ_WORK_O,x
    xba
    lda OBJ_WORK_P,x
    rep #$20
    .a16
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_G,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_O,x
    xba
    lda OBJ_WORK_P,x
    rep #$20
    .a16
    dec a
    sep #$20
    .a8
    sta OBJ_WORK_P,x
    xba
    sta OBJ_WORK_O,x
    lda OBJ_WORK_G,x
    clc
    adc #$04
    sta OBJ_WORK_G,x
    bcc @done
    inc OBJ_SUBSTATE,x
@done:
    rts

; @original MoveXUntilPastLeftEdge 70:BAA7
; WHAT IT DOES: Moves the object along X by its speed; once its X high byte is not 0 and its low byte is below
; $80 sets OBJ_WORK_E $20 and goes to the next OBJ_SUBSTATE.
; HOW: ApplyVelocityX, two tests of OBJ_X's bytes by the slot doubled (Y kept), a store, an INC.
; Entry: X object. Exit: as the last instruction that ran.
MoveXUntilPastLeftEdge:
    .a8
    .i8
    CALL VecApplyVelocityX
    SLOT2F
    lda OBJ_X+1,y
    beq @done
    lda OBJ_X,y
    bpl @done
    lda #$20
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@done:
    YKEEP
    rts

; @original CountDownThenClearAndAdvanceSlot10 70:BABD
; WHAT IT DOES: Counts OBJ_WORK_E down; at zero goes to the next state of slot $10 and clears the object.
; HOW: A memory decrement, an INC, ClearObject.
; Entry: X object. Exit: as the last instruction that ran.
CountDownThenClearAndAdvanceSlot10:
    .a8
    .i8
    dec OBJ_WORK_E,x
    bne @done
    inc OBJ_STATE+16
    CALL VecClearObject
@done:
    rts

; @original SoundWhenHurtInStatesOneToThree 70:BAEA
; WHAT IT DOES: In states 1 to 3, when OBJ_WORK_F is 1 or 2 or bit 7 of OBJ_HIT_STATUS is set, plays sound $43
; and goes to state 4 (state 5 when OBJ_WORK_F is 2).
; HOW: Compares, SoundCommand, a store.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
SoundWhenHurtInStatesOneToThree:
    .a8
    .i8
    lda OBJ_STATE,x
    beq @done
    cmp #$04
    bcs @done
    lda OBJ_WORK_F,x
    cmp #$01
    beq @sound
    cmp #$02
    beq @sound5
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @done
@sound:
    lda #$43
    CALL VecSoundCommand
    lda #$04
    sta OBJ_STATE,x
@done:
    rts
@sound5:
    lda #$43
    CALL VecSoundCommand
    lda #$05
    sta OBJ_STATE,x
    rts

; @original LoadRecordAimAtPlayer 70:BB1B
; WHAT IT DOES: Loads the object's record, sets X speed -$20 and moves it, finds the angle to the point
; $FF00:$00F0 from the player's side and sets the speed from it with a radius of $0280; OBJ_WORK_E $40.
; HOW: LoadObjectRecord, ApplyVelocityX, AngleToPlayerOffset, SetVelocityFromAngle. OBJ_VX's high byte alone (a byte
; access by the slot doubled, Y kept); the point zTemp08-0B and the radius zTemp00-01 are stored as 16-bit words.
; Entry: X object. Exit: A $40.
LoadRecordAimAtPlayer:
    .a8
    .i8
    CALL VecLoadObjectRecord
    SLOT2
    lda #$E0
    sta OBJ_VX+1,y
    ply
    CALL VecApplyVelocityX
    rep #$20
    .a16
    stz <zTemp08
    lda #$FFF0
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPlayerOffset
    pha
    rep #$20
    .a16
    lda #$0280
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    lda #$40
    sta OBJ_WORK_E,x
    rts

; @original StepListThenCountdownNextState 70:BB48
; WHAT IT DOES: Steps the animation list at $BB69, sets OBJ_HITBOX_ON 2, moves the object and counts OBJ_WORK_E
; down; at zero sets it $40 and goes to the next state.
; HOW: StepObjectFrames, ApplyVelocity, a memory decrement, a store, an INC.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_BB69
StepListThenCountdownNextState:
    .a8
    .i8
    SETLIST AnimList_BB69
    CALL VecStepObjectFrames
    lda #$02
    sta OBJ_HITBOX_ON,x
    CALL VecApplyVelocity
    dec OBJ_WORK_E,x
    bne @done
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@done:
    rts

; @original StepListThenSound43AtZero 70:BB76
; WHAT IT DOES: Steps the animation list at $BB69; when OBJ_WORK_E counts down to zero plays sound $43 and goes
; to the next state.
; HOW: StepObjectFrames, a memory decrement, SoundCommand, an INC.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_BB69
StepListThenSound43AtZero:
    .a8
    .i8
    SETLIST AnimList_BB69
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @done
    lda #$43
    CALL VecSoundCommand
    inc OBJ_STATE,x
@done:
    rts

; @original SeekObject19ThenHitAndClear 70:BB8F
; WHAT IT DOES: Steps the animation list at $BB69 while flying toward slot $19 with the radius $0280; when near
; it (NearObject19) sets the state of slot $19 to 7, its OBJ_WORK_I 2, the frame of slot $18 1 and its animation
; clear, picks OBJ_WORK_J of slot $19 from the table at $BBE5 by a random number and clears the object.
; HOW: StepObjectFrames, AngleToPoint, SetVelocityFromAngle, ApplyVelocity, NearObject19, NextRandom,
; ClearObject. Slot $19's place is OBJ_X and OBJ_Y's low bytes (the slot doubled, 50), made into the words zTemp08 and zTemp0A
; by AND $00FF and stored whole; the radius zTemp00-01 is one word store.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_BB69
SeekObject19ThenHitAndClear:
    .a8
    .i8
    SETLIST AnimList_BB69
    CALL VecStepObjectFrames
    rep #$20
    .a16
    lda OBJ_X+50
    and #$00FF
    sta <zTemp08
    lda OBJ_Y+50
    and #$00FF
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    pha
    rep #$20
    .a16
    lda #$0280
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    jsr NearObject19
    bcc @done
    lda #$07
    sta OBJ_STATE+25
    lda #$02
    sta OBJ_FALL_HI+25
    lda #$01
    sta OBJ_FRAME+24
    stz OBJ_ANIM_STEP+24
    stz OBJ_ANIM_TIMER+24
    CALL VecNextRandom
    and #$03
    tay
    lda SeekObject19ThenHitAndClearTables,y
    sta OBJ_DISSOLVE_CLOCK_J+25
    CALL VecClearObject
@done:
    rts

; @original NearObject19 70:BBE9
; WHAT IT DOES: Says whether the object is within 7 of the object in slot $19 on both axes (low bytes).
; HOW: Two absolute differences and compares; C 1 when near. The low bytes are OBJ_X's and OBJ_Y's by the slot
; doubled (Y kept).
; Entry: X object. Exit: C 1 near, 0 not; A the last difference, N and Z from the compare, V from the last
; subtract.
NearObject19:
    .a8
    .i8
    SLOT2
    lda OBJ_X,y
    sec
    sbc OBJ_X+50
    bcs @x
    eor #$FF
    inc a
@x:
    cmp #$08
    bcs @far
    lda OBJ_Y,y
    sec
    sbc OBJ_Y+50
    bcs @y
    eor #$FF
    inc a
@y:
    cmp #$08
    bcs @far
    sec
    YKEEP
    rts
@far:
    clc
    YKEEP
    rts

; @original-held StartRiseAndSpawnRing 70:BC25
; WHAT IT DOES: Starts the ring of seven objects (SpawnRingOfSeven), sets OBJ_WORK_M of slot $19 to 1, clears
; the object's OBJ_HITBOX_ON, animation and X speed, gives it the Y speed -$0400 and goes to the next
; OBJ_SUBSTATE.
; HOW: A call, stores, an INC; OBJ_VX and OBJ_VY are 16-bit stores by the slot doubled (Y kept); A $FC is given back after them.
; Entry: X object. Exit: A $FC, N and Z from the new OBJ_SUBSTATE.
StartRiseAndSpawnRing:
    .a8
    .i8
    jsr SpawnRingOfSeven
    lda #$01
    sta OBJ_KNOCK_FORWARD+25
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    SLOT2F
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    lda #$FC00
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$FC
    inc OBJ_SUBSTATE,x
    YKEEP
    rts

; @original SpawnRingOfSeven 70:BC48
; WHAT IT DOES: Clears the slots $20 to $26 and starts an object of type $2A in each at the object's place,
; giving each its number 0 to 6 in OBJ_WORK_D.
; HOW: A loop of ClearObjectInY, StartObjectAtPlace and a counter in zTemp00.
; Entry: X object. Exit: Y $27, C 1, N and Z from the compare, A the last number.
SpawnRingOfSeven:
    .a8
    .i8
    stz <zTemp00
    ldy #$20
@next:
    CALL VecClearObjectInY
    lda #$2A
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_WORK_D,y
    inc <zTemp00
    iny
    cpy #$27
    bcc @next
    rts

; @original FallAlongListUntilGround 70:BC61
; WHAT IT DOES: Steps the animation list at $BC98 while the object falls (ApplyGravityUnlimited,
; ApplyVelocityY); once its Y low byte reaches $B8 it takes sprite set 3, frame 0, the speed X -$0400, Y -$0200,
; clears the animation and goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, ApplyGravityUnlimited, ApplyVelocityY, stores, an INC; OBJ_Y's low byte and OBJ_VX's high byte alone
; (the original leaves its low byte) by the slot doubled (Y kept); OBJ_VY is one 16-bit store ($FE00).
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_BC98
FallAlongListUntilGround:
    .a8
    .i8
    SETLIST AnimList_BC98
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocityY
    SLOT2
    lda OBJ_Y,y
    cmp #$B8
    bcc @done
    lda #$03
    sta OBJ_SPRITE_SET,x
    stz OBJ_FRAME,x
    lda #$FC
    sta OBJ_VX+1,y
    rep #$20
    .a16
    lda #$FE00
    sta OBJ_VY,y
    sep #$20
    .a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@done:
    YKEEP
    rts

; @original StepListCCThenMoveOrClear 70:BCB9
; WHAT IT DOES: Steps the animation list at $BCCC; while it runs the object moves by its speed, when it ends the
; object is cleared.
; HOW: StepObjectFrames, then a tail jump into ClearObject or ApplyVelocity.
; Entry: X object, Y kept unless the step sets it. Exit: as the step and then ClearObject (all kept), or as
; ApplyVelocity.
; @proof pointer-part zTemp10 AnimList_BCCC
StepListCCThenMoveOrClear:
    .a8
    .i8
    SETLIST AnimList_BCCC
    CALL VecStepObjectFrames
    bne @move
    JUMP VecClearObject
@move:
    JUMP VecApplyVelocity

; @original LoadRecordThrowByNumber 70:BD34
; WHAT IT DOES: Loads the object's record, then gives it the speed (both axes) from a four byte entry of the
; table at $BD66 picked by its number OBJ_WORK_D, the timer OBJ_WORK_E from a table at $BD86 and the frame $28
; plus the number.
; HOW: LoadObjectRecord, table reads by the number times 4, an add. The speeds are copied as words (16-bit load and
; store each) by the slot doubled in X (kept on the stack).
; Entry: X object. Exit: A the frame, C and V from the add, Y the number.
LoadRecordThrowByNumber:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda OBJ_WORK_D,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadRecordThrowByNumberVxLos,y
    sta OBJ_VX,x
    lda LoadRecordThrowByNumberVyLos,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    ldy OBJ_WORK_D,x
    lda LoadRecordThrowByNumberWorkEs,y
    sta OBJ_WORK_E,x
    tya
    clc
    adc #$28
    sta OBJ_FRAME,x
    rts

; @original FallThenTurnAtTimerEnd 70:BD8E
; WHAT IT DOES: The object falls and moves; when OBJ_WORK_E counts down to zero it takes sprite set 3, frame 0,
; the speed X -$0400, Y -$0100, clears the animation and goes to the next state.
; HOW: ApplyGravityUnlimited, ApplyVelocity, a memory decrement, stores, an INC; OBJ_VX's high byte alone and OBJ_VY as one
; 16-bit store by the slot doubled (Y kept).
; Entry: X object. Exit: as the last instruction that ran.
FallThenTurnAtTimerEnd:
    .a8
    .i8
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocity
    dec OBJ_WORK_E,x
    bne @done
    SLOT2F
    lda #$03
    sta OBJ_SPRITE_SET,x
    stz OBJ_FRAME,x
    lda #$FC
    sta OBJ_VX+1,y
    rep #$20
    .a16
    lda #$FF00
    sta OBJ_VY,y
    sep #$20
    .a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    YKEEP
@done:
    rts

; @original StepListCBThenMoveOrClear 70:BDB8
; WHAT IT DOES: Steps the animation list at $BDCB; while it runs the object moves by its speed, when it ends the
; object is cleared.
; HOW: StepObjectFrames, then a tail jump into ClearObject or ApplyVelocity.
; Entry: X object, Y kept unless the step sets it. Exit: as the step and then ClearObject (all kept), or as
; ApplyVelocity.
; @proof pointer-part zTemp10 AnimList_BDCB
StepListCBThenMoveOrClear:
    .a8
    .i8
    SETLIST AnimList_BDCB
    CALL VecStepObjectFrames
    bne @move
    JUMP VecClearObject
@move:
    JUMP VecApplyVelocity

; @original FollowObject19ThenStepListByMode 70:BDF8
; WHAT IT DOES: In state 0 loads the record. Later it takes the place of slot $19, restarts its animation when
; OBJ_WORK_I of slot $19 changed, and shows frame by it: from a table at $BE33 when the entry is below $80,
; otherwise by stepping the list the entry names (low nibble times two, in the table of list addresses that
; follows the frames).
; HOW: LoadObjectRecord, CopyObjectPlaceBack, table reads, a tail jump into StepObjectFrames.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_BE46
; @proof pointer-part zTemp10 AnimList_BE69
; @proof pointer-part zTemp10 AnimList_BE84
; @proof pointer-part zTemp10 AnimList_BE9D
; @proof pointer-part zTemp10 AnimList_BEA4
FollowObject19ThenStepListByMode:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @following
    JUMP VecLoadObjectRecord
@following:
    ldy #$19
    CALL VecCopyObjectPlaceBack
    lda OBJ_FALL_HI+25
    cmp OBJ_WORK_D,x
    beq @same
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
@same:
    sta OBJ_WORK_D,x
    ldy OBJ_FALL_HI+25
    lda FollowObject19ThenStepListByModeFrames,y
    bmi @list
    sta OBJ_FRAME,x
    rts
@list:
    and #$0F
    asl a
    tay
    lda FollowObject19ThenStepListByModeLists,y
    sta <zTemp10
    lda FollowObject19ThenStepListByModeLists+1,y
    sta <zTemp11
    JUMP VecStepObjectFrames; @original StartScriptByWaveBit 70:BED6
; WHAT IT DOES: Starts script $8F or $90 (by bit 0 of the wave counter) as kind 1 in slot 4.
; HOW: StartScriptSlotKind1 between a PHX and a PLX.
; Entry: X object. Exit: A and Y the script, N and Z from X, C and V from the add.
StartScriptByWaveBit:
    .a8
    .i8
    phx
    lda <zWaveCounter
    and #$01
    clc
    adc #$8F
    ldx #$04
    CALL VecStartScriptSlotKind1
    plx
    rts

; @original LoadRecordWithSound1C 70:BEE5
; WHAT IT DOES: Loads the object's record and plays sound $1C.
; HOW: LoadObjectRecord, SoundCommand.
; Entry: X object. Exit: as the sound call.
LoadRecordWithSound1C:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$1C
    CALL VecSoundCommand
    rts

; @original FollowObject19ThenLaunch 70:BEEE
; WHAT IT DOES: Takes the place of slot $19 and steps the animation list at $BF16; when it ends sets the speed
; from the angle $68 with the radius $0400, OBJ_HITBOX_ON 2 and goes to the next state.
; HOW: CopyObjectPlaceBack, StepObjectFrames, SetVelocityFromAngle, stores, an INC.
; Entry: X object. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_BF16
FollowObject19ThenLaunch:
    .a8
    .i8
    ldy #$19
    CALL VecCopyObjectPlaceBack
    SETLIST AnimList_BF16
    CALL VecStepObjectFrames
    bne @done
    rep #$20
    .a16
    lda #$0400
    sta <zTemp00
    sep #$20
    .a8
    lda #$68
    CALL VecSetVelocityFromAngle
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@done:
    rts

; @original StepListThenSpawnUntilHurt 70:BF57
; WHAT IT DOES: Steps the animation list at $BF8E, moves the object and may spawn a piece
; (SpawnType30EveryFourthFrame); once bit 7 of OBJ_HIT_STATUS is set it takes the speed X $00C0, Y -$0300,
; clears OBJ_HITBOX_ON and the animation and goes to the next state.
; HOW: StepObjectFrames, ApplyVelocity, a call, a test, stores, an INC; the speeds are 16-bit stores by the slot doubled (Y
; kept).
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
; @proof pointer-part zTemp10 AnimList_BF8E
StepListThenSpawnUntilHurt:
    .a8
    .i8
    SETLIST AnimList_BF8E
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    jsr SpawnType30EveryFourthFrame
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @done
    SLOT2F
    rep #$20
    .a16
    lda #$00C0
    sta OBJ_VX,y
    lda #$FD00
    sta OBJ_VY,y
    sep #$20
    .a8
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    YKEEP
@done:
    rts

; @original SpawnType30EveryFourthFrame 70:BF97
; WHAT IT DOES: When the wave counter's low two bits are 0, starts an object of type $30 in a free slot of $20
; to $3F at the object's place.
; HOW: FindFreeSlotFrom20, StartObjectAtPlace.
; Entry: X object. Exit: as the last instruction that ran.
SpawnType30EveryFourthFrame:
    .a8
    .i8
    lda <zWaveCounter
    and #$03
    bne @done
    CALL VecFindFreeSlotFrom20
    bcc @done
    lda #$30
    CALL VecStartObjectAtPlace
@done:
    rts


.include "huc.inc"
; ---- Routines added to complete the file: asm/rondo/object/enemies_l8_st13.s converted for the SA-1 ----

.export StepListSlowSideways, SpawnType2FAtWaveMarks

; @original StepListSlowSideways 70:BFA8
; WHAT IT DOES: Steps the animation list at $BFDC; the X speed loses $0008 and the Y speed gains $0020 a frame; the
; object moves and may spawn a piece (SpawnType2FAtWaveMarks).
; HOW: StepObjectFrames, ApplyVelocity, a call. 16-bit: the X speed less $0008 and the Y speed plus $0020 as word operations by the slot doubled in Y (kept
; on the stack); the original's flags and A after the adds are not read (ApplyVelocity follows); animation lists are tables of
; this file, their pointers native addresses.
; Entry: X object, Y kept unless the step sets it. Exit: as the call.
StepListSlowSideways:
    .a8
    .i8
    lda #<AnimList_00_BFDC
    sta <zTemp10
    lda #>AnimList_00_BFDC
    sta <zTemp11
    CALL VecStepObjectFrames
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    sec
    sbc #$0008
    sta OBJ_VX,y
    lda OBJ_VY,y
    clc
    adc #$0020
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    CALL VecApplyVelocity
    jsr SpawnType2FAtWaveMarks
    rts

; @original SpawnType2FAtWaveMarks 70:BFED
; WHAT IT DOES: When the wave counter (low six bits) equals one of the eight marks at $C028, starts an object of type
; $2F in a free slot of $20 to $3F, plays sound $18 and gives the new object the speed from the table at $C030 (two
; bytes a mark), then moves it once.
; HOW: A loop over the marks, FindFreeSlotFrom20, StartObjectAtPlace, SoundCommand, ApplyVelocity with the slots
; swapped. The new object's speeds are the table's bytes stored into the HIGH bytes of OBJ_VX and OBJ_VY only
; (byte accesses by the slot doubled in Y, kept on the stack; the original leaves the low bytes); tables read from the disc (@disc).
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran. zD9 and zDA keep their address form
; until they have names.
SpawnType2FAtWaveMarks:
    .a8
    .i8
    lda <zWaveCounter
    and #$3F
    ldy #$00
@LBFF2:
    cmp SpawnType2FAtWaveMarksLimits,y
    beq @at0
    iny
    cpy #$08
    bcc @LBFF2
    rts
@at0:
    stx <zRichterObject
    sty <zHitSlot
    CALL VecFindFreeSlotFrom20
    bcc @at1
    lda #$2F
    CALL VecStartObjectAtPlace
    lda #$18
    CALL VecSoundCommand
    lda <zHitSlot
    asl a
    tax
    phy
    tya
    asl a
    tay
    lda SpawnType2FAtWaveMarksVxHis,x
    sta OBJ_VX+1,y
    lda SpawnType2FAtWaveMarksVxHis+1,x
    sta OBJ_VY+1,y
    ply
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zRichterObject
@at1:
    rts

; ---- The disc's tables the added routines read (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 0
; @disc bytes SpawnType2FAtWaveMarksLimits 71:C028 24
; @disc bytes SpawnType2FAtWaveMarksVxHis 71:C030 16
; @disc bytes AnimList_00_BFDC 70:BFDC 17
