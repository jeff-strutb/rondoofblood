; Converted from asm/rondo/object/enemies_l6_stage08.s for the SA-1 (every routine of the file). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head. Word fields of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollX...) are one word for the
; original's low and high byte arrays: reached with the slot doubled in Y (or in X where Y holds a table index).

.p816
.include "state.inc"
.include "slot.inc"

.export LoadThenSpeedF0, NextStateOnScrollY, DrawStepCountThenClear, StartThenFallAlongList
.export FrameBySideThenTimerOnScroll, StepListACB2ThenNextOnScreen, StartListSoundThenSpawn20, StartThreeNumberedObjects
.export LoadThenSpeedFromTable, CountThenNextStateF3510, FallAndBlinkThenClear, SetHitBoxFromFrameTable
.export LoadThenStartFiveFromTable, PlaySoundTwo, SetFrameThenCountToNext, StepListByIndex088A
.export CheckPlayerThenStepListIndex08, StartFallWithFrame21, FallThenSoundAtPeak, StepListIndex0AThenSpawn
.export SpeedFromRandomRow, TurnAroundInState9, FallBackInState9, SpeedBySideOfScreen
.export NearPlayerThenPlaceOrState11, SoundThenAimRandomLength, ClearFrame, PlaceFromTableCopySlot10
.export PlaceFromTableThenStepList, SetTimersOf12To15, FollowSlot10WithHitBox, StartThenWaitForField83

.segment "CODE"
.a8
.i8



; @original LoadThenSpeedF0 70:AB1C
; WHAT IT DOES: Loads the object's record and sets its X speed high to $F0.
; HOW: LoadObjectRecord. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: A $F0, N set, Z clear; C and Y from the record.
LoadThenSpeedF0:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$F0
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    rts

; @original NextStateOnScrollY 70:AB25
; WHAT IT DOES: Goes on to the next state when the scroll's Y high byte is not zero.
; HOW: A read and an INC.
; Entry: X object. Exit: the load, or the new state's N and Z.
NextStateOnScrollY:
.a8
.i8
    lda ScrollY+1
    beq @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original DrawStepCountThenClear 70:AB2E
; WHAT IT DOES: On every 32nd frame of the wave counter it draws the tile script of group 0 numbered OBJ_START_ARG,
; starts a kind $25 object in a free slot from $30 at its place and moves; it counts OBJ_START_ARG up and clears the
; object when it reaches 4.
; HOW: DrawTileScript, FindFreeSlotFrom30, StartObjectAtPlace, ApplyVelocity, an INC, ClearObject.
; Entry: X object. Exit: the compare, or as ClearObject.
DrawStepCountThenClear:
.a8
.i8
    lda <zWaveCounter
    and #$1F
    bne @at0
    lda OBJ_START_ARG,x
    clc
    adc #$00
    ldy #$00
    CALL VecDrawTileScript
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$25
    CALL VecStartObjectAtPlace
@at1:
    CALL VecApplyVelocity
    inc OBJ_START_ARG,x
    lda OBJ_START_ARG,x
    cmp #$04
    bcc @at0
    JUMP VecClearObject
@at0:
    rts

; @original StartThenFallAlongList 70:AB59
; WHAT IT DOES: In state 0 loads the object's record. Later it steps the animation list at $AB72, applies gravity
; without a limit and moves the object.
; HOW: LoadObjectRecord, StepObjectFrames, ApplyGravityUnlimited, ApplyVelocity.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: state 0: as LoadObjectRecord; else as ApplyVelocity.
StartThenFallAlongList:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    rep #$20
.a16
    lda #.loword(StartThenFallAlongListListAB72)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original FrameBySideThenTimerOnScroll 70:AB9B
; WHAT IT DOES: Sets the object's frame to $25 when its X low is under $C0, else 0; once the scroll's Y high byte is
; not zero it sets OBJ_WORK_D to $C0 and goes on to the next state.
; HOW: Stores, compares, an INC. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: the scroll's load, or the new state's N and Z (A $C0).
FrameBySideThenTimerOnScroll:
.a8
.i8
    stz OBJ_FRAME,x
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_X,y
    YKEEP
    cmp #$C0
    bcs @at0
    lda #$25
    sta OBJ_FRAME,x
@at0:
    lda ScrollY+1
    beq @at1
    lda #$C0
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at1:
    rts

; @original StepListACB2ThenNextOnScreen 70:AC00
; WHAT IT DOES: Steps the animation list at $ACB2, moves the object along Y and goes on to the next state once its Y
; position is on the first screen (high byte not zero and low byte under $C0).
; HOW: StepObjectFrames, ApplyVelocityY, compares, an INC. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object, Y kept unless the step sets it. Exit: the last compare or load, or the new state's N and Z.
StepListACB2ThenNextOnScreen:
.a8
.i8
    rep #$20
.a16
    lda #.loword(StepListACB2ThenNextOnScreenListACB2)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocityY
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_Y+1,y
    YKEEP
    beq @at0
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_Y,y
    YKEEP
    cmp #$C0
    bcs @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original StartListSoundThenSpawn20 70:AC1E
; WHAT IT DOES: Starts the script list $83 on channel 4, starts a kind $20 object in slot $10 at this object's place
; and clears this object.
; HOW: StartListChannelKind2, StartObjectAtPlace, a tail jump into ClearObject.
; Entry: X object. Exit: as ClearObject.
StartListSoundThenSpawn20:
.a8
.i8
    phx
    lda #$83
    ldx #$04
    CALL VecStartListChannelKind2
    plx
    ldy #$10
    lda #$20
    CALL VecStartObjectAtPlace
    JUMP VecClearObject

; @original StartThreeNumberedObjects 70:ACB9
; WHAT IT DOES: Clears the objects in slots $16 to $18, starts a kind $28 object in each at the place of the object in
; slot $3E, gives each sprite set 7, its number (0 to 2) as OBJ_WORK_D and the frame number plus $47, and then clears
; the object in slot $3E.
; HOW: A loop of ClearObjectInY and StartObjectAtPlace, ClearObject.
; Entry: X object (kept). Exit: the last compare of Y with $19; A the last frame.
StartThreeNumberedObjects:
.a8
.i8
    phx
    ldx #$3E
    ldy #$16
    stz <zTemp00
@at0:
    CALL VecClearObjectInY
    lda #$28
    CALL VecStartObjectAtPlace
    lda #$07
    sta OBJ_SPRITE_SET,y
    lda <zTemp00
    sta OBJ_WORK_D,y
    clc
    adc #$47
    sta OBJ_FRAME,y
    inc <zTemp00
    iny
    cpy #$19
    bcc @at0
    CALL VecClearObject
    plx
    rts

; @original LoadThenSpeedFromTable 70:ACFC
; WHAT IT DOES: Loads the object's record, takes its X speed from the two-byte entries of the table at $AD21 by
; OBJ_WORK_D, its timer from the table at $AD29 and its frame as OBJ_WORK_D plus $47.
; HOW: LoadObjectRecord, table reads (bank 70), an add. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: A the frame, N, Z, C and V from the add; Y OBJ_WORK_D.
LoadThenSpeedFromTable:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_WORK_D,x
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda LoadThenSpeedFromTableVxLo,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    ldy OBJ_WORK_D,x
    lda LoadThenSpeedFromTableWorkE,y
    sta OBJ_WORK_E,x
    tya
    clc
    adc #$47
    sta OBJ_FRAME,x
    rts

; @original CountThenNextStateF3510 70:AD2D
; WHAT IT DOES: Counts OBJ_WORK_E down; at zero it sets it to $30 and goes on to the next state.
; HOW: DEC, a store, INC.
; Entry: X object. Exit: the count, or the new state's N and Z (A $30).
CountThenNextStateF3510:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$30
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@at0:
    rts

; @original FallAndBlinkThenClear 70:AD3B
; WHAT IT DOES: Adds $0008 to the object's Y speed and moves the object. Its frame is 0, or on every other frame of
; the wave counter OBJ_WORK_D plus $47. Counts OBJ_WORK_E down and clears the object at zero.
; HOW: A 16-bit add, ApplyVelocity, a test of zTemp wave bit 0, an add, DEC, ClearObject. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: the count, or as ClearObject.
FallAndBlinkThenClear:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    clc
    lda OBJ_VY,y
    adc #$0008
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocity
    stz OBJ_FRAME,x
    lda <zWaveCounter
    and #$01
    beq @at0
    lda OBJ_WORK_D,x
    clc
    adc #$47
    sta OBJ_FRAME,x
@at0:
    dec OBJ_WORK_E,x
    bne @at1
    CALL VecClearObject
@at1:
    rts

; @original SetHitBoxFromFrameTable 70:AE3F
; WHAT IT DOES: Takes the object's hit box (OBJ_HITBOX_DX, OBJ_HITBOX_DY, OBJ_HITBOX_HALF_W, OBJ_HITBOX_HALF_H) from
; the four-byte row of the table at $B8F7 that its frame less one names.
; HOW: Table reads (bank 70).
; Entry: X object. Exit: A the last byte read, Y the row offset.
SetHitBoxFromFrameTable:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$01
    asl a
    asl a
    tay
    lda SetHitBoxFromFrameTableHitboxDx,y
    sta OBJ_HITBOX_DX,x
    lda SetHitBoxFromFrameTableHitboxDx+1,y
    sta OBJ_HITBOX_DY,x
    lda SetHitBoxFromFrameTableHitboxDx+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda SetHitBoxFromFrameTableHitboxDx+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original LoadThenStartFiveFromTable 70:AE99
; WHAT IT DOES: Loads the object's record, clears OBJ_WORK_L and its Y speed, sets OBJ_WORK_D to $30 and bit 2 of
; zField8E, copies its X and Y low bytes into all 64 entries of the two tables at $BB66 and $BBA6, then clears the
; objects in slots $11 to $15 and starts in each an object whose kind the table at $AEDA gives, at this object's
; place.
; HOW: LoadObjectRecord, two loops, ClearObjectInY, StartObjectAtPlace. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: the last compare of Y with $16.
LoadThenStartFiveFromTable:
.a8
.i8
    CALL VecLoadObjectRecord
    stz OBJ_WORK_L,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$30
    sta OBJ_WORK_D,x
    lda <zField8E
    ora #$04
    sta <zField8E
    txa
    asl a
    tay
    lda OBJ_X,y                 ; the slot's X and Y low bytes go into all 64 places of both tables
    pha                         ; (Stage08PointBuffer: the X table, and the Y table $40 on)
    lda OBJ_Y,y
    pha
    phx
    ldx #$00
@at0:
    lda 3,s
    sta f:Stage08PointBuffer,x
    lda 2,s
    sta f:Stage08PointBuffer+$40,x
    inx
    cpx #$40
    bcc @at0
    plx
    pla
    pla
    ldy #$40                    ; Y as the loop left it
    ldy #$11
@at1:
    CALL VecClearObjectInY
    phy
    tya
    sec
    sbc #$11
    tay
    lda LoadThenStartFiveFromTableTable,y
    ply
    CALL VecStartObjectAtPlace
    iny
    cpy #$16
    bcc @at1
    rts

; @original PlaySoundTwo 70:AF1E
; WHAT IT DOES: Plays sound 2.
; HOW: SoundCommand.
; Entry: X object, Y the sound driver's. Exit: see abi_sound_end.
PlaySoundTwo:
.a8
.i8
    lda #$02
    CALL VecSoundCommand
    rts

; @original SetFrameThenCountToNext 70:AF24
; WHAT IT DOES: Sets the object's frame (OBJ_FRAME) to $0C and counts OBJ_WORK_F down; at zero it sets it to $10 and
; goes on to the next state.
; HOW: A store, DEC, a store, INC.
; Entry: X object. Exit: the count, or the new state's N and Z (A $10).
SetFrameThenCountToNext:
.a8
.i8
    lda #$0C
    sta OBJ_FRAME,x
    dec OBJ_WORK_F,x
    bne @at0
    lda #$10
    sta OBJ_WORK_F,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StepListByIndex088A 70:AF65
; WHAT IT DOES: Steps the animation list whose address the table at $AF72 gives for the index in Y.
; HOW: Two table reads (bank 70), a tail jump into StepObjectFrames.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y the table index. Exit: as StepObjectFrames.
StepListByIndex088A:
.a8
.i8
    rep #$20
.a16
    lda StepListByIndex088AListPointer,y
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @original CheckPlayerThenStepListIndex08 70:B044
; WHAT IT DOES: With OBJ_SUBSTATE 0 it goes on to OBJ_SUBSTATE 1 and, when the player is $50 or more away along X,
; goes to state 6. Later it steps the animation list StepListByIndex088A gives for index 8 and when that ends clears
; its animation step and timer and goes to state 5. (The state 6 arm ran in no script; it is written from the decoded
; bytes.)
; HOW: DistanceXToPlayer, StepListByIndex088A, stores.
; Entry: X object. Exit: the compare, the step's, or A 5 / 6.
CheckPlayerThenStepListIndex08:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    inc OBJ_SUBSTATE,x
    CALL VecDistanceXToPlayer
    cmp #$50
    bcc @at1
    lda #$06
    sta OBJ_STATE,x
@at1:
    rts
@at0:
    ldy #$08
    jsr StepListByIndex088A
    bne @at2
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
@at2:
    rts

; @original StartFallWithFrame21 70:B084
; WHAT IT DOES: Zeroes the object's X speed, sets its Y speed high to $FD and its frame to $21 and goes on to the next
; OBJ_SUBSTATE.
; HOW: Stores and an INC. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: A $21, N and Z from the new OBJ_SUBSTATE.
StartFallWithFrame21:
.a8
.i8
    SLOT2X
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    lda #$FD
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
    lda #$21
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
    rts

; @original FallThenSoundAtPeak 70:B098
; WHAT IT DOES: Applies gravity and moves the object; once its Y speed high byte is not negative it sends sound $9A
; and goes on to the next OBJ_SUBSTATE.
; HOW: ApplyGravity, ApplyVelocity, SoundCommand, an INC. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object, Y kept for the sound's push. Exit: see the wrapper.
FallThenSoundAtPeak:
.a8
.i8
    CALL VecApplyGravity
    CALL VecApplyVelocity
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
    lda #$9A
    CALL VecSoundCommand
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepListIndex0AThenSpawn 70:B0AC
; WHAT IT DOES: Steps the animation list StepListByIndex088A gives for index $0A. When the list ends it clears its
; animation step and timer and goes to state 2. While it runs, on a changed frame $24 it starts a kind $23 object in a
; free slot from $30 at its place.
; HOW: StepListByIndex088A, FindFreeSlotFrom30, StartObjectAtPlace, stores.
; Entry: X object. Exit: the step's, the compare, or the start's registers.
StepListIndex0AThenSpawn:
.a8
.i8
    ldy #$0A
    jsr StepListByIndex088A
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$24
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$23
    CALL VecStartObjectAtPlace
    rts
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$02
    sta OBJ_STATE,x
@at1:
    rts

; @original SpeedFromRandomRow 70:B0E8
; WHAT IT DOES: Takes the object's two speeds (four bytes: X low and high, Y low and high) from the row of the table
; at $B109 that a random number from 0 to 7 picks.
; HOW: NextRandom, table reads (bank 70). 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: A the last byte read, Y the row offset, C clear.
SpeedFromRandomRow:
.a8
.i8
    CALL VecNextRandom
    and #$07
    asl a
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda SpeedFromRandomRowVxLo,y
    sta OBJ_VX,x
    lda SpeedFromRandomRowVxLo+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    rts

; @original TurnAroundInState9 70:B21D
; WHAT IT DOES: Sets the object's state to 9 and reverses its X speed (a tail jump into NegateVelocityX).
; HOW: A store, NegateVelocityX.
; Entry: X object. Exit: as NegateVelocityX.
TurnAroundInState9:
.a8
.i8
    lda #$09
    sta OBJ_STATE,x
    JUMP VecNegateVelocityX

; @original FallBackInState9 70:B225
; WHAT IT DOES: Sets the object's state to 9 and reverses its Y speed (a tail jump into NegateVelocityY).
; HOW: A store, NegateVelocityY.
; Entry: X object. Exit: as NegateVelocityY.
FallBackInState9:
.a8
.i8
    lda #$09
    sta OBJ_STATE,x
    JUMP VecNegateVelocityY

; @original SpeedBySideOfScreen 70:B240
; WHAT IT DOES: Sets OBJ_WORK_E to 2, takes the X speed high from the two-byte table at $B259 by bit 7 of the object's
; X low and clears the X speed low, then moves the object.
; HOW: Two ROLs, a table read (bank 70), a tail jump into ApplyVelocity. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object, C passed into the first ROL. Exit: as ApplyVelocity, Y the table index.
SpeedBySideOfScreen:
.a8
.i8
    lda #$02
    sta OBJ_WORK_E,x
    txa
    asl a
    tay
    lda OBJ_X,y
    rol a
    rol a
    and #$01
    tay
    lda SpeedBySideOfScreenVxHi,y
    xba
    txa
    asl a
    tay
    lda #$00
    rep #$20
.a16
    sta OBJ_VX,y
    sep #$20
.a8
    JUMP VecApplyVelocity

; @original NearPlayerThenPlaceOrState11 70:B25B
; WHAT IT DOES: When the player is within $60 along X and $A0 along Y the object goes on as SpeedBySideOfScreen;
; otherwise it goes to state $0B.
; HOW: DistanceXToPlayer, DistanceYToPlayer, a tail jump into SpeedBySideOfScreen, a store.
; Entry: X object. Exit: as SpeedBySideOfScreen, or A $0B.
NearPlayerThenPlaceOrState11:
.a8
.i8
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs @at0
    CALL VecDistanceYToPlayer
    cmp #$A0
    bcs :+
    jmp SpeedBySideOfScreen
    :
@at0:
    lda #$0B
    sta OBJ_STATE,x
    rts

; @original SoundThenAimRandomLength 70:B285
; WHAT IT DOES: Sends sound $2B, then sets the object's speed along the angle to the player with a length from a table
; at $B2A7 by a random 0 to 3, and goes on to the next OBJ_SUBSTATE.
; HOW: SoundCommand, AngleToPlayer, NextRandom, SetVelocityFromAngle, an INC.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept for the sound's push. Exit: see the wrapper.
SoundThenAimRandomLength:
.a8
.i8
    lda #$2B
    CALL VecSoundCommand
    CALL VecAngleToPlayer
    pha
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda SoundThenAimRandomLengthWords,y
    sta <zTemp00
    sep #$20
.a8
    pla
    CALL VecSetVelocityFromAngle
    inc OBJ_SUBSTATE,x
    rts

; @original ClearFrame 70:B6C5
; WHAT IT DOES: Sets the object's frame to 0.
; HOW: A store.
; Entry: X object. Exit: all kept.
ClearFrame:
.a8
.i8
    stz OBJ_FRAME,x
    rts

; @original PlaceFromTableCopySlot10 70:B6C9
; WHAT IT DOES: Puts the object at the X and Y low bytes the tables at $BB66 and $BBA6 give for the row the table at
; $B736 names by OBJ_WORK_E, copies the sprite set, frame and facing of the object in slot $10 and sets its flash
; flags to $10.
; HOW: Table reads (bank 70), copies. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: A $10, N and Z from it; Y the row.
PlaceFromTableCopySlot10:
.a8
.i8
    ldy OBJ_WORK_E,x
    lda PlaceFromTableCopySlot10XLo,y
    tay
    phx                         ; the tables are the buffer the loader fills (Stage08PointBuffer), by the row in Y
    tyx
    lda f:Stage08PointBuffer,x
    plx
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sta OBJ_X,y
    YKEEP
    phx
    tyx
    lda f:Stage08PointBuffer+$40,x
    plx
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_Y,y
    lda OBJ_SPRITE_SET+16
    sta OBJ_SPRITE_SET,x
    lda OBJ_FRAME+16
    sta OBJ_FRAME,x
    lda OBJ_FACING_LEFT+16
    sta OBJ_FACING_LEFT,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    rts

; @original PlaceFromTableThenStepList 70:B705
; WHAT IT DOES: Puts the object at the X and Y low bytes the tables at $BB66 and $BBA6 give for the row the table at
; $B73A names by OBJ_WORK_E, sets sprite set 7, copies the facing of the object in slot $10 and steps the animation
; list the table at $B73E gives for OBJ_WORK_E.
; HOW: Table reads (bank 70), StepObjectFrames. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object, Y overwritten. Exit: as StepObjectFrames.
PlaceFromTableThenStepList:
.a8
.i8
    ldy OBJ_WORK_E,x
    lda PlaceFromTableThenStepListXLo,y
    tay
    phx                         ; the tables are the buffer the loader fills (Stage08PointBuffer), by the row in Y
    tyx
    lda f:Stage08PointBuffer,x
    plx
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sta OBJ_X,y
    YKEEP
    phx
    tyx
    lda f:Stage08PointBuffer+$40,x
    plx
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_Y,y
    lda #$07
    sta OBJ_SPRITE_SET,x
    lda OBJ_FACING_LEFT+16
    sta OBJ_FACING_LEFT,x
    lda OBJ_WORK_E,x
    asl a
    tay
    rep #$20
.a16
    lda PlaceFromTableThenStepListListPointer,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rts

; @original SetTimersOf12To15 70:B777
; WHAT IT DOES: Sets OBJ_WORK_D of the objects 18 to 21 to 1.
; HOW: A loop of Y from 18.
; Entry: nothing. Exit: A 1, Y 22, the compare of Y with 22.
SetTimersOf12To15:
.a8
.i8
    ldy #$12
@at0:
    lda #$01
    sta OBJ_WORK_D,y
    iny
    cpy #$16
    bcc @at0
    rts

; @original FollowSlot10WithHitBox 70:B7AF
; WHAT IT DOES: In state 0 loads the object's record. Later it takes the place, facing and OBJ_HITBOX_ON of the object
; in slot $10 and a hit box from the four-byte row of the table at $B9DF that slot's frame less one names; with a zero
; half width and half height it clears OBJ_HITBOX_ON. When the object in slot $10 is no longer of kind $20 this object
; is cleared.
; HOW: LoadObjectRecord, CopyObjectPlaceBack, table reads (bank 70), ClearObject.
; Entry: X object. Exit: the compare with $20, or as ClearObject.
FollowSlot10WithHitBox:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    ldy #$10
    CALL VecCopyObjectPlaceBack
    lda OBJ_FRAME+16
    sec
    sbc #$01
    asl a
    asl a
    tay
    lda FollowSlot10WithHitBoxHitboxDx,y
    sta OBJ_HITBOX_DX,x
    lda FollowSlot10WithHitBoxHitboxDx+1,y
    sta OBJ_HITBOX_DY,x
    lda FollowSlot10WithHitBoxHitboxDx+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda FollowSlot10WithHitBoxHitboxDx+3,y
    sta OBJ_HITBOX_HALF_H,x
    lda OBJ_FACING_LEFT+16
    sta OBJ_FACING_LEFT,x
    lda OBJ_HITBOX_ON+16
    sta OBJ_HITBOX_ON,x
    lda OBJ_HITBOX_HALF_W,x
    ora OBJ_HITBOX_HALF_H,x
    bne @at1
    stz OBJ_HITBOX_ON,x
@at1:
    lda OBJ_KIND+16
    cmp #$20
    beq @at2
    JUMP VecClearObject
@at2:
    rts

; @original StartThenWaitForField83 70:BC3C
; WHAT IT DOES: In state 0 loads the object's record and sets frame 2 and sprite set 6. In state 1, once zField83 is
; not zero, it sets the scroll Y high to 1, frame $46, sprite set 7, X low $80, Y low $58 and goes on to the next
; state.
; HOW: LoadObjectRecord, a DEC, stores, an INC. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: the DEC, the load of zField83, or the new state's N and Z (A $58).
StartThenWaitForField83:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$02
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
@at0:
    dec a
    bne @at1
    lda <zField83
    beq @at1
    lda #$01
    sta ScrollY+1
    lda #$46
    sta OBJ_FRAME,x
    lda #$07
    sta OBJ_SPRITE_SET,x
    lda #$80
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_X,y
    lda #$58
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_Y,y
    inc OBJ_STATE,x
@at1:
    rts

; @disc load scene 33
; @disc bytes StartThenFallAlongListListAB72 70:AB72 14
; @disc bytes StepListACB2ThenNextOnScreenListACB2 70:ACB2 8
; @disc bytes LoadThenSpeedFromTableVxLo 70:AD21 16
; @disc bytes LoadThenSpeedFromTableWorkE 70:AD29 16
; @disc bytes SetHitBoxFromFrameTableHitboxDx 70:B8F7 128
; @disc bytes LoadThenStartFiveFromTableTable 70:AEDA 16
; @disc ptrs StepListByIndex088AListPointer 70:AF72 11
; @disc bytes StepListByIndex088AListPointerListBAC7 70:BAC7 18
; @disc bytes StepListByIndex088AListPointerListBAD8 70:BAD8 16
; @disc bytes StepListByIndex088AListPointerListBAE7 70:BAE7 30
; @disc bytes StepListByIndex088AListPointerListBB04 70:BB04 10
; @disc bytes StepListByIndex088AListPointerListBB0D 70:BB0D 10
; @disc bytes StepListByIndex088AListPointerListBB16 70:BB16 12
; @disc bytes StepListByIndex088AListPointerListBB21 70:BB21 18
; @disc bytes StepListByIndex088AListPointerListBB32 70:BB32 8
; @disc bytes StepListByIndex088AListPointerListBB39 70:BB39 22
; @disc bytes StepListByIndex088AListPointerListBB4E 70:BB4E 10
; @disc bytes StepListByIndex088AListPointerListBB57 70:BB57 16
; @disc bytes SpeedFromRandomRowVxLo 70:B109 32
; @disc bytes SpeedBySideOfScreenVxHi 70:B259 16
; @disc bytes SoundThenAimRandomLengthWords 70:B2A7 16
; @disc bytes PlaceFromTableCopySlot10XLo 70:B736 52
; @disc ptrs PlaceFromTableThenStepListListPointer 70:B73E 4
; @disc bytes PlaceFromTableThenStepListListPointerListB746 70:B746 10
; @disc bytes PlaceFromTableThenStepListListPointerListB74F 70:B74F 10
; @disc bytes PlaceFromTableThenStepListListPointerListB758 70:B758 10
; @disc bytes PlaceFromTableThenStepListListPointerListB761 70:B761 10
; @disc bytes PlaceFromTableThenStepListXLo 70:B73A 48
; @disc bytes FollowSlot10WithHitBoxHitboxDx 70:B9DF 128
