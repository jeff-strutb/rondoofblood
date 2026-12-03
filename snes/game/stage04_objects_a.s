; Stage 4's (the overlay of sectors 07DA-07E0) object handlers: asm/rondo/object/stage04_objects_a.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). The words of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached through a doubled slot register put
; round the instructions that touch them (SLOT2*/YKEEP/XKEEP: A, X, Y and every flag come back as they were).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export BounceOffWallsHigh07DA, ByState07DAABDD, LoadAndLockPlayer07DA
.export StopSoundWhenTimeRuns07DA, FlickerThenShatter07DA, FlickerThenDrop07DA
.export ThrowShards07DA, FallAfterWaitList07DA, FloatingLanterns07DA
.export PaletteSwapEveryThird07DA, ByState07DAAF5D, LoadShard07DA
.export CountOutWhenFlagged07DA, FallWithListByArgument07DA, TrailedOrbit07DB
.export ShiftAngleHistory07DB, DampSwingAtTurn07DB, DampSwingAtBottom07DB
.export ClampSwingAngle07DB, LinkLoadThenFollow07DB, LinkFollowChain07DB
.export ByState07DAB1F0, BobOnList07DAB234, SinkToLineBC07DB
.export ByState07DAB261, WaitForPlayerState07DB, FadeCdAtListEnd07DB
.export EndStageAfterCount07DB, ExpandListsForPart3_07DB, CountCheckThenByState07DB
.export BobOnList07DAB234_atB233

.segment "CODE"
.a8
.i8

; @disc load stage 4
; @disc code ByState07DAABDDStates 70:ABEF 4 map=4000:69,6000:6A,8000:6B pick=ABF7:LoadAndLockPlayer07DA,AC17:StopSoundWhenTimeRuns07DA,AC35:FlickerThenShatter07DA,AC70:FlickerThenDrop07DA
; @disc bytes FlickerThenShatter07DALevels 70:AC60 16
; @disc bytes FlickerThenDrop07DALevels 70:AC9F 16
; @disc bytes ThrowShards07DAShards 70:ACFE 192
; @disc ptrs FallAfterWaitList07DALists 70:ADE7 6
; @disc bytes FloatingLanterns07DAPlaces 70:AF05 8
; @disc bytes FloatingLanterns07DASpeeds 70:AF0D 32
; @disc code ByState07DAAF5DStates 70:AF6F 3 map=4000:69,6000:6A,8000:6B pick=AF75:LoadShard07DA,AFA5:CountOutWhenFlagged07DA,AFBF:FallWithListByArgument07DA
; @disc bytes LoadShard07DAFrames 70:AFD7 4
; @disc bytes LoadShard07DASpeeds 70:AFDB 16
; @disc ptrs FallWithListByArgument07DALists 70:AFEB 4
; @disc bytes TrailedOrbit07DAKicks 70:B17E 6
; @disc bytes TrailedOrbit07DAHistory 70:B1D0 32
; @disc bytes ShiftAngleHistory07DABefore 70:B1CF 1
; @disc bytes ShiftAngleHistory07DAHistory 70:B1D0 32
; @disc bytes LinkLoadThenFollow07DADrops 70:B199 7
; @disc bytes LinkFollowChain07DADelays 70:B1C8 7
; @disc bytes LinkFollowChain07DAHistory 70:B1D0 32
; @disc code ByState07DAB1F0States 70:B202 4 map=4000:69,6000:6A,8000:6B pick=40D2:VecLoadObjectRecord,B20A:BobOnList07DAB234,B239:SinkToLineBC07DB,B233:BobOnList07DAB234_atB233
; @disc bytes BobOnList07DAList 70:B234 5
; @disc bytes SinkToLineBC07DAList 70:B234 5
; @disc code ByState07DAB261States 70:B273 4 map=4000:69,6000:6A,8000:6B pick=40D2:VecLoadObjectRecord,B27B:WaitForPlayerState07DB,B2A2:FadeCdAtListEnd07DB,B2BA:EndStageAfterCount07DB
; @disc bytes WaitForPlayerState07DAList 70:B297 11
; @disc bytes FadeCdAtListEnd07DAList 70:B2CC 15
; @disc code CountCheckThenByState07DAStates 70:B303 7 map=4000:69,6000:6A,8000:6B pick=B384:LoadRecordFacingAndRandomFrame,B398:ChargeWhenPlayerNear,B46E:PickStateByPlayerDistance,B67B:TurnOnRandomBeatWalkA,B4A4:BySubstate07DAB4A4,B6CE:WaitThenState2,B6EC:BecomeType9CWhenAnimationEnds
; @disc bytes List_ADF3 70:ADF3 9
; @disc bytes List_ADFC 70:ADFC 9
; @disc bytes List_AE05 70:AE05 17
; @disc bytes List_AE16 70:AE16 17
; @disc bytes List_AE27 70:AE27 17
; @disc bytes List_AE38 70:AE38 17
; @disc bytes List_AFF3 70:AFF3 7
; @disc bytes List_AFFA 70:AFFA 11
; @disc bytes List_B005 70:B005 11


; @original BounceOffWallsHigh07DA 70:AA35
; WHAT IT DOES: Moves sideways; when the terrain ahead is solid at height 9 and height 2, turns back and moves again. Carry set when
; it turned.
; HOW: ApplyVelocityX, two ProbeTerrain on the side of the movement, the answers in TileHit.
; 16-bit: OBJ_VX as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object, Y the first probe's column, zProduct1 the probe height. Exit: true (C set) when it bounced off a
; wall (its X speed turned round and moved again); X kept.
BounceOffWallsHigh07DA:
.a8
.i8
    CALL VecApplyVelocityX
    lda #$09
    CALL VecProbeTerrain
    SLOT2F
    rep #$20
.a16
    lda OBJ_VX,y
    asl a
    lda #$0000
    rol a
    sep #$20
.a8
    YKEEP
    eor #$01
    tay
    lda TileHit+1,y
    and #$01
    beq BounceOffWallsHigh07DA_at0
    lda #$02
    CALL VecProbeTerrain
    SLOT2F
    rep #$20
.a16
    lda OBJ_VX,y
    asl a
    lda #$0000
    rol a
    sep #$20
.a8
    YKEEP
    eor #$01
    asl a
    tay
    lda TileHit,y
    ora TileHit+1,y
    and #$02
    bne BounceOffWallsHigh07DA_at0
    clc
    rts
BounceOffWallsHigh07DA_at0:
    CALL VecNegateVelocityX
    CALL VecApplyVelocityX
    sec
    rts

; @original ByState07DAABDD 70:ABDD
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $ABEF.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: as the handler leaves them.
ByState07DAABDD:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ByState07DAABDDStates,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original LoadAndLockPlayer07DA 70:ABF7
; WHAT IT DOES: Loads the record and records the event; zField92 cleared, a wait of $40, and the player's piece place $10, start
; pose 2, swoop count 0 and attack flags 2.
; HOW: Stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadAndLockPlayer07DA:
.a8
.i8
    CALL VecLoadObjectRecord
    CALL VecRecordObjectEvent
    stz <zField92
    lda #$40
    sta OBJ_PIECE_NEXT,x
    lda #$10
    sta OBJ_PIECE_PLACE
    lda #$02
    sta PlayerStartPose
    stz OBJ_SWOOP_SPEED_LO
    lda #$02
    sta HitAttackFlags
    rts

; @original StopSoundWhenTimeRuns07DA 70:AC17
; WHAT IT DOES: Keeps the player's piece place at $10 while time is slowed; once not, at $C0 stops the sound, plays $56, clears
; the attack flags and goes on.
; HOW: StopSound and SoundCommand.
; Entry: X the object, Y as the dispatch left it (it reaches the calls below). Exit: X kept; no caller reads more (it
; ends an object's handler).
StopSoundWhenTimeRuns07DA:
.a8
.i8
    lda #$10
    sta OBJ_PIECE_PLACE
    lda TimeSlowMode
    bne StopSoundWhenTimeRuns07DA_at0
    lda #$C0
    sta OBJ_PIECE_PLACE
    CALL VecStopSound
    lda #$56
    CALL VecSoundCommand
    stz HitAttackFlags
    inc OBJ_STATE,x
StopSoundWhenTimeRuns07DA_at0:
    rts

; @original FlickerThenShatter07DA 70:AC35
; WHAT IT DOES: Counts the wait down, flickering the water level from the table at $AC60; at zero draws tile script 3, throws the
; shards ($ACAF) and waits $80.
; HOW: DrawTileScript and a call.
; Entry: X the object. Exit: X as ThrowShards07DA leaves it (read back from zClimbStepBefore); no caller reads more (it
; ends an object's handler).
FlickerThenShatter07DA:
.a8
.i8
    dec OBJ_PIECE_NEXT,x
    bne FlickerThenShatter07DA_at0
    lda #$03
    ldy #$00
    CALL VecDrawTileScript
    jsr ThrowShards07DA
    lda #$80
    sta OBJ_PIECE_NEXT,x
    inc OBJ_STATE,x
    rts
FlickerThenShatter07DA_at0:
    lda OBJ_PIECE_NEXT,x
    and #$07
    asl a
    tay
    rep #$20
.a16
    lda FlickerThenShatter07DALevels,y
    sta RasterWaterWanted
    sep #$20
.a8
    rts

; @original FlickerThenDrop07DA 70:AC70
; WHAT IT DOES: Counts the wait down, flickering the water level; at zero clears the water level and the time slowing, clears slot
; $4B, starts a kind $AA object here and clears this one.
; HOW: ClearObjectInY, StartObjectAtPlace.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FlickerThenDrop07DA:
.a8
.i8
    dec OBJ_PIECE_NEXT,x
    beq FlickerThenDrop07DA_at0
    lda OBJ_PIECE_NEXT,x
    and #$07
    asl a
    tay
    rep #$20
.a16
    lda FlickerThenDrop07DALevels,y
    sta RasterWaterWanted
    sep #$20
.a8
    rts
FlickerThenDrop07DA_at0:
    stz RasterWaterWanted
    stz LevelYHi
    stz TimeSlowMode
    ldy #$4B
    CALL VecClearObjectInY
    lda #$AA
    CALL VecStartObjectAtPlace
    JUMP VecClearObject

; @original ThrowShards07DA 70:ACAF
; WHAT IT DOES: Starts a kind $3F shard in each of up to $18 free slots from $20, its place, speeds and counts from the table at
; $ACFE, eight bytes each.
; HOW: FindFreeSlotFrom20; the row in zBurstCount, X kept in zClimbStepBefore.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X the object. Exit: X the byte read back from zClimbStepBefore after each shard (where it was kept), which
; FlickerThenShatter07DA goes on with.
ThrowShards07DA:
.a8
.i8
    CLY_KEEP
ThrowShards07DA_at0:
    sty <zBurstCount
    CALL VecFindFreeSlotFrom20
    bcs @far3
    jmp ThrowShards07DA_at1
@far3:
    lda #$3F
    sta OBJ_KIND,y
    stx <zClimbStepBefore
    lda <zBurstCount
    asl a
    asl a
    asl a
    tax
    lda ThrowShards07DAShards,x
    sta OBJ_PIECE_NEXT,y
    phy
    tya
    asl a
    tay
    lda ThrowShards07DAShards+1,x
    sta OBJ_X,y
    lda ThrowShards07DAShards+2,x
    sta OBJ_Y,y
    rep #$20
.a16
    lda ThrowShards07DAShards+3,x
    xba
    sta OBJ_VX,y
    lda ThrowShards07DAShards+5,x
    xba
    sta OBJ_VY,y
    sep #$20
.a8
    ply
    lda ThrowShards07DAShards+7,x
    sta OBJ_PIECE_PLACE,y
    ldx <zClimbStepBefore
    ldy <zBurstCount
    iny
    cpy #$18
    bcs @far2
    jmp ThrowShards07DA_at0
@far2:
ThrowShards07DA_at1:
    rts

; @original FallAfterWaitList07DA 70:ADBE
; WHAT IT DOES: State 0 loads the record; then waits out OBJ_PIECE_PLACE, then steps the list OBJ_PIECE_NEXT picks and falls.
; HOW: StepObjectFrames, ApplyGravityUnlimited, ApplyVelocity.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallAfterWaitList07DA:
.a8
.i8
    lda OBJ_STATE,x
    bne FallAfterWaitList07DA_at0
    JUMP VecLoadObjectRecord
FallAfterWaitList07DA_at0:
    lda OBJ_PIECE_PLACE,x
    beq FallAfterWaitList07DA_at1
    dec OBJ_PIECE_PLACE,x
    rts
FallAfterWaitList07DA_at1:
    lda OBJ_PIECE_NEXT,x
    asl a
    tay
    rep #$20
.a16
    lda FallAfterWaitList07DALists,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original FloatingLanterns07DA 70:AE49
; WHAT IT DOES: State 0 sets it from the table by OBJ_START_ARG: speeds, entry place and, on later sections, the flip. Then it
; flickers every fourth frame by its number, slows by the table, moves and returns to its place when low.
; HOW: Eight-byte rows of speeds; a place word per number.
; 16-bit: OBJ_VX, OBJ_VY, OBJ_Y as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FloatingLanterns07DA:
.a8
.i8
    lda OBJ_STATE,x
    beq @far1
    jmp FloatingLanterns07DA_at1
@far1:
    CALL VecLoadObjectRecord
    CALL VecRecordObjectEvent
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    tay
    sta OBJ_PIECE_NEXT,x
    SLOT2X
    rep #$20
.a16
    lda FloatingLanterns07DASpeeds,y
    sta OBJ_VX,x
    lda FloatingLanterns07DASpeeds+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    stz OBJ_X+1,x
    lda #$FF
    sta OBJ_Y+1,x
    XKEEP
    lda OBJ_START_ARG,x
    asl a
    tay
    lda FloatingLanterns07DAPlaces,y
    sta OBJ_PIECE_PLACE,x
    lda FloatingLanterns07DAPlaces+1,y
    sta OBJ_SWOOP_SPEED_LO,x
    SLOT2F
    lda OBJ_PIECE_PLACE,x
    sta OBJ_X,y
    lda OBJ_SWOOP_SPEED_LO,x
    sta OBJ_Y,y
    YKEEP
    lda <zField83
    beq FloatingLanterns07DA_at0
    lda #$80
    sta OBJ_SPRITE_FLIP,x
FloatingLanterns07DA_at0:
    rts
FloatingLanterns07DA_at1:
    lda #$29
    sta OBJ_FRAME,x
    lda <zWaveCounter
    and #$03
    cmp OBJ_START_ARG,x
    bne FloatingLanterns07DA_at2
    stz OBJ_FRAME,x
FloatingLanterns07DA_at2:
    ldy OBJ_PIECE_NEXT,x
    SLOT2F
    lda OBJ_VY+1,y
    YKEEP
    cmp FloatingLanterns07DASpeeds+6,y
    bcs FloatingLanterns07DA_at3
    SLOT2X
    lda FloatingLanterns07DASpeeds+4,y
    rep #$20
.a16
    and #$00FF
    clc
    adc OBJ_VY,x
    sta OBJ_VY,x
    sep #$20
.a8
    lda FloatingLanterns07DASpeeds+5,y
    rep #$20
.a16
    and #$00FF
    eor #$FFFF
    sec
    adc OBJ_VX,x
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
FloatingLanterns07DA_at3:
    CALL VecApplyVelocity
    SLOT2F
    rep #$20
.a16
    lda OBJ_Y,y
    sep #$20
.a8
    YKEEP
    xba
    cmp #$01
    bne FloatingLanterns07DA_at4
    xba
    cmp #$20
    bcc FloatingLanterns07DA_at4
    SLOT2X
    stz OBJ_X+1,x
    lda #$FF
    sta OBJ_Y+1,x
    XKEEP
    SLOT2F
    lda OBJ_PIECE_PLACE,x
    sta OBJ_X,y
    lda OBJ_SWOOP_SPEED_LO,x
    sta OBJ_Y,y
    YKEEP
FloatingLanterns07DA_at4:
    rts

; @original PaletteSwapEveryThird07DA 70:AF2D
; WHAT IT DOES: State 0 sets a count of 3. Then each frame starts script $80 or $81 in slot 4 and swaps which every third frame.
; HOW: StartScriptSlotKind4.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PaletteSwapEveryThird07DA:
.a8
.i8
    lda OBJ_STATE,x
    bne PaletteSwapEveryThird07DA_at0
    CALL VecLoadObjectRecord
    lda #$03
    sta OBJ_PIECE_NEXT,x
    rts
PaletteSwapEveryThird07DA_at0:
    phx
    lda OBJ_PIECE_PLACE,x
    and #$01
    clc
    adc #$80
    ldx #$04
    CALL VecStartScriptSlotKind4
    plx
    dec OBJ_PIECE_NEXT,x
    bne PaletteSwapEveryThird07DA_at1
    lda #$03
    sta OBJ_PIECE_NEXT,x
    lda OBJ_PIECE_PLACE,x
    eor #$01
    sta OBJ_PIECE_PLACE,x
PaletteSwapEveryThird07DA_at1:
    rts

; @original ByState07DAAF5D 70:AF5D
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $AF6F.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: as the handler leaves them.
ByState07DAAF5D:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ByState07DAAF5DStates,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original LoadShard07DA 70:AF75
; WHAT IT DOES: Loads the record with the frame and speeds OBJ_START_ARG picks and a wait of $28.
; HOW: Tables by argument.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadShard07DA:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda LoadShard07DAFrames,y
    sta OBJ_FRAME,x
    lda #$28
    sta OBJ_PIECE_NEXT,x
    lda OBJ_START_ARG,x
    asl a
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda LoadShard07DASpeeds,y
    sta OBJ_VX,x
    lda LoadShard07DASpeeds+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    rts

; @original CountOutWhenFlagged07DA 70:AFA5
; WHAT IT DOES: Once zField92 is clear, counts the wait out, records the event and goes on, with sound $4E for number 0.
; HOW: RecordObjectEvent.
; Entry: X the object, Y as the dispatch left it (the sound's Y unless the event is marked). Exit: X kept; no caller
; reads more (it ends an object's handler).
CountOutWhenFlagged07DA:
.a8
.i8
    lda <zField92
    bne CountOutWhenFlagged07DA_at0
    dec OBJ_PIECE_NEXT,x
    bne CountOutWhenFlagged07DA_at0
    CALL VecRecordObjectEvent
    inc OBJ_STATE,x
    lda OBJ_START_ARG,x
    bne CountOutWhenFlagged07DA_at0
    lda #$4E
    CALL VecSoundCommand
CountOutWhenFlagged07DA_at0:
    rts

; @original FallWithListByArgument07DA 70:AFBF
; WHAT IT DOES: Steps the list OBJ_START_ARG picks from the table at $AFEB and falls.
; HOW: StepObjectFrames, ApplyGravityUnlimited, ApplyVelocity.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallWithListByArgument07DA:
.a8
.i8
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
.a16
    lda FallWithListByArgument07DALists,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original TrailedOrbit07DB 70:B010
; WHAT IT DOES: State 0: loads the record, fills the angle history with $40 and starts seven kind $C8 links in the slots below,
; numbered. Then follows the object in the slot below, orbiting it: a hit turns the swing, which eases back.
; HOW: The angle history at $B1D0, shifted each frame; a 16-bit swing.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
TrailedOrbit07DB:
.a8
.i8
    lda OBJ_STATE,x
    bne TrailedOrbit07DB_at2
    CALL VecLoadObjectRecord
    lda #$40
    sta OBJ_PIECE_NEXT,x
    ldy #$00
TrailedOrbit07DB_at0:
    lda #$40
    sta TrailedOrbit07DAHistory,y
    iny
    cpy #$20
    bcc TrailedOrbit07DB_at0
    txa
    sec
    sbc #$07
    tay
    lda #$07
    sta <zTemp00
    stz <zTemp01
TrailedOrbit07DB_at1:
    CALL VecClearObjectInY
    lda #$C8
    CALL VecStartObjectAtPlace
    lda <zTemp01
    sta OBJ_PIECE_PLACE,y
    iny
    inc <zTemp01
    dec <zTemp00
    bne TrailedOrbit07DB_at1
    rts
TrailedOrbit07DB_at2:
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    SLOT2F
    lda #$08
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocityY
    rep #$20
.a16
    lda #$0800
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_PIECE_NEXT,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_HIT_TAKEN,x
    beq TrailedOrbit07DB_at3
    lda #$12
    CALL VecSoundCommand
    lda #$20
    sta OBJ_INVULN_TIMER,x
    CALL VecSideOfPlayer
    and #$01
    tay
    lda OBJ_SWOOP_SPEED_LO,x
    clc
    adc TrailedOrbit07DAKicks,y
    sta OBJ_SWOOP_SPEED_LO,x
    lda #$0A
    sta OBJ_RAIN_COUNT,x
TrailedOrbit07DB_at3:
    jsr ShiftAngleHistory07DB
    jsr DampSwingAtTurn07DB
    jsr DampSwingAtBottom07DB
    lda OBJ_SWOOP_SPEED_LO,x
    sta OBJ_FALL_LO,x
    lda OBJ_PIECE_PLACE,x
    clc
    adc OBJ_SWOOP_SPEED_HI,x
    sta OBJ_PIECE_PLACE,x
    lda OBJ_PIECE_NEXT,x
    adc OBJ_SWOOP_SPEED_LO,x
    sta OBJ_PIECE_NEXT,x
    jsr ClampSwingAngle07DB
    lda OBJ_PIECE_NEXT,x
    cmp #$40
    bcc TrailedOrbit07DB_at4
    lda OBJ_SWOOP_SPEED_HI,x
    sec
    sbc OBJ_RAIN_COUNT,x
    sta OBJ_SWOOP_SPEED_HI,x
    lda OBJ_SWOOP_SPEED_LO,x
    sbc #$00
    sta OBJ_SWOOP_SPEED_LO,x
    rts
TrailedOrbit07DB_at4:
    lda OBJ_SWOOP_SPEED_HI,x
    clc
    adc OBJ_RAIN_COUNT,x
    sta OBJ_SWOOP_SPEED_HI,x
    lda OBJ_SWOOP_SPEED_LO,x
    adc #$00
    sta OBJ_SWOOP_SPEED_LO,x
    rts

; @original ShiftAngleHistory07DB 70:B0DB
; WHAT IT DOES: Shifts the 32-angle history along and puts this object's angle first.
; HOW: A copy from the end.
; Entry: X the object. Exit: X kept; TrailedOrbit07DB reads no register after it.
ShiftAngleHistory07DB:
.a8
.i8
    ldy #$1F
ShiftAngleHistory07DB_at0:
    lda ShiftAngleHistory07DABefore,y
    sta ShiftAngleHistory07DAHistory,y
    dey
    bne ShiftAngleHistory07DB_at0
    lda OBJ_PIECE_NEXT,x
    sta ShiftAngleHistory07DAHistory
    rts

; @original DampSwingAtTurn07DB 70:B0ED
; WHAT IT DOES: When the swing speed changes sign, takes one from the easing, down to 1.
; HOW: An EOR of the old and new high bytes.
; Entry: X the object. Exit: X kept; TrailedOrbit07DB reads no register after it.
DampSwingAtTurn07DB:
.a8
.i8
    lda OBJ_SWOOP_SPEED_LO,x
    eor OBJ_FALL_LO,x
    bpl DampSwingAtTurn07DB_at0
    lda OBJ_RAIN_COUNT,x
    cmp #$01
    beq DampSwingAtTurn07DB_at0
    dec OBJ_RAIN_COUNT,x
DampSwingAtTurn07DB_at0:
    rts

; @original DampSwingAtBottom07DB 70:B100
; WHAT IT DOES: Each time the angle passes the bottom ($40), takes a quarter off the swing speed, stopping the easing at zero.
; HOW: A signed 16-bit divide by four: the swing speed (OBJ_SWOOP_SPEED_LO high byte, _HI low byte, built into one word with XBA) is
; shifted twice arithmetically in zTemp00-01 (CMP #$8000, ROR) and subtracted from itself, one 16-bit run; OBJ_WORK_J the half passed.
; Entry: X the object. Exit: X kept; TrailedOrbit07DB reads no register after it.
DampSwingAtBottom07DB:
.a8
.i8
    lda OBJ_WORK_J,x
    beq DampSwingAtBottom07DB_at1
    lda OBJ_PIECE_NEXT,x
    cmp #$40
    bcc DampSwingAtBottom07DB_at2
DampSwingAtBottom07DB_at0:
    lda OBJ_WORK_J,x
    eor #$01
    sta OBJ_WORK_J,x
    lda OBJ_SWOOP_SPEED_LO,x
    xba
    lda OBJ_SWOOP_SPEED_HI,x
    rep #$20
.a16
    sta <zTemp00
    cmp #$8000
    ror <zTemp00
    cmp #$8000
    ror <zTemp00
    sec
    sbc <zTemp00
    sep #$20
.a8
    sta OBJ_SWOOP_SPEED_HI,x
    xba
    sta OBJ_SWOOP_SPEED_LO,x
    lda OBJ_SWOOP_SPEED_LO,x
    ora OBJ_SWOOP_SPEED_HI,x
    bne DampSwingAtBottom07DB_at2
    sta OBJ_RAIN_COUNT,x
    rts
DampSwingAtBottom07DB_at1:
    lda OBJ_PIECE_NEXT,x
    cmp #$40
    bcc DampSwingAtBottom07DB_at0
DampSwingAtBottom07DB_at2:
    rts

; @original ClampSwingAngle07DB 70:B151
; WHAT IT DOES: Keeps the angle between $C0 and $80 round the top: past $80 it stops there, and below 0 it stops at 0.
; HOW: Compares; a stop clears the swing speed.
; Entry: X the object. Exit: X kept; TrailedOrbit07DB reads no register after it.
ClampSwingAngle07DB:
.a8
.i8
    lda OBJ_PIECE_NEXT,x
    cmp #$C0
    bcs ClampSwingAngle07DB_at1
    cmp #$40
    bcc ClampSwingAngle07DB_at1
    lda OBJ_PIECE_NEXT,x
    cmp #$80
    bcc ClampSwingAngle07DB_at0
    lda #$80
    sta OBJ_PIECE_NEXT,x
    stz OBJ_SWOOP_SPEED_LO,x
    stz OBJ_SWOOP_SPEED_HI,x
ClampSwingAngle07DB_at0:
    rts
ClampSwingAngle07DB_at1:
    lda OBJ_PIECE_NEXT,x
    bpl ClampSwingAngle07DB_at0
    stz OBJ_PIECE_NEXT,x
    stz OBJ_SWOOP_SPEED_LO,x
    stz OBJ_SWOOP_SPEED_HI,x
    rts

; @original LinkLoadThenFollow07DB 70:B184
; @stop B199
; WHAT IT DOES: State 0 loads the record and drops by the link's number; later follows the chain ($B1A0).
; HOW: ApplyVelocityY.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LinkLoadThenFollow07DB:
.a8
.i8
    lda OBJ_STATE,x
    bne LinkFollowChain07DB
    CALL VecLoadObjectRecord
    ldy OBJ_PIECE_PLACE,x
    lda LinkLoadThenFollow07DADrops,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    rts

; @original LinkFollowChain07DB 70:B1A0
; WHAT IT DOES: Takes the angle from the history by the link's number and places itself at that angle from the link below.
; HOW: CopyObjectPlaceBack and SetVelocityFromAngle with magnitude $0800.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LinkFollowChain07DB:
.a8
.i8
    ldy OBJ_PIECE_PLACE,x
    lda LinkFollowChain07DADelays,y
    tay
    lda LinkFollowChain07DAHistory,y
    sta OBJ_PIECE_NEXT,x
    txa
    tay
    dey
    lda OBJ_PIECE_PLACE,x
    beq LinkFollowChain07DB_at0
    CALL VecCopyObjectPlaceBack
    rep #$20
.a16
    lda #$0800
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_PIECE_NEXT,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
LinkFollowChain07DB_at0:
    rts

; @original ByState07DAB1F0 70:B1F0
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $B202.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: as the handler leaves them.
ByState07DAB1F0:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ByState07DAB1F0States,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original BobOnList07DAB234 70:B20A
; WHAT IT DOES: Steps the list at $B234, bobbing on the cosine of a stepping angle at half speed.
; HOW: ScaleByCosine, ApplyVelocityY.
; 16-bit: zTemp10, zTemp00, SpriteFlipMask, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BobOnList07DAB234:
.a8
.i8
    rep #$20
.a16
    lda #.loword(BobOnList07DAList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rep #$20
.a16
    lda #$0080
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_PIECE_NEXT,x
    CALL VecScaleByCosine
    SLOT2F
    rep #$20
.a16
    lda <SpriteFlipMask
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
    CALL VecApplyVelocityY
    inc OBJ_PIECE_NEXT,x
; @entry BobOnList07DAB234_atB233 70:B233
BobOnList07DAB234_atB233:
.a8
.i8
    rts

; @original SinkToLineBC07DB 70:B239
; WHAT IT DOES: Steps the list at $B234 and sinks at $0140 to Y $BC, then goes on.
; HOW: ApplyVelocityY.
; 16-bit: zTemp10, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SinkToLineBC07DB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(BobOnList07DAList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    SLOT2F
    rep #$20
.a16
    lda #$0140
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
    CALL VecApplyVelocityY
    SLOT2F
    lda OBJ_Y,y
    YKEEP
    cmp #$BC
    bcc SinkToLineBC07DB_at0
    SLOT2F
    lda #$BC
    sta OBJ_Y,y
    YKEEP
    inc OBJ_STATE,x
SinkToLineBC07DB_at0:
    rts

; @original ByState07DAB261 70:B261
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $B273.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: as the handler leaves them.
ByState07DAB261:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ByState07DAB261States,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original WaitForPlayerState07DB 70:B27B
; WHAT IT DOES: Steps the list at $B297; once the player is in substate 1, restarts the animation and goes on.
; HOW: The player's substate.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WaitForPlayerState07DB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(WaitForPlayerState07DAList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_SUBSTATE
    cmp #$01
    bne WaitForPlayerState07DB_at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
WaitForPlayerState07DB_at0:
    rts

; @original FadeCdAtListEnd07DB 70:B2A2
; WHAT IT DOES: Steps the list at $B2CC; at its end fades the CD out ($0C) and goes on.
; HOW: cd_fade.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FadeCdAtListEnd07DB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(FadeCdAtListEnd07DAList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne EndStageAfterCount07DB_at0
    phx
    lda #$0C
    CALL BiosCdFade
    plx
    inc OBJ_STATE,x
    rts

; @original EndStageAfterCount07DB 70:B2BA
; WHAT IT DOES: Counts the wait down by two; at zero raises mode event bit 1, sets zFieldA3 to 9 and clears the object.
; HOW: Stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
EndStageAfterCount07DB:
.a8
.i8
    dec OBJ_PIECE_NEXT,x
    dec OBJ_PIECE_NEXT,x
    bne EndStageAfterCount07DB_at0
    SMB_KEEP 1, <zModeEvents
    lda #$09
    sta <zFieldA3
    JUMP VecClearObject
EndStageAfterCount07DB_at0:
    rts

; @original ExpandListsForPart3_07DB 70:B2DB
; WHAT IT DOES: Expands the stage lists of part 3 and goes back to part 2, then clears the object.
; HOW: ExpandStageListsE with zField82 set around it.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ExpandListsForPart3_07DB:
.a8
.i8
    lda #$03
    sta <zField82
    phx
    CALL ExpandStageListsE
    plx
    lda #$02
    sta <zField82
    JUMP VecClearObject

; @original CountCheckThenByState07DB 70:B2EB
; WHAT IT DOES: Counts OBJ_FALL_LO, bursts when hit and flagged ($B311) and goes to the state's handler.
; HOW: A table of handlers at $B303.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object, Y as the dispatch left it (BurstWhenFlaggedHit's sound takes it). Exit: as the handler leaves
; them.
CountCheckThenByState07DB:
.a8
.i8
    inc OBJ_FALL_LO,x
    CALL BurstWhenFlaggedHit
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda CountCheckThenByState07DAStates,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)
