; Stage 07's object routines of the overlay's banks $70 and $71 (the second part): asm/rondo/object/stage07_more_c.s converted for the SA-1.
; Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head; macros: snes/game/huc.inc, snes/game/slot.inc and the
; word-field macros below (the original's OBJ_X_LO/_HI, OBJ_Y, OBJ_VX, OBJ_VY byte arrays are one word array each, two bytes a slot).
;
; Tables and frame lists are the file's own copies read from the disc (@disc lines at the end); a frame list's address in zTemp10-11
; is a native address in this file's bank (the lists are stepped by StepObjectFrames, which reads them in the caller's bank).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export AddFiftyHeartsOnHit0BFB, ShoveByState0BFB, BreakPairByState0BFB, GuardThenFallByState0BFB
.export HoldGuardsAroundIt0BFB, RiseSteerByState0BFB, JustLoadRecord0BFB, OpenAndStartList0BFB, DefeatBySubstate0BFB
.export MoveThenOpenScroll0BFB, AngleFrameByState0BFB, OrbitByState0BFC, LoadRecordWait50_0BFC, LandThenStateOn0BFC
.export WalkTowardUntilNear0BFC, StepWalkByWorkE0BFC, TurnAtEdgeOrCount0BFC, WalkAwayUntilFar0BFC, ThrowOnFrame47_0BFC
.export LeapBySubstate0BFC, LeapAfterList0BFC, LandListThenState3_0BFC, LoadAndStartFollowers0BFD
.export CountWaitAndSpeed0BFD, WaitThenState2_0BFD, CountFGThenState3_0BFD, ThrowBySubstate0BFD, LaunchFlyByState0BFD
.export ByStateThenFollowY0BFD, BoxedByState0BFD, CountSoundBoxOn0BFD, ShiftAngleTrail0BFD, ChainByState0BFD
.export SwayByRowStep0BFD, DragThenBySubstate0BFD, AimOrBackToState1_0BFE, TimedAimSound0BFE, AimNineLinksAtPlayer0BFE
.export CollapseAndClear0BFE, LinkByState0BFE, LaunchLandBySubstate0BFE, ShotByState0BFE, FaceHitThenByState0BFE
.export AdvanceUntilNear0BFE, DodgeOrCountToState5_0BFE, BackOffUntilFar0BFE, AttackBySubstate0BFE
.export HoldFrame89ThenLeapBack0BFE, BackSlideListA0BFE, BackSlideListB0BFE, WakeTurnBySubstate0BFE
.export LoadRecordFrameByArg0BFF, BreakWallByState0BFF, LoadRecordInState0_0BFF, StoodOnThenSink0BFF
.export SecretWallByState0BFF, StateOnWhenField85Is2_0BFF, ReturnFromStep0BFF, StateOnUnlessField8CSet0BFF
.export StateOnUnlessField8CSet0BFF_LD4CF, AnimateTilesByScroll0BFF, WaitPlayerYThenFade0BFF

; Word fields of a slot (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY: two bytes a slot): the byte addr + 2 * slot, the slot in X (_X) or Y (_Y).
; Every register and flag the original's instruction leaves alone is kept (the original's byte arrays took the slot as an index).
; LDW_x: A the byte, N and Z from it.  STW_x: the byte from A.  STZW_x: the byte 0.  INCW_X, DECW_X: the byte stepped, N and Z from it; A lost.
.macro LDW_X addr
    SLOT2F
    lda addr,y
    YKEEP
.endmacro
.macro STW_X addr
    php
    pha
    phy
    txa
    asl a
    tay
    lda 2,s
    sta addr,y
    ply
    pla
    plp
.endmacro
.macro STW_Y addr
    php
    pha
    phx
    tya
    asl a
    tax
    lda 2,s
    sta addr,x
    plx
    pla
    plp
.endmacro
.macro STZW_X addr
    php
    pha
    phy
    txa
    asl a
    tay
    lda #$00
    sta addr,y
    ply
    pla
    plp
.endmacro
.macro STZW_Y addr
    php
    pha
    phx
    tya
    asl a
    tax
    lda #$00
    sta addr,x
    plx
    pla
    plp
.endmacro
.macro INCW_X addr
    phx
    php
    txa
    asl a
    tax
    plp
    inc addr,x
    XKEEP
.endmacro
.macro DECW_X addr
    phx
    php
    txa
    asl a
    tax
    plp
    dec addr,x
    XKEEP
.endmacro
.segment "CODE"
.a8
.i8

; @original AddFiftyHeartsOnHit0BFB 70:B0C6
; WHAT IT DOES: In state 0 becomes kind $84 when zField92 bit 0 is set, else loads its record and sets its Y low to
; $32; later, on a hit of 1 to 4 sounds $0D, adds 50 to the hearts (zField94, BCD, at most 99), runs the score
; blend at $9181 and removes itself (Stage 07's overlay).
; HOW: A test of the state; a decimal add with a cap; BlendStageScoreAddRows, ClearObject.
; Converted: the slot's position and speed words are reached by the slot doubled (LDW_X, STW_X); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
AddFiftyHeartsOnHit0BFB:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    lda <zField92
    and #$01
    bne @at1
    jmp @at2
@at1:
    lda #$84
    sta OBJ_KIND,x
    lda <zField92
    ora #$01
    sta <zField92
    rts
@at2:
    CALL VecLoadObjectRecord
    lda #$32
    STW_X OBJ_Y
    rts
@at0:
    lda OBJ_HIT_TAKEN,x
    beq @at3
    cmp #$05
    bcs @at3
    lda #$0D
    CALL VecSoundCommand
    sed
    lda <zField94
    clc
    adc #$50
    sta <zField94
    bcc @at4
    lda #$99
    sta <zField94
@at4:
    cld
    CALL BlendStageScoreAddRows
    JUMP VecClearObject
@at3:
    rts

; @original ShoveByState0BFB 70:B1D9
; WHAT IT DOES: Runs the step of the object's state: 0 loads its record, 1 ShoveToEdgeWhenHit0BFB, 2 does nothing
; (Stage 07's overlay).
; HOW: Twice the state indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ShoveByState0BFB:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ShoveByState0BFBSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original BreakPairByState0BFB 70:B2A5
; WHAT IT DOES: Runs the step of the object's state: 0 LoadRecordBoxDown08_0BFB, 1 BreakWithNextSlot0BFB, 2 does
; nothing (Stage 07's overlay).
; HOW: Twice the state indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BreakPairByState0BFB:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BreakPairByState0BFBSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original GuardThenFallByState0BFB 70:B2EE
; WHAT IT DOES: Runs the step of the object's state: 0 LoadRecordBoxDown4B_0BFB, 1 SoundAndGuardOnHit0BFB, 2
; FallThenClearLow0BFB (Stage 07's overlay).
; HOW: Twice the state indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
GuardThenFallByState0BFB:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda GuardThenFallByState0BFBSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original HoldGuardsAroundIt0BFB 70:B4B0
; WHAT IT DOES: Opens once its guards are down (OpenWhenGuardsDown0BFB), takes state 5 when hit in state 4, and
; runs its state's step ($B4FF); then in states 4 and 5 puts each of the three slots before it that holds kind $2D
; in a state below 2 at its own place, moved by that slot's fixed offset (Stage 07's overlay).
; HOW: A loop over X-3 to X-1 of CopyObjectPlace and ApplyVelocity on the slot, the offsets stored as its X and Y
; speed high bytes; zRichterObject keeps X.
; Converted: the slot's position and speed words are reached by the slot doubled (LDW_X, STW_X); calls of other files'
; routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
HoldGuardsAroundIt0BFB:
    .a8
    .i8
    CALL OpenWhenGuardsDown0BFB
    CALL State5WhenHitInState4_0BFB
    jsr RiseSteerByState0BFB
    lda OBJ_STATE,x
    cmp #$04
    bcc @at0
    cmp #$06
    bcs @at0
    stz <zTemp00
    txa
    sec
    sbc #$03
    tay
@at2:
    lda OBJ_KIND,y
    cmp #$2D
    bne @at1
    lda OBJ_STATE,y
    cmp #$02
    bcs @at1
    CALL VecCopyObjectPlace
    stx <zClimbStepBefore
    lda <zTemp00
    asl a
    tax
    lda HoldGuardsAroundIt0BFBOffsets,x
    STW_Y OBJ_VX+1
    lda HoldGuardsAroundIt0BFBOffsets+1,x
    STW_Y OBJ_VY+1
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zClimbStepBefore
@at1:
    iny
    inc <zTemp00
    lda <zTemp00
    cmp #$03
    bcc @at2
@at0:
    rts

; @original RiseSteerByState0BFB 70:B4FF
; WHAT IT DOES: Runs the step of the object's state: 0 loads its record, 1 RiseAtScreen3_0BFB, 2 RiseToListEnd0BFB,
; 3 OpenAndStartList0BFB, 4 SteerTowardPlayer0BFB, 5 BackAwayFromPlayer0BFB, 6 DefeatBySubstate0BFB (Stage 07's
; overlay).
; HOW: Twice the state indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RiseSteerByState0BFB:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda RiseSteerByState0BFBSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original JustLoadRecord0BFB 70:B56C
; WHAT IT DOES: Loads the object's record (Stage 07's overlay).
; HOW: LoadObjectRecord.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
JustLoadRecord0BFB:
    .a8
    .i8
    CALL VecLoadObjectRecord
    rts

; @original OpenAndStartList0BFB 70:B5C9
; WHAT IT DOES: Moves by its Y speed and plays the frame list at $B5F8; when the list ends sounds $57, starts the
; objects of its list (StartObjectsFromList0BFB), sets OBJ_HITBOX_ON 2 and OBJ_PACE bits 4 and 6, restarts its
; animation and steps the state on (Stage 07's overlay).
; HOW: ApplyVelocityY, StepObjectFrames, then stores. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
OpenAndStartList0BFB:
    .a8
    .i8
    CALL VecApplyVelocityY
    rep #$20
    .a16
    lda #.loword(List_70_B5F8)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$57
    CALL VecSoundCommand
    CALL StartObjectsFromList0BFB
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda OBJ_PACE,x
    ora #$50
    sta OBJ_PACE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @original DefeatBySubstate0BFB 70:B6FC
; WHAT IT DOES: Runs the step of the object's substate: 0 DefeatSoundsAndRecord0BFB, 1 CountThenFall0BFB, 2
; MoveThenOpenScroll0BFB (Stage 07's overlay).
; HOW: Twice the substate indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
DefeatBySubstate0BFB:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda DefeatBySubstate0BFBSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original MoveThenOpenScroll0BFB 70:B743
; WHAT IT DOES: Moves by its Y speed, counts OBJ_WORK_H down and drops pieces on its counts (PieceOnCount0BFB);
; while its Y is $100 to $1BF sets zField8E bit 7, sets the scroll's X range to high bytes 1 to 5 (ScrollXMinHi,
; ScrollXMaxHi) and removes itself (Stage 07's overlay).
; HOW: ApplyVelocityY, DEC, two compares of Y, SMB7, ClearObject.
; Converted: the slot's position and speed words are reached by the slot doubled (LDW_X, STW_X); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
MoveThenOpenScroll0BFB:
    .a8
    .i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_H,x
    CALL PieceOnCount0BFB
    LDW_X OBJ_Y+1
    cmp #$01
    bne @at0
    LDW_X OBJ_Y
    cmp #$C0
    bcs @at0
    SMB_KEEP 7, <zField8E
    lda #$01
    sta ScrollXMinHi
    lda #$05
    sta ScrollXMaxHi
    JUMP VecClearObject
@at0:
    rts

; @original AngleFrameByState0BFB 70:B7BE
; WHAT IT DOES: Runs the step of the object's state: 0 loads its record, 1 FrameByAngleUntilHit0BFB, 2
; FallDroppingPieces0BFC (Stage 07's overlay).
; HOW: Twice the state indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
AngleFrameByState0BFB:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda AngleFrameByState0BFBSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original OrbitByState0BFC 70:B839
; WHAT IT DOES: Runs the step of the object's state: 0 StartAngleByArg0BFC, 1 OrbitSlot4C0BFC, 2 FallFromRest0BFC
; (Stage 07's overlay).
; HOW: Twice the state indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
OrbitByState0BFC:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda OrbitByState0BFCSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original LoadRecordWait50_0BFC 70:BC74
; WHAT IT DOES: Loads the object's record and sets OBJ_WORK_D to $50 (Stage 07's overlay).
; HOW: LoadObjectRecord and a store.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadRecordWait50_0BFC:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$50
    sta OBJ_WORK_D,x
    rts

; @original LandThenStateOn0BFC 70:BC7D
; WHAT IT DOES: Falls and lands with height 6, stopping dead; on landing steps the state on (Stage 07's overlay).
; HOW: StopOnLanding, then INC on carry.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
LandThenStateOn0BFC:
    .a8
    .i8
    lda #$06
    CALL VecStopOnLanding
    bcc @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original WalkTowardUntilNear0BFC 70:BC88
; WHAT IT DOES: Walks a step (StepWalkByWorkE0BFC) and keeps its facing in OBJ_WORK_E as the way to walk; within
; $4C of the player along X goes to state 3; then checks the ground ahead (TurnAtEdgeOrCount0BFC) (Stage 07's
; overlay).
; HOW: The walk, DistanceXToPlayer and a compare, then a jump to $BD2F.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
WalkTowardUntilNear0BFC:
    .a8
    .i8
    jsr StepWalkByWorkE0BFC
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$4C
    bcs @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    jmp TurnAtEdgeOrCount0BFC

; @original StepWalkByWorkE0BFC 70:BCA0
; WHAT IT DOES: Faces the player and plays frame list 0; on the list's steps that report carry moves by an X speed
; of -4 or +4 by OBJ_WORK_E and moves down one pixel (Stage 07's overlay).
; HOW: FacePlayerPlayList0BFC with Y 0; a table read; ApplyVelocityX; a 16-bit INC of Y.
; Converted: the slot's position and speed words are reached by the slot doubled (LDW_X, STW_X); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StepWalkByWorkE0BFC:
    .a8
    .i8
    ldy #$00
    CALL FacePlayerPlayList0BFC
    bcc @at0
    ldy OBJ_WORK_E,x
    lda StepWalkByWorkE0BFCSpeeds,y
    STW_X OBJ_VX+1
    CALL VecApplyVelocityX
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    inc OBJ_Y,x                 ; one 16-bit increment (the original's INC, BNE, INC)
    sep #$20
    .a8
    plx
@at0:
    rts

; @original TurnAtEdgeOrCount0BFC 70:BD2F
; WHAT IT DOES: Probes the terrain with height 6: with no bit 0 for request $09 or with bit 1 for request $22,
; restarts the animation in state 5, substate 0; otherwise counts OBJ_WORK_D down and at 0 restarts it in state 4
; (Stage 07's overlay).
; HOW: Two ProbeTerrain calls with zProduct1 6; TileHit and the result tested by bit.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
TurnAtEdgeOrCount0BFC:
    .a8
    .i8
    lda #$06
    sta <SpriteFlipMask
    lda #$09
    CALL VecProbeTerrain
    lda TileHit
    and #$01
    beq @at0
    lda #$06
    sta <SpriteFlipMask
    lda #$22
    CALL VecProbeTerrain
    and #$02
    beq @at1
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    lda #$05
    sta OBJ_STATE,x
    rts
@at1:
    dec OBJ_WORK_D,x
    bne @at2
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
@at2:
    rts

; @original WalkAwayUntilFar0BFC 70:BD6C
; WHAT IT DOES: Walks a step (StepWalkByWorkE0BFC) with OBJ_WORK_E the opposite of its facing; at $6C or more from
; the player along X goes to state 2; then checks the ground ahead (TurnAtEdgeOrCount0BFC) (Stage 07's overlay).
; HOW: The walk, EOR #1, DistanceXToPlayer and a compare, then a jump to $BD2F.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
WalkAwayUntilFar0BFC:
    .a8
    .i8
    jsr StepWalkByWorkE0BFC
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$6C
    bcc @at0
    lda #$02
    sta OBJ_STATE,x
@at0:
    jmp TurnAtEdgeOrCount0BFC

; @original ThrowOnFrame47_0BFC 70:BD86
; WHAT IT DOES: Faces the player and plays frame list 2; on a step with carry at frame $47 starts kind $39 at its
; place in a free slot from $30; at the list's end restarts its animation in state 3, steps OBJ_WORK_F on and sets
; OBJ_WORK_D to the wait its low two bits pick (Stage 07's overlay).
; HOW: FacePlayerPlayList0BFC with Y 2; FindFreeSlotFrom30, StartObjectAtPlace; a table read.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ThrowOnFrame47_0BFC:
    .a8
    .i8
    ldy #$02
    CALL FacePlayerPlayList0BFC
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$47
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$39
    CALL VecStartObjectAtPlace
    rts
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    inc OBJ_WORK_F,x
    lda OBJ_WORK_F,x
    and #$03
    tay
    lda ThrowOnFrame47_0BFCWaits,y
    sta OBJ_WORK_D,x
@at1:
    rts

; @original LeapBySubstate0BFC 70:BDC9
; WHAT IT DOES: Runs the step of the object's substate: 0 LeapAfterList0BFC, 1 LandThenSubstate0BFC, 2
; LandListThenState3_0BFC (Stage 07's overlay).
; HOW: Twice the substate indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LeapBySubstate0BFC:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda LeapBySubstate0BFCSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original LeapAfterList0BFC 70:BDE1
; WHAT IT DOES: Faces the player and plays frame list 4; at its end leaps: X speed -2 or +2 by OBJ_WORK_E (by its
; facing turned when OBJ_START_ARG is not 0), Y speed -3, animation restarted and substate stepped on (Stage 07's
; overlay).
; HOW: FacePlayerPlayList0BFC with Y 4; table reads; stores. 16-bit runs (rep #$20 / sep #$20): OBJ_VX, OBJ_VY.
; Converted: the slot's position and speed words are reached by the slot doubled (LDW_X, STW_X); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LeapAfterList0BFC:
    .a8
    .i8
    ldy #$04
    CALL FacePlayerPlayList0BFC
    bne @at0
    ldy OBJ_WORK_E,x
    lda LeapAfterList0BFCSpeeds,y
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
    lda OBJ_START_ARG,x
    beq @at0
    lda OBJ_FACING_LEFT,x
    eor #$01
    tay
    lda LeapAfterList0BFCSpeeds,y
    STW_X OBJ_VX+1
@at0:
    rts

; @original LandListThenState3_0BFC 70:BE24
; WHAT IT DOES: Faces the player and plays frame list 6; at its end restarts its animation in state 3, substate 0
; (Stage 07's overlay).
; HOW: FacePlayerPlayList0BFC with Y 6, then stores.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LandListThenState3_0BFC:
    .a8
    .i8
    ldy #$06
    CALL FacePlayerPlayList0BFC
    bne @at0
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original LoadAndStartFollowers0BFD 71:C05F
; WHAT IT DOES: Loads its record; with OBJ_START_ARG below $80 starts that many objects of kind $3C at its place in
; the slots after it (OBJ_START_ARG $81 up, OBJ_WORK_M its slot, OBJ_WORK_N its slot plus the count), counting
; OBJ_START_ARG down to 0; then clears bit 7 of OBJ_START_ARG, faces left when its bit 0 is clear, and sets its
; side speed, a random wait and a random OBJ_WORK_F:OBJ_WORK_G (Stage 07's overlay).
; HOW: A loop of ClearObjectInY and StartObjectAtPlace; SideStepByArg0BFD, RandomWaitDE0BFD, RandomSpeedFG0BFD.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
LoadAndStartFollowers0BFD:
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
    lda #$3C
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
    CALL SideStepByArg0BFD
    CALL RandomWaitDE0BFD
    CALL RandomSpeedFG0BFD
    rts

; @original CountWaitAndSpeed0BFD 71:C10E
; WHAT IT DOES: Runs both counts of the object: WaitThenState2_0BFD, then CountFGThenState3_0BFD (Stage 07's
; overlay).
; HOW: Two calls.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
CountWaitAndSpeed0BFD:
    .a8
    .i8
    jsr WaitThenState2_0BFD
    jsr CountFGThenState3_0BFD
    rts

; @original WaitThenState2_0BFD 71:C115
; WHAT IT DOES: With OBJ_WORK_D:OBJ_WORK_E at 0 takes a new random wait (RandomWaitDE0BFD) and restarts its
; animation in state 2; otherwise counts it down by 1 (Stage 07's overlay).
; HOW: An ORA test; a 16-bit subtract.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
WaitThenState2_0BFD:
    .a8
    .i8
    lda OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    bne @at0
    CALL RandomWaitDE0BFD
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

; @original CountFGThenState3_0BFD 71:C13E
; WHAT IT DOES: While its X high byte is 0, counts OBJ_WORK_F:OBJ_WORK_G down by 1; at 0 takes a new random value
; (RandomSpeedFG0BFD) and restarts its animation in state 3, substate 0 (Stage 07's overlay).
; HOW: A test of X high; an ORA test; a 16-bit subtract.
; Converted: the slot's position and speed words are reached by the slot doubled (LDW_X, STW_X); calls of other files'
; routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
CountFGThenState3_0BFD:
    .a8
    .i8
    LDW_X OBJ_X+1
    bne @at0
    lda OBJ_WORK_F,x
    ora OBJ_WORK_G,x
    bne @at1
    CALL RandomSpeedFG0BFD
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

; @original ThrowBySubstate0BFD 71:C1A4
; WHAT IT DOES: Runs the step of the object's substate: 0 PickThrow0BFD, 1 ThrowKindByPick0BFD, 2
; ListByPickAndJ0BFD, 3 RepeatOrStand0BFD (Stage 07's overlay).
; HOW: Twice the substate indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ThrowBySubstate0BFD:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ThrowBySubstate0BFDSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original LaunchFlyByState0BFD 71:C330
; WHAT IT DOES: Runs the step of the object's state: 0 LaunchWithKind3F0BFD, 1 WaitThenBoxOn0BFD, 2
; FlyByListWorkD0BFD (Stage 07's overlay).
; HOW: Twice the state indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LaunchFlyByState0BFD:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda LaunchFlyByState0BFDSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original ByStateThenFollowY0BFD 71:C410
; WHAT IT DOES: Runs its state's step (BoxedByState0BFD), then takes its owner's Y (FollowOwnerY0BFD) (Stage 07's
; overlay).
; HOW: A call, then a jump to $C3C0.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ByStateThenFollowY0BFD:
    .a8
    .i8
    jsr BoxedByState0BFD
    JUMP FollowOwnerY0BFD

; @original BoxedByState0BFD 71:C416
; WHAT IT DOES: Runs the step of the object's state: 0 StartWithKind3FAtOne0BFD, 1 CountSoundBoxOn0BFD, 2
; AnimateBoxedTimed0BFD (Stage 07's overlay).
; HOW: Twice the state indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BoxedByState0BFD:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BoxedByState0BFDSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original CountSoundBoxOn0BFD 71:C465
; WHAT IT DOES: Counts OBJ_WORK_E down; at 0 sounds $26, sets OBJ_WORK_E to $40 and OBJ_HITBOX_ON to 2, and steps
; the state on (Stage 07's overlay).
; HOW: DEC, SoundCommand, stores.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
CountSoundBoxOn0BFD:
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

; @original ShiftAngleTrail0BFD 71:C543
; WHAT IT DOES: Takes state 4 when hit (State4SoundWhenHit0BFD), marks its parts by its blink
; (MarkPartsByBlink0BFD) and runs its state's step (ChainByState0BFD); then shifts the overlay's 128-byte trail at
; $C5F7 back by one and puts OBJ_WORK_D plus $80 in its first byte (Stage 07's overlay).
; HOW: Three calls; a copy loop by Y from $7F down to 1; an add and a store.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
ShiftAngleTrail0BFD:
    .a8
    .i8
    CALL State4SoundWhenHit0BFD
    CALL MarkPartsByBlink0BFD
    jsr ChainByState0BFD
    ldy #$7F
@at0:
    lda Stage07AngleTrail,y
    sta Stage07AngleTrail+1,y
    dey
    bne @at0
    lda OBJ_WORK_D,x
    clc
    adc #$80
    sta Stage07AngleTrail+1
    rts

; @original ChainByState0BFD 71:C5AA
; WHAT IT DOES: Runs the step of the object's state: 0 StartNineLinks0BFD, 1 SwayByRowStep0BFD, 2
; StartKindC2ThenState1_0BFD, 3 DragThenBySubstate0BFD, 4 CollapseAndClear0BFE (Stage 07's overlay).
; HOW: Twice the state indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ChainByState0BFD:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ChainByState0BFDSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original SwayByRowStep0BFD 71:C677
; WHAT IT DOES: Takes its next state on its timer, drags its chain, eases its speed and scales the cosine by its
; row; adds the scaled cosine to OBJ_WORK_D:OBJ_WORK_E and the row's other word to OBJ_WORK_K:OBJ_WORK_L; when that
; add carries out, picks a row 0 to 3 at random into OBJ_WORK_M and clears OBJ_WORK_D, E, K and L (Stage 07's
; overlay).
; HOW: NextStateOnTimer0BFD, DragChainAndMove0BFD, EaseWorkFToTarget0BFD, ScaleByLinkRow0BFD; 16-bit adds of
; zProduct and zMultiplier; NextRandom.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
SwayByRowStep0BFD:
    .a8
    .i8
    CALL NextStateOnTimer0BFD
    CALL DragChainAndMove0BFD
    CALL EaseWorkFToTarget0BFD
    CALL ScaleByLinkRow0BFD
    lda OBJ_WORK_E,x
    clc
    adc <SpriteFlipMask
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    adc <zPlaneRowsLeft
    sta OBJ_WORK_D,x
    lda OBJ_WORK_L,x
    clc
    adc <zSetUpColumnsLeft
    sta OBJ_WORK_L,x
    lda OBJ_WORK_K,x
    adc <zTransposeRowsLeft
    sta OBJ_WORK_K,x
    bcc @at0
    CALL VecNextRandom
    and #$03
    sta OBJ_WORK_M,x
    stz OBJ_WORK_D,x
    stz OBJ_WORK_E,x
    stz OBJ_WORK_K,x
    stz OBJ_WORK_L,x
@at0:
    rts

; @original DragThenBySubstate0BFD 71:C7EE
; WHAT IT DOES: Drags its chain and eases its speed, then runs the step of its substate: 0 AimOrBackToState1_0BFE,
; 1 TurnToZeroBy2_0BFE, 2 TimedAimSound0BFE, 3 TurnTowardWorkH0BFE, 4 TurnToZeroThenState1_0BFE (Stage 07's
; overlay).
; HOW: DragChainAndMove0BFD, EaseWorkFToTarget0BFD; twice the substate indexes a word table. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original; calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
DragThenBySubstate0BFD:
    .a8
    .i8
    CALL DragChainAndMove0BFD
    CALL EaseWorkFToTarget0BFD
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda DragThenBySubstate0BFDSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original AimOrBackToState1_0BFE 71:C810
; WHAT IT DOES: With the angle from its ninth link to the player $50 to $AF, puts the nine links in state 2, sets
; OBJ_WORK_I to $60 and steps the substate on; otherwise goes back to state 1 (Stage 07's overlay).
; HOW: AngleFromNinthToPlayer0BFD, two compares, SetNineAfterToState2_0BFE.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
AimOrBackToState1_0BFE:
    .a8
    .i8
    CALL AngleFromNinthToPlayer0BFD
    cmp #$50
    bcc @at0
    cmp #$B0
    bcs @at0
    CALL SetNineAfterToState2_0BFE
    lda #$60
    sta OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
    rts
@at0:
    lda #$01
    sta OBJ_STATE,x
    rts

; @original TimedAimSound0BFE 71:C861
; WHAT IT DOES: Counts OBJ_WORK_I down; at 0 aims its links at the player (AimNineLinksAtPlayer0BFE), sounds $B0,
; sets OBJ_WORK_I to $30 and steps the substate on (Stage 07's overlay).
; HOW: DEC, the call, SoundCommand, stores.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
TimedAimSound0BFE:
    .a8
    .i8
    dec OBJ_WORK_I,x
    bne @at0
    jsr AimNineLinksAtPlayer0BFE
    lda #$B0
    CALL VecSoundCommand
    lda #$30
    sta OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original AimNineLinksAtPlayer0BFE 71:C877
; WHAT IT DOES: Takes the angle from its ninth link to the player, held to $50 to $B0 and rounded down to a
; multiple of 8, into OBJ_WORK_H of the object and of the nine slots after it (Stage 07's overlay).
; HOW: AngleFromNinthToPlayer0BFD, ClampA50ToB0_0BFE, AND #$F8; a store loop.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
AimNineLinksAtPlayer0BFE:
    .a8
    .i8
    CALL AngleFromNinthToPlayer0BFD
    CALL ClampA50ToB0_0BFE
    and #$F8
    sta OBJ_WORK_H,x
    sta <zTemp00
    txa
    tay
    iny
    lda #$09
    sta <zTemp01
@at0:
    lda <zTemp00
    sta OBJ_WORK_H,y
    iny
    dec <zTemp01
    bne @at0
    rts

; @original CollapseAndClear0BFE 71:C8EC
; WHAT IT DOES: In substate 0 puts the nine links in state 3, sets frame $78 and OBJ_WORK_O $60, takes the hit box
; off and sets X speed 0 and Y speed -$400; then counts OBJ_WORK_O down, dropping pieces on its counts
; (PieceOnCount0BFE) and falling, and removes itself at 0 (Stage 07's overlay).
; HOW: SetNineAfterToState3_0BFE and stores; DEC, ApplyGravityUnlimited, ApplyVelocity, ClearObject. 16-bit runs (rep #$20 / sep #$20): OBJ_VX, OBJ_VY.
; Converted: the slot's position and speed words are reached by the slot doubled (LDW_X, STW_X); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CollapseAndClear0BFE:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    bne @at0
    CALL SetNineAfterToState3_0BFE
    lda #$78
    sta OBJ_FRAME,x
    lda #$60
    sta OBJ_WORK_O,x
    stz OBJ_HITBOX_ON,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VX,x
    lda #$FC00
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_SUBSTATE,x
    rts
@at0:
    dec OBJ_WORK_O,x
    bne @at1
    JUMP VecClearObject
@at1:
    CALL PieceOnCount0BFE
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original LinkByState0BFE 71:C969
; WHAT IT DOES: Runs the step of the object's state: 0 loads its record, 1 AimLinkFromBuffer0BFE, 2
; EaseThenBySubstate0BFE, 3 LaunchLandBySubstate0BFE (Stage 07's overlay).
; HOW: Twice the state indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LinkByState0BFE:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda LinkByState0BFESteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original LaunchLandBySubstate0BFE 71:CA64
; WHAT IT DOES: Runs the step of the object's substate: 0 LaunchByStep0BFE, 1 LandOrClearLow0BFE, 2
; FlickerThenBecomeL0BFE (Stage 07's overlay).
; HOW: Twice the substate indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LaunchLandBySubstate0BFE:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda LaunchLandBySubstate0BFESteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original ShotByState0BFE 71:CB13
; WHAT IT DOES: Runs the step of the object's state: 0 LoadRecordWorkF8E9_0BFE, 1 StepDownOwnerChain0BFE, 2
; ShotFromOwner0BFE, 3 FlyUntilOutside0BFE (Stage 07's overlay).
; HOW: Twice the state indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ShotByState0BFE:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ShotByState0BFESteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original FaceHitThenByState0BFE 71:CC22
; WHAT IT DOES: Steps OBJ_WORK_G on, faces the player in the states that do so, takes state 6 when hit, then runs
; the step of its state: 0 StartKind47Next0BFE, 1 LandThenNearPlayer0BFE, 2 ListThenBoxOn0BFE, 3
; AdvanceUntilNear0BFE, 4 BackOffUntilFar0BFE, 5 AttackBySubstate0BFE, 6 WakeTurnBySubstate0BFE (Stage 07's
; overlay).
; HOW: INC; FacePlayerInStates0BFE, State6SoundWhenHit0BFE; twice the state indexes a word table. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original; calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FaceHitThenByState0BFE:
    .a8
    .i8
    inc OBJ_WORK_G,x
    CALL FacePlayerInStates0BFE
    CALL State6SoundWhenHit0BFE
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda FaceHitThenByState0BFESteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original AdvanceUntilNear0BFE 71:CCC9
; WHAT IT DOES: Steps while landed with OBJ_WORK_E its facing; within $54 of the player along X goes to state 4,
; otherwise goes on to DodgeOrCountToState5_0BFE (Stage 07's overlay).
; HOW: StepWhileLanded0BFE, DistanceXToPlayer and a compare.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it, for StepWhileLanded0BFE.
; Exit: A, X, Y and the flags as its last instruction or call left them.
AdvanceUntilNear0BFE:
    .a8
    .i8
    CALL StepWhileLanded0BFE
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$54
    bcc @at0
    jmp DodgeOrCountToState5_0BFE
@at0:
    lda #$04
    sta OBJ_STATE,x
    rts

; @original DodgeOrCountToState5_0BFE 71:CD0F
; WHAT IT DOES: When the player is in state 3 and the sign of his X speed equals the object's OBJ_FACING_LEFT,
; restarts its animation in state 5, substate 8; otherwise counts OBJ_WORK_H down and at 0 restarts it in state 5,
; substate 0 (Stage 07's overlay).
; HOW: Slot 0's state and X speed bit 7 rolled to bit 0; a compare; DEC. 16-bit runs (rep #$20 / sep #$20): OBJ_VX.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
DodgeOrCountToState5_0BFE:
    .a8
    .i8
    lda OBJ_STATE
    cmp #$03
    bne @at0
    rep #$20
    .a16
    lda OBJ_VX                  ; the two ROLs of the word: the sign in bit 0, bit 14 in the carry as the original
    rol a
    rol a
    and #$0001
    sep #$20
    .a8
    cmp OBJ_FACING_LEFT,x
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
    lda #$08
    sta OBJ_SUBSTATE,x
    rts
@at0:
    dec OBJ_WORK_H,x
    bne @at1
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original BackOffUntilFar0BFE 71:CD47
; WHAT IT DOES: Steps while landed with OBJ_WORK_E the opposite of its facing; at $6C or more from the player along
; X goes to state 3, otherwise goes on to DodgeOrCountToState5_0BFE (Stage 07's overlay).
; HOW: StepWhileLanded0BFE, EOR #1, DistanceXToPlayer and a compare.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it, for StepWhileLanded0BFE.
; Exit: A, X, Y and the flags as its last instruction or call left them.
BackOffUntilFar0BFE:
    .a8
    .i8
    CALL StepWhileLanded0BFE
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$6C
    bcs @at0
    jmp DodgeOrCountToState5_0BFE
@at0:
    lda #$03
    sta OBJ_STATE,x
    rts

; @original AttackBySubstate0BFE 71:CD62
; WHAT IT DOES: Runs the step of the object's substate: 0 PickPhaseOfFour0BFE, 1 SetFrame89Wait28_0BFE, 2
; HoldFrame89ThenLeapBack0BFE, 3 BackSlideListA0BFE, 4 BackSlideListB0BFE, 5 JumpAtPlayer0BFE, 6
; FrameBySignLand0BFE, 7 and $0A ListThenState3_0BFE, 8 HopAtPlayer0BFE, 9 LandFrontColumn0BFE (Stage 07's
; overlay).
; HOW: Twice the substate indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
AttackBySubstate0BFE:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda AttackBySubstate0BFESteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original HoldFrame89ThenLeapBack0BFE 71:CDB6
; WHAT IT DOES: Shows frame $89, lands in place and counts OBJ_WORK_D down; within $30 of the player takes a speed
; away from him by its facing into OBJ_WORK_I:OBJ_WORK_J and substate 3 or 4 by bit 1 of its Y; at 0 goes to state
; 3, substate 0 (Stage 07's overlay).
; HOW: SlideByFacing0BFE, the X speed cleared, DEC, DistanceXToPlayer; a word table by twice the facing. 16-bit runs (rep #$20 / sep #$20): OBJ_VX.
; Converted: the slot's position and speed words are reached by the slot doubled (LDW_X, STW_X); calls of other files'
; routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
HoldFrame89ThenLeapBack0BFE:
    .a8
    .i8
    lda #$89
    sta OBJ_FRAME,x
    CALL SlideByFacing0BFE
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VX,x
    sep #$20
    .a8
    plx
    dec OBJ_WORK_D,x
    beq @at0
    CALL VecDistanceXToPlayer
    cmp #$30
    bcs @at1
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    lda HoldFrame89ThenLeapBack0BFESpeeds+1,y
    sta OBJ_WORK_I,x
    lda HoldFrame89ThenLeapBack0BFESpeeds,y
    sta OBJ_WORK_J,x
    LDW_X OBJ_Y
    lsr a
    and #$01
    clc
    adc #$03
    sta OBJ_SUBSTATE,x
@at1:
    rts
@at0:
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original BackSlideListA0BFE 71:CE12
; WHAT IT DOES: Slides and slows (SlideAndSlow0BFE) and plays the frame list at $CE2B; at its end goes to state 4,
; substate 0 (Stage 07's overlay).
; HOW: The call, StepObjectFrames, stores. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BackSlideListA0BFE:
    .a8
    .i8
    CALL SlideAndSlow0BFE
    rep #$20
    .a16
    lda #.loword(List_71_CE2B)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original BackSlideListB0BFE 71:CE6A
; WHAT IT DOES: Slides and slows (SlideAndSlow0BFE) and plays the frame list at $CE83; at its end goes to state 4,
; substate 0 (Stage 07's overlay).
; HOW: The call, StepObjectFrames, stores. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BackSlideListB0BFE:
    .a8
    .i8
    CALL SlideAndSlow0BFE
    rep #$20
    .a16
    lda #.loword(List_71_CE83)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original WakeTurnBySubstate0BFE 71:CF6B
; WHAT IT DOES: Runs the step of the object's substate: 0 HitBoxOffWait40_0BFE, 1 LandListThenWakeNext0BFE, 2
; TurnDownTimed0BFE, 3 TurnUpTimed0BFE (Stage 07's overlay).
; HOW: Twice the substate indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
WakeTurnBySubstate0BFE:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda WakeTurnBySubstate0BFESteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original LoadRecordFrameByArg0BFF 71:D084
; WHAT IT DOES: In state 0 loads the object's record and sets its frame to OBJ_START_ARG and its sprite set to 6
; (Stage 07's overlay).
; HOW: A test of the state, LoadObjectRecord, two stores.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadRecordFrameByArg0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
@at0:
    rts

; @original BreakWallByState0BFF 71:D098
; WHAT IT DOES: Runs the step of the object's state: 0 LoadRecordDrawTiles09_0BFF, 1 BreakWallOnHit0BFF (Stage 07's
; overlay).
; HOW: Twice the state indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BreakWallByState0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BreakWallByState0BFFSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original LoadRecordInState0_0BFF 71:D10C
; WHAT IT DOES: In state 0 loads the object's record (Stage 07's overlay).
; HOW: A test of the state, LoadObjectRecord.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadRecordInState0_0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
@at0:
    rts

; @original StoodOnThenSink0BFF 71:D28A
; WHAT IT DOES: In state 0 loads its record with sprite set 6 and frame $11; in state 1, once the player stands on
; it (StandOnUnlessSide2_0BFF), sets OBJ_WORK_D $20, records its event and steps on; in state 2 counts OBJ_WORK_D
; down to the next state; in state 3 speeds down by $14 a frame until its Y low is $BA, then moves at Y speed $40;
; in state 4, from Y low $C2, removes itself when its Y high is not 0, else flips its frame between $11 and 0; from
; state 1 on it keeps the player's contact each frame (Stage 07's overlay).
; HOW: A chain of DEC tests of the state; RecordObjectEvent; a 16-bit add to Y speed; ApplyVelocity; ends in
; ClearCarry0BFF.
; Converted: the slot's position and speed words are reached by the slot doubled (LDW_X, STW_X); calls of other files'
; routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
StoodOnThenSink0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$11
    sta OBJ_FRAME,x
@at2:
    rts
@at0:
    dec a
    bne @at1
    CALL StandOnUnlessSide2_0BFF
    bcc @at2
    lda #$20
    sta OBJ_WORK_D,x
    CALL VecRecordObjectEvent
    inc OBJ_STATE,x
    rts
@at1:
    dec a
    bne @at3
    CALL StandOnUnlessSide2_0BFF
    dec OBJ_WORK_D,x
    bne @at2
    inc OBJ_STATE,x
    rts
@at3:
    dec a
    beq @sk1366
    jmp @at4
@sk1366:
    CALL StandOnUnlessSide2_0BFF
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0014                  ; one 16-bit add (the original's low add and carried INC of the high byte)
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocity
    LDW_X OBJ_Y
    cmp #$BA
    bcs @sk1379
    jmp @at2
@sk1379:
    inc OBJ_STATE,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0040
    sta OBJ_VY,y
    sep #$20
    .a8
    rts
@at4:
    CALL StandOnUnlessSide2_0BFF
    CALL VecApplyVelocity
    LDW_X OBJ_Y
    cmp #$C2
    bcs @sk1390
    jmp @at2
@sk1390:
    LDW_X OBJ_Y+1
    beq @at6
    JUMP VecClearObject
@at6:
    lda OBJ_FRAME,x
    eor #$11
    sta OBJ_FRAME,x
    JUMP ClearCarry0BFF

; @original SecretWallByState0BFF 71:D451
; WHAT IT DOES: Runs the step of the object's state: 0 LoadRecordScreenY0BFF, 1 SecretWallOnHit0BFF, 2
; StateOnWhenField85Is2_0BFF, 3 StateOnAndMarkField8C0BFF, 4 StateOnUnlessField8CSet0BFF, 5 steps the state on, 6
; does nothing (Stage 07's overlay).
; HOW: Twice the state indexes a word table; a jump through zTemp00/01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SecretWallByState0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda SecretWallByState0BFFSteps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (ZeroPage)

; @original StateOnWhenField85Is2_0BFF 71:D4B7
; WHAT IT DOES: Steps the object's state on when zField85 is 2 (Stage 07's overlay).
; HOW: A compare, then INC or a jump to the RTS at $D4CA.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StateOnWhenField85Is2_0BFF:
    .a8
    .i8
    lda <zField85
    cmp #$02
    bne ReturnFromStep0BFF
    inc OBJ_STATE,x
    rts

; @original ReturnFromStep0BFF 71:D4CA
; WHAT IT DOES: Returns at once: the RTS that ends StateOnAndMarkField8C0BFF, which the steps beside it jump to
; when they do nothing (Stage 07's overlay).
; HOW: RTS.
; Entry: nothing. Exit: A, X, Y and the flags as its last instruction or call left them.
ReturnFromStep0BFF:
    .a8
    .i8
    rts

; @original StateOnUnlessField8CSet0BFF 71:D4CB
; WHAT IT DOES: Steps the object's state on unless zField8C bit 7 is set (Stage 07's overlay).
; HOW: A test of N, then INC or a jump to the RTS at $D4CA.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StateOnUnlessField8CSet0BFF:
    .a8
    .i8
    lda <zField8C
    bmi ReturnFromStep0BFF
; @entry StateOnUnlessField8CSet0BFF_LD4CF 71:D4CF
StateOnUnlessField8CSet0BFF_LD4CF:
    .a8
    .i8
    inc OBJ_STATE,x
    rts

; @original AnimateTilesByScroll0BFF 71:D4D3
; WHAT IT DOES: In state 0 loads its record; each frame takes scroll layer 1's X less this frame's step, and copies
; the VRAM rows picked by its high byte, rounded by the low byte's bit 7, plus 8 and held to 0 to $1F
; (CopyEightVramRows0BFF), so the tiles follow the scroll (Stage 07's overlay).
; HOW: A 16-bit subtract of ScrollStepX from the scroll's X (index 1), ASL and ADC #8, AND #$1F, the call.
; Converted: the original names layer 1 of the scroll words by an offset of 7 from the layer 0 name (ScrollXLo-7 is
; ScrollXFrac[1], ScrollXHi-7 ScrollX[1]'s low byte, ScrollStepXHi-7 ScrollStepX[1]'s low byte, ScrollYHiScreen-7 its
; high byte); the copy is hardware (CopyEightVramRows0BFF).
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
AnimateTilesByScroll0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
@at0:
    lda ScrollX+2               ; ScrollXHi-7: the low byte of layer 1's X, over
    xba
    lda ScrollXFrac+1           ; the original's ScrollXLo-7: the fraction byte of scroll layer 1's X
    rep #$20
    .a16
    sec
    sbc ScrollStepX+2           ; minus layer 1's step along X (one word)
    sta <zTemp00                ; zTemp00-01 the difference
    sep #$20
    .a8
    asl <zTemp00
    lda <zTemp01
    adc #$08
    and #$1F
    CALL CopyEightVramRows0BFF
    rts

; @original WaitPlayerYThenFade0BFF 71:D621
; WHAT IT DOES: In state 0 loads its record with sprite set 6 and frame $29; in state 1, once the player's Y low is
; $AA, calls the CD fade ($E02D) with $0C and steps on; in state 2 counts OBJ_WORK_D down by 2 and at 0 sets
; zModeEvents bit 1 and zFieldA3 to $0E (Stage 07's overlay).
; HOW: DEC tests of the state; vec_cd_fade with X kept on the stack; SMB1.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
WaitPlayerYThenFade0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$29
    sta OBJ_FRAME,x
@at2:
    rts
@at0:
    dec a
    bne @at1
    lda OBJ_Y+0
    cmp #$AA
    bne @at2
    phx
    lda #$0C
    CALL BiosCdFade
    plx
    inc OBJ_STATE,x
    rts
@at1:
    dec OBJ_WORK_D,x
    dec OBJ_WORK_D,x
    bne @at2
    SMB_KEEP 1, <zModeEvents
    lda #$0E
    sta <zFieldA3
    rts

; ---- the disc's tables and lists this file reads (made into this file's bank by the build) ----
; @disc load stage 7
; @disc bytes HoldGuardsAroundIt0BFBOffsets 70:B7FE 6
; @disc bytes StepWalkByWorkE0BFCSpeeds 70:BCBB 6 at=ThrowOnFrame47_0BFCWaits:2
; @disc bytes LeapAfterList0BFCSpeeds 70:BE17 2
; @disc bytes HoldFrame89ThenLeapBack0BFESpeeds 71:CDF7 4
; @disc bytes List_70_B5F8 70:B5F8 9
; @disc bytes List_71_CE2B 71:CE2B 9
; @disc bytes List_71_CE83 71:CE83 13
; @disc code ShoveByState0BFBSteps 70:B1EB 3 map=4000:69 pick=40D2:VecLoadObjectRecord,B1F1:ShoveToEdgeWhenHit0BFB,B24A:ShoveToEdgeWhenHit0BFB_at0
; @disc code BreakPairByState0BFBSteps 70:B2B7 3 map=4000:69 pick=B2BD:LoadRecordBoxDown08_0BFB,B2C6:BreakWithNextSlot0BFB,B2ED:BreakWithNextSlot0BFB_at0
; @disc code GuardThenFallByState0BFBSteps 70:B300 3 map=4000:69 pick=B306:LoadRecordBoxDown4B_0BFB,B30F:SoundAndGuardOnHit0BFB,B321:FallThenClearLow0BFB
; @disc code RiseSteerByState0BFBSteps 70:B511 7 map=4000:69 pick=B56C:JustLoadRecord0BFB,B570:RiseAtScreen3_0BFB,B58D:RiseToListEnd0BFB,B5C9:OpenAndStartList0BFB,B646:SteerTowardPlayer0BFB,B6B7:BackAwayFromPlayer0BFB,B6FC:DefeatBySubstate0BFB
; @disc code DefeatBySubstate0BFBSteps 70:B70E 3 map=4000:69 pick=B714:DefeatSoundsAndRecord0BFB,B732:CountThenFall0BFB,B743:MoveThenOpenScroll0BFB
; @disc code AngleFrameByState0BFBSteps 70:B7D0 3 map=4000:69 pick=40D2:VecLoadObjectRecord,B7D6:FrameByAngleUntilHit0BFB,B804:FallDroppingPieces0BFC
; @disc code OrbitByState0BFCSteps 70:B84B 3 map=4000:69 pick=B851:StartAngleByArg0BFC,B861:OrbitSlot4C0BFC,B8B5:FallFromRest0BFC
; @disc code LeapBySubstate0BFCSteps 70:BDDB 3 map=4000:69 pick=BDE1:LeapAfterList0BFC,BE19:LandThenSubstate0BFC,BE24:LandListThenState3_0BFC
; @disc code ThrowBySubstate0BFDSteps 71:C1B6 4 map=4000:69 pick=C1BE:PickThrow0BFD,C224:ThrowKindByPick0BFD,C269:ListByPickAndJ0BFD,C2A5:RepeatOrStand0BFD
; @disc code LaunchFlyByState0BFDSteps 71:C342 3 map=4000:69 pick=C348:LaunchWithKind3F0BFD,C3A5:WaitThenBoxOn0BFD,C3D4:FlyByListWorkD0BFD
; @disc code BoxedByState0BFDSteps 71:C428 3 map=4000:69 pick=C42E:StartWithKind3FAtOne0BFD,C465:CountSoundBoxOn0BFD,C47D:AnimateBoxedTimed0BFD
; @disc code ChainByState0BFDSteps 71:C5BC 5 map=4000:69 pick=C5C6:StartNineLinks0BFD,C677:SwayByRowStep0BFD,C7DA:StartKindC2ThenState1_0BFD,C7EE:DragThenBySubstate0BFD,C8EC:CollapseAndClear0BFE
; @disc code DragThenBySubstate0BFDSteps 71:C806 5 map=4000:69 pick=C810:AimOrBackToState1_0BFE,C843:TurnToZeroBy2_0BFE,C861:TimedAimSound0BFE,C8A5:TurnTowardWorkH0BFE,C8C5:TurnToZeroThenState1_0BFE
; @disc code LinkByState0BFESteps 71:C97B 4 map=4000:69 pick=40D2:VecLoadObjectRecord,C983:AimLinkFromBuffer0BFE,C9B9:EaseThenBySubstate0BFE,CA64:LaunchLandBySubstate0BFE
; @disc code LaunchLandBySubstate0BFESteps 71:CA76 3 map=4000:69 pick=CA7C:LaunchByStep0BFE,CACD:LandOrClearLow0BFE,CAE5:FlickerThenBecomeL0BFE
; @disc code ShotByState0BFESteps 71:CB25 4 map=4000:69 pick=CB2D:LoadRecordWorkF8E9_0BFE,CB3B:StepDownOwnerChain0BFE,CB66:ShotFromOwner0BFE,CBF2:FlyUntilOutside0BFE
; @disc code FaceHitThenByState0BFESteps 71:CC3D 7 map=4000:69 pick=CC86:StartKind47Next0BFE,CC9A:LandThenNearPlayer0BFE,CCAA:ListThenBoxOn0BFE,CCC9:AdvanceUntilNear0BFE,CD47:BackOffUntilFar0BFE,CD62:AttackBySubstate0BFE,CF6B:WakeTurnBySubstate0BFE
; @disc code AttackBySubstate0BFESteps 71:CD74 11 map=4000:69 pick=CD8A:PickPhaseOfFour0BFE,CDA8:SetFrame89Wait28_0BFE,CDB6:HoldFrame89ThenLeapBack0BFE,CE12:BackSlideListA0BFE,CE6A:BackSlideListB0BFE,CE90:JumpAtPlayer0BFE,CEE4:FrameBySignLand0BFE,CEFF:ListThenState3_0BFE,CF24:HopAtPlayer0BFE,CF60:LandFrontColumn0BFE
; @disc code WakeTurnBySubstate0BFESteps 71:CF7D 4 map=4000:69 pick=CF85:HitBoxOffWait40_0BFE,CF91:LandListThenWakeNext0BFE,CFCD:TurnDownTimed0BFE,CFFC:TurnUpTimed0BFE
; @disc code BreakWallByState0BFFSteps 71:D0AA 2 map=4000:69 pick=D0AE:LoadRecordDrawTiles09_0BFF,D0B7:BreakWallOnHit0BFF
; @disc code SecretWallByState0BFFSteps 71:D463 7 map=4000:69 pick=D471:LoadRecordScreenY0BFF,D481:LoadRecordScreenY0BFF_LD481,D482:SecretWallOnHit0BFF,D4B7:StateOnWhenField85Is2_0BFF,D4C1:StateOnAndMarkField8C0BFF,D4CB:StateOnUnlessField8CSet0BFF,D4CF:StateOnUnlessField8CSet0BFF_LD4CF
