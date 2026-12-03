; Stage 5's (the overlay of sectors 093A-0940) object handlers: asm/rondo/object/stage05_objects_b.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). The words of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached through a doubled slot register put
; round the instructions that touch them (SLOT2*/YKEEP/XKEEP: A, X, Y and every flag come back as they were).

.p816
.include "state.inc"
.include "huc.inc"

.export ItemMarkThenByState093C, ProbeFromBelow093C, BySubstate093CBA73
.export TossObjectByCount093C, State1ByWorkJ093C, TableThenFollow093C
.export CountHitThenByState093C, BurstWhenHit093C, ScatterSix093C
.export BySubstate093CBF67, SpringAway093C, HalveVelocity093D
.export ChaseAndRise093D, ClampSpeedXToTwo093D, ThrowUpward093D
.export HoverNearTop093D, BecomeType9CAtListEnd093D, CountThenByState093D1BF
.export CountdownThenState4_093D, LoadRecordStartAngle40_093D, OrbitStepBack093D
.export OrbitStepForward093D, ChecksThenByState093D251, DamageToState6_093D
.export NextStateOnFrontLanding093D, WalkNearOrAttack093D, MoveTurningAtWalls093D
.export CheckGroundAhead093D, WalkFarOrRetreat093D, BySubstate093DC420
.export LandThenFrame39_093D, CountThenState2_093D, BySubstate093DC48D
.export SlashAlongList093D, LandThenWait093DC595, HopAtPlayer093D
.export LandThenState3_093D, ChecksThenByState093D7C7, FacePlayerInSomeStates093D
.export CountdownNextState093D, ChangeToType9B_093D, GrabWhenStruckOrIdle093E
.export FindNearby093E, State9WhenHit093E, SetHitBoxByFrame093E

.segment "CODE"
.a8
.i8

; @disc load stage 5
; @disc code ItemMarkThenByState093CStates 70:B853 5 map=4000:69,6000:6A,8000:6B pick=B92E:StartGroupThenThrow,B9DD:CountBothPairs,BA3E:AnimateThenState1,BA73:BySubstate093CBA73,BB9A:AnimateThenNumberGroupAndLeave
; @disc code BySubstate093CBA73Substates 70:BA85 4 map=4000:69,6000:6A,8000:6B pick=BA8D:ChooseNextMoveWhenFacingAway,BAF3:TossObjectByCount093C,BB38:AnimateThenNextStep,BB74:PhaseTimerToState1
; @disc bytes TossObjectByCount093CKinds 70:BB35 3
; @disc code CountHitThenByState093CStates 70:BE2A 7 map=4000:69,6000:6A,8000:6B pick=40D2:VecLoadObjectRecord,BEAB:StartChargeWhenPlayerNear,BF31:PickStateByPlayerDistanceB,C13E:TurnOnRandomBeatWalkB,BF67:BySubstate093CBF67,C191:WaitThenState2B,C1AF:BecomeType9CAtListEnd093D
; @disc bytes ScatterSix093CRows 70:BE93 24
; @disc code BySubstate093CBF67Substates 70:BF79 4 map=4000:69,6000:6A,8000:6B pick=BF81:SpringAway093C,C02B:AnimateMoveThenSetUpAtRandom,C055:ChaseAndRise093D,C102:HoverNearTop093D
; @disc bytes ChaseAndRise093DPulls 71:C0BC 4
; @disc code CountThenByState093D1BFStates 71:C1D4 5 map=4000:69,6000:6A,8000:6B pick=C1E9:LoadRecordStartAngle40_093D,C1F5:CountdownNextState093D,C1FE:OrbitStepBack093D,C223:OrbitStepForward093D,C248:ChangeToType9B_093D
; @disc code ChecksThenByState093D251States 71:C272 8 map=4000:69,6000:6A,8000:6B pick=C2FD:StartAndMakeNeighbour,C316:NextStateOnFrontLanding093D,C321:WalkNearOrAttack093D,C404:WalkFarOrRetreat093D,C420:BySubstate093DC420,C48D:BySubstate093DC48D,C5D4:HopAtPlayer093D,C619:BurstIntoEightPieces
; @disc code BySubstate093DC420Substates 71:C432 4 map=4000:69,6000:6A,8000:6B pick=C43A:LaunchHopByF3510,C45E:CountdownNextStepB,C467:LandThenFrame39_093D,C47C:CountThenState2_093D
; @disc code BySubstate093DC48DSubstates 71:C49F 6 map=4000:69,6000:6A,8000:6B pick=C4AB:NextPhaseAtRandom,C4D2:SlashAlongList093D,C53D:LeapAwayFromPlayerTable,C579:AnimateThenNextStepB,C595:LandThenWait093DC595,C5C3:CountdownStopThenState3
; @disc bytes SlashAlongList093DSpeeds 71:C50A 2
; @disc bytes SlashAlongList093DList 71:C50C 19
; @disc bytes LandThenWait093DC595List 71:C5BA 9
; @disc bytes HopAtPlayer093DSpeeds 71:C602 4
; @disc code ChecksThenByState093D7C7States 71:C7E8 10 map=4000:69,6000:6A,8000:6B pick=C8EB:LoadPaleEnemy093E,C8F4:WakeWhenNear093E,C914:StepThenNext093E,C939:ChooseByDistance093E,C979:PickWaitThenMove093E,C9D9:AimNearPlayer093E,CA5A:DriftToPlayer093E,CADF:BySubstate093ECADF,CD6B:BySubstate093ECD6B,CE13:DieWithSparks093E
; @disc bytes FacePlayerInSomeStates093DFaced 71:C80D 10
; @disc bytes GrabWhenStruckOrIdle093EGrabs 71:C842 10
; @disc bytes SetHitBoxByFrame093ERows 71:CF4A 23
; @disc bytes SetHitBoxByFrame093EBoxes 71:CF61 56


; @original ItemMarkThenByState093C 70:B82F
; WHAT IT DOES: Checks contact ($B85D), the flag ($B868) and the mark ($B882); touching it ends here, else clears slot 5, sets the
; hit box offset and goes to the state's handler.
; HOW: A table of handlers at $B853.
; Entry: X the object. Exit: as the handler leaves them; with the mark, X kept and no caller reads more (it ends an
; object's handler).
ItemMarkThenByState093C:
.a8
.i8
    CALL ContactWithPlayerBox14By20
    CALL EnterStateFourOnFlag
    CALL TouchesPlayerMark
    bcc ItemMarkThenByState093C_at0
    rts
ItemMarkThenByState093C_at0:
    jsr ProbeFromBelow093C
    CALL SetHitboxDxFromFrame
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ItemMarkThenByState093CStates,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original ProbeFromBelow093C 70:B8B2
; WHAT IT DOES: On the first screen past state 0: probes $10 times OBJ_START_ARG below, falling, and stops on ground there.
; HOW: Y moved down for the probe and back.
; OBJ_Y's high byte is tested for zero (8-bit); the start-argument offset (zero-extended into zTemp00-01) is added to and later taken from OBJ_Y by 16-bit add and subtract; OBJ_VY is cleared by one 16-bit STZ (X doubled, pushed and pulled back). The flags of the 16-bit add and subtract are not read (the next call or load sets them).
; Entry: X the object. Exit: X kept; ItemMarkThenByState093C reads no register after it. The probe's Y (the one this
; routine was entered with) is passed as 0; its C is the gravity's.
ProbeFromBelow093C:
.a8
.i8
    lda OBJ_STATE,x
    bne @far5
    jmp ProbeFromBelow093C_at1
@far5:
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    beq @far4
    jmp ProbeFromBelow093C_at1
@far4:
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    rep #$20
.a16
    and #$00FF
    sta <zTemp00
    clc
    adc OBJ_Y,y
    sta OBJ_Y,y
    sep #$20
.a8
    CALL VecApplyVelocityY
    CALL VecApplyGravity
    lda #$04
    sta <SpriteFlipMask
    lda #$09
    CALL VecProbeTerrain
    and #$01
    beq ProbeFromBelow093C_at0
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    stz OBJ_VY,x
    sep #$20
.a8
    plx
ProbeFromBelow093C_at0:
    txa
    asl a
    tay
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    rep #$20
.a16
    and #$00FF
    sta <zTemp00
    sec
    lda OBJ_Y,y
    sbc <zTemp00
    sta OBJ_Y,y
    sep #$20
.a8
ProbeFromBelow093C_at1:
    rts

; @original BySubstate093CBA73 70:BA73
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers at $BA85.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate093CBA73:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda BySubstate093CBA73Substates,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original TossObjectByCount093C 70:BAF3
; WHAT IT DOES: In a free slot from $30 (none: $BB85) starts the kind the table gives for OBJ_RAIN_COUNT, thrown left at -8 or,
; with OBJ_WORK_J, at -18 facing the other way; goes to the next substate.
; HOW: The count and parent kept in the new object.
; Only the high byte of the new object's OBJ_VX is set (the low byte stays): 8-bit store, that slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
TossObjectByCount093C:
.a8
.i8
    CALL VecFindFreeSlotFrom30
    bcs TossObjectByCount093C_at0
    jmp State1ByWorkJ093C
TossObjectByCount093C_at0:
    sty <zBurstCount
    ldy OBJ_WORK_I,x
    lda TossObjectByCount093CKinds,y
    ldy <zBurstCount
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_I,x
    sta OBJ_WORK_D,y
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    txa
    sta OBJ_WORK_F,y
    lda OBJ_WORK_J,x
    bne TossObjectByCount093C_at1
    phx
    tya
    asl a
    tax
    lda #$F8
    sta OBJ_VX+1,x
    plx
    bra TossObjectByCount093C_at2
TossObjectByCount093C_at1:
    phx
    tya
    asl a
    tax
    lda #$EE
    sta OBJ_VX+1,x
    plx
    lda OBJ_FACING_LEFT,y
    eor #$01
    sta OBJ_FACING_LEFT,y
TossObjectByCount093C_at2:
    inc OBJ_SUBSTATE,x
    rts

; @original State1ByWorkJ093C 70:BB85
; WHAT IT DOES: State 1 with frame 1, or 4 with OBJ_WORK_J.
; HOW: Stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
State1ByWorkJ093C:
.a8
.i8
    lda #$01
    sta OBJ_STATE,x
    lda #$01
    sta OBJ_FRAME,x
    lda OBJ_WORK_J,x
    beq State1ByWorkJ093C_at0
    lda #$04
    sta OBJ_FRAME,x
State1ByWorkJ093C_at0:
    rts

; @original TableThenFollow093C 70:BCDF
; WHAT IT DOES: Dispatches by state ($BCE5) and follows the parent ($BC8F).
; HOW: Two routines.
; Entry: X the object. Exit: as FollowParentYAndLeave (a tail jump); no caller reads more (it ends an object's handler).
TableThenFollow093C:
.a8
.i8
    CALL JumpByStateTable093C4E5
    JUMP FollowParentYAndLeave

; @original CountHitThenByState093C 70:BE12
; WHAT IT DOES: Counts OBJ_FALL_LO, bursts when hit ($BE38) and goes to the state's handler.
; HOW: A table of handlers at $BE2A.
; Entry: X the object. Exit: as the handler leaves them.
CountHitThenByState093C:
.a8
.i8
    inc OBJ_WORK_H,x
    jsr BurstWhenHit093C
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda CountHitThenByState093CStates,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original BurstWhenHit093C 70:BE38
; WHAT IT DOES: A hit outside state 6 sounds $93, bursts ($BE5D) and goes to state 6 without a hit box.
; HOW: A call and stores.
; Entry: X the object. Exit: X kept; CountHitThenByState093C reads no register after it. Y at SoundCommand is passed
; as 0: it only pushes and pulls it back, and ScatterSix093C clears Y first (Jeff, 2026-11-28).
BurstWhenHit093C:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    beq BurstWhenHit093C_at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq BurstWhenHit093C_at0
    lda #$93
    CALL VecSoundCommand
    jsr ScatterSix093C
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$06
    sta OBJ_STATE,x
BurstWhenHit093C_at0:
    rts

; @original ScatterSix093C 70:BE5D
; WHAT IT DOES: Starts up to six kind $2B pieces in free slots, each with the row's waits and speeds.
; HOW: The row in zBurstCount, X kept in zClimbStepBefore.
; Only the high bytes of the new piece's OBJ_VX and OBJ_VY are set (the low bytes stay): 8-bit stores by that slot doubled in X (X is reloaded from zClimbStepBefore afterwards).
; Entry: X the object. Exit: X kept (read back from zClimbStepBefore after each piece); BurstWhenHit093C reads no
; other register after it.
ScatterSix093C:
.a8
.i8
    CLY_KEEP
ScatterSix093C_at0:
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc ScatterSix093C_at1
    lda #$2B
    CALL VecStartObjectAtPlace
    stx <zClimbStepBefore
    lda <zBurstCount
    asl a
    asl a
    tax
    lda ScatterSix093CRows,x
    sta OBJ_WORK_D,y
    lda ScatterSix093CRows+1,x
    sta OBJ_WORK_E,y
    lda ScatterSix093CRows+3,x
    pha
    lda ScatterSix093CRows+2,x
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    pla
    sta OBJ_VY+1,x
    ldx <zClimbStepBefore
    ldy <zBurstCount
    iny
    cpy #$06
    bcc ScatterSix093C_at0
ScatterSix093C_at1:
    rts

; @original BySubstate093CBF67 70:BF67
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers at $BF79.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate093CBF67:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda BySubstate093CBF67Substates,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original SpringAway093C 70:BF81
; WHAT IT DOES: As SpringAway07DB with this stage's speeds ($BFAA) and halving ($C016).
; HOW: PlayerDistanceSum, NegateVelocityX and Y.
; Entry: X the object, C the carry PlayerDistanceSum starts from (kept through a far distance). Exit: X kept; no
; caller reads more (it ends an object's handler).
SpringAway093C:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_K,x
    CALL VecPlayerDistanceSum
    and #$0F
    sta OBJ_WORK_I,x
    CALL PickSpeedAndTurnFromTableC
    CALL VecNegateVelocityX
    CALL VecNegateVelocityY
    jsr HalveVelocity093D
    lda #$0C
    sta OBJ_WORK_D,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts

; @original HalveVelocity093D 71:C016
; WHAT IT DOES: Halves both speeds, keeping their signs.
; HOW: ASL for the sign into carry, then ROR of the high and low bytes.
; OBJ_VX and OBJ_VY are halved as words (arithmetic right: CMP #$8000 puts the sign in C, then a 16-bit ROR in memory); C at the exit is the last bit shifted out, as the original; N, Z differ and no caller reads them (X kept).
; Entry: X the object. Exit: X kept; its callers read no register after it (the original leaves C the last bit out,
; N and Z from VY low).
HalveVelocity093D:
.a8
.i8
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_VX,x
    cmp #$8000
    ror OBJ_VX,x
    lda OBJ_VY,x
    cmp #$8000
    ror OBJ_VY,x
    sep #$20
.a8
    plx
    rts

; @original ChaseAndRise093D 71:C055
; WHAT IT DOES: As ChaseAndRise07DB with this stage's clamp ($C0C0), pictures ($BEE9), throw ($C0E5) and sound ($C0F5).
; HOW: Calls and 16-bit adds.
; OBJ_VX += the table's pull word and OBJ_VY -= $0010 are 16-bit add and subtract (N from the subtract as the original, kept by SEP for BMI); OBJ_VX's sign bit is the word's bit 15 (two 16-bit ROLs); OBJ_Y is tested by its halves (high byte zero, low byte against OBJ_WORK_J): 8-bit.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundEveryFourthFrame is
; passed as 0: it goes only to SoundCommand, which pushes and pulls it back (Jeff, 2026-11-28).
ChaseAndRise093D:
.a8
.i8
    CALL VecApplyVelocity
    CALL VecSideOfPlayer
    and #$01
    sta <zTemp00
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
    adc ChaseAndRise093DPulls,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    jsr ClampSpeedXToTwo093D
    txa
    asl a
    tay
    rep #$20
.a16
    sec
    lda OBJ_VY,y
    sbc #$0010
    sta OBJ_VY,y
    sep #$20
.a8
    bmi ChaseAndRise093D_at0
    ldy #$04
    CALL StepFramesFacingPlayerC
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VX,y
    rol a
    rol a
    and #$0001
    sep #$20
.a8
    eor <zTemp00
    beq ChaseAndRise093D_at1
    lda #$20
    sta OBJ_FRAME,x
    rts
ChaseAndRise093D_at0:
    jsr ThrowUpward093D
    ldy #$04
    CALL StepFramesFacingPlayerC
    CALL SoundEveryFourthFrame
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne ChaseAndRise093D_at1
    lda OBJ_Y,y
    cmp OBJ_WORK_J,x
    bcs ChaseAndRise093D_at1
    inc OBJ_SUBSTATE,x
ChaseAndRise093D_at1:
    rts

; @original ClampSpeedXToTwo093D 71:C0C0
; WHAT IT DOES: Keeps the X speed within -2 and 2.
; HOW: Compares of the high byte.
; OBJ_VX is clamped to $0200 or $FE00 as a word: one 16-bit load (N the sign, as the original's high byte), 16-bit compares (the original compares only the high byte against 2 and $FE, which is the same test on the word's unsigned value) and 16-bit stores; both exits narrow to 8-bit before RTS. The exit's A and Z differ and no caller reads them.
; Entry: X the object. Exit: X kept; ChaseAndRise093D reads no register after it.
ClampSpeedXToTwo093D:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VX,y
    bmi ClampSpeedXToTwo093D_at1
    cmp #$0200
    bcc ClampSpeedXToTwo093D_at0
    lda #$0200
    sta OBJ_VX,y
ClampSpeedXToTwo093D_at0:
.a16
    sep #$20
.a8
    rts
ClampSpeedXToTwo093D_at1:
.a16
    cmp #$FE00
    bcs ClampSpeedXToTwo093D_at0
    lda #$FE00
    sta OBJ_VX,y
    bra ClampSpeedXToTwo093D_at0

; @original ThrowUpward093D 71:C0E5
; WHAT IT DOES: Unless already rising at -2 or less, rises at -3.
; HOW: A compare of the Y speed.
; OBJ_VY is compared with $FE00 as a word (the original compares only the high byte with $FE: the same test) and set to $FD00 by one 16-bit store; the exit narrows to 8-bit before RTS.
; Entry: X the object. Exit: X kept; ChaseAndRise093D reads no register after it.
ThrowUpward093D:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    cmp #$FE00
    bcs ThrowUpward093D_at0
    lda #$FD00
    sta OBJ_VY,y
ThrowUpward093D_at0:
.a16
    sep #$20
.a8
    rts

; @original HoverNearTop093D 71:C102
; WHAT IT DOES: As HoverNearTop07DB with this stage's pictures, sound and halving.
; HOW: HalveVelocity093D.
; OBJ_Y is tested by its halves (8-bit); OBJ_VY is tested as a word: zero (16-bit load, Z the word's, kept by SEP) and $FFFF (16-bit compare, equality: the same branch). A differs and is not read.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundEveryFourthFrame is
; passed as 0: it goes only to SoundCommand, which pushes and pulls it back (Jeff, 2026-11-28).
HoverNearTop093D:
.a8
.i8
    ldy #$04
    CALL StepFramesFacingPlayerC
    CALL SoundEveryFourthFrame
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne HoverNearTop093D_at1
    lda OBJ_Y,y
    cmp #$10
    bcc HoverNearTop093D_at0
    lda OBJ_WORK_H,x
    and #$01
    bne HoverNearTop093D_at1
    jsr HalveVelocity093D
    rep #$20
.a16
    lda OBJ_VY,y
    sep #$20
.a8
    beq HoverNearTop093D_at0
    rep #$20
.a16
    lda OBJ_VY,y
    cmp #$FFFF
    sep #$20
.a8
    bne HoverNearTop093D_at1
HoverNearTop093D_at0:
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
HoverNearTop093D_at1:
    rts

; @original BecomeType9CAtListEnd093D 71:C1AF
; WHAT IT DOES: Steps list 8 ($BEE9) and becomes kind $9C when it ends.
; HOW: StepFramesFacingPlayerC.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BecomeType9CAtListEnd093D:
.a8
.i8
    ldy #$08
    CALL StepFramesFacingPlayerC
    bne BecomeType9CAtListEnd093D_at0
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
BecomeType9CAtListEnd093D_at0:
    rts

; @original CountThenByState093D1BF 71:C1BF
; WHAT IT DOES: Counts down to state 4 ($C1DE) and goes to the state's handler.
; HOW: A table of handlers at $C1D4.
; Entry: X the object. Exit: as the handler leaves them.
CountThenByState093D1BF:
.a8
.i8
    jsr CountdownThenState4_093D
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda CountThenByState093D1BFStates,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original CountdownThenState4_093D 71:C1DE
; WHAT IT DOES: Counts OBJ_PIECE_PLACE out and goes to state 4.
; HOW: A countdown.
; Entry: X the object. Exit: X kept; CountThenByState093D1BF reads no register after it.
CountdownThenState4_093D:
.a8
.i8
    dec OBJ_WORK_E,x
    bne CountdownThenState4_093D_at0
    lda #$04
    sta OBJ_STATE,x
CountdownThenState4_093D_at0:
    rts

; @original LoadRecordStartAngle40_093D 71:C1E9
; WHAT IT DOES: Loads the record, moves, and starts the angle at $40.
; HOW: The calls in turn.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadRecordStartAngle40_093D:
.a8
.i8
    CALL VecLoadObjectRecord
    CALL VecApplyVelocity
    lda #$40
    sta OBJ_WORK_F,x
    rts

; @original OrbitStepBack093D 71:C1FE
; WHAT IT DOES: Moves along the angle at speed 1 and turns it back by 4; at $E0 starts again at $40 and goes on.
; HOW: SetVelocityFromAngle and ApplyVelocity.
; The speed $0100 (zTemp00-01) is one 16-bit store (A, N, Z differ; the next load sets A).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
OrbitStepBack093D:
.a8
.i8
    rep #$20
.a16
    lda #$0100
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_F,x
    sec
    sbc #$04
    sta OBJ_WORK_F,x
    cmp #$E0
    bne OrbitStepBack093D_at0
    lda #$40
    sta OBJ_WORK_F,x
    inc OBJ_STATE,x
OrbitStepBack093D_at0:
    rts

; @original OrbitStepForward093D 71:C223
; WHAT IT DOES: Moves along the angle at speed 1 and turns it on by 4; at $A0 starts again at $40 and goes back.
; HOW: SetVelocityFromAngle and ApplyVelocity.
; The speed $0100 (zTemp00-01) is one 16-bit store (A, N, Z differ; the next load sets A).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
OrbitStepForward093D:
.a8
.i8
    rep #$20
.a16
    lda #$0100
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_F,x
    clc
    adc #$04
    sta OBJ_WORK_F,x
    cmp #$A0
    bne OrbitStepForward093D_at0
    lda #$40
    sta OBJ_WORK_F,x
    dec OBJ_STATE,x
OrbitStepForward093D_at0:
    rts

; @original ChecksThenByState093D251 71:C251
; WHAT IT DOES: Counts, faces the player in some states, takes damage ($C29B), the flag ($C2B7) and the hit box ($C2D7), then goes
; to the state's handler.
; HOW: A table of handlers at $C272.
; Entry: X the object. Exit: as the handler leaves them.
ChecksThenByState093D251:
.a8
.i8
    inc OBJ_WORK_H,x
    CALL FaceThePlayerInSomeStates
    jsr DamageToState6_093D
    CALL EnterState7OnFlagOrYSignChange
    CALL SetHitboxFromFrameRowsIndirect
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ChecksThenByState093D251States,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original DamageToState6_093D 71:C29B
; WHAT IT DOES: With OBJ_RAIN_COUNT set and under state 6, damage that leaves zTemp00 goes to state 6.
; HOW: HitDamage0939.
; Entry: X the object. Exit: X kept; ChecksThenByState093D251 reads no register after it.
DamageToState6_093D:
.a8
.i8
    lda OBJ_WORK_I,x
    beq DamageToState6_093D_at0
    lda OBJ_STATE,x
    cmp #$06
    bcs DamageToState6_093D_at0
    CALL ObjDamage0939              ; bank 0939's HitDamage, its whole damage table (object_banks.s)
    lda <zTemp00
    beq DamageToState6_093D_at0
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
DamageToState6_093D_at0:
    rts

; @original NextStateOnFrontLanding093D 71:C316
; WHAT IT DOES: Goes to the next state on landing at the front column, height 6.
; HOW: StopOnLandingFrontColumn.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). The landing test's Y and C
; (those the handler was entered with) are passed as 0 and false.
NextStateOnFrontLanding093D:
.a8
.i8
    lda #$06
    CALL VecStopOnLandingFrontColumn
    bcc NextStateOnFrontLanding093D_at0
    inc OBJ_STATE,x
NextStateOnFrontLanding093D_at0:
    rts

; @original WalkNearOrAttack093D 71:C321
; WHAT IT DOES: Walks ($C33A with Y 0), keeps the facing, goes to state 3 within $4C and checks the ground ($C3B3).
; HOW: DistanceXToPlayer.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It goes on to
; CheckGroundAhead093D.
WalkNearOrAttack093D:
.a8
.i8
    ldy #$00
    CALL WalkWhileFrameChangesB
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$4C
    bcs WalkNearOrAttack093D_at0
    lda #$03
    sta OBJ_STATE,x
WalkNearOrAttack093D_at0:
    jmp CheckGroundAhead093D

; @original MoveTurningAtWalls093D 71:C36E
; WHAT IT DOES: Moves sideways; with no floor ahead (probe 1) or a wall ahead (probe 2), turns back and moves. Carry clear when
; it turned, set when not.
; HOW: ApplyVelocityX and two ProbeTerrain with SpriteFlipMask 6.
; OBJ_VX's sign bit (the word's bit 15 by two 16-bit ROLs) picks the probe side; A, N, Z, C differ and are set again by the loads and compares that follow.
; Entry: X the object, Y the first probe's column. Exit: true (C set) when it went on, false (C clear) when it turned;
; X kept.
MoveTurningAtWalls093D:
.a8
.i8
    CALL VecApplyVelocityX
    lda #$06
    sta <SpriteFlipMask
    lda #$01
    CALL VecProbeTerrain
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VX,y
    rol a
    rol a
    and #$0001
    eor #$0001
    tay
    sep #$20
.a8
    lda TileHit+1,y
    and #$01
    beq MoveTurningAtWalls093D_at0
    lda #$06
    sta <SpriteFlipMask
    lda #$02
    CALL VecProbeTerrain
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VX,y
    rol a
    rol a
    and #$0001
    eor #$0001
    asl a
    tay
    sep #$20
.a8

    lda TileHit,y
    ora TileHit+1,y
    and #$02
    bne MoveTurningAtWalls093D_at0
    sec
    rts
MoveTurningAtWalls093D_at0:
    CALL VecNegateVelocityX
    CALL VecApplyVelocityX
    clc
    rts

; @original CheckGroundAhead093D 71:C3B3
; WHAT IT DOES: Without solid ground below, or with a wall ahead on its side, goes to state 4; otherwise counts OBJ_WORK_D down
; to state 5.
; HOW: Two ProbeTerrain with SpriteFlipMask 6.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). The first probe's Y and C
; (those this routine was entered with) are passed as 0 and false; the second takes the first's.
CheckGroundAhead093D:
.a8
.i8
    lda #$06
    sta <SpriteFlipMask
    lda #$09
    CALL VecProbeTerrain
    lda TileHit
    and TileHit+1
    and TileHit+2
    and #$01
    beq CheckGroundAhead093D_at0
    lda #$06
    sta <SpriteFlipMask
    lda #$22
    CALL VecProbeTerrain
    lda OBJ_WORK_E,x
    asl a
    tay
    lda TileHit,y
    ora TileHit+1,y
    and #$02
    beq CheckGroundAhead093D_at1
CheckGroundAhead093D_at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
CheckGroundAhead093D_at1:
    dec OBJ_WORK_D,x
    bne CheckGroundAhead093D_at2
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
CheckGroundAhead093D_at2:
    rts

; @original WalkFarOrRetreat093D 71:C404
; WHAT IT DOES: Walks ($C33A with Y 2), keeps the facing reversed, goes to state 2 from $6C away and checks the ground.
; HOW: DistanceXToPlayer.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It goes on to
; CheckGroundAhead093D.
WalkFarOrRetreat093D:
.a8
.i8
    ldy #$02
    CALL WalkWhileFrameChangesB
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$6C
    bcc WalkFarOrRetreat093D_at0
    lda #$02
    sta OBJ_STATE,x
WalkFarOrRetreat093D_at0:
    jmp CheckGroundAhead093D

; @original BySubstate093DC420 71:C420
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers at $C432.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate093DC420:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda BySubstate093DC420Substates,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original LandThenFrame39_093D 71:C467
; WHAT IT DOES: On landing at the front column: frame $39, a wait of $C, next substate.
; HOW: StopOnLandingFrontColumn.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). The landing test's Y and C
; (those the handler was entered with) are passed as 0 and false.
LandThenFrame39_093D:
.a8
.i8
    lda #$06
    CALL VecStopOnLandingFrontColumn
    bcc LandThenFrame39_093D_at0
    lda #$0C
    sta OBJ_WORK_G,x
    lda #$39
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
LandThenFrame39_093D_at0:
    rts

; @original CountThenState2_093D 71:C47C
; WHAT IT DOES: Counts OBJ_SWOOP_SPEED_HI out and goes to state 2 from its start.
; HOW: A countdown.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountThenState2_093D:
.a8
.i8
    dec OBJ_WORK_G,x
    bne CountThenState2_093D_at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$02
    sta OBJ_STATE,x
CountThenState2_093D_at0:
    rts

; @original BySubstate093DC48D 71:C48D
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers at $C49F.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate093DC48D:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda BySubstate093DC48DSubstates,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original SlashAlongList093D 71:C4D2
; @stop C50A
; WHAT IT DOES: Steps the list at $C50C; at its end sets OBJ_RAIN_COUNT and goes to state 3. On a new frame, frame $2B sounds
; $46; moves at the frame's speed and, unless it turned back, throws ($C51F).
; HOW: MoveTurningAtWalls093D.
; The list pointer is one 16-bit store to zTemp10-11; only OBJ_VX's high byte is set (8-bit, Y doubled).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundCommand is passed
; as 0: it only pushes and pulls it back, and the LDY that follows sets Y (Jeff, 2026-11-28).
SlashAlongList093D:
.a8
.i8
    stz OBJ_WORK_I,x
    rep #$20
.a16
    lda #.loword(SlashAlongList093DList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq SlashAlongList093D_at1
    bcc SlashAlongList093D_at2
    lda OBJ_FRAME,x
    cmp #$2B
    bne SlashAlongList093D_at0
    lda #$46
    CALL VecSoundCommand
SlashAlongList093D_at0:
    ldy OBJ_WORK_E,x
    lda SlashAlongList093DSpeeds,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    jsr MoveTurningAtWalls093D
    bcc @out1
    JUMP SpawnShotFromFrame
@out1:
    rts
SlashAlongList093D_at1:
    lda #$01
    sta OBJ_WORK_I,x
    lda #$03
    sta OBJ_STATE,x
SlashAlongList093D_at2:
    rts

; @original LandThenWait093DC595 71:C595
; WHAT IT DOES: Steps the list at $C5BA; on landing: sound 2, a wait of $18, frame $39, next substate.
; HOW: StopOnLandingFrontColumn.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundCommand is passed
; as 0: it only pushes and pulls it back, and nothing reads it after (Jeff, 2026-11-28).
LandThenWait093DC595:
.a8
.i8
    rep #$20
.a16
    lda #.loword(LandThenWait093DC595List)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda #$06
    CALL VecStopOnLandingFrontColumn
    bcc LandThenWait093DC595_at0
    lda #$02
    CALL VecSoundCommand
    lda #$18
    sta OBJ_WORK_G,x
    lda #$39
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
LandThenWait093DC595_at0:
    rts

; @original HopAtPlayer093D 71:C5D4
; @stop C602
; WHAT IT DOES: Substate 0 hops toward the player with frame $36; later lands ($C606).
; HOW: Speeds by side.
; OBJ_VX is one table word copied and OBJ_VY = $FD00 one store, both 16-bit (X doubled, pushed and pulled back); the original's store of $80 to OBJ_VY's low byte was overwritten at once by STZ and is not written.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
HopAtPlayer093D:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne LandThenState3_093D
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
    lda HopAtPlayer093DSpeeds,y
    sta OBJ_VX,x
    lda #$FD00
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$36
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
    rts

; @original LandThenState3_093D 71:C606
; WHAT IT DOES: On landing at the front column, state 3 from its start.
; HOW: StopOnLandingFrontColumn.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). The landing test's Y and C
; (those the handler was entered with) are passed as 0 and false.
LandThenState3_093D:
.a8
.i8
    lda #$06
    CALL VecStopOnLandingFrontColumn
    bcc LandThenState3_093D_at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
LandThenState3_093D_at0:
    rts

; @original ChecksThenByState093D7C7 71:C7C7
; WHAT IT DOES: Counts, faces the player in some states, runs three checks and goes to the state's handler.
; HOW: A table of handlers at $C7E8.
; Entry: X the object. Exit: as the handler leaves them.
ChecksThenByState093D7C7:
.a8
.i8
    inc OBJ_WORK_D,x
    jsr FacePlayerInSomeStates093D
    jsr GrabWhenStruckOrIdle093E
    jsr State9WhenHit093E
    jsr SetHitBoxByFrame093E
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ChecksThenByState093D7C7States,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original FacePlayerInSomeStates093D 71:C7FC
; WHAT IT DOES: Faces the player in the states the table at $C80D marks.
; HOW: SideOfPlayer.
; Entry: X the object. Exit: X kept; ChecksThenByState093D7C7 reads no register after it.
FacePlayerInSomeStates093D:
.a8
.i8
    ldy OBJ_STATE,x
    lda FacePlayerInSomeStates093DFaced,y
    beq FacePlayerInSomeStates093D_at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
FacePlayerInSomeStates093D_at0:
    rts

; @original CountdownNextState093D 71:C1F5
; WHAT IT DOES: Counts OBJ_PIECE_NEXT out and goes on.
; HOW: A countdown.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountdownNextState093D:
.a8
.i8
    dec OBJ_WORK_D,x
    bne CountdownNextState093D_at0
    inc OBJ_STATE,x
CountdownNextState093D_at0:
    rts

; @original ChangeToType9B_093D 71:C248
; WHAT IT DOES: Becomes kind $9B.
; HOW: Stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ChangeToType9B_093D:
.a8
.i8
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @original GrabWhenStruckOrIdle093E 71:C817
; WHAT IT DOES: With five hits, or in a state the table at $C842 marks on the first screen: once an object to grab is near
; ($C84C), goes to state 8.
; HOW: FindNearby093E.
; The high bytes of OBJ_X and OBJ_Y are tested together for zero: 8-bit reads by the slot doubled in Y.
; Entry: X the object. Exit: X kept; ChecksThenByState093D7C7 reads no register after it.
GrabWhenStruckOrIdle093E:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcs GrabWhenStruckOrIdle093E_at0
    ldy OBJ_STATE,x
    lda GrabWhenStruckOrIdle093EGrabs,y
    beq GrabWhenStruckOrIdle093E_at1
    txa
    asl a
    tay
    lda OBJ_X+1,y
    ora OBJ_Y+1,y
    bne GrabWhenStruckOrIdle093E_at1
GrabWhenStruckOrIdle093E_at0:
    jsr FindNearby093E
    bcc GrabWhenStruckOrIdle093E_at1
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$08
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
GrabWhenStruckOrIdle093E_at1:
    rts

; @original FindNearby093E 71:C84C
; WHAT IT DOES: Looks for an on-screen object in slots 1-15 within $3C across (from its hit box centre) and $30 down; keeps its
; slot in OBJ_WORK_L and returns carry set, else clear.
; HOW: A walk of the slots with absolute differences.
; Both slots' OBJ_X and OBJ_Y are compared on their low bytes (a distance by byte subtract, no word carry) and the high bytes tested for zero: 8-bit reads, each slot doubled in an index register (pushed and pulled back) at the access.
; Entry: X the object. Exit: true (C set) when found; X kept.
FindNearby093E:
.a8
.i8
    ldy #$01
FindNearby093E_at0:
    lda OBJ_KIND,y
    bne @far3
    jmp FindNearby093E_at4
@far3:
    phx
    tya
    asl a
    tax
    lda OBJ_X+1,x
    ora OBJ_Y+1,x
    plx
    beq @far2
    jmp FindNearby093E_at4
@far2:
    lda OBJ_HITBOX_DX,y
    sta <zTemp00
    lda OBJ_FACING_LEFT,y
    beq FindNearby093E_at1
    lda <zTemp00
    eor #$FF
    inc a
    sta <zTemp00
FindNearby093E_at1:
    phx
    tya
    asl a
    tax
    lda OBJ_X,x
    plx
    clc
    adc <zTemp00
    phy
    pha
    txa
    asl a
    tay
    pla
    sec
    sbc OBJ_X,y
    ply
    bcs FindNearby093E_at2
    eor #$FF
    inc a
FindNearby093E_at2:
    cmp #$3C
    bcs FindNearby093E_at4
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
    sec
    sbc OBJ_Y,y
    ply
    bcs FindNearby093E_at3
    eor #$FF
    inc a
FindNearby093E_at3:
    cmp #$30
    bcs FindNearby093E_at4
    tya
    sta OBJ_WORK_L,x
    sec
    rts
FindNearby093E_at4:
    iny
    cpy #$10
    bcs @far1
    jmp FindNearby093E_at0
@far1:
    clc
    rts

; @original State9WhenHit093E 71:C89C
; WHAT IT DOES: Under state 9, a hit goes to state 9 without a hit box.
; HOW: Two tests.
; Entry: X the object. Exit: X kept; ChecksThenByState093D7C7 reads no register after it.
State9WhenHit093E:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$09
    bcs State9WhenHit093E_at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq State9WhenHit093E_at0
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$09
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
State9WhenHit093E_at0:
    rts

; @original SetHitBoxByFrame093E 71:C8BC
; WHAT IT DOES: From frame $59 the hit box the frame's row names (offsets and half size); below it no size.
; HOW: A row index table.
; Entry: X the object. Exit: X kept; ChecksThenByState093D7C7 reads no register after it.
SetHitBoxByFrame093E:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$59
    bcs SetHitBoxByFrame093E_at0
    stz OBJ_HITBOX_HALF_W,x
    stz OBJ_HITBOX_HALF_H,x
    rts
SetHitBoxByFrame093E_at0:
    tay
    lda SetHitBoxByFrame093ERows,y
    asl a
    asl a
    tay
    lda SetHitBoxByFrame093EBoxes,y
    sta OBJ_HITBOX_DX,x
    lda SetHitBoxByFrame093EBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda SetHitBoxByFrame093EBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda SetHitBoxByFrame093EBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts
