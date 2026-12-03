; Converted from asm/rondo/object/enemies_l6_misc.s for the SA-1 (every routine of the file). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head. Word fields of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are native 16-bit words, reached
; with the slot doubled in Y (or in X by SLOT2X where Y holds a table index).

.p816
.include "state.inc"
.include "slot.inc"

.export WaitForPressThenAnimate, LoadRecordA06, ClearHitsTaken, HalveDirectionWhenHurt
.export StateSevenOnStatusBit7, SetHitBoxFromTable, LoadThenSpawn24, FallThenStopForRaster
.export StepListB1BAThenSound, StepListB25CThenStartList, LandThenNextState, CountDownThenState6
.export StepListB53CToState5, SetRasterSpawnThenStepList, SpawnOnTimerInTable, NextPhaseUnlessKind25
.export StepListB5FEToState4, LoadThenSwingAndDrop, LoadThenRiseFast, StepListB9B7ThenAimAtPlayer
.export TurnTowardPlayerAndMove, TurnTowardPlayerOrStepList, CopyPlaceAndHitBoxOfSlot10, RandomTimerC0
.export TimerFromA_C0

.segment "CODE"
.a8
.i8

; @original WaitForPressThenAnimate 71:D454
; WHAT IT DOES: In state 0 loads the object's record and sets sprite set 6. Later, with OBJ_SUBSTATE 0, it waits until
; the first object is at Y low $AA and X low $CC to $D3 and the pad's new presses have bit 4; then it moves to the
; next OBJ_SUBSTATE, clears its animation step and timer and takes the first object's X low and Y low plus $D8 as its
; place. With OBJ_SUBSTATE not 0 it sets the first object's OBJ_WORK_E to $C0 and OBJ_WORK_F to $10 and steps the
; animation list at $D443; sound $3B when a frame changes; when the list ends it clears OBJ_SUBSTATE, its frame and
; the first object's OBJ_WORK_E.
; HOW: LoadObjectRecord, StepObjectFrames, SoundCommand, stores. OBJ_VY, OBJ_Y, OBJ_VX as native words (the slot doubled in Y, or in X where Y holds a table index); the A and Z the original left from the high byte are read by nothing after, except LoadThenRiseFast whose Exit (A 0, Z set) is set by a final LDA #0.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: see the wrapper.
WaitForPressThenAnimate:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    rts
@at0:
    lda OBJ_SUBSTATE,x
    bne @at1
    lda OBJ_Y
    cmp #$AA
    bne @at2
    lda OBJ_X
    cmp #$D4
    bcs @at2
    lda OBJ_X
    cmp #$CC
    bcc @at2
    lda <zPadPressed
    and #$10
    beq @at2
    inc OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    SLOT2
    lda OBJ_X
    sta OBJ_X,y
    lda OBJ_Y
    clc
    adc #$D8
    sta OBJ_Y,y
    YKEEP
@at2:
    rts
@at1:
    lda #$C0
    sta OBJ_WORK_E
    lda #$10
    sta OBJ_WORK_F
    rep #$20
.a16
    lda #.loword(WaitForPressThenAnimateListD443)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at3
    stz OBJ_SUBSTATE,x
    stz OBJ_FRAME,x
    stz OBJ_WORK_E
    rts
@at3:
    bcc @at4
    lda #$3B
    CALL VecSoundCommand
@at4:
    rts

; @original LoadRecordA06 70:BDA7
; WHAT IT DOES: Loads the object's record.
; HOW: LoadObjectRecord.
; Entry: X object. Exit: as LoadObjectRecord.
LoadRecordA06:
.a8
.i8
    CALL VecLoadObjectRecord
    rts

; @original ClearHitsTaken 6B:8AD1
; WHAT IT DOES: Sets the object's hits taken (OBJ_HIT_TAKEN) to 0.
; HOW: A store.
; Entry: X object. Exit: all kept.
ClearHitsTaken:
.a8
.i8
    stz OBJ_HIT_TAKEN,x
    rts

; @original HalveDirectionWhenHurt 70:B099
; WHAT IT DOES: Unless the object is in state 6, halves its OBJ_WORK_H once its hits taken reach 5.
; HOW: Two compares and a memory shift right.
; Entry: X object. Exit: the last compare, or the shift's N, Z and C.
HalveDirectionWhenHurt:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    beq @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    lsr OBJ_WORK_H,x
@at0:
    rts

; @original StateSevenOnStatusBit7 70:B0AB
; WHAT IT DOES: An object in a state under 7 whose OBJ_HIT_STATUS has bit 7 set goes to state 7 and clears
; OBJ_SUBSTATE. (The part after the test ran in no script; it is written from the bytes.)
; HOW: A test, a compare, two stores.
; Entry: X object. Exit: the test, the compare, or A 7.
StateSevenOnStatusBit7:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$07
    bcs @at0
    lda #$07
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original SetHitBoxFromTable 70:B0C2
; WHAT IT DOES: When OBJ_HITBOX_ON is not zero, takes the object's hit box (four bytes: OBJ_HITBOX_DX, OBJ_HITBOX_DY,
; OBJ_HITBOX_HALF_W, OBJ_HITBOX_HALF_H) from the table at $BEEC, four bytes a row, the row being the frame less one.
; HOW: A pointer built in zTemp00-01 by two adds of twice the row, four reads through it.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: A the last byte read, Y 3; or the test of OBJ_HITBOX_ON.
SetHitBoxFromTable:
.a8
.i8
    lda OBJ_HITBOX_ON,x
    beq @at0
    lda OBJ_FRAME,x
    sec
    sbc #$01
    asl a
    rep #$20
.a16
    and #$00FF
    asl a
    clc
    adc #.loword(SetHitBoxFromTableTabBEEC)
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    sta OBJ_HITBOX_DX,x
    iny
    lda (<zTemp00),y
    sta OBJ_HITBOX_DY,x
    iny
    lda (<zTemp00),y
    sta OBJ_HITBOX_HALF_W,x
    iny
    lda (<zTemp00),y
    sta OBJ_HITBOX_HALF_H,x
@at0:
    rts

; @original LoadThenSpawn24 70:B10B
; WHAT IT DOES: Loads the object's record, sets OBJ_WORK_H to $80, clears the object in slot $11 and starts a kind $24
; object there at this object's place.
; HOW: LoadObjectRecord, ClearObjectInY, a tail jump into StartObjectAtPlace.
; Entry: X object. Exit: A the last byte copied, Y $11.
LoadThenSpawn24:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$80
    sta OBJ_WORK_H,x
    ldy #$11
    CALL VecClearObjectInY
    lda #$24
    JUMP VecStartObjectAtPlace

; @original FallThenStopForRaster 70:B184
; WHAT IT DOES: Moves the object along Y by its speed and counts OBJ_WORK_D down; at zero it clears the raster effect
; and its argument, clears the object's Y speed and goes on to the next OBJ_SUBSTATE.
; HOW: ApplyVelocityY, DEC, stores, INC. OBJ_VY as one native word (the slot doubled in Y); LoadThenRiseFast's Exit (A 0, Z set) is reproduced by a final LDA #0.
; 16-bit: OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: the count, or the new OBJ_SUBSTATE's N and Z.
FallThenStopForRaster:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne @at0
    stz <zRasterArg
    stz <zRasterEffect
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
.a8
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepListB1BAThenSound 70:B19A
; WHAT IT DOES: Steps the animation list at $B1BA; when it ends it sends sound $46, sets sprite set 4 and frame 1 and
; goes on to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, SoundCommand, stores, an INC.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: see the wrapper.
StepListB1BAThenSound:
.a8
.i8
    rep #$20
.a16
    lda #.loword(StepListB1BAThenSoundListB1BA)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$46
    CALL VecSoundCommand
    lda #$04
    sta OBJ_SPRITE_SET,x
    lda #$01
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepListB25CThenStartList 70:B237
; WHAT IT DOES: Steps the animation list at $B25C; when it ends it starts the script list $82 on channel 5, sets bit 2
; of zField8E, sets OBJ_HITBOX_ON to 2 and goes on to the next state.
; HOW: StepObjectFrames, StartListChannelKind2, stores, an INC.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: the step, or the new state's N and Z when the list ended.
StepListB25CThenStartList:
.a8
.i8
    rep #$20
.a16
    lda #.loword(StepListB25CThenStartListListB25C)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    lda #$82
    ldx #$05
    CALL VecStartListChannelKind2
    plx
    lda <zField8E
    ora #$04
    sta <zField8E
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original LandThenNextState 70:B27B
; WHAT IT DOES: Asks StopOnLanding with a probe height of 4; on landing the object goes to the next state.
; HOW: StopOnLanding, an INC.
; Entry: X object, Y the probe's column, C passed on. Exit: the mover's registers, then the new state's N and Z when
; landed.
LandThenNextState:
.a8
.i8
    lda #$04
    CALL VecStopOnLanding
    bcc @off0A
    inc OBJ_STATE,x
@off0A:
    rts

; @original CountDownThenState6 70:B34D
; WHAT IT DOES: Counts OBJ_WORK_H down; at zero the object goes to state 6, clears OBJ_SUBSTATE and takes a new
; OBJ_WORK_H from a table at $B36B by the low two bits of OBJ_WORK_G.
; HOW: DEC, stores, a table read (bank 70).
; Entry: X object. Exit: the count; at zero, the table byte as loaded (Y its index).
CountDownThenState6:
.a8
.i8
    lda OBJ_WORK_H,x
    beq @at0
    dec OBJ_WORK_H,x
    rts
@at0:
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    lda OBJ_WORK_G,x
    and #$03
    tay
    lda CountDownThenState6WorkH,y
    sta OBJ_WORK_H,x
    rts

; @original StepListB53CToState5 70:B51C
; WHAT IT DOES: Steps the animation list at $B53C; when it ends it clears the raster effect and its argument and the
; animation step and timer, and the object goes to state 5 with OBJ_SUBSTATE 0.
; HOW: StepObjectFrames, stores.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: the step, or A 5 when the list ended.
StepListB53CToState5:
.a8
.i8
    rep #$20
.a16
    lda #.loword(StepListB53CToState5ListB53C)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @off1F
    stz <zRasterArg
    stz <zRasterEffect
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@off1F:
    rts

; @original SetRasterSpawnThenStepList 70:B543
; WHAT IT DOES: Sets the raster effect to $0B with argument $BF, runs SpawnOnTimerInTable, then steps the animation
; list at $B568; when it ends it clears the raster effect and its argument, goes to state 4 and clears OBJ_SUBSTATE.
; HOW: SpawnOnTimerInTable, StepObjectFrames, stores.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless a callee sets it. Exit: see the wrapper.
SetRasterSpawnThenStepList:
.a8
.i8
    lda #$0B
    sta <zRasterEffect
    lda #$BF
    sta <zRasterArg
    jsr SpawnOnTimerInTable
    rep #$20
.a16
    lda #.loword(SetRasterSpawnThenStepListListB568)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    stz <zRasterArg
    stz <zRasterEffect
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original SpawnOnTimerInTable 70:B579
; WHAT IT DOES: When OBJ_ANIM_STEP is 6 and OBJ_ANIM_TIMER equals one of the three bytes at $B5A5 it finds a free slot
; from $30, sends sound $48 and starts a kind $27 object there at its place with its facing.
; HOW: A search loop, FindFreeSlotFrom30, SoundCommand, StartObjectAtPlace.
; Entry: X object, Y kept for the sound's push only when the search ran. Exit: see the wrapper.
SpawnOnTimerInTable:
.a8
.i8
    lda OBJ_ANIM_STEP,x
    cmp #$06
    bne @at0
    ldy #$00
@at2:
    lda OBJ_ANIM_TIMER,x
    cmp SpawnOnTimerInTableLimits,y
    beq @at1
    iny
    cpy #$03
    bcc @at2
    rts
@at1:
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$48
    CALL VecSoundCommand
    lda #$27
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
@at0:
    rts

; @original NextPhaseUnlessKind25 70:B5DD
; WHAT IT DOES: Goes on to the next OBJ_SUBSTATE unless the object in slot $50 is of kind $25.
; HOW: A compare and an INC.
; Entry: X object. Exit: the compare, or the new OBJ_SUBSTATE's N and Z.
NextPhaseUnlessKind25:
.a8
.i8
    lda OBJ_KIND+80
    cmp #$25
    beq @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepListB5FEToState4 70:B5E8
; WHAT IT DOES: Steps the animation list at $B5FE; when it ends, the object goes to state 4 and OBJ_SUBSTATE 0.
; HOW: StepObjectFrames, then stores and an increment.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: the step, or A 4 when the list ended.
StepListB5FEToState4:
.a8
.i8
    rep #$20
.a16
    lda #.loword(StepListB5FEToState4ListB5FE)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @off15
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@off15:
    rts

; @original LoadThenSwingAndDrop 70:B845
; WHAT IT DOES: In state 0 loads the object's record, puts it at Y low $F0, gives it the X speed high the table at
; $B86D names by its facing, moves it along X, takes the other X speed high from the table at $B86F and sets
; OBJ_WORK_D to $80. Later it sets its Y speed from the cosine of OBJ_WORK_D with length $0C00, moves along Y, adds 8
; to OBJ_WORK_D and, when that carries, restarts it at $80, puts the object at Y low $F0, moves along X, counts
; OBJ_WORK_E up and clears the object at 5 or sets its Y position from the table at $B8C0.
; HOW: LoadObjectRecord, ApplyVelocityX, ScaleByCosine, ApplyVelocityY, table reads (bank 70), ClearObject. OBJ_VY, OBJ_Y as native 16-bit words (the slot doubled in Y or X); the A and Z the original left from the high byte are read by nothing after.
; Entry: X object. Exit: the last instruction's registers.
LoadThenSwingAndDrop:
.a8
.i8
    lda OBJ_STATE,x
    bne @off2C
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$F0
    sta OBJ_Y,y
    ldy OBJ_FACING_LEFT,x
    lda LoadThenSwingAndDropVxHi,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    CALL VecApplyVelocityX
    ldy OBJ_FACING_LEFT,x
    lda LoadThenSwingAndDropVxHi+2,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    lda #$80
    sta OBJ_WORK_D,x
    rts
    .byte $E0,$20 ; the X speed high bytes by facing, before the move along X
    .byte $EC,$14 ; and after it
@off2C:
    rep #$20
.a16
    lda #$0C00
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
    lda OBJ_WORK_D,x
    clc
    adc #$08
    sta OBJ_WORK_D,x
    bcc @store_end
    lda #$80
    sta OBJ_WORK_D,x
    txa
    asl a
    tay
    lda #$F0
    sta OBJ_Y,y
    CALL VecApplyVelocityX
    inc OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    cmp #$05
    bcc @down
    JUMP VecClearObject
@down:
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda LoadThenSwingAndDropHeights,y
    sta OBJ_Y,x
    sep #$20
.a8
    XKEEP
@store_end:                     ; the RTS the original's BCC StoreYHigh0E0C+3 reaches
    rts

; @original LoadThenRiseFast 70:B928
; WHAT IT DOES: Loads the object's record, moves it up once by a Y speed high of $D8, then sets OBJ_WORK_E to $30 and
; the Y speed to $FA00.
; HOW: LoadObjectRecord, ApplyVelocityY, stores. OBJ_VY as one native word (the slot doubled in Y); LoadThenRiseFast's Exit (A 0, Z set) is reproduced by a final LDA #0.
; 16-bit: OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: A 0, Z set.
LoadThenRiseFast:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$D8
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    lda #$30
    sta OBJ_WORK_E,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FA00
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$00
    rts

; @original StepListB9B7ThenAimAtPlayer 70:B987
; WHAT IT DOES: Steps the animation list at $B9B7; when it ends the object takes the angle to the player as
; OBJ_WORK_D, sets its speed along it with length $0180, clears its animation step and timer, sets OBJ_WORK_E to $C0
; and goes on to the next state.
; HOW: StepObjectFrames, AngleToPlayer, SetVelocityFromAngle, stores, an INC.
; 16-bit: zTemp10, zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: the step, or the new state's N and Z (A $C0) when the list
; ended.
StepListB9B7ThenAimAtPlayer:
.a8
.i8
    rep #$20
.a16
    lda #.loword(StepListB9B7ThenAimAtPlayerListB9B7)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    CALL VecAngleToPlayer
    sta OBJ_WORK_D,x
    rep #$20
.a16
    lda #$0180
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$C0
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@at0:
    rts

; @original TurnTowardPlayerAndMove 70:B9C2
; WHAT IT DOES: Runs TurnTowardPlayerOrStepList, sets the object's speed from its angle OBJ_WORK_D with length $01C0
; and moves it, then turns the angle toward the angle to the player (step 2) with the low bit cleared; counts
; OBJ_WORK_E down and at zero sets it to $F0 and goes on to the next state.
; HOW: TurnTowardPlayerOrStepList, SetVelocityFromAngle, ApplyVelocity, AngleToPlayer, TurnAngleToward, DEC, an INC.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless a callee sets it. Exit: the count, or the new state's N and Z (A $F0).
TurnTowardPlayerAndMove:
.a8
.i8
    jsr TurnTowardPlayerOrStepList
    rep #$20
.a16
    lda #$01C0
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    CALL VecAngleToPlayer
    sta <zTemp02
    lda #$02
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FE
    sta OBJ_WORK_D,x
    dec OBJ_WORK_E,x
    bne @at0
    lda #$F0
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@at0:
    rts

; @original TurnTowardPlayerOrStepList 70:BA01
; WHAT IT DOES: While OBJ_WORK_F counts down the object waits, turning round when it reaches zero. At zero it compares
; its facing with the player's side: when they differ it sets OBJ_WORK_F to 5 and frame $2C, otherwise it steps the
; animation list at $B9FA.
; HOW: DEC, EOR, SideOfPlayer, StepObjectFrames.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: the last instruction's registers.
TurnTowardPlayerOrStepList:
.a8
.i8
    lda OBJ_WORK_F,x
    beq @off13
    dec OBJ_WORK_F,x
    bne @at0
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts
@off13:
    CALL VecSideOfPlayer
    and #$01
    cmp OBJ_FACING_LEFT,x
    beq @at1
    lda #$05
    sta OBJ_WORK_F,x
    lda #$2C
    sta OBJ_FRAME,x
    rts
@at1:
    rep #$20
.a16
    lda #.loword(TurnTowardPlayerOrStepListListB9FA)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rts

; @original CopyPlaceAndHitBoxOfSlot10 70:BC12
; WHAT IT DOES: In state 0 loads the object's record. Later it takes the place of the object in slot $10 and its
; facing; if that object's OBJ_HITBOX_ON is not zero it takes the hit box (four bytes a row from the table at $C024,
; the row being that object's frame less one; the half width plus 8), else it clears its half width and half height.
; HOW: LoadObjectRecord, CopyObjectPlaceBack, a pointer built in zTemp00-01, four reads through it.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: see the code: the last read or the clears.
CopyPlaceAndHitBoxOfSlot10:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    ldy #$10
    CALL VecCopyObjectPlaceBack
    lda OBJ_FACING_LEFT+16
    sta OBJ_FACING_LEFT,x
    lda OBJ_HITBOX_ON+16
    beq @at1
    lda OBJ_FRAME+16
    sec
    sbc #$01
    asl a
    rep #$20
.a16
    and #$00FF
    asl a
    clc
    adc #.loword(CopyPlaceAndHitBoxOfSlot10TabC024)
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    sta OBJ_HITBOX_DX,x
    iny
    lda (<zTemp00),y
    sta OBJ_HITBOX_DY,x
    iny
    lda (<zTemp00),y
    clc
    adc #$08
    sta OBJ_HITBOX_HALF_W,x
    iny
    lda (<zTemp00),y
    sta OBJ_HITBOX_HALF_H,x
    rts
@at1:
    stz OBJ_HITBOX_HALF_W,x
    stz OBJ_HITBOX_HALF_H,x
    rts

; @original RandomTimerC0 71:D038
; WHAT IT DOES: Sets the object's timer OBJ_WORK_D to a random number with bits 6 and 7 set.
; HOW: NextRandom, then runs into TimerFromA_C0.
; Entry: X object. Exit: A the timer, N set, Z clear; C and V from the random number.
RandomTimerC0:
.a8
.i8
    CALL VecNextRandom

; @original TimerFromA_C0 71:D03B
; WHAT IT DOES: Sets the object's timer OBJ_WORK_D to A with bits 6 and 7 set.
; HOW: ORA, STA.
; Entry: A the value; X object. Exit: A the timer, N set, Z clear; X, Y, C and V kept.
TimerFromA_C0:
.a8
.i8
    ora #$C0
    sta OBJ_WORK_D,x
    rts

; @disc load scene 21
; @disc bytes WaitForPressThenAnimateListD443 71:D443 18
; @disc load scene 57
; @disc bytes SetHitBoxFromTableTabBEEC 70:BEEC 256
; @disc bytes StepListB1BAThenSoundListB1BA 70:B1BA 126
; @disc bytes StepListB25CThenStartListListB25C 70:B25C 32
; @disc bytes CountDownThenState6WorkH 70:B36B 16
; @disc bytes StepListB53CToState5ListB53C 70:B53C 8
; @disc bytes SetRasterSpawnThenStepListListB568 70:B568 18
; @disc bytes SpawnOnTimerInTableLimits 70:B5A5 16
; @disc bytes StepListB5FEToState4ListB5FE 70:B5FE 8
; @disc bytes LoadThenSwingAndDropHeights 70:B8C0 16
; @disc bytes LoadThenSwingAndDropVxHi 70:B86D 79
; @disc bytes StepListB9B7ThenAimAtPlayerListB9B7 70:B9B7 12
; @disc bytes TurnTowardPlayerOrStepListListB9FA 70:B9FA 8
; @disc bytes CopyPlaceAndHitBoxOfSlot10TabC024 71:C024 256
