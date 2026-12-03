; Stage 4's (the overlay of sectors 07DA-07E0) object handlers: asm/rondo/object/stage04_objects_b.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). The words of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached through a doubled slot register put
; round the instructions that touch them (SLOT2*/YKEEP/XKEEP: A, X, Y and every flag come back as they were).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export BySubstate07DAB4A4, SpringAway07DB, HalveVelocity07DB
.export ChaseAndRise07DB, HoverNearTop07DB, CountThenByState07DB6FC
.export FlagThenByState07DB78E, LandUnlessSlot54_07DB, WalkNearOrAttack07DB
.export CheckGroundAhead07DB, WalkFarOrRetreat07DB, BySubstate07DAB90B
.export StartHopAtListEnd07DB, NextSubstateOnLanding07DB, State3AtListEnd07DB
.export ThrowFromHandAndMove07DB, FacePlayerInSomeStates07DB, DropThrownAndRecoil07DB
.export SetHitBoxByFrame12_07DB, ByState07DABB44, LoadThrowerWithObject07DB
.export NextStateOnLanding07DC38A, WalkUntilNear07DB, StepAndWalk07DB
.export AttackWhenWaitOver07DB, WalkAwayUntilFar07DB, BySubstate07DABC4B
.export ChooseNextMove07DB, ThrowAlongList07DB4D5, RestartInState3_07DB
.export ThrowAtFrameFive07DB, ThrowAlongList07DB528, ThrowAlongList07DB546
.export DashAlongList07DB, BurningDebris07DB, SparkByCount07DB

.segment "CODE"
.a8
.i8

; @disc load stage 4
; @disc code BySubstate07DAB4A4Substates 70:B4B6 4 map=4000:69,6000:6A,8000:6B pick=B4BE:SpringAway07DB,B568:AnimateMoveThenSetUpNextStep,B592:ChaseAndRise07DB,B63F:HoverNearTop07DB
; @disc bytes ChaseAndRise07DAPulls 70:B5F9 70
; @disc code CountThenByState07DB6FCStates 70:B711 5 map=4000:69,6000:6A,8000:6B pick=B726:LoadRecordStartAngle40,B732:CountdownNextStateB,B73B:OrbitStepBack,B760:OrbitStepForward,B785:ChangeToType9B
; @disc code FlagThenByState07DB78EStates 70:B7A3 7 map=4000:69,6000:6A,8000:6B pick=B7BE:LoadRecordTimer50,B7C7:LandUnlessSlot54_07DB,B7D9:WalkNearOrAttack07DB,B8AE:WalkFarOrRetreat07DB,B8C8:AnimateThenFireOrWait,B90B:BySubstate07DAB90B,B96B:BurstIntoSixPieces
; @disc code BySubstate07DAB90BSubstates 70:B91D 3 map=4000:69,6000:6A,8000:6B pick=B923:StartHopAtListEnd07DB,B94A:NextSubstateOnLanding07DB,B955:State3AtListEnd07DB
; @disc bytes StartHopAtListEnd07DASpeeds 70:B948 2
; @disc bytes ThrowFromHandAndMove07DASpeeds 70:BFCC 46
; @disc bytes FacePlayerInSomeStates07DAFaced 70:BAF4 6
; @disc code ByState07DABB44States 70:BB56 6 map=4000:69,6000:6A,8000:6B pick=BB62:LoadThrowerWithObject07DB,BB8A:NextStateOnLanding07DC38A,BB95:WalkUntilNear07DB,BC2E:WalkAwayUntilFar07DB,BC4B:BySubstate07DABC4B,BDB5:BurningDebris07DB
; @disc bytes StepAndWalk07DASpeeds 70:BBD4 4
; @disc bytes StepAndWalk07DAList 70:BBD8 13
; @disc bytes AttackWhenWaitOver07DAWaits 70:BC16 24
; @disc code BySubstate07DABC4BSubstates 70:BC5D 5 map=4000:69,6000:6A,8000:6B pick=BC67:ChooseNextMove07DB,BCD5:ThrowAlongList07DB4D5,BD28:ThrowAlongList07DB528,BD46:ThrowAlongList07DB546,BD68:DashAlongList07DB
; @disc bytes ChooseNextMove07DAMoves 70:BCA5 48
; @disc bytes ThrowAlongList07DB4D5List 70:BCF7 13
; @disc bytes ThrowAlongList07DB528List 70:BD3B 11
; @disc bytes ThrowAlongList07DB546List 70:BD59 15
; @disc bytes DashAlongList07DAList 70:BD98 25
; @disc bytes DashAlongList07DASpeeds 70:BDB1 4
; @disc bytes BurningDebris07DABounces 70:BDF5 14
; @disc bytes BurningDebris07DAList 70:BE03 9
; @disc bytes SparkByCount07DATimes 70:BE46 8
; @disc bytes SparkByCount07DASpeeds 70:BE4E 16

.macro SLOT2YK
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
.endmacro
.macro SLOT2YF
    phx
    php
    tya
    asl a
    tax
    plp
.endmacro

; @original BySubstate07DAB4A4 70:B4A4
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers at $B4B6. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate07DAB4A4:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BySubstate07DAB4A4Substates,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original SpringAway07DB 70:B4BE
; WHAT IT DOES: Keeps the facing, picks a count from the distance to the player and a speed ($B4E7), turns both speeds back,
; halves them ($B553), waits $0C and goes to the next substate.
; HOW: PlayerDistanceSum, NegateVelocityX and Y.
; Entry: X the object, C as the dispatch left it (PlayerDistanceSum's carry in). Exit: X kept; no caller reads more (it
; ends an object's handler).
SpringAway07DB:
    .a8
    .i8
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_K,x
    CALL VecPlayerDistanceSum
    and #$0F
    sta OBJ_WORK_I,x
    CALL PickSpeedAndTurnFromTableB
    CALL VecNegateVelocityX
    CALL VecNegateVelocityY
    jsr HalveVelocity07DB
    lda #$0C
    sta OBJ_WORK_D,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts

; @original HalveVelocity07DB 70:B553
; WHAT IT DOES: Halves both speeds, keeping their signs.
; HOW: ASL for the sign into carry, then ROR of the high and low bytes. 16-bit runs (rep #$20 / sep #$20): OBJ_VX, OBJ_VY.
; Entry: X the object. Exit: X kept; its callers read no register after it.
HalveVelocity07DB:
    .a8
    .i8
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VX,x
    cmp #$8000                  ; C the sign: the arithmetic shift right of the word
    ror OBJ_VX,x
    lda OBJ_VY,x
    cmp #$8000
    ror OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; @original ChaseAndRise07DB 70:B592
; WHAT IT DOES: Moves, accelerates toward the player (clamped to 2), and rises faster. While moving down, steps the list and
; shows frame $4A when moving toward the player; once moving up, throws upward and sounds, and at the height in
; OBJ_WORK_J goes to the next substate.
; HOW: Calls and 16-bit adds.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ChaseAndRise07DB:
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
    adc ChaseAndRise07DAPulls,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL ClampSpeedXToTwo
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sec
    sbc #$0010
    sta OBJ_VY,y
    sep #$20
    .a8
    bmi ChaseAndRise07DB_at0    ; N the word's sign, as the high byte's
    ldy #$04
    CALL StepFramesFacingPlayer
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y                ; the two ROLs of the word: the sign in bit 0, bit 14 in the carry as the original
    rol a
    rol a
    and #$0001
    sep #$20
    .a8
    eor <zTemp00
    beq ChaseAndRise07DB_at1
    lda #$4A
    sta OBJ_FRAME,x
    rts
ChaseAndRise07DB_at0:
    CALL ThrowUpward
    ldy #$04
    CALL StepFramesFacingPlayer
    CALL SoundEveryFourthFrameB
    SLOT2F
    lda OBJ_Y+1,y
    YKEEP
    bne ChaseAndRise07DB_at1
    SLOT2F
    lda OBJ_Y,y
    YKEEP
    cmp OBJ_WORK_J,x
    bcs ChaseAndRise07DB_at1
    inc OBJ_SUBSTATE,x
ChaseAndRise07DB_at1:
    rts

; @original HoverNearTop07DB 70:B63F
; WHAT IT DOES: Steps the list with its sound and moves. On the first screen: high up, goes to state 5; otherwise every other
; count halves the speeds, and once they have died away (0 or -1) goes to state 5.
; HOW: HalveVelocity07DB. 16-bit runs (rep #$20 / sep #$20): OBJ_VY.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
HoverNearTop07DB:
    .a8
    .i8
    ldy #$04
    CALL StepFramesFacingPlayer
    CALL SoundEveryFourthFrameB
    CALL VecApplyVelocity
    SLOT2F
    lda OBJ_Y+1,y
    YKEEP
    bne HoverNearTop07DB_at1
    SLOT2F
    lda OBJ_Y,y
    YKEEP
    cmp #$10
    bcc HoverNearTop07DB_at0
    lda OBJ_WORK_H,x
    and #$01
    bne HoverNearTop07DB_at1
    jsr HalveVelocity07DB
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y                ; zero test of the word (Z)
    sep #$20
    .a8
    beq HoverNearTop07DB_at0
    rep #$20
    .a16
    cmp #$FFFF                  ; both bytes $FF (the original's AND of them, compared with $FF)
    sep #$20
    .a8
    bne HoverNearTop07DB_at1
HoverNearTop07DB_at0:
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
HoverNearTop07DB_at1:
    rts

; @original CountThenByState07DB6FC 70:B6FC
; WHAT IT DOES: Counts down to state 4 ($B71B) and goes to the state's handler.
; HOW: A table of handlers at $B711. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the handler leaves them.
CountThenByState07DB6FC:
    .a8
    .i8
    CALL CountdownThenState4
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CountThenByState07DB6FCStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original FlagThenByState07DB78E 70:B78E
; WHAT IT DOES: Enters state 6 if flagged ($B7B1) and goes to the state's handler.
; HOW: A table of handlers at $B7A3. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the handler leaves them.
FlagThenByState07DB78E:
    .a8
    .i8
    CALL EnterState6IfFlagged
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda FlagThenByState07DB78EStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original LandUnlessSlot54_07DB 70:B7C7
; WHAT IT DOES: Unless the object in slot $54 shows frame 4, goes on when it lands.
; HOW: StopOnLanding with height 4.
; Entry: X the object; Y and C as the dispatch left them (StopOnLanding's column and carry). Exit: X kept; no caller
; reads more (it ends an object's handler).
LandUnlessSlot54_07DB:
    .a8
    .i8
    lda OBJ_FRAME+84
    cmp #$04
    beq LandUnlessSlot54_07DB_at0
    lda #$04
    CALL VecStopOnLanding
    bcc LandUnlessSlot54_07DB_at0
    inc OBJ_STATE,x
LandUnlessSlot54_07DB_at0:
    rts

; @original WalkNearOrAttack07DB 70:B7D9
; WHAT IT DOES: Walks ($B7F1), keeps the facing in OBJ_PIECE_PLACE and, within $4C, goes to state 3; then checks the ground
; ($B878).
; HOW: DistanceXToPlayer.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WalkNearOrAttack07DB:
    .a8
    .i8
    CALL WalkWhileFrameChanges
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$4C
    bcs WalkNearOrAttack07DB_at0
    lda #$03
    sta OBJ_STATE,x
WalkNearOrAttack07DB_at0:
    jmp CheckGroundAhead07DB

; @original CheckGroundAhead07DB 70:B878
; WHAT IT DOES: Without solid ground ahead and below, goes to state 5; otherwise counts OBJ_WORK_D down to state 4.
; HOW: ProbeTerrain request 9 with SpriteFlipMask 4; the three TileHit answers.
; Entry: X the object; Y and C as the walk and the distance compare before left them (the probe's column and carry).
; Exit: X kept; no caller reads more (it ends an object's handler).
CheckGroundAhead07DB:
    .a8
    .i8
    lda #$04
    sta <SpriteFlipMask
    lda #$09
    CALL VecProbeTerrain
    lda TileHit
    and TileHit+1
    and TileHit+2
    and #$01
    beq @out1
    JUMP CountdownStopThenState4
@out1:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    lda #$05
    sta OBJ_STATE,x
    rts

; @original WalkFarOrRetreat07DB 70:B8AE
; WHAT IT DOES: Walks, keeps the facing reversed in OBJ_PIECE_PLACE and, from $6C away, goes to state 2; then checks the ground.
; HOW: DistanceXToPlayer.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WalkFarOrRetreat07DB:
    .a8
    .i8
    CALL WalkWhileFrameChanges
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$6C
    bcc WalkFarOrRetreat07DB_at0
    lda #$02
    sta OBJ_STATE,x
WalkFarOrRetreat07DB_at0:
    jmp CheckGroundAhead07DB

; @original BySubstate07DAB90B 70:B90B
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers at $B91D. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate07DAB90B:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BySubstate07DAB90BSubstates,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original StartHopAtListEnd07DB 70:B923
; WHAT IT DOES: Steps the list ($B817); at its end jumps the way OBJ_PIECE_PLACE says, rising at -3.
; HOW: A table of speeds by direction. 16-bit runs (rep #$20 / sep #$20): OBJ_VX, OBJ_VY.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartHopAtListEnd07DB:
    .a8
    .i8
    ldy #$04
    CALL StepFramesFacingPlayerAlways
    bne StartHopAtListEnd07DB_at0
    ldy OBJ_WORK_E,x
    lda StartHopAtListEnd07DASpeeds,y
    xba
    lda #$00                    ; A the table's byte as the high byte, the low byte 0
    phx
    pha
    txa
    asl a
    tax
    pla
    rep #$20
    .a16
    sta OBJ_VX,x
    lda #$FD00
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
StartHopAtListEnd07DB_at0:
    rts

; @original NextSubstateOnLanding07DB 70:B94A
; WHAT IT DOES: Goes to the next substate on landing.
; HOW: StopOnLanding with height 4.
; Entry: X the object; Y and C as the dispatch left them (StopOnLanding's column and carry). Exit: X kept; no caller
; reads more (it ends an object's handler).
NextSubstateOnLanding07DB:
    .a8
    .i8
    lda #$04
    CALL VecStopOnLanding
    bcc NextSubstateOnLanding07DB_at0
    inc OBJ_SUBSTATE,x
NextSubstateOnLanding07DB_at0:
    rts

; @original State3AtListEnd07DB 70:B955
; WHAT IT DOES: Steps the list ($B817); at its end goes to state 3.
; HOW: StepFramesFacingPlayerAlways with list 6.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
State3AtListEnd07DB:
    .a8
    .i8
    ldy #$06
    CALL StepFramesFacingPlayerAlways
    bne State3AtListEnd07DB_at0
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
State3AtListEnd07DB_at0:
    rts

; @original ThrowFromHandAndMove07DB 70:BA91
; WHAT IT DOES: Counts, picks a speed at random toward the player at state starts ($BAE3), handles a hit ($BAFA), sets the hit
; box ($BB32) and goes to the state's handler ($BB44). While the slot below holds kind $27 in a state under 2,
; places it at the hand with the speed the frame picks, mirrored by facing, and moves it.
; HOW: CopyObjectPlace to the slot below.
; Entry: X the object. Exit: X as the state's handler left it, or read back from zClimbStepBefore; no caller reads more
; (it ends an object's handler).
ThrowFromHandAndMove07DB:
    .a8
    .i8
    inc OBJ_WORK_G,x
    jsr FacePlayerInSomeStates07DB
    jsr DropThrownAndRecoil07DB
    jsr SetHitBoxByFrame12_07DB
    jsr ByState07DABB44
    lda OBJ_KIND-1,x
    cmp #$27
    beq @far1
    jmp ThrowFromHandAndMove07DB_at1
@far1:
    lda OBJ_STATE-1,x
    cmp #$02
    bcs ThrowFromHandAndMove07DB_at1
    txa
    tay
    dey
    CALL VecCopyObjectPlace
    stx <zClimbStepBefore
    lda OBJ_FRAME,x
    sec
    sbc #$01
    asl a
    tax
    lda ThrowFromHandAndMove07DASpeeds,x
    SLOT2YK
    sta OBJ_VX+1,x
    XKEEP
    lda ThrowFromHandAndMove07DASpeeds+1,x
    SLOT2YK
    sta OBJ_VY+1,x
    XKEEP
    ldx <zClimbStepBefore
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT-1,x
    beq ThrowFromHandAndMove07DB_at0
    SLOT2YF
    lda OBJ_VX+1,x
    eor #$FF
    inc a
    sta OBJ_VX+1,x
    XKEEP
ThrowFromHandAndMove07DB_at0:
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
ThrowFromHandAndMove07DB_at1:
    rts

; @original FacePlayerInSomeStates07DB 70:BAE3
; WHAT IT DOES: Faces the player in the states the table at $BAF4 marks.
; HOW: SideOfPlayer.
; Entry: X the object. Exit: X kept; ThrowFromHandAndMove07DB reads no register after it.
FacePlayerInSomeStates07DB:
    .a8
    .i8
    ldy OBJ_STATE,x
    lda FacePlayerInSomeStates07DAFaced,y
    beq FacePlayerInSomeStates07DB_at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
FacePlayerInSomeStates07DB_at0:
    rts

; @original DropThrownAndRecoil07DB 70:BAFA
; WHAT IT DOES: A hit outside state 5 drops the object below and sends this one up and back for $40 frames in state 5.
; HOW: ClearObjectInY and stores. 16-bit runs (rep #$20 / sep #$20): OBJ_VX, OBJ_VY.
; Entry: X the object. Exit: X kept; ThrowFromHandAndMove07DB reads no register after it.
DropThrownAndRecoil07DB:
    .a8
    .i8
    lda OBJ_STATE,x
    cmp #$05
    beq DropThrownAndRecoil07DB_at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq DropThrownAndRecoil07DB_at0
    stz OBJ_HITBOX_ON,x
    txa
    tay
    dey
    CALL VecClearObjectInY
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VX,x
    lda #$FE40
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$40
    sta OBJ_WORK_D,x
    lda #$05
    sta OBJ_STATE,x
DropThrownAndRecoil07DB_at0:
    rts

; @original SetHitBoxByFrame12_07DB 70:BB32
; WHAT IT DOES: Half width 8, or $13 at frame $12.
; HOW: Stores.
; Entry: X the object. Exit: X kept; ThrowFromHandAndMove07DB reads no register after it.
SetHitBoxByFrame12_07DB:
    .a8
    .i8
    lda #$08
    sta OBJ_HITBOX_HALF_W,x
    lda OBJ_FRAME,x
    cmp #$12
    bne SetHitBoxByFrame12_07DB_at0
    lda #$13
    sta OBJ_HITBOX_HALF_W,x
SetHitBoxByFrame12_07DB_at0:
    rts

; @original ByState07DABB44 70:BB44
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $BB56. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the handler leaves them.
ByState07DABB44:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ByState07DABB44States,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original LoadThrowerWithObject07DB 70:BB62
; WHAT IT DOES: Loads the record facing the player with a wait of $40 and starts the kind $27 object it holds in the slot below;
; number 2 draws behind (attribute $87).
; HOW: ClearObjectInY and StartObjectAtPlace.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadThrowerWithObject07DB:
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
    lda #$27
    CALL VecStartObjectAtPlace
    lda OBJ_START_ARG,x
    cmp #$02
    bne LoadThrowerWithObject07DB_at0
    lda #$87
    sta OBJ_SPRITE_ATTR,x
LoadThrowerWithObject07DB_at0:
    rts

; @original NextStateOnLanding07DC38A 70:BB8A
; WHAT IT DOES: Goes to the next state on landing, with height 6.
; HOW: StopOnLanding.
; Entry: X the object; Y and C as the dispatch left them (StopOnLanding's column and carry). Exit: X kept; no caller
; reads more (it ends an object's handler).
NextStateOnLanding07DC38A:
    .a8
    .i8
    lda #$06
    CALL VecStopOnLanding
    bcc NextStateOnLanding07DC38A_at0
    inc OBJ_STATE,x
NextStateOnLanding07DC38A_at0:
    rts

; @original WalkUntilNear07DB 70:BB95
; WHAT IT DOES: Walks ($BBB0) the way it faces; unless an attack starts ($BBE5), goes to state 3 within $4E.
; HOW: DistanceXToPlayer.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WalkUntilNear07DB:
    .a8
    .i8
    jsr StepAndWalk07DB
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_F,x
    jsr AttackWhenWaitOver07DB
    bcs WalkUntilNear07DB_at0
    CALL VecDistanceXToPlayer
    cmp #$4E
    bcs WalkUntilNear07DB_at0
    lda #$03
    sta OBJ_STATE,x
WalkUntilNear07DB_at0:
    rts

; @original StepAndWalk07DB 70:BBB0
; WHAT IT DOES: Steps the list at $BBD8 and walks the way OBJ_WORK_F says, bouncing off walls.
; HOW: StepObjectFrames, then BounceOffWallsHigh07DA with SpriteFlipMask 6. 16-bit runs (rep #$20 / sep #$20): zTemp10, OBJ_VX.
; Entry: X the object. Exit: X kept; its callers read no register after it.
StepAndWalk07DB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(StepAndWalk07DAList)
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
    lda StepAndWalk07DASpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$06
    sta <SpriteFlipMask
    CALL BounceOffWallsHigh07DA
    rts

; @original AttackWhenWaitOver07DB 70:BBE5
; WHAT IT DOES: While OBJ_WORK_D counts, carry clear. At zero picks the next wait from the table by number and OBJ_RAIN_COUNT,
; starts state 4 and returns carry set.
; HOW: Eight waits per number.
; Entry: X the object. Exit: true (C set) when the wait was over and it attacks (state 4); its callers test only C.
AttackWhenWaitOver07DB:
    .a8
    .i8
    lda OBJ_WORK_D,x
    beq AttackWhenWaitOver07DB_at0
    dec OBJ_WORK_D,x
    clc
    rts
AttackWhenWaitOver07DB_at0:
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    sta <zTemp00
    lda OBJ_WORK_I,x
    and #$07
    clc
    adc <zTemp00
    tay
    lda AttackWhenWaitOver07DAWaits,y
    sta OBJ_WORK_D,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    sec
    rts

; @original WalkAwayUntilFar07DB 70:BC2E
; WHAT IT DOES: Walks away from the way it faces; unless an attack starts, goes to state 2 from $64 away.
; HOW: DistanceXToPlayer.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WalkAwayUntilFar07DB:
    .a8
    .i8
    jsr StepAndWalk07DB
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_F,x
    jsr AttackWhenWaitOver07DB
    bcs WalkAwayUntilFar07DB_at0
    CALL VecDistanceXToPlayer
    cmp #$64
    bcc WalkAwayUntilFar07DB_at0
    lda #$02
    sta OBJ_STATE,x
WalkAwayUntilFar07DB_at0:
    rts

; @original BySubstate07DABC4B 70:BC4B
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers at $BC5D. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate07DABC4B:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BySubstate07DABC4BSubstates,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original ChooseNextMove07DB 70:BC67
; WHAT IT DOES: Off the first screen, state 3. With the player within $18 in height, takes the substate from the table by number
; and count; further, every fourth count goes to substate 3, else state 3.
; HOW: DistanceYToPlayer.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ChooseNextMove07DB:
    .a8
    .i8
    SLOT2F
    lda OBJ_X+1,y
    YKEEP
    bne ChooseNextMove07DB_at0
    CALL VecDistanceYToPlayer
    cmp #$18
    bcc ChooseNextMove07DB_at2
    inc OBJ_WORK_I,x
    lda OBJ_WORK_I,x
    and #$03
    beq ChooseNextMove07DB_at1
ChooseNextMove07DB_at0:
    lda #$03
    sta OBJ_STATE,x
    rts
ChooseNextMove07DB_at1:
    lda #$03
    sta OBJ_SUBSTATE,x
    rts
ChooseNextMove07DB_at2:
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
    lda ChooseNextMove07DAMoves,y
    sta OBJ_SUBSTATE,x
    inc OBJ_WORK_I,x
    rts

; @original ThrowAlongList07DB4D5 70:BCD5
; WHAT IT DOES: Steps the list at $BCF7: at its end starts state 3 ($BCE8); on a new frame throws ($BD04).
; HOW: StepObjectFrames. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ThrowAlongList07DB4D5:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(ThrowAlongList07DB4D5List)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq RestartInState3_07DB
    bcc ThrowAlongList07DB4D5_at0
    jmp ThrowAtFrameFive07DB
ThrowAlongList07DB4D5_at0:
    rts

; @original RestartInState3_07DB 70:BCE8
; WHAT IT DOES: State 3 from its start.
; HOW: Stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RestartInState3_07DB:
    .a8
    .i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original ThrowAtFrameFive07DB 70:BD04
; WHAT IT DOES: At animation step 5, sound 6 and a kind $26 object with this facing, its OBJ_PIECE_PLACE the substate less one.
; HOW: FindFreeSlotFrom30 and StartObjectAtPlace.
; Entry: X the object, Y as the frame list's step left it (the sound's Y). Exit: X kept; no caller reads more (it ends
; an object's handler).
ThrowAtFrameFive07DB:
    .a8
    .i8
    lda OBJ_ANIM_STEP,x
    cmp #$05
    bne ThrowAtFrameFive07DB_at0
    lda #$06
    CALL VecSoundCommand
    CALL VecFindFreeSlotFrom30
    bcc ThrowAtFrameFive07DB_at0
    lda #$26
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda OBJ_SUBSTATE,x
    dec a
    sta OBJ_WORK_E,y
ThrowAtFrameFive07DB_at0:
    rts

; @original ThrowAlongList07DB528 70:BD28
; WHAT IT DOES: As ThrowAlongList07DB4D5 with the list at $BD3B.
; HOW: StepObjectFrames. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ThrowAlongList07DB528:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(ThrowAlongList07DB528List)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq RestartInState3_07DB
    bcc ThrowAlongList07DB528_at0
    jmp ThrowAtFrameFive07DB
ThrowAlongList07DB528_at0:
    rts

; @original ThrowAlongList07DB546 70:BD46
; WHAT IT DOES: As ThrowAlongList07DB4D5 with the list at $BD59.
; HOW: StepObjectFrames. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ThrowAlongList07DB546:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(ThrowAlongList07DB546List)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq RestartInState3_07DB
    bcc ThrowAlongList07DB546_at0
    jmp ThrowAtFrameFive07DB
ThrowAlongList07DB546_at0:
    rts

; @original DashAlongList07DB 70:BD68
; WHAT IT DOES: Steps the list at $BD98 (state 3 at its end), moving the way it faces and, from step 2, bouncing off walls.
; HOW: StepObjectFrames, BounceOffWallsHigh07DA with SpriteFlipMask 6. 16-bit runs (rep #$20 / sep #$20): zTemp10, OBJ_VX.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DashAlongList07DB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(DashAlongList07DAList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne DashAlongList07DB_at0
    jmp RestartInState3_07DB
DashAlongList07DB_at0:
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda DashAlongList07DASpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda OBJ_ANIM_STEP,x
    cmp #$02
    bcc DashAlongList07DB_at1
    lda #$06
    sta <SpriteFlipMask
    CALL BounceOffWallsHigh07DA
DashAlongList07DB_at1:
    rts

; @original BurningDebris07DB 70:BDB5
; WHAT IT DOES: Steps the list at $BE03, counts out and clears; drips ($BE0C); on landing at frame $1B bounces by the table,
; smaller each time, six times.
; HOW: StepObjectFrames, StopOnLanding with height 6. 16-bit runs (rep #$20 / sep #$20): zTemp10, OBJ_VY.
; Entry: X the object. Exit: X as SparkByCount07DB leaves it; no caller reads more (it ends an object's handler).
BurningDebris07DB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(BurningDebris07DAList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_D,x
    bne BurningDebris07DB_at0
    JUMP VecClearObject
BurningDebris07DB_at0:
    jsr SparkByCount07DB
    lda #$06
    CALL VecStopOnLanding
    bcc BurningDebris07DB_at1
    lda OBJ_FRAME,x
    cmp #$1B
    bne BurningDebris07DB_at1
    lda OBJ_WORK_H,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda BurningDebris07DABounces,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda OBJ_WORK_H,x
    cmp #$06
    beq BurningDebris07DB_at1
    inc OBJ_WORK_H,x
BurningDebris07DB_at1:
    rts

; @original SparkByCount07DB 70:BE0C
; WHAT IT DOES: When OBJ_WORK_D matches one of eight values at $BE46, starts a kind $9C spark with that row's speed, sound $15,
; and moves it once.
; HOW: As DripByWaveCounter051B.
; Entry: X the object. Exit: X the object (read back from zClimbStepBefore after a spark), Y and C as the search, the
; start or the move left them (BurningDebris07DB's StopOnLanding takes them).
SparkByCount07DB:
    .a8
    .i8
    ldy #$00
SparkByCount07DB_at0:
    lda OBJ_WORK_D,x
    cmp SparkByCount07DATimes,y
    beq SparkByCount07DB_at1
    iny
    cpy #$08
    bcc SparkByCount07DB_at0
    rts
SparkByCount07DB_at1:
    stx <zClimbStepBefore
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc SparkByCount07DB_at2
    lda #$9C
    CALL VecStartObjectAtPlace
    lda #$15
    CALL VecSoundIfOnFirstScreen
    lda <zBurstCount
    asl a
    tax
    lda SparkByCount07DASpeeds,x
    SLOT2YK
    sta OBJ_VX+1,x
    XKEEP
    lda SparkByCount07DASpeeds+1,x
    SLOT2YK
    sta OBJ_VY+1,x
    XKEEP
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zClimbStepBefore
SparkByCount07DB_at2:
    rts
