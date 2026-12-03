; asm/rondo/object/stage08_calls_c.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md; house style:
; snes/game/object_loop.s and player_input.s. The words of a slot (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached with the
; slot doubled in an index register around the instructions that touch them (macros below, slot.inc, batch1.inc).
; The tables the routines read are the disc's own bytes (the @disc lines); pointers in them, and the animation
; lists the routines hand to StepObjectFrames (zTemp10-11), are the SNES's own addresses of copies in this file.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export FrameAndTimerByArgSound0D2D, RiseThenBecomeKind0D2D, StartSevenLinks0D2D, FollowLinkAtAngle0D2D
.export SwingLinkByCosine0D2D, StartLinkByIndex0D2D, StartFromArgBits0D5B, SetSectionBySide0D5B
.export BuildSection2AndClear0D5B, ActByDistanceToPlayer0D5B, FallFrameThenLand0D5B, EnterState3_0D5B
.export ReturnOnly0D5B, Frame5FallOrLand0D5B, SpawnKind21WhileFlag0D5B, StartNineParts0D5B
.export ScaleByRecordWords0D5B, NextStateByPattern0D5B, MoveChainOfNine0D5B, StartKindA4Child0D5B
.export TurnTowardWorkH0D5B, SpawnKind9COnBeat0D5B, StartWithHitBox82_0D5B, AimPartFromBuffer0D5B
.export MoveThenBySubstate0D5B, TurnPartToTarget0D5B, BlinkThenRise0D5C, ActByStateUnlessBroken0D5C
.export FollowYAndCount0D5C, LaunchWhenOwnerAnimEnds0D5C, FlyUntilFarOff0D5C, ActByStateAfterHitCheck0D5C
.export StartWithKind26Partner0D5C, BounceThreeTimes0D5C, StateOnPlayerNear0D5C, SpawnSixKind27AfterAnim0D5C
.export HomeOnPlayerWavering0D5C, RideLeaderThenRelease0D5C, SwingAndSpeedUp0D5C, FollowAndMoveAtAngle0D5C
.export FaceTowardPlayer0D5C, StartAndAnimate0D5C, StartThenStateByArg0D5C, StateByStartArg0D5C
.export ReturnOnly0D5C, State3UnlessEnd0D5C, SetStateFromA0D5C, BecomeKindACFrame5C0D5C
.export StartFrame5F0D5C, BuildChainOfKindBA0D5C, SwitchBlockByEvent0D5C, SagUnderSlotArg0D5C
.export SwaySlotArgBySine0D5D, SetFrameAndSlotY0D5D, StepStateThenReturn0D5D, ReturnOnly0D5D
.export SlideInThenRideOrFall0D5D, MoveOnEventThenStand0D5D, MoveForCountThenStep0D5D, StepState0D5D
.export StandOnBlock0D5D, AnimateWithHeightByFrame0D5D, StepWhenStoodOn0D5D, StartOrSinkBlock0D5D
.export StartFrameC0D5D, SinkWhenStoodOn0D5D, StartFrameCHitUp0D5D, RiseToY58AfterHits0D5D
.export SwitchPressedByStanding0D5D, FacePlayerInStates0D5D, StartWithKind38Below0D5D, WalkBySpeedIndex0D5D
.export PickMoveByPattern0D5D, RestartInState3_0D5D, WalkByFacing0D5D, ShootKind9COnCount0D5D
.export MoveByDirectionIndex0D5D, FlyListOrFall0D5E, SpeedXToTarget0D5E, FlyWithList0D5E
.export ActByStateUnlessFlagged0D5E, JumpAfterList0D5E, LandThenSubstate0D5E, ListThenState3_0D5E
.export BurstIntoSixKind42_0D5E, FlyArcThenKind9B0D5E, State5WhenStruck0D5E, WakeWhenPlayerNear0D5E
.export WalkOnFloorOrFall0D5E, ListThenArm0D5E, ReturnOnly0D5E, ReverseListWhenStruck0D5E
.export StartOrRoamNearPlayer0D5E, TurnTowardPlayerOffset0D5F, MoveByOwnerBuffers0D5F, CountThenKind9B0D5F
.export SpawnKind4FOnTimer0D5F, FallWithLowerProbe0D5F, ShiftOnceByArg0D5F, RandomWaitDE0D5F
.export RandomWordFG0D5F, AlternateListThenState1_0D5F, PickMoveWhenFacing0D5F, StartChildByWorkI0D5F
.export PlayChosenList0D5F, BackToState1Frame0D5F, RenumberKind52ThenClear0D5F, StartWithKind55AndSpeed0D5F
.export CountThenArm0D5F, KeepYOfWorkFSlot0D5F, FlyListByWorkD0D5F, StartWithKind55Step0D5F
.export AnimateHitBoxForCount0D5F, AnimateFollowingYForCount0D5F, RideAboveOwner0D60, CarryPlayerByHeightTable0D60
.export StartDrifting0D60, ReturnOnly0D60, SpawnKindC5WhenClear0D60, LevelWordByStep0D6C
.export SpawnKind9EEvery8_0D6C, SpawnKind9EScattered0D6C, ReturnOnly0D6C, FallToB0ThenArm0D6C
.export Kind9BAtFifthHit0D6C, StartKind9EInY0D6C, StartKind5CByWorkL0D6C, MaskTilesByRecord0D6C

.export NoRoutine08_B7DE, NoRoutine08_BBE4
.segment "CODE"
.a8
.i8

; --- helpers of this file -------------------------------------------------------------------------------------------
; Words of a slot (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached with the slot doubled in an index register, around a run
; of instructions that touch them. The register that is doubled is saved on the stack and put back after the run, with
; the accumulator and every flag the original's next instruction may read kept (YKEEP, XKEEP: slot.inc; SLOT_Y2:
; batch1.inc). Where the run starts with a load into A and no carry is read before it is set, the lighter forms are
; used (A, N, Z and C are lost across the prologue, N and Z across the epilogue).

; YDBL: Y := 2 * Y (the slot already in Y), the old Y on the stack; A and every flag kept.
.macro YDBL
    phy
    php
    pha
    tya
    asl a
    tay
    pla
    plp
.endmacro

; XDBL: X := 2 * X, the old X on the stack; A and every flag kept.
.macro XDBL
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
.endmacro

; ZERO_FILL dest, count: clears count bytes (1 to 255) at dest; A, X, Y and every flag kept (the original's TAI block
; clear from the kernel's table of zeros).
.macro ZERO_FILL dest, count
    php
    phx
    ldx #count
:   stz dest-1,x
    dex
    bne :-
    plx
    plp
.endmacro

; @disc load stage 8

; @original FrameAndTimerByArgSound0D2D 81:C335
; WHAT IT DOES: Sets the object's frame and OBJ_WORK_E from two tables by OBJ_START_ARG, plays sound $3A and steps
; the substate on (Stage 08's overlay).
; HOW: Two table reads by OBJ_START_ARG, the sound call, INC.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes FrameAndTimerByArgSound0D2DFrames 81:C194 20
; @disc bytes FrameAndTimerByArgSound0D2DWorkE 81:C1A8 40
FrameAndTimerByArgSound0D2D:
.a8
.i8
    ldy OBJ_START_ARG,x
    lda FrameAndTimerByArgSound0D2DFrames,y
    sta OBJ_FRAME,x
    lda FrameAndTimerByArgSound0D2DWorkE,y
    sta OBJ_WORK_E,x
    lda #$3A
    CALL VecSoundCommand
    inc OBJ_SUBSTATE,x
    rts

; @original RiseThenBecomeKind0D2D 81:C34D
; WHAT IT DOES: Moves the object up a pixel and counts OBJ_WORK_E down; at zero records its event and turns it into
; the kind a table gives by OBJ_START_ARG, in state 0 with no hit box offset and no Y speed (Stage 08's overlay).
; HOW: DEC of the Y low byte and of the count, then RecordObjectEvent, a table read and stores.
; 16-BIT: OBJ_VY as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes RiseThenBecomeKind0D2DKinds 81:C1D0 40
RiseThenBecomeKind0D2D:
.a8
.i8
    XDBL
    dec OBJ_Y,x
    XKEEP
    dec OBJ_WORK_E,x
    bne @at0
    CALL VecRecordObjectEvent
    ldy OBJ_START_ARG,x
    lda RiseThenBecomeKind0D2DKinds,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_HITBOX_DX,x
    stz OBJ_HITBOX_DY,x
    SLOT2X
    rep #$20
    .a16
    stz OBJ_VY,x
    sep #$20
    .a8
    plx
@at0:
    rts

; @original StartSevenLinks0D2D 81:C3E7
; WHAT IT DOES: Starts the object with hit box $82, OBJ_WORK_D $40 and OBJ_WORK_G 7, and seven objects of kind $C4
; at its place in the seven slots below it, each with its OBJ_START_ARG and its index 0 to 6 in OBJ_WORK_G;
; OBJ_WORK_H comes from a table (Stage 08's overlay).
; HOW: LoadObjectRecord, stores, a loop of ClearObjectInY and StartObjectAtPlace, then a table read by eight times
; OBJ_START_ARG plus OBJ_WORK_G.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
; @disc bytes StartSevenLinks0D2DCounts 81:C430 64
StartSevenLinks0D2D:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$82
    sta OBJ_HITBOX_ON,x
    lda #$40
    sta OBJ_WORK_D,x
    lda #$07
    sta OBJ_WORK_G,x
    txa
    sec
    sbc #$07
    tay
    lda #$07
    sta <zTemp00
    stz <zTemp01
@at0:
    CALL VecClearObjectInY
    lda #$C4
    CALL VecStartObjectAtPlace
    lda OBJ_START_ARG,x
    sta OBJ_START_ARG,y
    lda <zTemp01
    sta OBJ_WORK_G,y
    iny
    inc <zTemp01
    dec <zTemp00
    bne @at0
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    clc
    adc OBJ_WORK_G,x
    tay
    lda StartSevenLinks0D2DCounts,y
    sta OBJ_WORK_H,x
    rts

; @original FollowLinkAtAngle0D2D 81:C448
; WHAT IT DOES: With OBJ_WORK_G not 0, puts the object at the place of the slot below it and moves it at angle
; OBJ_WORK_D by a speed a table gives by OBJ_WORK_G; counts OBJ_WORK_H down and steps the state on at zero (Stage
; 08's overlay).
; HOW: CopyObjectPlaceBack from X less 1, a table read, SetVelocityFromAngle and ApplyVelocity, then DEC.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes FollowLinkAtAngle0D2DSpeeds 81:C46F 16
FollowLinkAtAngle0D2D:
.a8
.i8
    lda OBJ_WORK_G,x
    beq @at0
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    stz <zTemp00
    ldy OBJ_WORK_G,x
    lda FollowLinkAtAngle0D2DSpeeds,y
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
@at0:
    dec OBJ_WORK_H,x
    bne @at1
    inc OBJ_STATE,x
@at1:
    rts

; @original SwingLinkByCosine0D2D 81:C477
; WHAT IT DOES: Clears the object unless the slot below holds kind $C4; else puts it at that slot's place, moves it
; at angle OBJ_WORK_D with speed $1000, and swings the 16-bit angle OBJ_WORK_D-E by a cosine of OBJ_WORK_F, which
; steps by 2; when that wraps to 0 the angle goes back to $40: that part is MoveAndSwingByCosine0D2D, which it runs
; into (Stage 08's overlay).
; HOW: A kind compare, CopyObjectPlaceBack, SetVelocityFromAngle, then MoveAndSwingByCosine0D2D's ApplyVelocity,
; ScaleByCosine of a word from a table by OBJ_START_ARG and a 16-bit add.
; Entry: X the object. Exit: X kept; no caller reads more.
SwingLinkByCosine0D2D:
.a8
.i8
    lda OBJ_KIND-1,x
    cmp #$C4
    beq @at0
    JUMP VecClearObject
@at0:
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    stz <zTemp00
    lda #$10
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    JUMP MoveAndSwingByCosine0D2D    ; the original falls into it

; @original StartLinkByIndex0D2D 81:C4EE
; WHAT IT DOES: Starts the object with OBJ_WORK_D $40, moves it once by a Y speed a table gives by OBJ_WORK_G, and
; sets OBJ_WORK_H from the table of StartSevenLinks0D2D (Stage 08's overlay).
; HOW: LoadObjectRecord, a table read, ApplyVelocityY, a table read by eight times OBJ_START_ARG plus OBJ_WORK_G.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
; @disc bytes StartLinkByIndex0D2DCounts 81:C430 64
; @disc bytes StartLinkByIndex0D2DSpeeds 81:C514 16
StartLinkByIndex0D2D:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$40
    sta OBJ_WORK_D,x
    ldy OBJ_WORK_G,x
    lda StartLinkByIndex0D2DSpeeds,y
    phy
    SLOT_Y2
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocityY
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    clc
    adc OBJ_WORK_G,x
    tay
    lda StartLinkByIndex0D2DCounts,y
    sta OBJ_WORK_H,x
    rts

; @original StartFromArgBits0D5B 70:B09B
; WHAT IT DOES: Starts the object, adds $80 to its hit box byte, and from OBJ_START_ARG sets OBJ_WORK_E (its low
; four bits plus $10), OBJ_WORK_D (bits 4 and 5) and OBJ_WORK_F (bits 6 and 7); then makes it kind $BB (Stage 08's
; overlay).
; HOW: LoadObjectRecord, an add, then the argument's bits taken by AND and ROL.
; Entry: X the object. Exit: X kept; no caller reads more.
StartFromArgBits0D5B:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$80
    clc
    adc OBJ_HITBOX_ON,x
    sta OBJ_HITBOX_ON,x
    lda OBJ_START_ARG,x
    tay
    and #$0F
    ora #$10
    sta OBJ_WORK_E,x
    tya
    rol a
    rol a
    rol a
    tay
    and #$03
    sta OBJ_WORK_F,x
    tya
    rol a
    rol a
    and #$03
    sta OBJ_WORK_D,x
    lda #$BB
    sta OBJ_KIND,x
    rts

; @original SetSectionBySide0D5B 70:B0CB
; WHAT IT DOES: In state 0 starts the object; then, with OBJ_START_ARG 0, sets zField82 (the stage section) from a
; table by whether the object is left of the player; with OBJ_START_ARG not 0 runs BuildSection2AndClear0D5B (Stage
; 08's overlay).
; HOW: LoadObjectRecord, or SideOfPlayer's bit 0 indexing a two-byte table.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes SetSectionBySide0D5BSections 70:B0E4 2
SetSectionBySide0D5B:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_START_ARG,x
    bne BuildSection2AndClear0D5B
    CALL VecSideOfPlayer
    and #$01
    tay
    lda SetSectionBySide0D5BSections,y
    sta <zField82
    rts

; @original BuildSection2AndClear0D5B 70:B0E6
; WHAT IT DOES: Sets zField82 to 2, builds that section's stage lists, sets zField86 to 2 and clears the object
; (Stage 08's overlay).
; HOW: A store, ExpandStageListsM with X kept, a store and ClearObject.
; Entry: X the object. Exit: X kept; no caller reads more. The PHX and PLX around ExpandStageListsM only keep X
; across it, and nothing reads the byte between them: the C keeps the object in slot instead.
BuildSection2AndClear0D5B:
.a8
.i8
    lda #$02
    sta <zField82
    phx
    CALL ExpandStageListsM
    plx
    lda #$02
    sta <zField86
    JUMP VecClearObject

; @original ActByDistanceToPlayer0D5B 70:B192
; WHAT IT DOES: An object hit 1 to 4 times goes to SetPhase2; otherwise runs the routine a table picks by its X
; distance to the player in steps of 16 pixels (Stage 08's overlay).
; HOW: A compare of OBJ_HIT_TAKEN; DistanceXToPlayer over 16 indexes a byte table that picks from a jump table.
; 16-BIT: zTemp00 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; FacePlayerThenActByDistance0D5B reads only X.
; @disc bytes ActByDistanceToPlayer0D5BChoices 70:B1B8 16
; @disc code ActByDistanceToPlayer0D5BJumps 70:B1C8 3 pick=B1CE:PickPhaseAtRandomA,B1E3:PickPhaseAtRandomB,B20C:SetPhase4
ActByDistanceToPlayer0D5B:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    JUMP SetPhase2
@at0:
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda ActByDistanceToPlayer0D5BChoices,y
    asl a
    tay
    rep #$20
    .a16
    lda ActByDistanceToPlayer0D5BJumps,y
    sta <zTemp00
    sep #$20
    .a8
    jmp (zTemp00)

; @original FallFrameThenLand0D5B 70:B269
; WHAT IT DOES: Gives the object a frame by whether its Y speed is upward, falls and lands with probe height 4, and
; on landing goes to state 3 (Stage 08's overlay).
; HOW: The speed's sign bit indexes a two-byte table; StopOnLanding's carry picks the landing.
; Entry: X the object (the C its ROLs take in is shifted out of the frame's index). Exit: X kept; no caller reads
; more.
; @disc bytes FallFrameThenLand0D5BFrames 70:B284 2
FallFrameThenLand0D5B:
.a8
.i8
    phy
    SLOT_Y2
    lda OBJ_VY+1,y
    ply
    rol a
    rol a
    and #$01
    tay
    lda FallFrameThenLand0D5BFrames,y
    sta OBJ_FRAME,x
    lda #$04
    CALL VecStopOnLanding
    bcc ReturnOnly0D5B

; @original EnterState3_0D5B 70:B27E
; WHAT IT DOES: Puts the object in state 3 (Stage 08's overlay).
; HOW: One store.
; Entry: X the object. Exit: X kept; no caller reads more.
EnterState3_0D5B:
.a8
.i8
    lda #$03
    sta OBJ_STATE,x

; @original ReturnOnly0D5B 70:B283
; WHAT IT DOES: Returns at once: the end the routines around it share (Stage 08's overlay).
; HOW: An RTS.
; Entry: nothing in the registers. Exit: all kept.
ReturnOnly0D5B:
.a8
.i8
    rts

; @original Frame5FallOrLand0D5B 70:B286
; WHAT IT DOES: Gives the object frame 5 and falls with probe height 4: on landing it goes to state 3; while in the
; air $14 comes off its Y speed each frame (Stage 08's overlay).
; HOW: StopOnLanding, then a 16-bit subtract.
; 16-BIT: OBJ_VY as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; Y as the caller left it, StopOnLanding's column; StopOnLanding does not read the C it is
; given. Exit: X kept; no caller reads more.
Frame5FallOrLand0D5B:
.a8
.i8
    lda #$05
    sta OBJ_FRAME,x
    lda #$04
    CALL VecStopOnLanding
    bcs EnterState3_0D5B
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sec
    sbc #$0014
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    rts

; @original SpawnKind21WhileFlag0D5B 70:B2A4
; WHAT IT DOES: In state 0 starts the object. While event flag bit 2 is set it starts an object of kind $21
; (OBJ_START_ARG 1) at its place in the first free slot from $38 to $3F every $29 frames, shifted by a random X
; step; once flag bit 4 is set too the object is cleared (Stage 08's overlay).
; HOW: Flag tests, a countdown in OBJ_WORK_D, a search loop, StartObjectAtPlace, NextRandom as the X speed for one
; ApplyVelocityX.
; Entry: X the object. Exit: X kept; no caller reads more.
SpawnKind21WhileFlag0D5B:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda EventFlags
    and #$04
    beq @at1
    lda EventFlags
    and #$10
    beq @at2
    JUMP VecClearObject
@at2:
    lda OBJ_WORK_D,x
    beq @at3
    dec OBJ_WORK_D,x
    rts
@at3:
    lda #$28
    sta OBJ_WORK_D,x
    ldy #$38
@at5:
    lda OBJ_KIND,y
    beq @at4
    iny
    cpy #$40
    bcc @at5
    rts
@at4:
    CALL VecClearObjectInY
    lda #$21
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_START_ARG,y
    SXY_KEEP
    CALL VecNextRandom
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    YKEEP
    CALL VecApplyVelocityX
    XDBL
    stz OBJ_VX+1,x
    XKEEP
    SXY_KEEP
@at1:
    rts

; @original StartNineParts0D5B 70:B372
; WHAT IT DOES: Starts the object with OBJ_WORK_O $80, fills a 128-byte buffer with $70, and starts nine objects of
; kind $23 at its place in the nine slots after it, each with its index 0 to 8 in OBJ_WORK_K (Stage 08's overlay).
; HOW: LoadObjectRecord, a fill loop, a loop of ClearObjectInY and StartObjectAtPlace.
; Entry: X the object. Exit: X kept; no caller reads more.
; StartNineParts0D5BBuffer is RAM the stage writes (state name Stage08PartAngle+0): not a table.
StartNineParts0D5B:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$80
    sta OBJ_WORK_O,x
    lda #$70
    CLY_KEEP
@at0:
    sta Stage08PartAngle,y
    iny
    cpy #$80
    bcc @at0
    txa
    tay
    iny
    lda #$09
    sta <zTemp00
    stz <zTemp01
@at1:
    CALL VecClearObjectInY
    lda #$23
    CALL VecStartObjectAtPlace
    lda <zTemp01
    sta OBJ_WORK_K,y
    iny
    inc <zTemp01
    dec <zTemp00
    bne @at1
    rts

; @original ScaleByRecordWords0D5B 70:B485
; WHAT IT DOES: Takes the four-byte record OBJ_WORK_M picks: scales its second word by the cosine of OBJ_WORK_K and
; puts its first word in zMultiplier (Stage 08's overlay).
; HOW: Four times OBJ_WORK_M indexes the records, kept in zHitSlot across ScaleByCosine.
; 16-BIT: zSetUpColumnsLeft, zTemp00 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: zProduct the scaled word; zMultiplier the record's first word; zHitSlot the record's
; index; X kept. SwingChainThenPickRandom0D5B reads no register after it.
; @disc bytes ScaleByRecordWords0D5BRecords 70:B468 32
ScaleByRecordWords0D5B:
.a8
.i8
    lda OBJ_WORK_M,x
    asl a
    asl a
    tay
    sty <zBurstCount
    rep #$20
    .a16
    lda ScaleByRecordWords0D5BRecords+2,y
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_K,x
    CALL VecScaleByCosine
    ldy <zBurstCount
    rep #$20
    .a16
    lda ScaleByRecordWords0D5BRecords,y
    sta <zSetUpColumnsLeft
    sep #$20
    .a8
    rts

; @original NextStateByPattern0D5B 70:B4AA
; WHAT IT DOES: Counts OBJ_WORK_O down; at zero sets a new random wait and puts the object in the next state of a
; 16-step pattern counted by OBJ_WORK_N, substate 0 (Stage 08's overlay).
; HOW: NextRandom's low two bits index the waits; OBJ_WORK_N's low four bits index a table that indexes the states.
; Entry: X the object. Exit: X kept; SwingChainThenPickRandom0D5B reads only X.
; @disc bytes NextStateByPattern0D5BWaits 70:B4D6 4
; @disc bytes NextStateByPattern0D5BSteps 70:B4DA 16
; @disc bytes NextStateByPattern0D5BStates 70:B4EA 16
NextStateByPattern0D5B:
.a8
.i8
    lda OBJ_WORK_O,x
    beq @at0
    dec OBJ_WORK_O,x
    rts
@at0:
    CALL VecNextRandom
    and #$03
    tay
    lda NextStateByPattern0D5BWaits,y
    sta OBJ_WORK_O,x
    lda OBJ_WORK_N,x
    and #$0F
    tay
    lda NextStateByPattern0D5BSteps,y
    tay
    lda NextStateByPattern0D5BStates,y
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    inc OBJ_WORK_N,x
    rts

; @original MoveChainOfNine0D5B 70:B4ED
; WHAT IT DOES: Moves a chain of nine objects: from the slot eight after the object down to the one after it, each
; takes the place of the slot above it and moves by its speed; the object itself takes the next slot's place, moves
; 8 pixels left, then moves at angle OBJ_WORK_D plus $70 with the speed in OBJ_WORK_F and OBJ_WORK_G (Stage 08's
; overlay).
; HOW: A loop down the slots of CopyObjectPlaceBack and ApplyVelocity, with the object's slot kept in
; zRichterObject; then ApplyVelocityX, SetVelocityFromAngle and ApplyVelocity.
; Entry: X the object. Exit: X kept; its callers read only X.
MoveChainOfNine0D5B:
.a8
.i8
    stx <zClimbStepBefore
    txa
    clc
    adc #$08
    tax
@at0:
    txa
    tay
    iny
    CALL VecCopyObjectPlaceBack
    CALL VecApplyVelocity
    dex
    cpx <zClimbStepBefore
    bne @at0
    txa
    tay
    iny
    CALL VecCopyObjectPlaceBack
    lda #$F8
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    YKEEP
    CALL VecApplyVelocityX
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    clc
    adc #$70
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts

; @original StartKindA4Child0D5B 70:B586
; WHAT IT DOES: Starts an object of kind $A4 at the object's place in a free slot from $30, with the object's slot
; in its OBJ_WORK_D, and puts the object in state 1 (Stage 08's overlay).
; HOW: FindFreeSlotFrom30, StartObjectAtPlace, stores.
; Entry: X the object. Exit: X kept; no caller reads more.
StartKindA4Child0D5B:
.a8
.i8
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$A4
    CALL VecStartObjectAtPlace
    txa
    sta OBJ_WORK_D,y
@at0:
    lda #$01
    sta OBJ_STATE,x
    rts

; @original TurnTowardWorkH0D5B 70:B651
; WHAT IT DOES: Turns the angle OBJ_WORK_D by 8 toward OBJ_WORK_H less $70 and counts OBJ_WORK_I down, stepping the
; substate on at zero (Stage 08's overlay).
; HOW: TurnAngleToward, then DEC.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
TurnTowardWorkH0D5B:
.a8
.i8
    lda OBJ_WORK_H,x
    sec
    sbc #$70
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    dec OBJ_WORK_I,x
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SpawnKind9COnBeat0D5B 70:B6EC
; WHAT IT DOES: When OBJ_WORK_O's low five bits match one of eight values, starts an object of kind $9C at the
; object's place in a free slot from $30 and plays sound $15 (Stage 08's overlay).
; HOW: A search of the table, FindFreeSlotFrom30, StartObjectAtPlace, SoundCommand.
; Entry: X the object. Exit: X kept; DropChainThenFall0D5B reads only X.
; @disc bytes SpawnKind9COnBeat0D5BBeats 70:B70D 8
SpawnKind9COnBeat0D5B:
.a8
.i8
    CLY_KEEP
@at1:
    lda OBJ_WORK_O,x
    and #$1F
    cmp SpawnKind9COnBeat0D5BBeats,y
    beq @at0
    iny
    cpy #$08
    bcc @at1
    rts
@at0:
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$9C
    CALL VecStartObjectAtPlace
    lda #$15
    CALL VecSoundCommand
@at2:
    rts

; @original StartWithHitBox82_0D5B 70:B72F
; WHAT IT DOES: Starts the object and sets its hit box byte to $82 (Stage 08's overlay).
; HOW: LoadObjectRecord, one store.
; Entry: X the object. Exit: X kept; no caller reads more.
StartWithHitBox82_0D5B:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$82
    sta OBJ_HITBOX_ON,x
    rts

; @original AimPartFromBuffer0D5B 70:B738
; WHAT IT DOES: Unless OBJ_WORK_K is 8, takes the angle OBJ_WORK_D from the buffer StartNineParts0D5B filled at the
; place a table gives by OBJ_WORK_K, eases the speed (EaseWorkFToTarget0D5B) and sets the speed at that angle
; (Stage 08's overlay).
; HOW: Two table reads, a call, SetVelocityFromAngle with OBJ_WORK_G and OBJ_WORK_F as the speed.
; Entry: X the object. Exit: X kept; no caller reads more.
; AimPartFromBuffer0D5BBuffer is RAM the stage writes (state name Stage08PartAngle+0): not a table.
; @disc bytes AimPartFromBuffer0D5BPlaces 70:B75E 8
AimPartFromBuffer0D5B:
.a8
.i8
    lda OBJ_WORK_K,x
    cmp #$08
    beq @at0
    tay
    lda AimPartFromBuffer0D5BPlaces,y
    tay
    lda Stage08PartAngle,y
    sta OBJ_WORK_D,x
    CALL EaseWorkFToTarget0D5B
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
@at0:
    rts

; @original MoveThenBySubstate0D5B 70:B76E
; WHAT IT DOES: Eases the speed (EaseWorkFToTarget0D5B), sets the speed at angle OBJ_WORK_D, then runs the routine
; for its substate (Stage 08's overlay).
; HOW: A call, SetVelocityFromAngle, then a jump table by the substate.
; 16-BIT: zTemp00 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code MoveThenBySubstate0D5BJumps 70:B793 4 pick=B79B:WorkIByStep0D5B,B7B1:TurnPartToTarget0D5B,B7DE:NoRoutine08_B7DE,B7F1:TurnToAimThenState1_0D5B
MoveThenBySubstate0D5B:
.a8
.i8
    CALL EaseWorkFToTarget0D5B
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda MoveThenBySubstate0D5BJumps,y
    sta <zTemp00
    sep #$20
    .a8
    jmp (zTemp00)

; @original TurnPartToTarget0D5B 70:B7B1
; WHAT IT DOES: Counts OBJ_WORK_I down and turns the angle OBJ_WORK_D by 2 toward the target a table gives by
; OBJ_WORK_K, keeping it even; on reaching it the substate steps on (Stage 08's overlay).
; HOW: A table read, TurnAngleToward, AND #$FE and a compare.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes TurnPartToTarget0D5BTargets 70:B7D5 16
TurnPartToTarget0D5B:
.a8
.i8
    dec OBJ_WORK_I,x
    ldy OBJ_WORK_K,x
    lda TurnPartToTarget0D5BTargets,y
    sta <zTemp02
    lda #$02
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FE
    sta OBJ_WORK_D,x
    cmp <zTemp02
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original BlinkThenRise0D5C 70:B89A
; WHAT IT DOES: Counts OBJ_WORK_M down, switching between two frames as it goes; at zero moves the object up 4
; pixels, sets its Y speed to -1 and runs BecomeWorkLKind0D5C (Stage 08's overlay).
; HOW: DEC; the count's bit 0 indexes the frames; ApplyVelocityY, stores, then falls into the next routine.
; 16-BIT: OBJ_VY as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes BlinkThenRise0D5CFrames 70:B8C6 2
BlinkThenRise0D5C:
.a8
.i8
    dec OBJ_WORK_M,x
    beq @at0
    lda OBJ_WORK_M,x
    and #$01
    tay
    lda BlinkThenRise0D5CFrames,y
    sta OBJ_FRAME,x
    rts
@at0:
    lda #$FC
    phy
    SLOT_Y2
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocityY
    phy
    SLOT_Y2
    rep #$20
    .a16
    lda #$FFFF
    sta OBJ_VY,y
    sep #$20
    .a8
    YKEEP
    JUMP BecomeWorkLKind0D5C    ; the original falls into it

; @original ActByStateUnlessBroken0D5C 70:B8C8
; WHAT IT DOES: Runs BreakUnlessLeaderAlive0D5C; unless that set the carry, runs the routine for the object's state
; (Stage 08's overlay).
; HOW: A call, then a jump table by the state.
; 16-BIT: zTemp00 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByStateUnlessBroken0D5CJumps 70:B8E0 5 pick=B905:StartWithCounts8And9_0D5C,B913:FollowYWithOffset0D5C,B931:LaunchWhenOwnerAnimEnds0D5C,B9BD:FlyUntilFarOff0D5C,B8BC:BecomeWorkLKind0D5C
ActByStateUnlessBroken0D5C:
.a8
.i8
    CALL BreakUnlessLeaderAlive0D5C
    bcc @at0
    rts
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByStateUnlessBroken0D5CJumps,y
    sta <zTemp00
    sep #$20
    .a8
    jmp (zTemp00)

; @original FollowYAndCount0D5C 70:B91B
; WHAT IT DOES: Puts the object at the place of slot Y and counts OBJ_WORK_F down by eights of OBJ_WORK_E: every 8
; frames OBJ_WORK_E steps down, and at zero the state steps on (Stage 08's overlay).
; HOW: CopyObjectPlaceBack, then two nested countdowns.
; Entry: X the object; Y the slot whose place it takes. Exit: A, X, Y and the flags as its last instruction or call
; left them.
FollowYAndCount0D5C:
.a8
.i8
    CALL VecCopyObjectPlaceBack
    dec OBJ_WORK_F,x
    bne @at0
    lda #$08
    sta OBJ_WORK_F,x
    dec OBJ_WORK_E,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original LaunchWhenOwnerAnimEnds0D5C 70:B931
; WHAT IT DOES: Plays the object's frame list; clears it once the slot in OBJ_WORK_D is in state 4, else puts it at
; that slot's place and plays that slot's own list; when that list ends, launches the object toward the player at
; speed $3C0 with hit box 2 and steps its state on, or clears it when the angle is under $40 or $C0 and up (Stage
; 08's overlay).
; HOW: StepObjectFrames twice with zRichterObject keeping the slot, CopyObjectPlaceBack, AngleToPlayer and two
; compares, SetVelocityFromAngle.
; 16-BIT: zTemp00, zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more. The PHP and PLP around the reload of X only keep the
; owner's frame step across it, and the PHA and PLA only keep the angle across two stores: the C keeps both in
; locals.
LaunchWhenOwnerAnimEnds0D5C:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_70_B987)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    ldy OBJ_WORK_D,x
    lda OBJ_STATE,y
    cmp #$04
    bne @at0
    JUMP VecClearObject
@at0:
    CALL VecCopyObjectPlaceBack
    stx <zClimbStepBefore
    SXY_KEEP
    rep #$20
    .a16
    lda #.loword(AnimList_70_B98E)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    php
    ldx <zClimbStepBefore
    plp
    bne @at1
    CALL VecAngleToPlayer
    cmp #$40
    bcs @at2
    JUMP VecClearObject
@at2:
    cmp #$C0
    bcc @at3
    JUMP VecClearObject
@at3:
    pha
    rep #$20
    .a16
    lda #$03C0
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at1:
    rts

; @original FlyUntilFarOff0D5C 70:B9BD
; WHAT IT DOES: Clears the object once its X or Y high byte is 2 or $FE; otherwise plays its frame list and moves
; it by its speed (Stage 08's overlay).
; HOW: Four compares, then StepObjectFrames and ApplyVelocity.
; 16-BIT: zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
FlyUntilFarOff0D5C:
.a8
.i8
    phy
    txa
    asl a
    tay
    lda OBJ_X+1,y
    ply
    cmp #$02
    bne @at0
    JUMP VecClearObject
@at0:
    cmp #$FE
    bne @at1
    JUMP VecClearObject
@at1:
    phy
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    ply
    cmp #$02
    bne @at2
    JUMP VecClearObject
@at2:
    cmp #$FE
    bne @at3
    JUMP VecClearObject
@at3:
    rep #$20
    .a16
    lda #.loword(AnimList_70_B987)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    JUMP VecApplyVelocity

; @original ActByStateAfterHitCheck0D5C 70:B9ED
; WHAT IT DOES: Runs BreakUpWhenHit0D5C, then the routine for the object's state (Stage 08's overlay).
; HOW: A call, then a jump table by the state.
; 16-BIT: zTemp00 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByStateAfterHitCheck0D5CJumps 70:BA02 6 pick=BA52:StartWithKind26Partner0D5C,BAF3:StateOnPlayerNear0D5C,BAFE:SpawnSixKind27AfterAnim0D5C,BB5C:HomeOnPlayerWavering0D5C,BBE4:NoRoutine08_BBE4,BA75:ActBySubstate0D5C_275
ActByStateAfterHitCheck0D5C:
.a8
.i8
    CALL BreakUpWhenHit0D5C
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByStateAfterHitCheck0D5CJumps,y
    sta <zTemp00
    sep #$20
    .a8
    jmp (zTemp00)

; @original StartWithKind26Partner0D5C 70:BA52
; WHAT IT DOES: Starts the object with OBJ_WORK_E $60 and OBJ_WORK_D $F0 and an object of kind $26 at its place in
; the next slot; with OBJ_START_ARG negative it begins in state 5 (Stage 08's overlay).
; HOW: LoadObjectRecord, ClearObjectInY, StartObjectAtPlace, stores, a sign test.
; Entry: X the object. Exit: X kept; no caller reads more.
StartWithKind26Partner0D5C:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$60
    sta OBJ_WORK_E,x
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$26
    CALL VecStartObjectAtPlace
    lda #$F0
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    bpl @at0
    lda #$05
    sta OBJ_STATE,x
@at0:
    rts

; @original BounceThreeTimes0D5C 70:BAB0
; WHAT IT DOES: Moves the object under gravity; on reaching Y $B8 it stops there and, for its first three landings,
; bounces with the Y speed a table gives by OBJ_WORK_J; after that OBJ_WORK_D becomes $90 and the state 2 (Stage
; 08's overlay).
; HOW: ApplyGravity and ApplyVelocity, a compare of Y, a table read by twice OBJ_WORK_J.
; 16-BIT: OBJ_VY as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes BounceThreeTimes0D5CSpeeds 70:BAEB 8
BounceThreeTimes0D5C:
.a8
.i8
    CALL VecApplyGravity
    CALL VecApplyVelocity
    phy
    SLOT_Y2
    lda OBJ_Y+1,y
    YKEEP
    bne @at0
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y
    ply
    cmp #$B8
    bcc @at0
    lda #$B8
    phy
    SLOT_Y2
    sta OBJ_Y,y
    ply
    lda OBJ_WORK_J,x
    cmp #$03
    bcs @at1
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda BounceThreeTimes0D5CSpeeds,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_WORK_J,x
    rts
@at1:
    lda #$90
    sta OBJ_WORK_D,x
    lda #$02
    sta OBJ_STATE,x
@at0:
    rts

; @original StateOnPlayerNear0D5C 70:BAF3
; WHAT IT DOES: Steps the object's state on once the player is less than $78 pixels away along X (Stage 08's
; overlay).
; HOW: DistanceXToPlayer and a compare.
; Entry: X the object. Exit: X kept; no caller reads more.
StateOnPlayerNear0D5C:
.a8
.i8
    CALL VecDistanceXToPlayer
    cmp #$78
    bcs @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original SpawnSixKind27AfterAnim0D5C 70:BAFE
; WHAT IT DOES: Plays the object's frame list; when it ends, steps the state on with hit box 2 and health 3 and
; starts six objects of kind $27 at its place in the slots two to seven after it, each with the object's slot in
; OBJ_WORK_L, its index 0 to 5 in OBJ_WORK_M and OBJ_WORK_D 3, $0B, $13 and so on (Stage 08's overlay).
; HOW: StepObjectFrames, stores, a loop of ClearObjectInY and StartObjectAtPlace.
; 16-BIT: zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
SpawnSixKind27AfterAnim0D5C:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_70_BB4F)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda #$03
    sta OBJ_HEALTH,x
    txa
    tay
    iny
    iny
    lda #$06
    sta <zTemp00
    lda #$03
    sta <zTemp01
    stz <zTemp02
@at1:
    CALL VecClearObjectInY
    lda #$27
    CALL VecStartObjectAtPlace
    txa
    sta OBJ_WORK_L,y
    lda <zTemp01
    sta OBJ_WORK_D,y
    clc
    adc #$08
    sta <zTemp01
    lda <zTemp02
    sta OBJ_WORK_M,y
    inc <zTemp02
    iny
    dec <zTemp00
    bne @at1
@at0:
    rts

; @original HomeOnPlayerWavering0D5C 70:BB5C
; WHAT IT DOES: Plays the object's frame list and turns its angle OBJ_WORK_D by 1 toward the point $20 above the
; player, or toward $C0 when OBJ_START_ARG is 1 and slot $10 holds kind $22; then moves at that angle with speed
; $140 plus a cosine swing by OBJ_WORK_H, which steps by 2. In that second case, once its Y high byte is not 0 it
; clears its own and the next seven slots (Stage 08's overlay).
; HOW: StepObjectFrames, AngleToPlayerOffset, TurnAngleToward, ScaleByCosine, SetVelocityFromAngle, ApplyVelocity;
; a loop of ClearObjectInY.
; 16-BIT: SpriteFlipMask, zTemp00, zTemp08, zTemp0A, zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
HomeOnPlayerWavering0D5C:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_70_BBDB)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_START_ARG,x
    cmp #$01
    bne @at0
    lda OBJ_KIND+16
    cmp #$22
    bne @at0
    phy
    SLOT_Y2
    lda OBJ_Y+1,y
    YKEEP
    beq @at1
    txa
    tay
    lda #$08
    sta <zTemp00
@at2:
    CALL VecClearObjectInY
    iny
    dec <zTemp00
    bne @at2
    rts
@at1:
    lda #$C0
    bra @at3
@at0:
    rep #$20
    .a16
    stz <zTemp08
    lda #$FFE0
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPlayerOffset
@at3:
    sta <zTemp02
    lda #$01
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    rep #$20
    .a16
    lda #$00C0
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_H,x
    CALL VecScaleByCosine
    lda OBJ_WORK_H,x
    clc
    adc #$02
    sta OBJ_WORK_H,x
    rep #$20
    .a16
    lda <SpriteFlipMask
    clc
    adc #$0140
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts

; @original RideLeaderThenRelease0D5C 70:BC09
; WHAT IT DOES: Puts the object at the place of the slot in OBJ_WORK_L; once that slot's state is 3 or more, counts
; OBJ_WORK_D down and at zero gives the object the frame a table picks by OBJ_WORK_M, OBJ_WORK_E $40 and the next
; state (Stage 08's overlay).
; HOW: CopyObjectPlaceBack, a compare, DEC, a table read.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes RideLeaderThenRelease0D5CFrames 70:BC2D 16
RideLeaderThenRelease0D5C:
.a8
.i8
    ldy OBJ_WORK_L,x
    CALL VecCopyObjectPlaceBack
    lda OBJ_STATE,y
    cmp #$03
    bcc @at0
    dec OBJ_WORK_D,x
    bne @at0
    ldy OBJ_WORK_M,x
    lda RideLeaderThenRelease0D5CFrames,y
    sta OBJ_FRAME,x
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SwingAndSpeedUp0D5C 70:BC33
; WHAT IT DOES: Takes the sprite attributes of the slot in OBJ_WORK_L and moves (FollowAndMoveAtAngle0D5C); counts
; OBJ_WORK_N down to turn into kind $9B in state 0 with sound $10. Otherwise raises the speed OBJ_WORK_J-K by 8 a
; frame up to $600, swings the angle OBJ_WORK_E-F by a cosine of OBJ_WORK_G, and steps OBJ_WORK_G-H by a word of
; four phases picked by OBJ_WORK_I; when that carries the angle goes back to $40 and the phase steps on (Stage 08's
; overlay).
; HOW: A call, DEC, SoundCommand, 16-bit adds, ScaleByCosine and a table read by twice OBJ_WORK_I's low two bits.
; 16-BIT: zTemp00 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
; @disc bytes SwingAndSpeedUp0D5CSteps 70:BCB6 16
SwingAndSpeedUp0D5C:
.a8
.i8
    ldy OBJ_WORK_L,x
    lda OBJ_SPRITE_ATTR,y
    sta OBJ_SPRITE_ATTR,x
    jsr FollowAndMoveAtAngle0D5C
    lda OBJ_WORK_N,x
    beq @at0
    dec OBJ_WORK_N,x
    bne @at0
    lda #$10
    CALL VecSoundCommand
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
@at0:
    lda OBJ_WORK_J,x
    cmp #$06
    bcs @at1
    lda OBJ_WORK_K,x
    clc
    adc #$08
    sta OBJ_WORK_K,x
    lda OBJ_WORK_J,x
    adc #$00
    sta OBJ_WORK_J,x
@at1:
    rep #$20
    .a16
    lda #$0400
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_G,x
    CALL VecScaleByCosine
    lda OBJ_WORK_F,x
    clc
    adc <SpriteFlipMask
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    adc <zPlaneRowsLeft
    sta OBJ_WORK_E,x
    lda OBJ_WORK_I,x
    and #$03
    asl a
    tay
    lda OBJ_WORK_H,x
    clc
    adc SwingAndSpeedUp0D5CSteps,y
    sta OBJ_WORK_H,x
    lda OBJ_WORK_G,x
    adc SwingAndSpeedUp0D5CSteps+1,y
    sta OBJ_WORK_G,x
    bcc @at2
    lda #$40
    sta OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    inc OBJ_WORK_I,x
@at2:
    rts

; @original FollowAndMoveAtAngle0D5C 70:BCBE
; WHAT IT DOES: Puts the object at the place of the slot below it, or with OBJ_WORK_M 0 of the slot two below and 4
; pixels lower; then moves it at angle OBJ_WORK_E with the speed in OBJ_WORK_J-K (Stage 08's overlay).
; HOW: CopyObjectPlaceBack, a 16-bit add to Y, SetVelocityFromAngle and ApplyVelocity.
; 16-BIT: OBJ_Y as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; Y 0 (SetVelocityFromAngle's; ApplyVelocity keeps it), which
; SwingAndSpeedUp0D5C hands to SoundCommand.
FollowAndMoveAtAngle0D5C:
.a8
.i8
    txa
    tay
    dey
    lda OBJ_WORK_M,x
    beq @at0
    CALL VecCopyObjectPlaceBack
    bra @at1
@at0:
    dey
    CALL VecCopyObjectPlaceBack
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_Y,y
    clc
    adc #$0004
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
@at1:
    lda OBJ_WORK_K,x
    sta <zTemp00
    lda OBJ_WORK_J,x
    sta <zTemp01
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts

; @original FaceTowardPlayer0D5C 70:BCF1
; WHAT IT DOES: In state 0 starts the object; then it takes the sprite attributes and place of the slot below it
; and the frame $13 to $1A that points toward the player, one per eighth of a turn (Stage 08's overlay).
; HOW: LoadObjectRecord, or CopyObjectPlace, AngleToPlayer plus $10 shifted down five bits plus $13.
; Entry: X the object. Exit: X kept; no caller reads more.
FaceTowardPlayer0D5C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_SPRITE_ATTR-1,x
    sta OBJ_SPRITE_ATTR,x
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    CALL VecAngleToPlayer
    clc
    adc #$10
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc #$13
    sta OBJ_FRAME,x
    rts

; @original StartAndAnimate0D5C 70:BD25
; WHAT IT DOES: In state 0 starts the object with sprite set 6; plays its frame list every frame (Stage 08's
; overlay).
; HOW: LoadObjectRecord, a store, StepObjectFrames.
; 16-BIT: zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
StartAndAnimate0D5C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
@at0:
    rep #$20
    .a16
    lda #.loword(AnimList_70_BD3D)
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original StartThenStateByArg0D5C 70:BD62
; WHAT IT DOES: Starts the object and runs StateByStartArg0D5C (Stage 08's overlay).
; HOW: LoadObjectRecord, then falls into the next piece.
; Entry: X the object. Exit: X kept; no caller reads more.
StartThenStateByArg0D5C:
.a8
.i8
    CALL VecLoadObjectRecord

; @original StateByStartArg0D5C 70:BD65
; WHAT IT DOES: Sets the object's state by OBJ_START_ARG: positive runs State3UnlessEnd0D5C, negative gives state
; 5; with 0, unless OBJ_WORK_D is 3, it runs SetFrame60_0D5C (Stage 08's overlay).
; HOW: Sign and compare tests, then jumps or falls into the next routine.
; Entry: X the object. Exit: X kept; no caller reads more.
StateByStartArg0D5C:
.a8
.i8
    lda OBJ_START_ARG,x
    beq @at0
    bpl State3UnlessEnd0D5C
    lda #$05
    bra SetStateFromA0D5C
@at0:
    lda OBJ_WORK_D,x
    cmp #$03
    beq ReturnOnly0D5C
    JUMP SetFrame60_0D5C    ; the original falls into it

; @original ReturnOnly0D5C 70:BD7F
; WHAT IT DOES: Returns at once: the end the routines around it share (Stage 08's overlay).
; HOW: An RTS.
; Entry: nothing in the registers. Exit: all kept.
ReturnOnly0D5C:
.a8
.i8
    rts

; @original State3UnlessEnd0D5C 70:BD80
; WHAT IT DOES: Runs SetFrame60_0D5C unless OBJ_WORK_D is 3 or the object is in slot $23, then puts the object in
; state 3 (Stage 08's overlay).
; HOW: Two compares, a call, then falls into SetStateFromA0D5C with A 3.
; Entry: X the object. Exit: X kept; no caller reads more.
State3UnlessEnd0D5C:
.a8
.i8
    lda OBJ_WORK_D,x
    cmp #$03
    beq @at0
    cpx #$23
    beq @at0
    CALL SetFrame60_0D5C
@at0:
    lda #$03

; @original SetStateFromA0D5C 70:BD8F
; WHAT IT DOES: Puts the object in the state in A (Stage 08's overlay).
; HOW: One store.
; Entry: X the object; A the state. Exit: X kept; no caller reads more.
SetStateFromA0D5C:
.a8
.i8
    sta OBJ_STATE,x
    rts

; @original BecomeKindACFrame5C0D5C 70:BD93
; WHAT IT DOES: Turns the object into kind $AC, starts it with frame $5C and sets its state by OBJ_START_ARG
; (StateByStartArg0D5C) (Stage 08's overlay).
; HOW: A store, LoadObjectRecord, a store, then the piece.
; Entry: X the object. Exit: X kept; no caller reads more.
BecomeKindACFrame5C0D5C:
.a8
.i8
    lda #$AC
    sta OBJ_KIND,x
    CALL VecLoadObjectRecord
    lda #$5C
    sta OBJ_FRAME,x
    bra StateByStartArg0D5C

; @original StartFrame5F0D5C 70:BDA2
; WHAT IT DOES: Starts the object with OBJ_WORK_C 0, sprite set 6 and frame $5F (Stage 08's overlay).
; HOW: LoadObjectRecord, three stores.
; Entry: X the object. Exit: X kept; no caller reads more.
StartFrame5F0D5C:
.a8
.i8
    CALL VecLoadObjectRecord
    stz OBJ_WORK_C,x
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$5F
    sta OBJ_FRAME,x
    rts

; @original BuildChainOfKindBA0D5C 70:BDB3
; WHAT IT DOES: By OBJ_WORK_D 3, 2 or 1 runs BecomeKindACFrame5C0D5C, StartFrame5F0D5C or StartThenStateByArg0D5C.
; With 0 starts the object with frame $5D and builds a chain of kind $BA objects in the slots after it, each with
; the slot before it in OBJ_WORK_F: with OBJ_START_ARG 0 five (OBJ_WORK_E $0E, the last OBJ_WORK_D 2), then six, or
; seven for a negative argument, that take its OBJ_START_ARG and OBJ_WORK_E $E0, or $72 for 0, the last OBJ_WORK_D
; 3 and the first the object's slot; then clears the slots up to $2B (Stage 08's overlay).
; HOW: Compares of OBJ_WORK_D, LoadObjectRecord, loops of ClearObjectInY and StartObjectAtPlace, a clearing loop.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more. The PHY and PLY only keep the
; link index across the store to the first link: the C keeps it in a local.
BuildChainOfKindBA0D5C:
.a8
.i8
    lda OBJ_WORK_D,x
    cmp #$03
    beq BecomeKindACFrame5C0D5C
    cmp #$02
    beq StartFrame5F0D5C
    cmp #$01
    beq StartThenStateByArg0D5C
    CALL VecLoadObjectRecord
    lda #$5D
    sta OBJ_FRAME,x
    lda #$05
    sta <zTemp00
    txa
    tay
    iny
    lda OBJ_START_ARG,x
    beq @at0
    bpl @at1
    lda #$07
    bra @at2
@at0:
    CALL VecClearObjectInY
    lda #$BA
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_D,y
    lda #$0E
    sta OBJ_WORK_E,y
    tya
    dec a
    sta OBJ_WORK_F,y
    iny
    dec <zTemp00
    bne @at0
    lda #$02
    sta OBJ_WORK_D-1,y
@at1:
    lda #$06
@at2:
    sta <zTemp00
    sta <zTemp01
@at5:
    CALL VecClearObjectInY
    lda #$BA
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_D,y
    lda OBJ_START_ARG,x
    sta OBJ_START_ARG,y
    beq @at3
    lda #$E0
    bra @at4
@at3:
    lda #$72
@at4:
    sta OBJ_WORK_E,y
    tya
    dec a
    sta OBJ_WORK_F,y
    iny
    dec <zTemp00
    bne @at5
    lda #$03
    sta OBJ_WORK_D-1,y
    phy
    tya
    sec
    sbc <zTemp01
    tay
    txa
    sta OBJ_WORK_F,y
    ply
@at7:
    cpy #$2C
    beq @at6
    CALL VecClearObjectInY
    iny
    bra @at7
@at6:
    rts

; @original SwitchBlockByEvent0D5C 70:BF8C
; WHAT IT DOES: In state 0 starts the object with hit box Y offset $10; in state 1, once the event flag
; OBJ_START_ARG names is set, steps OBJ_WORK_D and the state on; in every state after 0 it is a block the player
; can stand on, $18 wide and $16 high (Stage 08's overlay).
; HOW: LoadObjectRecord, or BitOfIndex and an AND of the event flags, then ContactWithPlayer.
; Entry: X the object. Exit: X kept; no caller reads more.
SwitchBlockByEvent0D5C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$10
    sta OBJ_HITBOX_DY,x
    rts
@at0:
    dec a
    bne @at1
    lda OBJ_START_ARG,x
    CALL VecBitOfIndex
    and EventFlags,y
    beq @at1
    inc OBJ_WORK_D,x
    inc OBJ_STATE,x
@at1:
    lda #$18
    sta <zTemp08
    lda #$16
    sta <zTemp09
    CALL ContactWithPlayer
    rts

; @original SagUnderSlotArg0D5C 70:BFBB
; WHAT IT DOES: In state 0 starts the object with sprite set 6 and keeps in OBJ_WORK_D the Y of the slot
; OBJ_START_ARG names. In state 1, while that slot's OBJ_WORK_D is 0, counts OBJ_WORK_E up and picks a sag 0 to
; $1F: 0 below $40, then growing by a speed that gains $10 a frame, then from $80 shrinking back to 0; it then sets
; the frame and that slot's Y (SetFrameAndSlotY0D5D); once that slot's OBJ_WORK_D is not 0 the state steps on
; (Stage 08's overlay).
; HOW: LoadObjectRecord; a count, 16-bit adds of a speed to OBJ_WORK_F-G, a clamp, then the shared piece.
; 16-BIT: OBJ_VY as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
SagUnderSlotArg0D5C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    ldy OBJ_START_ARG,x
    YDBL
    lda OBJ_Y,y
    YKEEP
    sta OBJ_WORK_D,x
    rts
@at0:
    dec a
    beq @lb19
    jmp @at1
@lb19:
    ldy OBJ_START_ARG,x
    lda OBJ_WORK_D,y
    beq @lb18
    jmp @at2
@lb18:
    inc OBJ_WORK_E,x
    beq @at3
    lda OBJ_WORK_E,x
    bpl @lb17
    jmp @at4
@lb17:
    cmp #$40
    bcs @lb16
    jmp @at5
@lb16:
    phy
    SLOT_Y2
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0010
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
@at6:
    lda OBJ_WORK_F,x
    clc
    phy
    SLOT_Y2
    adc OBJ_VY,y
    sta OBJ_WORK_F,x
    lda OBJ_WORK_G,x
    adc OBJ_VY+1,y
    YKEEP
    sta OBJ_WORK_G,x
    cmp #$1F
    bcs @lb15
    jmp SetFrameAndSlotY0D5D
@lb15:
    lda #$1F
    jmp SetFrameAndSlotY0D5D
@at3:
    SLOT2X
    rep #$20
    .a16
    stz OBJ_VY,x
    sep #$20
    .a8
    plx
    stz OBJ_WORK_F,x
    stz OBJ_WORK_G,x
@at5:
    CLA_KEEP
    bra SetFrameAndSlotY0D5D
@at4:
    eor #$FF
    lsr a
    lsr a
    bra SetFrameAndSlotY0D5D
@at2:
    inc OBJ_STATE,x
@at1:
    rts

; @original SwaySlotArgBySine0D5D 71:C02D
; WHAT IT DOES: In state 0 starts the object with sprite set 6 and keeps in OBJ_WORK_D the Y of the slot
; OBJ_START_ARG names. In state 1, while that slot's OBJ_WORK_D is 0, steps OBJ_WORK_E and takes a sag of $10 plus
; a sine swing, 0 to $1F, for the frame and that slot's Y (SetFrameAndSlotY0D5D); once it is not 0 the state steps
; on (Stage 08's overlay).
; HOW: LoadObjectRecord; ScaleBySine of twice OBJ_WORK_E by $0FFF, then the shared piece.
; 16-BIT: zTemp00 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
SwaySlotArgBySine0D5D:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    ldy OBJ_START_ARG,x
    YDBL
    lda OBJ_Y,y
    YKEEP
    sta OBJ_WORK_D,x
    rts
@at0:
    dec a
    bne ReturnOnly0D5D
    ldy OBJ_START_ARG,x
    lda OBJ_WORK_D,y
    bne StepStateThenReturn0D5D
    rep #$20
    .a16
    lda #$0FFF
    sta <zTemp00
    sep #$20
    .a8
    inc OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    asl a
    CALL VecScaleBySine
    lda <zPlaneRowsLeft
    clc
    adc #$10
    and #$1F

; @original SetFrameAndSlotY0D5D 71:C068
; WHAT IT DOES: From a sag in A gives the object frame $33 less the sag, and puts the slot OBJ_START_ARG names at Y
; OBJ_WORK_D plus twice the sag (Stage 08's overlay).
; HOW: A subtract, a doubled add, two stores.
; Entry: X the object; A the sag, 0 to $1F. Exit: X kept; no caller reads more.
SetFrameAndSlotY0D5D:
.a8
.i8
    sta <zTemp10
    lda #$33
    sec
    sbc <zTemp10
    sta OBJ_FRAME,x
    lda <zTemp10
    asl a
    clc
    adc OBJ_WORK_D,x
    ldy OBJ_START_ARG,x
    YDBL
    sta OBJ_Y,y
    YKEEP
    rts

; @original StepStateThenReturn0D5D 71:C080
; WHAT IT DOES: Steps the object's state on (Stage 08's overlay).
; HOW: INC, then falls into the RTS.
; Entry: X the object. Exit: X kept; no caller reads more.
StepStateThenReturn0D5D:
.a8
.i8
    inc OBJ_STATE,x

; @original ReturnOnly0D5D 71:C083
; WHAT IT DOES: Returns at once: the end the routines around it share (Stage 08's overlay).
; HOW: An RTS.
; Entry: nothing in the registers. Exit: all kept.
ReturnOnly0D5D:
.a8
.i8
    rts

; @original SlideInThenRideOrFall0D5D 71:C084
; WHAT IT DOES: In state 0 starts the object moving left at 4 pixels a frame (hit box X offset -8, OBJ_WORK_D $35);
; state 2 plays sound 6, records its event and moves on. In state 3 it moves along X counting OBJ_WORK_D down, at
; $25 stepping on the state of the slot OBJ_START_ARG's low bits name; hit once or twice it keeps its offset from
; the player and stays there 16 frames before it is cleared (state 5); hit 3 times or more, or when the count runs
; out with OBJ_START_ARG not negative, it wakes that slot (WakeSlotInStartArg0D5D) and falls away with X speed $80
; and Y speed -2, gaining $20 a frame (state 4) (Stage 08's overlay).
; HOW: A chain of DEC tests of the state; LoadObjectRecord, SoundCommand, RecordObjectEvent, ApplyVelocityX,
; ApplyVelocity, ClearObject.
; 16-BIT: OBJ_VX, OBJ_VY as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; Y as the caller left it, which SoundCommand keeps. Exit: X kept; no caller reads more.
SlideInThenRideOrFall0D5D:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$F8
    sta OBJ_HITBOX_DX,x
    lda #$FC
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    ply
    lda #$35
    sta OBJ_WORK_D,x
    rts
@at0:
    dec a
    bne @at1
@at7:
    rts
@at1:
    dec a
    bne @at2
    lda #$06
    CALL VecSoundCommand
    CALL VecRecordObjectEvent
@at8:
    inc OBJ_STATE,x
    rts
@at2:
    dec a
    beq @lb13
    jmp @at3
@lb13:
    lda OBJ_HIT_TAKEN,x
    beq @at4
    cmp #$03
    bcs @at5
    phy
    txa
    asl a
    tay
    lda OBJ_X,y
    sec
    sbc OBJ_X
    sta OBJ_VX,y
    lda OBJ_Y,y
    sec
    sbc OBJ_Y
    sta OBJ_VY,y
    ply
    lda #$10
    sta OBJ_WORK_D,x
    CALL WakeSlotInStartArg0D5D
    inc OBJ_STATE,x
    inc OBJ_STATE,x
    rts
@at4:
    CALL VecApplyVelocityX
    dec OBJ_WORK_D,x
    beq @at6
    lda OBJ_WORK_D,x
    cmp #$25
    bne @at7
    lda OBJ_START_ARG,x
    and #$7F
    beq @at7
    tay
    lda OBJ_STATE,y
    inc a
    sta OBJ_STATE,y
    rts
@at6:
    lda OBJ_START_ARG,x
    bmi @at7
@at5:
    CALL WakeSlotInStartArg0D5D
    SLOT2X
    rep #$20
    .a16
    lda #$0080
    sta OBJ_VX,x
    sep #$20
    .a8
    lda #$FE
    sta OBJ_VY+1,x
    plx
    jmp @at8
@at3:
    dec a
    bne @at9
    phy
    SLOT_Y2
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0020
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
@at10:
    JUMP VecApplyVelocity
@at9:
    dec OBJ_WORK_D,x
    beq @at11
    lda OBJ_X
    clc
    phy
    SLOT_Y2
    adc OBJ_VX,y
    sta OBJ_X,y
    lda OBJ_Y
    clc
    adc OBJ_VY,y
    sta OBJ_Y,y
    YKEEP
    rts
@at11:
    JUMP VecClearObject

; @original MoveOnEventThenStand0D5D 71:C159
; WHAT IT DOES: In state 0 starts the object with hit box X offset $14, X speed 2 and OBJ_WORK_D $28; in state 1,
; once the event flag OBJ_START_ARG names is set, steps on; in state 2 moves $28 frames then steps on. In states 1
; and up it is a block the player can stand on (StandOnBlock0D5D) (Stage 08's overlay).
; HOW: LoadObjectRecord, BitOfIndex and an AND of the event flags, or the pieces after it.
; Entry: X the object. Exit: X kept; no caller reads more.
MoveOnEventThenStand0D5D:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$14
    sta OBJ_HITBOX_DX,x
    lda #$02
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    ply
    lda #$28
    sta OBJ_WORK_D,x
    rts
@at0:
    dec a
    bne MoveForCountThenStep0D5D
    lda OBJ_START_ARG,x
    CALL VecBitOfIndex
    and EventFlags,y
    bne StepState0D5D
    bra StandOnBlock0D5D

; @original MoveForCountThenStep0D5D 71:C182
; WHAT IT DOES: In state 2 moves the object by its speed and counts OBJ_WORK_D down, stepping the state on at zero;
; in any state it then is a block the player can stand on (StandOnBlock0D5D) (Stage 08's overlay).
; HOW: DEC of the state copy in A, ApplyVelocity, DEC, then the pieces after it.
; Entry: X the object; A its state less 1. Exit: X kept; no caller reads more.
MoveForCountThenStep0D5D:
.a8
.i8
    dec a
    bne StandOnBlock0D5D
    CALL VecApplyVelocity
    dec OBJ_WORK_D,x
    bne StandOnBlock0D5D

; @original StepState0D5D 71:C18D
; WHAT IT DOES: Steps the object's state on (Stage 08's overlay).
; HOW: INC and RTS.
; Entry: X the object. Exit: X kept; no caller reads more.
StepState0D5D:
.a8
.i8
    inc OBJ_STATE,x
    rts

; @original StandOnBlock0D5D 71:C191
; WHAT IT DOES: Lets the player stand on the object as a block $18 wide and $26 high, tested with its hit box X
; offset at 0 and then put back to $14 (Stage 08's overlay).
; HOW: Two stores around ContactWithPlayer.
; Entry: X the object. Exit: C set when the player stands on it, from ContactWithPlayer (returned); X kept.
StandOnBlock0D5D:
.a8
.i8
    stz OBJ_HITBOX_DX,x
    lda #$18
    sta <zTemp08
    lda #$26
    sta <zTemp09
    CALL ContactWithPlayer
    lda #$14
    sta OBJ_HITBOX_DX,x
    rts

; @original AnimateWithHeightByFrame0D5D 71:C1A5
; WHAT IT DOES: In state 0 starts the object; plays its frame list and gives it the hit box half height of its
; frame from 3 on (Stage 08's overlay).
; HOW: LoadObjectRecord, StepObjectFrames, a table read by the frame less 3.
; 16-BIT: zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
; @disc bytes AnimateWithHeightByFrame0D5DHeights 71:C1C6 32
AnimateWithHeightByFrame0D5D:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
@at0:
    rep #$20
    .a16
    lda #.loword(AnimList_71_C1CE)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    sec
    sbc #$03
    tay
    lda AnimateWithHeightByFrame0D5DHeights,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original StepWhenStoodOn0D5D 71:C1DB
; WHAT IT DOES: Passes its record on (PassRecordFromState2_0D5D) and is a block $12 wide and $15 high; when the
; player stands on it and the first three of RichterColumnHit are 0, steps the substate on (Stage 08's overlay).
; HOW: Two calls, then an OR of three bytes.
; Entry: X the object. Exit: X kept; no caller reads more.
StepWhenStoodOn0D5D:
.a8
.i8
    CALL PassRecordFromState2_0D5D
    lda #$12
    sta <zTemp08
    lda #$15
    sta <zTemp09
    CALL ContactWithPlayer
    bcc @at0
    lda RichterColumnHit
    ora RichterColumnRow-4
    ora RichterColumnRow-3
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StartOrSinkBlock0D5D 71:C1FA
; WHAT IT DOES: In state 0 keeps its Y plus 8 in OBJ_WORK_D and starts with frame $0C (StartFrameC0D5D); in the
; other states runs SinkWhenStoodOn0D5D (Stage 08's overlay).
; HOW: A test of the state, an add, then falls into the next routine.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
StartOrSinkBlock0D5D:
.a8
.i8
    lda OBJ_STATE,x
    bne SinkWhenStoodOn0D5D
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y
    YKEEP
    clc
    adc #$08
    sta OBJ_WORK_D,x

; @original StartFrameC0D5D 71:C208
; WHAT IT DOES: Starts the object with sprite set 6 and frame $0C (Stage 08's overlay).
; HOW: LoadObjectRecord, two stores.
; Entry: X the object. Exit: X kept; StartFrameCHitUp0D5D reads only X.
StartFrameC0D5D:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$0C
    sta OBJ_FRAME,x
    rts

; @original SinkWhenStoodOn0D5D 71:C216
; WHAT IT DOES: A block $12 wide and $15 high that passes its record on (PassRecordFromState2_0D5D). State 1: in
; substate 0 waits to be stood on (StepWhenStoodOn0D5D), then sinks a pixel a frame to the Y in OBJ_WORK_D, plays
; sound $C5 and steps on, or with OBJ_START_ARG 0 records its event and is cleared. State 2 steps on once
; OthersInState2_0D5D sets Z. Later states rise a pixel a frame back to 8 above OBJ_WORK_D and return to state 1,
; substate 0 (Stage 08's overlay).
; HOW: DEC tests of the state in A; the calls, INC or DEC of Y and a compare.
; Entry: X the object; A its state. Exit: X kept; no caller reads more.
SinkWhenStoodOn0D5D:
.a8
.i8
    dec a
    bne @at0
    lda OBJ_SUBSTATE,x
    beq StepWhenStoodOn0D5D
    CALL PassRecordFromState2_0D5D
    lda #$12
    sta <zTemp08
    lda #$15
    sta <zTemp09
    CALL ContactWithPlayer
    XDBL
    inc OBJ_Y,x
    lda OBJ_Y,x
    plx
    cmp OBJ_WORK_D,x
    beq @at1
    rts
@at1:
    lda #$C5
    CALL VecSoundCommand
    lda OBJ_START_ARG,x
    bne @at2
    CALL VecRecordObjectEvent
    JUMP VecClearObject
@at2:
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at3
    CALL OthersInState2_0D5D
    bne @at4
    inc OBJ_STATE,x
@at4:
    CALL PassRecordFromState2_0D5D
    rts
@at3:
    CALL PassRecordFromState2_0D5D
    lda #$12
    sta <zTemp08
    lda #$15
    sta <zTemp09
    CALL ContactWithPlayer
    XDBL
    dec OBJ_Y,x
    lda OBJ_Y,x
    XKEEP
    clc
    adc #$08
    cmp OBJ_WORK_D,x
    bne @at5
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at5:
    rts

; @original StartFrameCHitUp0D5D 71:C2E3
; WHAT IT DOES: Starts the object with sprite set 6 and frame $0C (StartFrameC0D5D) and hit box Y offset $F0 (Stage
; 08's overlay).
; HOW: A call and a store.
; Entry: X the object. Exit: X kept; no caller reads more.
StartFrameCHitUp0D5D:
.a8
.i8
    jsr StartFrameC0D5D
    lda #$F0
    sta OBJ_HITBOX_DY,x
    rts

; @original RiseToY58AfterHits0D5D 71:C2EC
; WHAT IT DOES: In state 0 starts the object (StartFrameCHitUp0D5D); in state 1, once hit 5 times, plays sound $3A
; and steps on; then rises a pixel every fourth frame of zWaveCounter until Y $58, where it becomes kind $AF in
; state 0 (Stage 08's overlay).
; HOW: DEC tests of the state, a compare of OBJ_HIT_TAKEN, a TST of the counter, DEC of Y, stores.
; Entry: X the object; Y as the caller left it, which SoundCommand keeps. Exit: X kept; no caller reads more.
RiseToY58AfterHits0D5D:
.a8
.i8
    lda OBJ_STATE,x
    beq StartFrameCHitUp0D5D
    dec a
    bne @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at1
    lda #$3A
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at1:
    rts
@at0:
    TST_KEEP $03, <zWaveCounter
    bne @at1
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y
    ply
    cmp #$58
    beq @at2
    XDBL
    dec OBJ_Y,x
    XKEEP
    rts
@at2:
    lda #$AF
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original SwitchPressedByStanding0D5D 71:C320
; WHAT IT DOES: A block $18 wide and $15 high. In state 0 starts with sprite set 6, frame $34, OBJ_WORK_E 8 and its
; Y plus 8 in OBJ_WORK_D, already at that Y in state 2 when its event (OBJ_EVENT_ID plus 1) is recorded; in state 1
; steps on once the player stands on it and the first three of RichterColumnHit are 0; in state 2 sinks a pixel a
; frame for nine frames, then steps on the state of the slot OBJ_START_ARG names, its own state, plays sound $C5
; and records the event (Stage 08's overlay).
; HOW: DEC tests of the state; LoadObjectRecord, BitOfIndex, ContactWithPlayer, SoundCommand, RecordEvent.
; Entry: X the object. Exit: X kept; no caller reads more.
SwitchPressedByStanding0D5D:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y
    YKEEP
    clc
    adc #$08
    sta OBJ_WORK_D,x
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$34
    sta OBJ_FRAME,x
    lda #$08
    sta OBJ_WORK_E,x
    lda OBJ_EVENT_ID,x
    inc a
    CALL VecBitOfIndex
    and EventFlags,y
    beq @at0
    lda OBJ_WORK_D,x
    phy
    SLOT_Y2
    sta OBJ_Y,y
    YKEEP
    inc OBJ_STATE,x
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    lda #$18
    sta <zTemp08
    lda #$15
    sta <zTemp09
    CALL ContactWithPlayer
    bcc @at2
    lda RichterColumnHit
    ora RichterColumnRow-4
    ora RichterColumnRow-3
    bne @at2
    inc OBJ_STATE,x
@at2:
    rts
@at1:
    dec a
    bne @at2
    dec OBJ_WORK_E,x
    bmi @at3
    XDBL
    inc OBJ_Y,x
    plx
    lda #$18
    sta <zTemp08
    lda #$15
    sta <zTemp09
    JUMP ContactWithPlayer
@at3:
    ldy OBJ_START_ARG,x
    beq @at4
    lda OBJ_STATE,y
    inc a
    sta OBJ_STATE,y
@at4:
    inc OBJ_STATE,x
    lda #$C5
    CALL VecSoundCommand
    lda OBJ_EVENT_ID,x
    inc a
    JUMP VecRecordEvent

; @original FacePlayerInStates0D5D 71:C3FB
; WHAT IT DOES: In the states a table marks, turns the object to face the player (Stage 08's overlay).
; HOW: A table read by the state, SideOfPlayer's bit 0 into OBJ_FACING_LEFT.
; Entry: X the object. Exit: X kept; ActAndThrowPartBelow0D5D reads only X.
; @disc bytes FacePlayerInStates0D5DStates 71:C40C 16
FacePlayerInStates0D5D:
.a8
.i8
    ldy OBJ_STATE,x
    lda FacePlayerInStates0D5DStates,y
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @original StartWithKind38Below0D5D 71:C47A
; WHAT IT DOES: Starts the object facing the player with OBJ_WORK_D $40, and an object of kind $38 at its place in
; the slot below it; with OBJ_START_ARG 2 its sprite attributes are $87 (Stage 08's overlay).
; HOW: LoadObjectRecord, SideOfPlayer, ClearObjectInY, StartObjectAtPlace, a compare.
; Entry: X the object. Exit: X kept; no caller reads more.
StartWithKind38Below0D5D:
.a8
.i8
    CALL VecLoadObjectRecord
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda #$40
    sta OBJ_WORK_D,x
    txa
    tay
    dey
    CALL VecClearObjectInY
    lda #$38
    CALL VecStartObjectAtPlace
    lda OBJ_START_ARG,x
    cmp #$02
    bne @at0
    lda #$87
    sta OBJ_SPRITE_ATTR,x
@at0:
    rts

; @original WalkBySpeedIndex0D5D 71:C4C8
; WHAT IT DOES: Plays the object's frame list and walks it at the X speed a table gives by OBJ_WORK_F, turning
; round at walls (BounceAtWalls with probe height 6) (Stage 08's overlay).
; HOW: StepObjectFrames, a word table read by twice OBJ_WORK_F, BounceAtWalls.
; 16-BIT: OBJ_VX, zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; its callers read only X.
; @disc bytes WalkBySpeedIndex0D5DSpeeds 71:C4EC 32
WalkBySpeedIndex0D5D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_C4F0)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_F,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda WalkBySpeedIndex0D5DSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$06
    sta <SpriteFlipMask
    CALL BounceAtWalls
    rts

; @original PickMoveByPattern0D5D 71:C57F
; WHAT IT DOES: With the object in the first 256 pixels across and the player less than $18 pixels away in Y, takes
; its substate from a 16-step pattern by OBJ_START_ARG and OBJ_WORK_I; otherwise state 3, or substate 3 every
; fourth count of OBJ_WORK_I when only the Y distance is too large (Stage 08's overlay).
; HOW: A test of the X high byte, DistanceYToPlayer, a table read by 16 times OBJ_START_ARG plus OBJ_WORK_I's low
; four bits.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
; @disc bytes PickMoveByPattern0D5DSubstates 71:C5BD 64
PickMoveByPattern0D5D:
.a8
.i8
    phy
    SLOT_Y2
    lda OBJ_X+1,y
    YKEEP
    bne @at0
    CALL VecDistanceYToPlayer
    cmp #$18
    bcc @at1
    inc OBJ_WORK_I,x
    lda OBJ_WORK_I,x
    and #$03
    beq @at2
@at0:
    lda #$03
    sta OBJ_STATE,x
    rts
@at2:
    lda #$03
    sta OBJ_SUBSTATE,x
    rts
@at1:
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    lda OBJ_WORK_I,x
    and #$0F
    clc
    adc <zTemp00
    tay
    lda PickMoveByPattern0D5DSubstates,y
    sta OBJ_SUBSTATE,x
    inc OBJ_WORK_I,x
    rts

; @original RestartInState3_0D5D 71:C600
; WHAT IT DOES: Restarts the object's animation and puts it in state 3, substate 0 (Stage 08's overlay).
; HOW: Four stores.
; Entry: X the object. Exit: X kept; no caller reads more.
RestartInState3_0D5D:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original WalkByFacing0D5D 71:C680
; WHAT IT DOES: Plays the object's frame list, and when it ends restarts in state 3 (RestartInState3_0D5D);
; otherwise sets the X speed by its facing and, from the list's step 2 on, walks, turning round at walls
; (BounceAtWalls with probe height 6) (Stage 08's overlay).
; HOW: StepObjectFrames, a word table read by twice OBJ_FACING_LEFT, a compare of OBJ_ANIM_STEP, BounceAtWalls.
; 16-BIT: OBJ_VX, zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes WalkByFacing0D5DSpeeds 71:C6C9 4
WalkByFacing0D5D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_C6B0)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    jmp RestartInState3_0D5D
@at0:
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda WalkByFacing0D5DSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda OBJ_ANIM_STEP,x
    cmp #$02
    bcc @at1
    lda #$06
    sta <SpriteFlipMask
    CALL BounceAtWalls
@at1:
    rts

; @original ShootKind9COnCount0D5D 71:C724
; WHAT IT DOES: When OBJ_WORK_D matches one of eight counts, starts an object of kind $9C at the object's place in
; a free slot from $30, plays sound $15 if on the first screen, and moves it once by the X and Y speeds for that
; count (Stage 08's overlay).
; HOW: A search of the table, FindFreeSlotFrom30, StartObjectAtPlace, SoundIfOnFirstScreen, a pair read by twice
; the match, ApplyVelocity on the new slot.
; Entry: X the object. Exit: X the object; Y 8 when no count matched, $40 when no slot was free, else the shot
; (returned: BounceAndShootThenClear0D5D hands it to StopOnLanding as the column).
; @disc bytes ShootKind9COnCount0D5DCounts 71:C75E 8
; @disc bytes ShootKind9COnCount0D5DSpeeds 71:C766 16
ShootKind9COnCount0D5D:
.a8
.i8
    CLY_KEEP
@at1:
    lda OBJ_WORK_D,x
    cmp ShootKind9COnCount0D5DCounts,y
    beq @at0
    iny
    cpy #$08
    bcc @at1
    rts
@at0:
    stx <zClimbStepBefore
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$9C
    CALL VecStartObjectAtPlace
    lda #$15
    CALL VecSoundIfOnFirstScreen
    lda <zBurstCount
    asl a
    tax
    lda ShootKind9COnCount0D5DSpeeds,x
    YDBL
    sta OBJ_VX+1,y
    lda ShootKind9COnCount0D5DSpeeds+1,x
    sta OBJ_VY+1,y
    YKEEP
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zClimbStepBefore
@at2:
    rts

; @original MoveByDirectionIndex0D5D 71:C7F5
; WHAT IT DOES: Sets the object's X and Y speeds from a pair of bytes by OBJ_WORK_E, turning the X speed round when
; it faces left, and moves it (Stage 08's overlay).
; HOW: A table read by twice OBJ_WORK_E, NegateVelocityX, ApplyVelocity.
; Entry: X the object. Exit: X kept; StartWithSpeedByWorkE0D5D reads only X.
; @disc bytes MoveByDirectionIndex0D5DSpeeds 71:C811 16
MoveByDirectionIndex0D5D:
.a8
.i8
    lda OBJ_WORK_E,x
    asl a
    tay
    lda MoveByDirectionIndex0D5DSpeeds,y
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    ply
    lda MoveByDirectionIndex0D5DSpeeds+1,y
    phy
    SLOT_Y2
    sta OBJ_VY+1,y
    ply
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    JUMP VecApplyVelocity

; @original FlyListOrFall0D5E 71:C817
; WHAT IT DOES: Plays the object's frame list and moves it by its speed; with OBJ_WORK_E 2 it gains $1C of Y speed
; a frame, otherwise it counts OBJ_WORK_F down and steps its state on at zero (Stage 08's overlay).
; HOW: StepObjectFrames, ApplyVelocity, a compare, a 16-bit add or DEC.
; 16-BIT: OBJ_VY, zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
FlyListOrFall0D5E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_C847)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    lda OBJ_WORK_E,x
    cmp #$02
    bne @at0
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$001C
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    rts
@at0:
    dec OBJ_WORK_F,x
    bne @at1
    inc OBJ_STATE,x
@at1:
    rts

; @original SpeedXToTarget0D5E 71:C858
; WHAT IT DOES: Plays the object's frame list, moves it, and adds a step to its X speed until the speed reaches a
; target, when the state steps on; both come from a record by OBJ_WORK_D (Stage 08's overlay).
; HOW: StepObjectFrames, ApplyVelocity, a 16-bit add and compare of four-byte records by four times OBJ_WORK_D.
; 16-BIT: OBJ_VX, zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
; @disc bytes SpeedXToTarget0D5ERecords 71:C890 16
SpeedXToTarget0D5E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_C847)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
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
    lda OBJ_VX,x
    clc
    adc SpeedXToTarget0D5ERecords,y
    sta OBJ_VX,x
    cmp SpeedXToTarget0D5ERecords+2,y
    sep #$20
    .a8
    beq @eq
    plx
    rts
@eq:
    plx
    inc OBJ_STATE,x
@at0:
    rts

; @original FlyWithList0D5E 71:C898
; WHAT IT DOES: Plays the object's frame list and moves it by its speed (Stage 08's overlay).
; HOW: StepObjectFrames, then ApplyVelocity.
; 16-BIT: zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
FlyWithList0D5E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_C847)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    JUMP VecApplyVelocity

; @original ActByStateUnlessFlagged0D5E 71:C92C
; WHAT IT DOES: Sends the object to state 6 when flagged (EnterState6IfFlaggedB), then runs the routine for its
; state (Stage 08's overlay).
; HOW: A call, then a jump table by the state.
; 16-BIT: zTemp00 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByStateUnlessFlagged0D5EJumps 71:C941 7 pick=C95C:StartWithTimerByNextKind,C971:AdvanceState,C975:WalkTowardUntilNear0D5E,CA6A:WalkAwayUntilFar0D5E,CA86:AnimateAndSpawnThenPause,CACB:ActBySubstate0D5E,CB37:BurstIntoSixKind42_0D5E
ActByStateUnlessFlagged0D5E:
.a8
.i8
    CALL EnterState6IfFlaggedB
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByStateUnlessFlagged0D5EJumps,y
    sta <zTemp00
    sep #$20
    .a8
    jmp (zTemp00)

; @original JumpAfterList0D5E 71:CAE3
; WHAT IT DOES: Faces the player and plays the list at offset 4 (StepFramesFacingPlayerE); when it ends, gives the
; object the X speed a table picks by OBJ_WORK_E and Y speed -3, restarts its animation, sets OBJ_WORK_D 1 and
; steps the substate on (Stage 08's overlay).
; HOW: A call, then a word table read by twice OBJ_WORK_E and stores.
; 16-BIT: OBJ_VX, OBJ_VY as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes JumpAfterList0D5ESpeeds 71:CB12 8
JumpAfterList0D5E:
.a8
.i8
    ldy #$04
    CALL StepFramesFacingPlayerE
    bne @at0
    lda OBJ_WORK_E,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda JumpAfterList0D5ESpeeds,y
    sta OBJ_VX,x
    lda #$FD00
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$01
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LandThenSubstate0D5E 71:CB16
; WHAT IT DOES: Falls and lands with probe height $0A; on landing steps the object's substate on (Stage 08's
; overlay).
; HOW: StopOnLanding, then INC on the carry.
; Entry: X the object; Y as the caller set it, StopOnLanding's column; StopOnLanding does not read the C it is
; given. Exit: X kept; no caller reads more.
LandThenSubstate0D5E:
.a8
.i8
    lda #$0A
    CALL VecStopOnLanding
    bcc @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ListThenState3_0D5E 71:CB21
; WHAT IT DOES: Faces the player and plays the list at offset 6 (StepFramesFacingPlayerE); when it ends, restarts
; the animation in state 3, substate 0 (Stage 08's overlay).
; HOW: A call, then four stores.
; Entry: X the object. Exit: X kept; no caller reads more.
ListThenState3_0D5E:
.a8
.i8
    ldy #$06
    CALL StepFramesFacingPlayerE
    bne @at0
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original BurstIntoSixKind42_0D5E 71:CB37
; WHAT IT DOES: Starts up to six objects of kind $42 at the object's place in free slots from $30, each facing as
; it does with OBJ_WORK_D, OBJ_WORK_E and X and Y speeds from its own record; then clears the object (Stage 08's
; overlay).
; HOW: A loop of FindFreeSlotFrom30 and StartObjectAtPlace with the count in zHitSlot and X in zRichterObject;
; eight-byte records by eight times the count; ClearObject.
; 16-BIT: OBJ_VX, OBJ_VY as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes BurstIntoSixKind42_0D5ERecords 71:CB82 48
BurstIntoSixKind42_0D5E:
.a8
.i8
    CLY_KEEP
@at1:
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$42
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    stx <zClimbStepBefore
    lda <zBurstCount
    asl a
    asl a
    asl a
    tax
    lda BurstIntoSixKind42_0D5ERecords,x
    sta OBJ_WORK_D,y
    lda BurstIntoSixKind42_0D5ERecords+1,x
    sta OBJ_WORK_E,y
    phy
    tya
    asl a
    tay
    rep #$20
    .a16
    lda BurstIntoSixKind42_0D5ERecords+2,x
    xba
    sta OBJ_VX,y
    lda BurstIntoSixKind42_0D5ERecords+4,x
    xba
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    ldx <zClimbStepBefore
    ldy <zBurstCount
    iny
    cpy #$06
    bcc @at1
@at0:
    JUMP VecClearObject

; @original FlyArcThenKind9B0D5E 71:CC1C
; WHAT IT DOES: In state 0 starts the object, turning its X speed round when it is left of the player; then counts
; OBJ_WORK_E down to become kind $9B in state 0, and meanwhile plays the frame list OBJ_WORK_D picks and moves
; under gravity (Stage 08's overlay).
; HOW: LoadObjectRecord, SideOfPlayer, NegateVelocityX; DEC, a word table read, StepObjectFrames,
; ApplyGravityUnlimited, ApplyVelocity.
; 16-BIT: zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc ptrs FlyArcThenKind9B0D5ELists 71:CC55 4
FlyArcThenKind9B0D5E:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CALL VecSideOfPlayer
    and #$01
    beq @at1
    CALL VecNegateVelocityX
@at1:
    rts
@at0:
    dec OBJ_WORK_E,x
    bne @at2
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
@at2:
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda FlyArcThenKind9B0D5ELists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original State5WhenStruck0D5E 71:CC81
; WHAT IT DOES: When a player attack hits this frame (HitAttackFlags bits 0 and 1) or the object has been hit 5
; times, and it is in a state below 5, plays sound $16 if on the first screen, turns its hit box off and restarts
; it in state 5, substate 0 with OBJ_WORK_C 0 (Stage 08's overlay).
; HOW: Two tests, a compare of the state, SoundIfOnFirstScreen, stores.
; Entry: X the object; Y as the caller set it, which SoundIfOnFirstScreen keeps. Exit: X kept;
; ActByStateAfterStruckCheck0D5E reads only X.
State5WhenStruck0D5E:
.a8
.i8
    lda HitAttackFlags
    and #$03
    bne @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at1
@at0:
    lda OBJ_STATE,x
    cmp #$05
    bcs @at1
    lda #$16
    CALL VecSoundIfOnFirstScreen
    stz OBJ_HITBOX_ON,x
    stz OBJ_WORK_C,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original WakeWhenPlayerNear0D5E 71:CCC9
; WHAT IT DOES: Falls and lands with probe height 8; once the player is within $60 pixels along X and $20 along Y,
; steps the state on and, unless OBJ_START_ARG bit 4 is set, plays sound $17 if on the first screen (Stage 08's
; overlay).
; HOW: StopOnLanding, DistanceXToPlayer and DistanceYToPlayer with compares, SoundIfOnFirstScreen.
; Entry: X the object; Y as the caller set it, StopOnLanding's column; StopOnLanding does not read the C it is
; given. Exit: X kept; no caller reads more.
WakeWhenPlayerNear0D5E:
.a8
.i8
    lda #$08
    CALL VecStopOnLanding
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs @at0
    CALL VecDistanceYToPlayer
    cmp #$20
    bcs @at0
    inc OBJ_STATE,x
    lda OBJ_START_ARG,x
    and #$10
    bne @at0
    lda #$17
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original WalkOnFloorOrFall0D5E 71:CD60
; WHAT IT DOES: With floor under the object plays its frame list and, when the frame changes, sets the X speed from
; a table by OBJ_START_ARG's low four bits and OBJ_WORK_F and walks, turning round at walls; with no floor stops
; along X and falls with probe height 8 (Stage 08's overlay).
; HOW: ProbeTerrain request 9, StepObjectFrames, a word table read by four times the argument plus twice
; OBJ_WORK_F, BounceAtWalls; or StopOnLanding.
; 16-BIT: OBJ_VX, zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; Y the probe's column; C as the caller left it, which reaches the probe's lookup. Exit: X
; kept; its callers read only X.
; @disc bytes WalkOnFloorOrFall0D5ESpeeds 71:CDAB 16
WalkOnFloorOrFall0D5E:
.a8
.i8
    lda #$08
    sta <SpriteFlipMask
    lda #$09
    CALL VecProbeTerrain
    and #$01
    beq @at0
    rep #$20
    .a16
    lda #.loword(AnimList_71_CDB3)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at1
    lda OBJ_START_ARG,x
    and #$0F
    asl a
    asl a
    sta <zTemp00
    lda OBJ_WORK_F,x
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
    lda WalkOnFloorOrFall0D5ESpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$08
    sta <SpriteFlipMask
    CALL BounceAtWalls
@at1:
    rts
@at0:
    SLOT2X
    rep #$20
    .a16
    stz OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$08
    CALL VecStopOnLanding
    rts

; @original ListThenArm0D5E 71:CE01
; WHAT IT DOES: Sets the object's hit box from its frame (SetHitboxFromFrameRowsB). In substate 0 plays the frame
; list OBJ_START_ARG's low four bits pick; when it ends, unless a player attack with HitAttackFlags bit 0 hits this
; frame, plays sound $17 if on the first screen, turns the hit box on (2) and steps the substate on. Later
; substates run ReverseListWhenStruck0D5E (Stage 08's overlay).
; HOW: A call, a word table read, StepObjectFrames and tests.
; 16-BIT: zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc ptrs ListThenArm0D5ELists 71:CE34 2
ListThenArm0D5E:
.a8
.i8
    CALL SetHitboxFromFrameRowsB
    lda OBJ_SUBSTATE,x
    bne ReverseListWhenStruck0D5E
    lda OBJ_START_ARG,x
    and #$0F
    asl a
    tay
    rep #$20
    .a16
    lda ListThenArm0D5ELists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne ReturnOnly0D5E
    lda HitAttackFlags
    and #$01
    bne ReturnOnly0D5E
    lda #$17
    CALL VecSoundIfOnFirstScreen
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_SUBSTATE,x

; @original ReturnOnly0D5E 71:CE33
; WHAT IT DOES: Returns at once: the end the routines around it share (Stage 08's overlay).
; HOW: An RTS.
; Entry: nothing in the registers. Exit: all kept.
ReturnOnly0D5E:
.a8
.i8
    rts

; @original ReverseListWhenStruck0D5E 71:CE6A
; WHAT IT DOES: Plays the frame list OBJ_START_ARG's low four bits pick; when it ends runs
; EnterState3WithTallHitbox. When a player attack hits this frame (HitAttackFlags bits 0 and 1) or it has been hit
; 5 times, plays sound $16 if on the first screen, sets its list step to $0A less the step, turns the hit box off
; and goes back to substate 0 (Stage 08's overlay).
; HOW: A word table read, StepObjectFrames, tests, SoundIfOnFirstScreen, a subtract and stores.
; 16-BIT: zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
; @disc ptrs ReverseListWhenStruck0D5ELists 71:CE38 2
ReverseListWhenStruck0D5E:
.a8
.i8
    lda OBJ_START_ARG,x
    and #$0F
    asl a
    tay
    rep #$20
    .a16
    lda ReverseListWhenStruck0D5ELists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @s1
    JUMP EnterState3WithTallHitbox
@s1:
    lda HitAttackFlags
    and #$03
    bne @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc ReturnOnly0D5E
@at0:
    lda #$16
    CALL VecSoundIfOnFirstScreen
    lda #$0A
    sec
    sbc OBJ_ANIM_STEP,x
    sta OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_HITBOX_ON,x
    stz OBJ_SUBSTATE,x
    rts

; @original StartOrRoamNearPlayer0D5E 71:CF7E
; WHAT IT DOES: In state 0 starts the object, at X $0080, Y -$40 unless OBJ_START_ARG is negative, with OBJ_WORK_D
; $40; clears $40 bytes of four speed buffers from a place by OBJ_START_ARG, and starts seven objects of kind $50
; at its place in the slots after it, each with its index 0 to 6 in OBJ_WORK_D and the object's slot in OBJ_WORK_E.
; Later it takes the frame $80 to $87 of its angle OBJ_WORK_D, moves at speed $100 at that angle, and turns toward
; a point near the player (TurnTowardPlayerOffset0D5F) chosen at random from eight for a random $40 to $5F frames
; (Stage 08's overlay).
; HOW: LoadObjectRecord, a clearing loop, a loop of ClearObjectInY and StartObjectAtPlace; NextRandom twice,
; SetVelocityFromAngle, ApplyVelocity, then falls into the next routine.
; 16-BIT: OBJ_X, OBJ_Y, zTemp00 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; D as the caller left it. Exit: X kept; RoamAndKeepSpeedHistory0D5E reads only X.
; StartOrRoamNearPlayer0D5ESpeedXHi is RAM the stage writes (state name Stage08SpeedXHi+0): not a table.
; StartOrRoamNearPlayer0D5ESpeedXLo is RAM the stage writes (state name Stage08SpeedXLo+0): not a table.
; StartOrRoamNearPlayer0D5ESpeedYHi is RAM the stage writes (state name Stage08SpeedYHi+0): not a table.
; StartOrRoamNearPlayer0D5ESpeedYLo is RAM the stage writes (state name Stage08SpeedYLo+0): not a table.
; @disc bytes StartOrRoamNearPlayer0D5EBases 71:CF7C 16
StartOrRoamNearPlayer0D5E:
.a8
.i8
    lda OBJ_STATE,x
    beq @lb11
    jmp @at0
@lb11:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    bmi @at1
    SLOT2X
    rep #$20
    .a16
    lda #$0080
    sta OBJ_X,x
    lda #$FFC0
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
@at1:
    lda OBJ_START_ARG,x
    and #$7F
    sta OBJ_START_ARG,x
    lda #$40
    sta OBJ_WORK_D,x
    lda #$40
    sta <zTemp00
    ldy OBJ_START_ARG,x
    lda StartOrRoamNearPlayer0D5EBases,y
    sec
    sbc #$3F
    tay
    CLA_KEEP
@at2:
    sta Stage08SpeedXHi,y
    sta Stage08SpeedXLo,y
    sta Stage08SpeedYHi,y
    sta Stage08SpeedYLo,y
    iny
    dec <zTemp00
    bne @at2
    txa
    tay
    iny
    lda #$07
    sta <zTemp00
    stz <zTemp01
@at3:
    CALL VecClearObjectInY
    lda #$50
    CALL VecStartObjectAtPlace
    lda <zTemp01
    sta OBJ_WORK_D,y
    txa
    sta OBJ_WORK_E,y
    iny
    inc <zTemp01
    dec <zTemp00
    bne @at3
    rts
@at0:
    lda OBJ_WORK_D,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc #$80
    sta OBJ_FRAME,x
    lda OBJ_WORK_H,x
    bne @at4
    CALL VecNextRandom
    and #$1F
    clc
    adc #$40
    sta OBJ_WORK_H,x
    CALL VecNextRandom
    and #$07
    sta OBJ_WORK_G,x
@at4:
    dec OBJ_WORK_H,x
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_G,x
    asl a
    asl a

; @original TurnTowardPlayerOffset0D5F 71:D02B
; WHAT IT DOES: Turns the object's angle OBJ_WORK_D by 1 toward the player's place plus an offset from a table
; (Stage 08's overlay).
; HOW: Two 16-bit adds into zTemp08-0B, AngleToPoint, TurnAngleToward.
; 16-BIT: OBJ_X, OBJ_Y, zTemp08, zTemp0A as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; A four times the offset's index. Exit: X kept; no caller reads more.
; @disc bytes TurnTowardPlayerOffset0D5FOffsets 71:D063 16
TurnTowardPlayerOffset0D5F:
.a8
.i8
    tay
    rep #$20
    .a16
    lda OBJ_X
    clc
    adc TurnTowardPlayerOffset0D5FOffsets,y
    sta <zTemp08
    lda OBJ_Y
    clc
    adc TurnTowardPlayerOffset0D5FOffsets+2,y
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    sta <zTemp02
    lda #$01
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    rts

; @original MoveByOwnerBuffers0D5F 71:D09B
; WHAT IT DOES: While the slot in OBJ_WORK_E holds kind $4F, moves the object by the X and Y speeds kept in four
; buffers at a place by that slot's OBJ_START_ARG and its own OBJ_WORK_D; otherwise sets OBJ_WORK_F to four times
; OBJ_WORK_D plus $10, turns its hit box off and steps its state on (Stage 08's overlay).
; HOW: A kind compare, table reads for the index, four buffer reads, ApplyVelocity.
; 16-BIT: OBJ_VX, OBJ_VY as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
; MoveByOwnerBuffers0D5FSpeedXHi is RAM the stage writes (state name Stage08SpeedXHi+0): not a table.
; MoveByOwnerBuffers0D5FSpeedXLo is RAM the stage writes (state name Stage08SpeedXLo+0): not a table.
; MoveByOwnerBuffers0D5FSpeedYHi is RAM the stage writes (state name Stage08SpeedYHi+0): not a table.
; MoveByOwnerBuffers0D5FSpeedYLo is RAM the stage writes (state name Stage08SpeedYLo+0): not a table.
; @disc bytes MoveByOwnerBuffers0D5FBases 71:CF7C 16
; @disc bytes MoveByOwnerBuffers0D5FDelays 71:D0E8 8
MoveByOwnerBuffers0D5F:
.a8
.i8
    ldy OBJ_WORK_E,x
    lda OBJ_KIND,y
    cmp #$4F
    beq @at0
    lda OBJ_WORK_D,x
    asl a
    asl a
    clc
    adc #$10
    sta OBJ_WORK_F,x
    stz OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
    rts
@at0:
    lda OBJ_START_ARG,y
    tay
    lda MoveByOwnerBuffers0D5FBases,y
    sec
    sbc #$3F
    sta <zTemp00
    ldy OBJ_WORK_D,x
    lda MoveByOwnerBuffers0D5FDelays,y
    clc
    adc <zTemp00
    tay
    phx
    txa
    asl a
    tax
    lda Stage08SpeedXHi,y
    xba
    lda Stage08SpeedXLo,y
    rep #$20
    .a16
    sta OBJ_VX,x
    sep #$20
    .a8
    lda Stage08SpeedYHi,y
    xba
    lda Stage08SpeedYLo,y
    rep #$20
    .a16
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    JUMP VecApplyVelocity

; @original CountThenKind9B0D5F 71:D0EF
; WHAT IT DOES: Counts OBJ_WORK_F down; at zero plays sound $11 and turns the object into kind $9B in state 0
; (Stage 08's overlay).
; HOW: DEC, SoundCommand, two stores.
; Entry: X the object; Y as the caller left it, which SoundCommand keeps. Exit: X kept; no caller reads more.
CountThenKind9B0D5F:
.a8
.i8
    dec OBJ_WORK_F,x
    bne @at0
    lda #$11
    CALL VecSoundCommand
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
@at0:
    rts

; @original SpawnKind4FOnTimer0D5F 71:D102
; WHAT IT DOES: In state 0 starts the object; then counts the 16-bit OBJ_WORK_D-E down. At zero, starts an object
; of kind $4F at its place in slot $20, OBJ_START_ARG 0, when slots $20 and $27 are empty, or with OBJ_START_ARG 0
; in slot $28, argument 1, when $28 and $2F are; then waits again by a table. With no group free it waits a shorter
; time by another table (Stage 08's overlay).
; HOW: A 16-bit DEC, ORs of two kinds, ClearObjectInY and StartObjectAtPlace, word tables by twice OBJ_START_ARG.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
; @disc bytes SpawnKind4FOnTimer0D5FWaits 71:D172 4
; @disc bytes SpawnKind4FOnTimer0D5FRetries 71:D176 4
SpawnKind4FOnTimer0D5F:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    beq @at1
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
    rts
@at1:
    stz <zTemp00
    ldy #$20
    lda OBJ_KIND,y
    ora OBJ_KIND+7,y
    beq @at2
    lda OBJ_START_ARG,x
    bne @at3
    inc <zTemp00
    ldy #$28
    lda OBJ_KIND,y
    ora OBJ_KIND+7,y
    beq @at2
@at3:
    lda OBJ_START_ARG,x
    asl a
    tay
    lda SpawnKind4FOnTimer0D5FRetries,y
    sta OBJ_WORK_E,x
    lda SpawnKind4FOnTimer0D5FRetries+1,y
    sta OBJ_WORK_D,x
    rts
@at2:
    CALL VecClearObjectInY
    lda #$4F
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_START_ARG,y
    lda OBJ_START_ARG,x
    asl a
    tay
    lda SpawnKind4FOnTimer0D5FWaits,y
    sta OBJ_WORK_E,x
    lda SpawnKind4FOnTimer0D5FWaits+1,y
    sta OBJ_WORK_D,x
    rts

; @original FallWithLowerProbe0D5F 71:D1FD
; WHAT IT DOES: Outside state 0, and while its Y high byte is 0, the object falls under gravity and stops on the
; floor (probe request 9, height $0C) with its Y taken $10 times OBJ_START_ARG lower for the probe (Stage 08's
; overlay).
; HOW: A 16-bit add to Y, ApplyVelocityY, ApplyGravity, ProbeTerrain, the same subtract back.
; 16-BIT: OBJ_VY, OBJ_Y, zTemp00 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; Y the probe's column. Exit: X kept; BlockActUnlessSlowed0D5F reads only X.
FallWithLowerProbe0D5F:
.a8
.i8
    lda OBJ_STATE,x
    bne @lb10
    jmp @at0
@lb10:
    phy
    SLOT_Y2
    lda OBJ_Y+1,y
    YKEEP
    beq @lb9
    jmp @at0
@lb9:
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zTemp00
    and #$00FF
    clc
    adc OBJ_Y,y
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    CALL VecApplyVelocityY
    CALL VecApplyGravity
    lda #$0C
    sta <SpriteFlipMask
    lda #$09
    CALL VecProbeTerrain
    and #$01
    beq @at1
    SLOT2X
    rep #$20
    .a16
    stz OBJ_VY,x
    sep #$20
    .a8
    plx
@at1:
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zTemp00
    and #$00FF
    eor #$FFFF
    sec
    adc OBJ_Y,y
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
@at0:
    rts

; @original ShiftOnceByArg0D5F 71:D2CB
; WHAT IT DOES: Moves the object once by an X step a table gives by OBJ_START_ARG bit 0 and up by 16 times
; OBJ_START_ARG, then zeroes those speeds (Stage 08's overlay).
; HOW: A table read, a negated shift, ApplyVelocity, two stores.
; Entry: X the object. Exit: X kept; StartWithKind52Followers0D5F reads only X.
; @disc bytes ShiftOnceByArg0D5FSteps 71:D2EE 2
ShiftOnceByArg0D5F:
.a8
.i8
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda ShiftOnceByArg0D5FSteps,y
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    eor #$FF
    inc a
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocity
    XDBL
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    XKEEP
    rts

; @original RandomWaitDE0D5F 71:D2F0
; WHAT IT DOES: Sets OBJ_WORK_E and OBJ_WORK_D from one of four words chosen at random (Stage 08's overlay).
; HOW: NextRandom's low two bits index a word table.
; Entry: X the object. Exit: X kept; its callers read only X.
; @disc bytes RandomWaitDE0D5FWords 71:D304 16
RandomWaitDE0D5F:
.a8
.i8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    lda RandomWaitDE0D5FWords,y
    sta OBJ_WORK_E,x
    lda RandomWaitDE0D5FWords+1,y
    sta OBJ_WORK_D,x
    rts

; @original RandomWordFG0D5F 71:D30C
; WHAT IT DOES: Sets OBJ_WORK_G and OBJ_WORK_F from one of four words chosen at random (Stage 08's overlay).
; HOW: NextRandom's low two bits index a word table.
; Entry: X the object. Exit: X kept; its callers read only X.
; @disc bytes RandomWordFG0D5FWords 71:D320 16
RandomWordFG0D5F:
.a8
.i8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    lda RandomWordFG0D5FWords,y
    sta OBJ_WORK_G,x
    lda RandomWordFG0D5FWords+1,y
    sta OBJ_WORK_F,x
    rts

; @original AlternateListThenState1_0D5F 71:D389
; WHAT IT DOES: Plays one of two frame lists by OBJ_WORK_H bit 0; when it ends, steps OBJ_WORK_H on and puts the
; object in state 1 (Stage 08's overlay).
; HOW: A word table read, StepObjectFrames, INC and a store.
; 16-BIT: zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc ptrs AlternateListThenState1_0D5FLists 71:D3A8 2
AlternateListThenState1_0D5F:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$01
    asl a
    tay
    rep #$20
    .a16
    lda AlternateListThenState1_0D5FLists,y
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

; @original PickMoveWhenFacing0D5F 71:D3D8
; WHAT IT DOES: When the object's facing, flipped by OBJ_WORK_H bit 0, differs from its side of the player, goes to
; state 1; otherwise picks OBJ_WORK_I from 16 at random, OBJ_WORK_K from four for that choice at random, OBJ_WORK_J
; by OBJ_WORK_H bit 0, and steps the substate on (Stage 08's overlay).
; HOW: An EOR and SideOfPlayer, NextRandom twice and three table reads.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
; @disc bytes PickMoveWhenFacing0D5FChoices 71:D420 16
; @disc bytes PickMoveWhenFacing0D5FWorkK 71:D430 12
; @disc bytes PickMoveWhenFacing0D5FWorkJ 71:D43C 2
PickMoveWhenFacing0D5F:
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
    lda PickMoveWhenFacing0D5FChoices,y
    sta OBJ_WORK_I,x
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    and #$03
    clc
    adc <zTemp00
    tay
    lda PickMoveWhenFacing0D5FWorkK,y
    sta OBJ_WORK_K,x
    lda OBJ_WORK_H,x
    and #$01
    tay
    lda PickMoveWhenFacing0D5FWorkJ,y
    sta OBJ_WORK_J,x
    inc OBJ_SUBSTATE,x
    rts

; @original StartChildByWorkI0D5F 71:D43E
; WHAT IT DOES: Starts an object of the kind a table gives by OBJ_WORK_I at the object's place in a free slot from
; $30, with OBJ_WORK_I in its OBJ_WORK_D, the object's facing and its slot in OBJ_WORK_F, and X speed $F8, or $EE
; facing the other way when OBJ_WORK_J is set; steps the substate on. With no free slot runs BackToState1Frame0D5F
; (Stage 08's overlay).
; HOW: FindFreeSlotFrom30, a table read, StartObjectAtPlace, stores.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes StartChildByWorkI0D5FKinds 71:D480 3
StartChildByWorkI0D5F:
.a8
.i8
    CALL VecFindFreeSlotFrom30
    bcs @at0
    jmp BackToState1Frame0D5F
@at0:
    sty <zBurstCount
    ldy OBJ_WORK_I,x
    lda StartChildByWorkI0D5FKinds,y
    ldy <zBurstCount
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_I,x
    sta OBJ_WORK_D,y
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    txa
    sta OBJ_WORK_F,y
    lda OBJ_WORK_J,x
    bne @at1
    lda #$F8
    YDBL
    sta OBJ_VX+1,y
    YKEEP
    bra @at2
@at1:
    lda #$EE
    YDBL
    sta OBJ_VX+1,y
    ply
    lda OBJ_FACING_LEFT,y
    eor #$01
    sta OBJ_FACING_LEFT,y
@at2:
    inc OBJ_SUBSTATE,x
    rts

; @original PlayChosenList0D5F 71:D483
; WHAT IT DOES: Plays the frame list at twice OBJ_WORK_I plus OBJ_WORK_J in a table; when it ends steps the
; substate on (Stage 08's overlay).
; HOW: A word table read, StepObjectFrames, INC.
; 16-BIT: zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
; @disc ptrs PlayChosenList0D5FLists 71:D49F 6
PlayChosenList0D5F:
.a8
.i8
    lda OBJ_WORK_I,x
    asl a
    clc
    adc OBJ_WORK_J,x
    tay
    rep #$20
    .a16
    lda PlayChosenList0D5FLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original BackToState1Frame0D5F 71:D4D0
; WHAT IT DOES: Puts the object in state 1 with frame $8A, or $8D when OBJ_WORK_J is set (Stage 08's overlay).
; HOW: Stores and a test.
; Entry: X the object. Exit: X kept; no caller reads more.
BackToState1Frame0D5F:
.a8
.i8
    lda #$01
    sta OBJ_STATE,x
    lda #$8A
    sta OBJ_FRAME,x
    lda OBJ_WORK_J,x
    beq @at0
    lda #$8D
    sta OBJ_FRAME,x
@at0:
    rts

; @original RenumberKind52ThenClear0D5F 71:D4E5
; WHAT IT DOES: Plays one of two frame lists by OBJ_WORK_H bit 0; when it ends, numbers the objects of kind $52 in
; a state below 4 from slot OBJ_WORK_M to OBJ_WORK_N in their OBJ_START_ARG, gives each the first one's slot in
; OBJ_WORK_M, and clears the object (Stage 08's overlay).
; HOW: A word table read, StepObjectFrames, a loop over the slots with the count in zTemp00, ClearObject.
; 16-BIT: zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc ptrs RenumberKind52ThenClear0D5FLists 71:D530 2
RenumberKind52ThenClear0D5F:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$01
    asl a
    tay
    rep #$20
    .a16
    lda RenumberKind52ThenClear0D5FLists,y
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
@at3:
    lda OBJ_KIND,y
    cmp #$52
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
    bcc @at3
    CALL VecClearObject
@at0:
    rts

; @original StartWithKind55AndSpeed0D5F 71:D562
; WHAT IT DOES: Starts the object with OBJ_WORK_E $28, moves it once along X (its speed turned round when facing
; left), sets its X and Y speeds from a record by OBJ_WORK_D and its facing, and starts an object of kind $55 at
; its place in a free slot from $50 with its OBJ_WORK_F (Stage 08's overlay).
; HOW: LoadObjectRecord, NegateVelocityX, ApplyVelocityX, a read of four-byte records by eight times OBJ_WORK_D
; plus four times the facing, FindFreeSlotFrom50, StartObjectAtPlace.
; 16-BIT: OBJ_VX, OBJ_VY as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
; @disc bytes StartWithKind55AndSpeed0D5FSpeeds 71:D5AF 16
StartWithKind55AndSpeed0D5F:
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
    lda StartWithKind55AndSpeed0D5FSpeeds,y
    sta OBJ_VX,x
    lda StartWithKind55AndSpeed0D5FSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecFindFreeSlotFrom50
    bcc @at1
    lda #$55
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_F,x
    sta OBJ_WORK_F,y
@at1:
    rts

; @original CountThenArm0D5F 71:D5BF
; WHAT IT DOES: Counts OBJ_WORK_E down; at zero plays sound $25, turns the hit box on (2), restarts the animation
; and steps the state on; then keeps the Y of the slot in OBJ_WORK_F (KeepYOfWorkFSlot0D5F) (Stage 08's overlay).
; HOW: DEC, SoundCommand, stores, then the piece.
; Entry: X the object; Y as the caller left it, which SoundCommand keeps. Exit: X kept; no caller reads more.
CountThenArm0D5F:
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
    jmp KeepYOfWorkFSlot0D5F

; @original KeepYOfWorkFSlot0D5F 71:D5DA
; WHAT IT DOES: Puts the object at the Y of the slot in OBJ_WORK_F, and clears it once that slot is in state 4
; (Stage 08's overlay).
; HOW: A copy of the Y low byte, a compare, ClearObject.
; Entry: X the object. Exit: X kept; no caller reads more.
KeepYOfWorkFSlot0D5F:
.a8
.i8
    ldy OBJ_WORK_F,x
    phy
    tya
    asl a
    tay
    lda OBJ_Y,y
    YKEEP
    phy
    SLOT_Y2
    sta OBJ_Y,y
    ply
    lda OBJ_STATE,y
    cmp #$04
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original FlyListByWorkD0D5F 71:D5EE
; WHAT IT DOES: Plays the frame list OBJ_WORK_D picks and moves the object by its speed; with OBJ_WORK_D 1 it gains
; $18 of Y speed a frame (Stage 08's overlay).
; HOW: A word table read, StepObjectFrames, ApplyVelocity, a 16-bit add.
; 16-BIT: OBJ_VY, zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
; @disc ptrs FlyListByWorkD0D5FLists 71:D61C 2
FlyListByWorkD0D5F:
.a8
.i8
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda FlyListByWorkD0D5FLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    lda OBJ_WORK_D,x
    cmp #$01
    bne @at0
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0018
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
@at0:
    rts

; @original StartWithKind55Step0D5F 71:D648
; WHAT IT DOES: Starts the object with OBJ_WORK_E $40, moves it once along X (its speed turned round when facing
; left), starts an object of kind $55 at its place in a free slot from $50 with OBJ_WORK_D 1 and its OBJ_WORK_F,
; then moves it once more by an X step for its facing (Stage 08's overlay).
; HOW: LoadObjectRecord, NegateVelocityX, ApplyVelocityX, FindFreeSlotFrom50, StartObjectAtPlace, a table read by
; the facing, ApplyVelocityX.
; Entry: X the object. Exit: X kept; ActThenKeepYOfSlot0D5F reads only X.
; @disc bytes StartWithKind55Step0D5FSteps 71:D67D 2
StartWithKind55Step0D5F:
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
    lda #$55
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_D,y
    lda OBJ_WORK_F,x
    sta OBJ_WORK_F,y
@at1:
    ldy OBJ_FACING_LEFT,x
    lda StartWithKind55Step0D5FSteps,y
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    YKEEP
    CALL VecApplyVelocityX
    rts

; @original AnimateHitBoxForCount0D5F 71:D697
; WHAT IT DOES: Plays the object's frame list, gives it its frame's hit box (HitBoxByFrame0D5F), and counts
; OBJ_WORK_E down, clearing the object at zero (Stage 08's overlay).
; HOW: StepObjectFrames, a call, DEC, ClearObject.
; 16-BIT: zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; ActThenKeepYOfSlot0D5F reads only X.
AnimateHitBoxForCount0D5F:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_D6AE)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL HitBoxByFrame0D5F
    dec OBJ_WORK_E,x
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original AnimateFollowingYForCount0D5F 71:D70F
; WHAT IT DOES: In state 0 starts the object with sprite set OBJ_WORK_D plus 3 and OBJ_WORK_E $28; then plays the
; frame list OBJ_WORK_D picks, counts OBJ_WORK_E down to clear it, and keeps the Y of the slot in OBJ_WORK_F
; (KeepYOfWorkFSlot0D5F) (Stage 08's overlay).
; HOW: LoadObjectRecord, an add; a word table read, StepObjectFrames, DEC, then the piece.
; 16-BIT: zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object; D as the caller left it. Exit: X kept; no caller reads more.
; @disc ptrs AnimateFollowingYForCount0D5FLists 71:D743 2
AnimateFollowingYForCount0D5F:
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
    lda AnimateFollowingYForCount0D5FLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @at1
    JUMP VecClearObject
@at1:
    jmp KeepYOfWorkFSlot0D5F

; @original RideAboveOwner0D60 71:D938
; WHAT IT DOES: In state 0 starts the object with frame 0, not cleared far off screen when OBJ_START_ARG is
; negative, and item 2 in its hit reaction. Later it plays its frame list and follows the slot in OBJ_WORK_D: on
; kind $C5 it sits $17 above that slot's place, facing left when that slot's X speed is negative unless the slot is
; in state 2; on kind $BF it sits $17 above that slot's place plus its hit box offset; on any other kind it is
; cleared (Stage 08's overlay).
; HOW: LoadObjectRecord and ORs; StepObjectFrames, kind compares, 16-bit copies and subtracts.
; 16-BIT: OBJ_VX, OBJ_X, OBJ_Y, zTemp00, zTemp02, zTemp10 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more.
RideAboveOwner0D60:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    stz OBJ_FRAME,x
    lda OBJ_START_ARG,x
    bpl @at1
    lda OBJ_LOOP_FLAGS,x
    ora #$02
    sta OBJ_LOOP_FLAGS,x
@at1:
    lda OBJ_HIT_REACTION,x
    and #$E3
    ora #$08
    sta OBJ_HIT_REACTION,x
    jmp @at2
@at0:
    rep #$20
    .a16
    lda #.loword(AnimList_71_D9F0)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    ldy OBJ_WORK_D,x
    lda OBJ_KIND,y
    cmp #$C5
    beq @at3
    cmp #$BF
    bne @lb7
    jmp @at4
@lb7:
    JUMP VecClearObject
@at3:
    phx
    phy
    tya
    asl a
    tay
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X,y
    sta OBJ_X,x
    lda OBJ_Y,y
    sec
    sbc #$0017
    sta OBJ_Y,x
    sep #$20
    .a8
    ply
    plx
    lda OBJ_STATE,y
    cmp #$02
    beq @at5
@at2:
    stz OBJ_FACING_LEFT,x
    phy
    tya
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    sep #$20
    .a8
    ply
    bpl @at5
    inc OBJ_FACING_LEFT,x
@at5:
    rts
@at4:
    rep #$20
    .a16
    lda OBJ_HITBOX_DX,y
    and #$00FF
    cmp #$0080
    bcc @dxok
    ora #$FF00
@dxok:
    sta <zTemp00
    lda OBJ_HITBOX_DY,y
    and #$00FF
    cmp #$0080
    bcc @dyok
    ora #$FF00
@dyok:
    sta <zTemp02
    sep #$20
    .a8
    phx
    phy
    tya
    asl a
    tay
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X,y
    clc
    adc <zTemp00
    sta OBJ_X,x
    lda OBJ_Y,y
    clc
    adc <zTemp02
    sec
    sbc #$0017
    sta OBJ_Y,x
    sep #$20
    .a8
    ply
    plx
    rts

; @original CarryPlayerByHeightTable0D60 71:DB23
; WHAT IT DOES: Is a block $17 wide whose height above $16 a table gives by the player's X distance less 6, from 0
; to $0F; when the player stands on it, sets bits 0, 4 and 5 of zPlayerPush and gives the player its Y speed and
; one and a half times its X speed as the push (Stage 08's overlay).
; HOW: DistanceXToPlayer clamped, a table read, ContactWithPlayer, then the speeds copied and halved with LSR and
; ROR.
; 16-BIT: OBJ_VX, OBJ_VY, zPushXLo, zPushYLo as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; its callers read only X. The PHP and PLP keep the C of the ASL (the speed's
; sign) across the ROR, into the ADC: the C has it as sign.
; @disc bytes CarryPlayerByHeightTable0D60Heights 71:DB74 16
CarryPlayerByHeightTable0D60:
.a8
.i8
    CALL VecDistanceXToPlayer
    sec
    sbc #$06
    bcc @at0
    cmp #$10
    bcc @at1
    lda #$0F
    bra @at1
@at0:
    CLA_KEEP
@at1:
    tay
    lda CarryPlayerByHeightTable0D60Heights,y
    clc
    adc #$16
    sta <zTemp09
    lda #$17
    sta <zTemp08
    CALL ContactWithPlayer
    bcc @at2
    lda <zPlayerPush
    ora #$31
    sta <zPlayerPush
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sta <zPushYLo
    lda OBJ_VX,y
    cmp #$8000
    ror a
    clc
    adc OBJ_VX,y
    sta <zPushXLo
    sep #$20
    .a8
    ply
@at2:
    rts

; @original StartDrifting0D60 71:DB84
; WHAT IT DOES: Starts the object in state 1 with X speed $40, turned round when OBJ_START_ARG bit 0 is set; with
; OBJ_START_ARG negative it is not cleared far off screen and starts in state 2, or 1 when OBJ_WORK_H is set (Stage
; 08's overlay).
; HOW: LoadObjectRecord, INC, an OR of OBJ_LOOP_FLAGS, NegateVelocityX.
; Entry: X the object. Exit: X kept; no caller reads more.
StartDrifting0D60:
.a8
.i8
    CALL VecLoadObjectRecord
    inc OBJ_STATE,x
    lda OBJ_START_ARG,x
    bpl @at0
    lda OBJ_LOOP_FLAGS,x
    ora #$02
    sta OBJ_LOOP_FLAGS,x
    inc OBJ_STATE,x
    lda OBJ_WORK_H,x
    beq @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    lda #$40
    phy
    SLOT_Y2
    sta OBJ_VX,y
    ply
    lda OBJ_START_ARG,x
    lsr a
    bcc @at1
    CALL VecNegateVelocityX
@at1:
    rts

; @original ReturnOnly0D60 71:DCFA
; WHAT IT DOES: Returns at once: the end the routines around it share (Stage 08's overlay).
; HOW: An RTS.
; Entry: nothing in the registers. Exit: all kept.
ReturnOnly0D60:
.a8
.i8
    rts

; @original SpawnKindC5WhenClear0D60 71:DCFB
; WHAT IT DOES: In state 0 starts the object and moves it 256 pixels up. Later, with zField8C 0 and no object of
; kind $C5 in slots $10 to $57 still above the screen or short of the X and Y a table gives by OBJ_START_ARG,
; starts one at its place in a free slot from $30: with OBJ_START_ARG set at X $90, Y 8 with argument 1; else at
; the X, Y and argument tables give by the scroll's Y over 8, the Y $40 above the scroll when the table's byte is
; positive. Then, except one time in four at random for the second case, starts an object of kind $2E in a free
; slot from $30 with the new slot in OBJ_WORK_D (Stage 08's overlay).
; HOW: LoadObjectRecord and DEC; a scan of the slots with compares; FindFreeSlotFrom30, StartObjectAtPlace and
; table reads by the scroll's Y shifted three bits; NextRandom.
; 16-BIT: OBJ_Y as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; no caller reads more. The PHX and PLX only keep the object across the use of X
; as the table index: the C keeps it in slot.
; @disc bytes SpawnKindC5WhenClear0D60MinX 71:DDC0 2
; @disc bytes SpawnKindC5WhenClear0D60MinY 71:DDC2 2
; @disc bytes SpawnKindC5WhenClear0D60X 71:DDC4 64
; @disc bytes SpawnKindC5WhenClear0D60YLo 71:DE05 64
; @disc bytes SpawnKindC5WhenClear0D60YHi 71:DE46 64
; @disc bytes SpawnKindC5WhenClear0D60Args 71:DE87 64
SpawnKindC5WhenClear0D60:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    XDBL
    dec OBJ_Y+1,x
    XKEEP
    rts
@at0:
    lda <zField8C
    bne ReturnOnly0D60
    ldy OBJ_START_ARG,x
    lda SpawnKindC5WhenClear0D60MinX,y
    sta <zTemp00
    lda SpawnKindC5WhenClear0D60MinY,y
    sta <zTemp01
    ldy #$10
@at2:
    lda OBJ_KIND,y
    cmp #$C5
    bne @at1
    YDBL
    lda OBJ_X+1,y
    YKEEP
    bne @at1
    YDBL
    lda OBJ_Y+1,y
    YKEEP
    bmi ReturnOnly0D60
    YDBL
    lda OBJ_Y+1,y
    YKEEP
    bne @at1
    phy
    tya
    asl a
    tay
    lda OBJ_X,y
    ply
    cmp <zTemp00
    bcs @lb6
    jmp ReturnOnly0D60
@lb6:
    phy
    tya
    asl a
    tay
    lda OBJ_Y,y
    ply
    cmp <zTemp01
    bcs @lb5
    jmp ReturnOnly0D60
@lb5:
@at1:
    iny
    cpy #$58
    bne @at2
    CALL VecFindFreeSlotFrom30
    bcs @lb4
    jmp @at3
@lb4:
    lda #$C5
    CALL VecStartObjectAtPlace
    lda OBJ_START_ARG,x
    beq @at4
    phy
    tya
    asl a
    tay
    lda #$90
    sta OBJ_X,y
    rep #$20
    .a16
    lda #$0008
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    lda #$01
    sta OBJ_START_ARG,y
    jmp @at5
@at4:
    phx
    lda ScrollYHiScreen
    sta <zTemp00
    lda ScrollY
    lsr <zTemp00
    ror a
    lsr <zTemp00
    ror a
    lsr <zTemp00
    ror a
    tax
    lda SpawnKindC5WhenClear0D60X,x
    YDBL
    sta OBJ_X,y
    ply
    lda SpawnKindC5WhenClear0D60YLo,x
    bmi @at6
    lda #$40
    sec
    sbc ScrollY
    YDBL
    sta OBJ_Y,y
    YKEEP
    lda #$00
    sbc ScrollYHiScreen
    YDBL
    sta OBJ_Y+1,y
    YKEEP
    bra @at7
@at6:
    YDBL
    sta OBJ_Y,y
    lda SpawnKindC5WhenClear0D60YHi,x
    sta OBJ_Y+1,y
    YKEEP
@at7:
    lda SpawnKindC5WhenClear0D60Args,x
    sta OBJ_START_ARG,y
    plx
    CALL VecNextRandom
    and #$03
    beq @at3
@at5:
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc @at3
    lda #$2E
    CALL VecStartObjectAtPlace
    lda <zBurstCount
    sta OBJ_WORK_D,y
@at3:
    rts

; @original LevelWordByStep0D6C 74:DAE9
; WHAT IT DOES: Sets the level word at $3EB8 (RasterWaterWanted, LevelYHi) from a table by OBJ_WORK_F's low three
; bits; when those are 0 plays sound $4E if the first byte of a second table is not 0, the index being always 0
; since the AND comes before the shifts (Stage 08's overlay).
; HOW: A word table read by twice the low bits, a test, a byte table read, SoundCommand.
; 16-BIT: RasterWaterWanted as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; its callers read only X.
; @disc bytes LevelWordByStep0D6CWords 74:DB12 64
; @disc bytes LevelWordByStep0D6CSounds 74:DB52 16
LevelWordByStep0D6C:
.a8
.i8
    lda OBJ_WORK_F,x
    and #$07
    asl a
    tay
    rep #$20
    .a16
    lda LevelWordByStep0D6CWords,y
    sta RasterWaterWanted
    sep #$20
    .a8
    lda OBJ_WORK_F,x
    and #$07
    bne @at0
    lsr a
    lsr a
    lsr a
    tay
    lda LevelWordByStep0D6CSounds,y
    beq @at0
    lda #$4E
    CALL VecSoundCommand
@at0:
    rts

; @original SpawnKind9EEvery8_0D6C 74:DB72
; WHAT IT DOES: Every eighth frame of zWaveCounter starts an object of kind $9E (SpawnKind9EScattered0D6C) (Stage
; 08's overlay).
; HOW: A TST of the counter, then falls into the next routine.
; Entry: X the object. Exit: X kept; CountUpThenRestoreScroll0D6C reads only X.
SpawnKind9EEvery8_0D6C:
.a8
.i8
    TST_KEEP $07, <zWaveCounter
    beq @lb2
    jmp ReturnOnly0D6C
@lb2:

; @original SpawnKind9EScattered0D6C 74:DB77
; WHAT IT DOES: Starts an object of kind $9E at the object's place in a free slot from $20, with the object's
; OBJ_WORK_G as its OBJ_START_ARG, sprite attributes $10 and Y $B0, moved by a random Y step of -$10 to $0F, an X
; step a table gives by its argument's low four bits and a random X step of -3 to 4; then steps OBJ_WORK_G on
; (Stage 08's overlay).
; HOW: FindFreeSlotFrom20, StartObjectAtPlace, NextRandom twice with ApplyVelocityY and ApplyVelocityX three times.
; 16-BIT: OBJ_Y as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; its callers read only X. The PHX and PLX only keep the object across the SXY
; that puts the new slot in X: the C keeps it in slot.
; @disc bytes SpawnKind9EScattered0D6CSteps 74:DD1A 32
SpawnKind9EScattered0D6C:
.a8
.i8
    CALL VecFindFreeSlotFrom20
    bcs @lb1
    jmp ReturnOnly0D6C
@lb1:
    lda #$9E
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_G,x
    sta OBJ_START_ARG,y
    phx
    SXY_KEEP
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    SLOT2X
    rep #$20
    .a16
    lda #$00B0
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    phy
    SLOT_Y2
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocityY
    lda OBJ_START_ARG,x
    and #$0F
    tay
    lda SpawnKind9EScattered0D6CSteps,y
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    YKEEP
    CALL VecApplyVelocityX
    CALL VecNextRandom
    and #$07
    sec
    sbc #$03
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    YKEEP
    CALL VecApplyVelocityX
    plx
    inc OBJ_WORK_G,x

; @original ReturnOnly0D6C 74:DBC5
; WHAT IT DOES: Returns at once: the end the routines around it share (Stage 08's overlay).
; HOW: An RTS.
; Entry: nothing in the registers. Exit: all kept.
ReturnOnly0D6C:
.a8
.i8
    rts

; @original CopyBlockToVram0D6C 74:DC01
; WHAT IT DOES: Copies the 32 bytes at $C000 plus 32 times A to VRAM as four rows of four words, from the address
; in zTemp10-11 with the rows $40 words apart, the address kept below $1000 (Stage 08's overlay).
; HOW: Shifts build the source in zTemp12 and zProductLo; ClearVdcControlHigh, then per row SelectVramWriteAddress,
; SelectVramData and four word writes counted in zMultiplierHi.
; Entry: A the block's index; zTemp10-11 the VRAM address. Exit: no caller reads a register.
; (not converted: copies the 32 bytes at $C000 + 32 * A (a block of the stage ...; see hw/stage08_calls_c.txt)

; @original FallToB0ThenArm0D6C 74:DD68
; WHAT IT DOES: Moves the object down under gravity; once its Y low byte reaches $B0 it stops there with hit box 1
; and steps its state on (Stage 08's overlay).
; HOW: ApplyGravity, ApplyVelocityY, a compare and stores.
; Entry: X the object. Exit: X kept; no caller reads more.
FallToB0ThenArm0D6C:
.a8
.i8
    CALL VecApplyGravity
    CALL VecApplyVelocityY
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y
    ply
    cmp #$B0
    bcc @at0
    lda #$B0
    phy
    SLOT_Y2
    sta OBJ_Y,y
    ply
    lda #$01
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original Kind9BAtFifthHit0D6C 74:DD83
; WHAT IT DOES: When the object has been hit exactly 5 times, starts an object of kind $9B in slot $1E at its
; place, 12 pixels left and 8 down, and steps its state on with OBJ_WORK_M 4 and OBJ_WORK_L 0 (Stage 08's overlay).
; HOW: A compare, ClearObjectInY, StartObjectAtPlace, ApplyVelocityX and ApplyVelocityY on the new slot, stores.
; Entry: X the object. Exit: X kept; no caller reads more.
Kind9BAtFifthHit0D6C:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bne @at0
    ldy #$1E
    CALL VecClearObjectInY
    lda #$9B
    CALL VecStartObjectAtPlace
    SXY_KEEP
    lda #$F4
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    YKEEP
    CALL VecApplyVelocityX
    lda #$08
    phy
    SLOT_Y2
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocityY
    SXY_KEEP
    lda #$04
    sta OBJ_WORK_M,x
    stz OBJ_WORK_L,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StartKind9EInY0D6C 74:DE0F
; WHAT IT DOES: Starts an object of kind $9E at the object's place in slot Y and moves it once by its own speeds;
; the two random numbers drawn in A beside those moves are not read (Stage 08's overlay).
; HOW: StartObjectAtPlace, NextRandom with ApplyVelocityX, NextRandom with ApplyVelocityY, on the new slot.
; Entry: X the object; Y the new slot. Exit: X and Y kept; SpawnKind9EEvery8Counts0D6C reads them.
StartKind9EInY0D6C:
.a8
.i8
    lda #$9E
    CALL VecStartObjectAtPlace
    SXY_KEEP
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$08
    CALL VecApplyVelocityX
    CALL VecNextRandom
    and #$0F
    CALL VecApplyVelocityY
    SXY_KEEP
    rts

; @original StartKind5CByWorkL0D6C 74:DE2A
; WHAT IT DOES: Starts an object of kind $5C at the object's place in a free slot from $20 and moves it once by the
; X and Y steps a table gives by OBJ_WORK_L (Stage 08's overlay).
; HOW: FindFreeSlotFrom20, StartObjectAtPlace, a pair read by twice OBJ_WORK_L, ApplyVelocityX and ApplyVelocityY.
; Entry: X the object. Exit: C set when an object was started (returned); Y its slot; X kept.
; StartKind5CRowsThenMask0D6C reads only C and X. The PHY and PLY only keep the new slot across the table reads.
; @disc bytes StartKind5CByWorkL0D6CSteps 74:DE59 32
StartKind5CByWorkL0D6C:
.a8
.i8
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$5C
    CALL VecStartObjectAtPlace
    phy
    lda OBJ_WORK_L,x
    asl a
    tay
    lda StartKind5CByWorkL0D6CSteps,y
    sta <zTemp00
    lda StartKind5CByWorkL0D6CSteps+1,y
    sta <zTemp01
    ply
    SXY_KEEP
    lda <zTemp00
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    YKEEP
    CALL VecApplyVelocityX
    lda <zTemp01
    phy
    SLOT_Y2
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocityY
    SXY_KEEP
    sec
@at0:
    rts

; @original MaskTilesByRecord0D6C 74:DEE6
; WHAT IT DOES: Takes the five-byte record OBJ_WORK_L picks and masks VRAM words at $3F00 plus its first byte
; (MaskVramWords0D6C) with its second byte, then its third, and its third again unless that is $FF (Stage 08's
; overlay).
; HOW: Five times OBJ_WORK_L indexes the records; three calls with zTemp08, zTemp09 $3F and zTemp0F set.
; 16-BIT: zTemp08 as native words in rep/sep runs (the 8-bit byte accesses left are halves the original uses alone); A, N, Z and C after a run are read by no one (Exit line), so none is reproduced.
; Entry: X the object. Exit: X kept; StartKind5CRowsThenMask0D6C reads no register after it. The PHY and PLY only
; keep the record's index across MaskVramWords0D6C.
; @disc bytes MaskTilesByRecord0D6CRecords 74:DF83 125
MaskTilesByRecord0D6C:
.a8
.i8
    lda OBJ_WORK_L,x
    sta <zTemp00
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    rep #$20
    .a16
    lda MaskTilesByRecord0D6CRecords,y
    and #$00FF
    ora #$3F00
    sta <zTemp08
    sep #$20
    .a8
    lda MaskTilesByRecord0D6CRecords+1,y
    sta <zTemp0F
    phy
    CALL MaskVramWords0D6C
    ply
    lda MaskTilesByRecord0D6CRecords+2,y
    sta <zTemp0F
    phy
    CALL MaskVramWords0D6C
    ply
    lda MaskTilesByRecord0D6CRecords+2,y
    sta <zTemp0F
    cmp #$FF
    beq @s2
    JUMP MaskVramWords0D6C
@s2:
    rts

; @original MaskVramWords0D6C 74:DF18
; WHAT IT DOES: ANDs four VRAM words, $10 apart from zTemp09-08 plus zTemp0F's high four bits, with the low and
; high mask bytes zTemp0F's low four bits pick (Stage 08's overlay).
; HOW: A loop of SelectVramReadAddress, SelectVramWriteAddress and SelectVramData with a read, AND and write.
; Entry: zTemp08 the address low byte; zTemp09 its high byte; zTemp0F the offset and mask nibbles. Exit: no caller
; reads a register. The PHX, PHY, PLY and PLX only keep X and the mask's index across the VRAM selects, which take
; the address in X and Y: the C keeps them in locals.
; @disc bytes MaskVramWords0D6CMasksLo 74:DF6B 8
; @disc bytes MaskVramWords0D6CMasksHi 74:DF73 8
; (not converted: reads four rows of video-memory words from the address in zT...; see hw/stage08_calls_c.txt)

; AnimList_70_B987: an animation list the routines point at
; @disc bytes AnimList_70_B987 70:B987 7
; AnimList_70_B98E: an animation list the routines point at
; @disc bytes AnimList_70_B98E 70:B98E 47
; AnimList_70_BB4F: an animation list the routines point at
; @disc bytes AnimList_70_BB4F 70:BB4F 13
; AnimList_70_BBDB: an animation list the routines point at
; @disc bytes AnimList_70_BBDB 70:BBDB 9
; AnimList_70_BD3D: an animation list the routines point at
; @disc bytes AnimList_70_BD3D 70:BD3D 5
; AnimList_71_C1CE: an animation list the routines point at
; @disc bytes AnimList_71_C1CE 71:C1CE 13
; AnimList_71_C6B0: an animation list the routines point at
; @disc bytes AnimList_71_C6B0 71:C6B0 25
; AnimList_71_CA01: an animation list the routines point at
; @disc bytes AnimList_71_CA01 71:CA01 7
; AnimList_71_CA08: an animation list the routines point at
; @disc bytes AnimList_71_CA08 71:CA08 17
; AnimList_71_CA19: an animation list the routines point at
; @disc bytes AnimList_71_CA19 71:CA19 3
; AnimList_71_CA1C: an animation list the routines point at
; @disc bytes AnimList_71_CA1C 71:CA1C 3
; AnimList_71_CDB3: an animation list the routines point at
; @disc bytes AnimList_71_CDB3 71:CDB3 39
; AnimList_71_CE3C: an animation list the routines point at
; @disc bytes AnimList_71_CE3C 71:CE3C 23
; AnimList_71_CE53: an animation list the routines point at
; @disc bytes AnimList_71_CE53 71:CE53 23
; AnimList_71_CEC4: an animation list the routines point at
; @disc bytes AnimList_71_CEC4 71:CEC4 21
; AnimList_71_CED9: an animation list the routines point at
; @disc bytes AnimList_71_CED9 71:CED9 21
; AnimList_71_C4F0: an animation list the routines point at
; @disc bytes AnimList_71_C4F0 71:C4F0 13
; AnimList_71_C847: an animation list the routines point at
; @disc bytes AnimList_71_C847 71:C847 17
; AnimList_71_D6AE: an animation list the routines point at
; @disc bytes AnimList_71_D6AE 71:D6AE 35
; AnimList_71_D9F0: an animation list the routines point at
; @disc bytes AnimList_71_D9F0 71:D9F0 5
; AnimList_71_D3AC: an animation list the routines point at
; @disc bytes AnimList_71_D3AC 71:D3AC 9
; AnimList_71_D3B5: an animation list the routines point at
; @disc bytes AnimList_71_D3B5 71:D3B5 9
; AnimList_71_D4AB: an animation list the routines point at
; @disc bytes AnimList_71_D4AB 71:D4AB 5
; AnimList_71_D4B0: an animation list the routines point at
; @disc bytes AnimList_71_D4B0 71:D4B0 5
; AnimList_71_D4B5: an animation list the routines point at
; @disc bytes AnimList_71_D4B5 71:D4B5 5
; AnimList_71_D4BA: an animation list the routines point at
; @disc bytes AnimList_71_D4BA 71:D4BA 5
; AnimList_71_D534: an animation list the routines point at
; @disc bytes AnimList_71_D534 71:D534 11
; AnimList_71_D53F: an animation list the routines point at
; @disc bytes AnimList_71_D53F 71:D53F 11
; AnimList_71_D620: an animation list the routines point at
; @disc bytes AnimList_71_D620 71:D620 5
; AnimList_71_D625: an animation list the routines point at
; @disc bytes AnimList_71_D625 71:D625 5
; AnimList_71_D747: an animation list the routines point at
; @disc bytes AnimList_71_D747 71:D747 17
; AnimList_71_D758: an animation list the routines point at
; @disc bytes AnimList_71_D758 71:D758 5

; ---- jump-table targets the disassembly has no routine for (item 7 of snes/game/INTEGRATION.txt) ----
; @original NoRoutine08_B7DE 70:B7DE
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine08_B7DE:
.a8
.i8
    dec OBJ_WORK_I,x
    bne @LB7F0
    lda #$30
    sta OBJ_WORK_I,x
    lda #$01
    sta OBJ_WORK_J,x
    inc OBJ_SUBSTATE,x
@LB7F0:
    rts

; @original NoRoutine08_BBE4 70:BBE4
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine08_BBE4:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @LBBEC
    JUMP VecClearObject
@LBBEC:
    rts

