; The enemy routines of asm/rondo/object/enemies_stage09_temp.s converted for the SA-1: object routines of the stage overlays whose enemy kinds the
; original lists together. Conventions: snes/game/player_input.s's head; macros: huc.inc, slot.inc and the word macros below.
;
; The tables and animation lists the routines read are the disc's own, as the overlay held them, declared by @disc lines (the lists
; the routines hand to StepObjectFrames in zTemp10-11 are local tables of this file: the callee reads them in the data bank it was called
; with). The words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export TouchesPlayerMark, CountBothPairs, HitRowByKindAndHits
.export HealAndClear, StepWithHitTable, FaceByCue
.export SwitchStateOnHitRow, AdvanceByHealth, JumpByStateTableF
.export StartTwinSpawner, WalkTowardPlayer, WalkSideways
.export WalkAndTurnAtEdges, PickNextAction, WalkAndPick
.export StepShootOnCue, PlayCueOnFrame, StartCueScript
.export StepFlyingCue, StepThenQuarterWait, StartShotRing
.export EnterStateWhenSlotClear, BurstOnLanding, StepFacingAndJump
.export MoveThenPick, PickGroundSpeedInWindow, InWindowRange
.export StartSplitterHigh, SwingAndPick, StartSplitterLow
.export ShootMoveAndPickSpeed, MaybeShootAhead, PickWaterOnTenth
.export PickWaterLevel, JumpByStateTableE, WaitForPage2
.export RiseUntilAboveGround, WaitForSlot10State4, FinalSpinAndEnd
.export StartOnPlayerAnimation, StartFallingSpark09, StepFallingSpark
.export FollowPlayerHitbox, StartNumberedPiece, RiseAndClear
.export RaiseStateAfterSlot10, StartChainLink, ChainCountdown
.export ChainSwings, ChainFollowsPrevious, StartKickedPiece
.export FallStepAndLeave, StepThenClear, JumpByStateTable
.export StartTracker, SwayThenReact, SwayOrAdvance
.export SwayThenFlip, SwayThenRestart, ClearAnimation
.export StepListByPhase, ReactAtWindowEdge, EnterNextAndReset
.export FlipSide, BobAndMove, SetSwaySpeed
.export StartThenStepList


.segment "CODE"
.a8
.i8

; The animation lists and records the routines point at (listed before the other tables: a pointer takes the first table that holds it).
; @disc load stage 22
; @disc bytes AnimList_LAEC3 70:AEC3 9
; @disc bytes AnimList_LAF89 70:AF89 9
; @disc bytes AnimList_LAFFE 70:AFFE 61
; @disc bytes AnimList_LB060 70:B060 7
; @disc bytes AnimList_LB101 70:B101 7
; @disc bytes AnimList_LB13B 70:B13B 15
; @disc bytes AnimList_LB781 70:B781 35
; @disc bytes AnimList_LB9F2 70:B9F2 17
; @disc bytes AnimList_LBA14 70:BA14 15
; @disc bytes AnimList_LC112 71:C112 7
; @disc bytes StartOnPlayerAnimationListPointer2_LB70B 70:B70B 13
; @disc bytes StartOnPlayerAnimationListPointer2_LB718 70:B718 13
; @disc bytes StepListByPhaseListPointer_LC109 71:C109 9
; @disc bytes StepListByPhaseListPointer_LC119 71:C119 5
; @disc bytes StepListByPhaseListPointer_LC11E 71:C11E 5

; @disc load stage 22
; @disc bytes SoundEffectTable_T 70:B7FB 22

; @original TouchesPlayerMark 70:B882
; WHAT IT DOES: Says, with C, whether a mark applies to the object: false (C clear) when the object has no state or is in state 4 or the player byte TimeSlowMode is 0;
; otherwise a table byte decides: with the player byte 2 the table at $A166, else the table at $A146, indexed by the wave counter's low three bits plus $18; a nonzero
; byte (zero for the first table) says yes (C set).
; HOW: Compares and a table read (bank 70).
; Untraced: the player byte 2 arm (B88E to B89A).
; Entry: X object. Exit: C the answer; A and N, Z as the last load or compare left them.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 5
; @disc bytes TouchesPlayerMarkValues 70:A146 256
; @disc bytes TouchesPlayerMarkValues2 70:A166 256
TouchesPlayerMark:
.a8
.i8
    lda OBJ_STATE,x
    beq @at0
    cmp #$04
    beq @at0
    lda TimeSlowMode
    beq @at0
    cmp #$02
    bne @at1
    lda <zWaveCounter
    and #$07
    clc
    adc #$18
    tay
    lda TouchesPlayerMarkValues2,y
    beq @at0
@at2:
    sec
    rts
@at1:
    lda <zWaveCounter
    and #$07
    clc
    adc #$18
    tay
    lda TouchesPlayerMarkValues,y
    bne @at2
@at0:
    clc
    rts

; @original CountBothPairs 70:B9DD
; WHAT IT DOES: Runs CountTimerPairDownOrRepick and CountAnglePairDownOrRepick.
; HOW: Two calls.
; Entry: X object. Exit: as the second, over the first's.
CountBothPairs:
.a8
.i8
    CALL CountTimerPairDownOrRepick
    CALL CountAnglePairDownOrRepick
    rts

; @original HitRowByKindAndHits 70:A28D
; WHAT IT DOES: Puts the byte of a table at $AB9F picked by 16 times OBJ_2EE0 plus the hits taken (OBJ_HIT_TAKEN) into zTemp00.
; HOW: Four shifts, an add, a table read (bank 70).
; Entry: X object. Exit: A the table byte, Y its index, C and V from the add.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes HitRowByKindAndHitsWords 70:AB9F 256
HitRowByKindAndHits:
.a8
.i8
    lda OBJ_WORK_A,x
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    lda OBJ_HIT_TAKEN,x
    clc
    adc <zTemp00
    tay
    lda HitRowByKindAndHitsWords,y
    sta <zTemp00
    rts

; @original HealAndClear 70:A6B0
; WHAT IT DOES: An item that heals: the player's health goes up $28 (to at most $5C) and the item is cleared; when the health is already $5C the object instead plays sound $0B
; and becomes a kind $9F in state 0 with a timer of 3.
; HOW: A compare, an add, a tail jump into ClearObject.
; Untraced: the full-health arm (A6B6) and the cap (A6D4).
; Entry: X object. Exit: the last compare, add or load.
HealAndClear:
.a8
.i8
    lda <zPlayerHealth
    cmp #$5C
    bne @at0
    lda #$0B
    CALL VecSoundCommand
    lda #$9F
    sta OBJ_KIND,x
    lda #$03
    sta OBJ_WORK_D,x
    stz OBJ_STATE,x
    rts
@at0:
    lda <zPlayerHealth
    clc
    adc #$28
    sta <zPlayerHealth
    cmp #$5C
    bcc @at1
    lda #$5C
    sta <zPlayerHealth
@at1:
    JUMP VecClearObject

; @original StepWithHitTable 70:AD47
; WHAT IT DOES: One frame: OBJ_WORK_G goes up, then FaceByCue, SwitchStateOnHitRow, AdvanceByHealth, SetHitboxFromFrameFive, and the code the state table at $AE42 names (JumpByStateTableF).
; HOW: INC and five calls.
; Entry: X object. Exit: as the code jumped to.
StepWithHitTable:
.a8
.i8
    inc OBJ_WORK_G,x
    jsr FaceByCue
    jsr SwitchStateOnHitRow
    jsr AdvanceByHealth
    CALL SetHitboxFromFrameFive
    jsr JumpByStateTableF
    rts

; @original FaceByCue 70:AD5A
; WHAT IT DOES: While the screen is not scrolling along X, and in a state the table at $AD70 marks, the object
; faces the way the player is (bit 0 of SideOfPlayer into its facing).
; HOW: Reads ScrollSpeedX and the table by state, then SideOfPlayer.
; Entry: X object. Exit: A and N, Z from the last load or AND; Y the state when the table was read.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes FaceByCueFacingLeft 70:AD70 24
FaceByCue:
.a8
.i8
    lda ScrollSpeedX
    bne @at0
    ldy OBJ_STATE,x
    lda FaceByCueFacingLeft,y
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @original SwitchStateOnHitRow 70:AD88
; WHAT IT DOES: For a state that a table at $ADB0 gives a row number, looks up the hit row (HitRowByKindAndHits); when that is not 0 the object takes the state a table at $ADC8 gives for the row,
; plays sound $9F and clears OBJ_SUBSTATE, OBJ_ANIM_STEP and OBJ_ANIM_TIMER.
; HOW: HitRowByKindAndHits, SoundCommand, table reads (bank 70).
; Entry: X object. Exit: see abi_sound_end.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes SwitchStateOnHitRowWords 70:ADB0 27
; @disc bytes SwitchStateOnHitRowState 70:ADC8 3
SwitchStateOnHitRow:
.a8
.i8
    ldy OBJ_STATE,x
    lda SwitchStateOnHitRowWords,y
    beq SwitchStateOnHitRow_E27
    sta <zTemp01
    jsr HitRowByKindAndHits
    lda <zTemp00
    beq SwitchStateOnHitRow_E27
    ldy <zTemp01
    lda SwitchStateOnHitRowState,y
    sta OBJ_STATE,x
    lda #$9F
    CALL VecSoundCommand
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
SwitchStateOnHitRow_E27:
    rts

; @original AdvanceByHealth 70:ADCB
; WHAT IT DOES: An object with a state moves to its next phase (OBJ_WORK_H) when its health OBJ_HEALTH falls below the limit a table at $AE09 gives for the phase (phase 2 moves on
; when bit 7 of the health is set): its state becomes the byte a table at $AE0B gives, the phase goes up, the animation and OBJ_SUBSTATE are reset, and from phase 2 its OBJ_PACE loses
; bits 3 to 6.
; HOW: Table reads (bank 70).
; Untraced: the phase 2 test (ADD7) and the OBJ_PACE mask (AE00).
; Entry: X object. Exit: the last compare, load or AND.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes AdvanceByHealthLimits 70:AE09 5
AdvanceByHealth:
.a8
.i8
    lda OBJ_STATE,x
    beq @at0
    ldy OBJ_WORK_H,x
    cpy #$02
    bne @at1
    lda OBJ_HEALTH,x
    and #$80
    bne @at2
    rts
@at1:
    lda OBJ_HEALTH,x
    cmp AdvanceByHealthLimits,y
    bcs @at0
@at2:
    lda AdvanceByHealthLimits+2,y
    sta OBJ_STATE,x
    inc OBJ_WORK_H,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    lda OBJ_WORK_H,x
    cmp #$02
    bcc @at0
    lda OBJ_PACE,x
    and #$87
    sta OBJ_PACE,x
@at0:
    rts

; @original JumpByStateTableF 70:AE30
; WHAT IT DOES: Goes to the code a table at $AE42 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
; SNES: its tables are read from the disc into this file (@disc); the jump goes through a table of this file's routines (near stubs for other files').
; @disc load stage 22
; @disc code JumpByStateTableFHandlers 70:AE42 15 pick=AE64:StartTwinSpawner,AE89:WalkTowardPlayer,AF2C:WalkAndPick,AF46:StepShootOnCue,AFDC:StepFlyingCue,B03B:StepThenQuarterWait,B067:StartShotRing,B0AE:EnterStateWhenSlotClear,B0B7:BurstOnLanding,B108:StepFacingAndJump,B239:StartParts09EB,B280:CountThenErupt09EB,B2AD:SinkOnWater09EB,B32B:CircleOnWater09EB,B3F2:RunListThenState13_09EB
JumpByStateTableF:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTableFHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original StartTwinSpawner 70:AE64
; WHAT IT DOES: Loads the object's record, clears OBJ_WORK_H, sets its wait to $60 and sets bit 2 of zField8E; then
; clears objects $11 and $12 and starts a kind $22 and a kind $27 at this object's place in them.
; HOW: LoadObjectRecord, ClearObjectInY, StartObjectAtPlace; the last is a tail jump.
; Entry: X object. Exit: A the last byte copied, N and Z from it, Y $12, C from the record.
StartTwinSpawner:
.a8
.i8
    CALL VecLoadObjectRecord
    stz OBJ_WORK_H,x
    lda #$60
    sta OBJ_WORK_E,x
    lda <zField8E
    ora #$04
    sta <zField8E
    ldy #$11
    CALL VecClearObjectInY
    lda #$22
    CALL VecStartObjectAtPlace
    ldy #$12
    CALL VecClearObjectInY
    lda #$27
    JUMP VecStartObjectAtPlace

; @original WalkTowardPlayer 70:AE89
; WHAT IT DOES: PickNextAction and WalkSideways, then the facing byte becomes the walk direction and, if the player is
; within $40 along X, the object enters state 2.
; HOW: DistanceXToPlayer.
; Untraced: the state 2 arm (AE9C).
; Entry: X object. Exit: the last compare, A the distance.
WalkTowardPlayer:
.a8
.i8
    jsr PickNextAction
    jsr WalkSideways
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_F,x
    CALL VecDistanceXToPlayer
    cmp #$40
    bcs @at0
    lda #$02
    sta OBJ_STATE,x
@at0:
    rts

; @original WalkSideways 70:AEA2
; WHAT IT DOES: Steps the walk animation (list $AEC3), sets the X speed to $FFC0 (left), reverses it when the object's
; direction byte OBJ_WORK_F is set, and moves with WalkAndTurnAtEdges.
; HOW: StepObjectFrames, NegateVelocityX, WalkAndTurnAtEdges.
; Entry: X object. Exit: as WalkAndTurnAtEdges.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
WalkSideways:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LAEC3)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    SLOT2X
    rep #$20
.a16
    lda #$FFC0
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    lda OBJ_WORK_F,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    jsr WalkAndTurnAtEdges
    rts

; @original WalkAndTurnAtEdges 70:AECC
; WHAT IT DOES: Moves the object along X; when its X plus the scroll reaches an edge (page 3 from $30, or any other
; page below $48) it turns round: the X speed is reversed and the move made again.
; HOW: ApplyVelocityX, the add of ScrollXLo and ScrollXHiScreen, then the compare; the turn is NegateVelocityX and a
; tail jump into ApplyVelocityX.
; Untraced: both arms that turn, and the page 3 branch (AEE9 and AEEF).
; Entry: X object. Exit: no turn: A the low byte, N, Z, C from its compare; turn: as ApplyVelocityX.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept.
WalkAndTurnAtEdges:
.a8
.i8
    CALL VecApplyVelocityX
    SLOT2X
    lda ScrollXHiScreen
    xba
    lda ScrollX
    rep #$20
.a16
    clc
    adc OBJ_X,x
    sep #$20
.a8
    XKEEP
    sta <zTemp00
    xba
    cmp #$03
    beq @at0
    lda <zTemp00
    cmp #$48
    bcc @at1
@at2:
    rts
@at0:
    lda <zTemp00
    cmp #$30
    bcc @at2
@at1:
    CALL VecNegateVelocityX
    JUMP VecApplyVelocityX

; @original PickNextAction 70:AEF5
; WHAT IT DOES: While its wait OBJ_WORK_E runs, counts it down. At zero it picks a random state (from the pair of bytes
; at $AF28), plays the sound the pair's second byte names, resets its animation and picks a new wait from the table
; at $AF24 by a random 0 to 3.
; HOW: NextRandom twice, SoundCommand.
; Entry: X object, Y kept unless the picks set it. Exit: waiting: A the old wait, N and Z from the new; else A the
; new wait, Y its index, C and V from the second random.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes PickNextActionWorkE 70:AF24 8
; @disc bytes PickNextActionState 70:AF28 4
PickNextAction:
.a8
.i8
    lda OBJ_WORK_E,x
    beq @at0
    dec OBJ_WORK_E,x
    rts
@at0:
    CALL VecNextRandom
    and #$01
    asl a
    tay
    lda PickNextActionState,y
    sta OBJ_STATE,x
    lda PickNextActionState+1,y
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    CALL VecNextRandom
    and #$03
    tay
    lda PickNextActionWorkE,y
    sta OBJ_WORK_E,x
    rts

; @original WalkAndPick 70:AF2C
; WHAT IT DOES: WalkSideways; the walk direction OBJ_WORK_F becomes the facing turned round; when the player is $80 or more away along X the object enters state 1; then
; PickNextAction (a tail jump).
; HOW: WalkSideways, DistanceXToPlayer, PickNextAction.
; Entry: X object, Y kept unless a callee sets it. Exit: as PickNextAction.
WalkAndPick:
.a8
.i8
    jsr WalkSideways
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_F,x
    CALL VecDistanceXToPlayer
    cmp #$80
    bcc @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    jmp PickNextAction

; @original StepShootOnCue 70:AF46
; WHAT IT DOES: Steps the animation list at $AF89; when it ends the object enters state 2; on a new frame with animation step 3 it plays sound $26; then PlayCueOnFrame runs;
; on frame $0A with OBJ_WORK_G's low three bits clear it starts a kind $24 object at its place in the first free slot from $30, facing as it does.
; HOW: StepObjectFrames, SoundCommand, PlayCueOnFrame, FindFreeSlotFrom30, StartObjectAtPlace.
; Untraced: one byte.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless a callee sets it. Exit: see the wrapper.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepShootOnCue:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LAF89)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_ANIM_STEP,x
    cmp #$03
    bne @at1
    lda #$26
    CALL VecSoundCommand
@at1:
    jsr PlayCueOnFrame
    lda OBJ_FRAME,x
    cmp #$0A
    bne @at2
    lda OBJ_WORK_G,x
    and #$07
    bne @at2
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$24
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    rts
@at0:
    lda #$02
    sta OBJ_STATE,x
@at2:
    rts

; @original PlayCueOnFrame 70:AF92
; WHAT IT DOES: An object showing frame 8 or $0A starts a script when its animation timer equals one of the cue
; counts in a table at $AFB9 (frame 8: the first eight; frame $0A: the next fourteen); the script is $80 plus the
; cue's index.
; HOW: A scan of the table with the timer, ending in StartCueScript.
; Untraced: the table (AFB9 to AFCF) is data the traced run only read.
; Entry: X object. Exit: no cue: A and flags of the last compare; cue: as StartCueScript.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes PlayCueOnFrameLimits 70:AFB9 23
PlayCueOnFrame:
.a8
.i8
    lda OBJ_FRAME,x
    cmp #$08
    beq @at0
    cmp #$0A
    beq @at1
    rts
@at0:
    ldy #$00
    lda #$08
    sta <zTemp00
    bra @at2
@at1:
    ldy #$08
    lda #$16
    sta <zTemp00
@at2:
    lda OBJ_ANIM_TIMER,x
    cmp PlayCueOnFrameLimits,y
    beq StartCueScript
    iny
    cpy <zTemp00
    bcc @at2
    rts

; @original StartCueScript 70:AFD0
; WHAT IT DOES: Starts the script slot 5 with the script $80 plus Y (the last part of PlayCueOnFrame).
; HOW: X is pushed and pulled around StartScriptSlotKind4.
; Entry: X object, Y the cue's index. Exit: A and Y the script, N and Z from X, C and V from the add of $80.
StartCueScript:
.a8
.i8
    phx
    tya
    clc
    adc #$80
    ldx #$05
    CALL VecStartScriptSlotKind4
    plx
    rts

; @original StepFlyingCue 70:AFDC
; WHAT IT DOES: Steps the animation list at $AFFE; when it ends the object enters state 2; on a new frame, at animation
; step $1A, sound $1A plays.
; HOW: StepObjectFrames, SoundCommand.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: see the wrapper.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepFlyingCue:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LAFFE)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at1
    bcc @at2
    lda OBJ_ANIM_STEP,x
    cmp #$1A
    bne @at2
    lda #$1A
@at0:
    CALL VecSoundCommand
    rts
@at1:
    lda #$02
    sta OBJ_STATE,x
@at2:
    rts

; @original StepThenQuarterWait 70:B03B
; WHAT IT DOES: Steps the animation list at $B060; when it ends the object's wait OBJ_WORK_E is quartered, it enters state 2
; and its timer is raised to at least 3.
; HOW: StepObjectFrames, two LSRs of memory, a compare.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: list running: as the step; ended: the last compare or load.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepThenQuarterWait:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LB060)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lsr OBJ_WORK_E,x
    lsr OBJ_WORK_E,x
    lda #$02
    sta OBJ_STATE,x
    lda OBJ_INVULN_TIMER,x
    cmp #$03
    bcs @at0
    lda #$03
    sta OBJ_INVULN_TIMER,x
@at0:
    rts

; @original StartShotRing 70:B067
; WHAT IT DOES: Clears objects $11 and $12, starts ten objects of kind $28 at this object's place in slots $18 to $27, each
; with this object's facing; then resets the animation, puts the object off the left of the screen (X from $C0 less the scroll,
; Y $FFC0), stops it and enters its next state.
; HOW: ClearObjectInY and StartObjectAtPlace in a loop.
; Entry: X object. Exit: A $C0, Y $28, N and Z from the new state, C and V from the subtract of the scroll.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept.
StartShotRing:
.a8
.i8
    ldy #$11
    CALL VecClearObjectInY
    iny
    CALL VecClearObjectInY
    ldy #$18
@at0:
    CALL VecClearObjectInY
    lda #$28
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    iny
    cpy #$28
    bcc @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
    stz OBJ_X+1,x
    XKEEP
    lda #$C0
    sec
    sbc ScrollX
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
    SLOT2X
    rep #$20
.a16
    lda #$FFC0
    sta OBJ_Y,x
    lda #$0000
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    stz OBJ_FRAME,x
    inc OBJ_STATE,x
    rts

; @original EnterStateWhenSlotClear 70:B0AE
; WHAT IT DOES: The object enters its next state once object $26's kind is 0 (the one it waits for is gone).
; HOW: A read of that kind and an INC.
; Entry: X object. Exit: A the kind read, N and Z from it or from the new state.
EnterStateWhenSlotClear:
.a8
.i8
    lda OBJ_KIND+38
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original BurstOnLanding 70:B0B7
; WHAT IT DOES: A thing that falls (list $B101, unlimited gravity) and bursts when it reaches Y $0040 on the first page: sound
; $A1, script slot 3 started, kind $29 objects started in slots $12 to $19, a sideways speed of $0140 and the next state.
; HOW: StepObjectFrames, ApplyGravityUnlimited, ApplyVelocityY, SoundCommand, StartSoleScriptSlot, StartObjectAtPlace.
; Entry: X object, Y kept unless a callee sets it. Exit: see the wrapper.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
BurstOnLanding:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LB101)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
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
    bne @at0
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
    cmp #$40
    bcc @at0
    lda #$A1
    CALL VecSoundCommand
    phx
    lda #$00
    ldx #$03
    CALL VecStartSoleScriptSlot
    plx
    ldy #$12
@at1:
    lda #$29
    CALL VecStartObjectAtPlace
    iny
    cpy #$1A
    bcc @at1
    SLOT2X
    rep #$20
.a16
    lda #$0140
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StepFacingAndJump 70:B108
; WHAT IT DOES: Steps the animation list at $B13B, sets the facing flag OBJ_FACING_LEFT from the sign of the X speed's high byte (1 when it is not negative) and goes on to the code a table at $B131 names for OBJ_SUBSTATE.
; HOW: StepObjectFrames, two rotates through the carry the step leaves, a table jump.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; the list handed to StepObjectFrames in zTemp10-11 is a table of this file; its tables are read from the disc into this file (@disc); the jump goes through a table of this file's routines (near stubs for other files').
; @disc load stage 22
; @disc code StepFacingAndJumpWords 70:B131 5 pick=B14A:MoveThenPick,B196:StartSplitterHigh,B1C7:SwingAndPick,B1E8:StartSplitterLow,B211:ShootMoveAndPickSpeed
StepFacingAndJump:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LB13B)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_VX+1,y
    YKEEP
    rol a
    rol a
    and #$01
    eor #$01
    sta OBJ_FACING_LEFT,x
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda StepFacingAndJumpWords,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original MoveThenPick 70:B14A
; WHAT IT DOES: Moves the object along X, then PickGroundSpeedInWindow.
; HOW: ApplyVelocityX, then the next routine's bytes.
; Entry: X object. Exit: as PickGroundSpeedInWindow.
MoveThenPick:
.a8
.i8
    CALL VecApplyVelocityX
    ; runs on into the next routine

; @original PickGroundSpeedInWindow 70:B14D
; WHAT IT DOES: When the object is inside the window (InWindowRange), OBJ_SUBSTATE takes a byte of a sixteen-byte table at $B15F picked at random.
; HOW: InWindowRange, NextRandom, a table read (bank 70).
; Entry: X object. Exit: outside: the window test's flags; inside: A the table byte, Y the pick, C and V from the random.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes PickGroundSpeedInWindowSubstate 70:B15F 16
PickGroundSpeedInWindow:
.a8
.i8
    jsr InWindowRange
    bcc @at0
    CALL VecNextRandom
    and #$0F
    tay
    lda PickGroundSpeedInWindowSubstate,y
    sta OBJ_SUBSTATE,x
@at0:
    rts

; @original InWindowRange 70:B16F
; WHAT IT DOES: Says whether the object is inside the page range the stage keeps its things alive in: the object's X plus the scroll,
; high byte 3 or more with the low byte $C0 or more, or high byte 1 with the low byte under $C0.
; HOW: The add of ScrollXLo and ScrollXHiScreen and two compares.
; Entry: X object. Exit: C set when inside; A the last load, N and Z from the last compare, V from the add.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept.
InWindowRange:
.a8
.i8
    SLOT2X
    lda ScrollXHiScreen
    xba
    lda ScrollX
    rep #$20
.a16
    clc
    adc OBJ_X,x
    sep #$20
.a8
    XKEEP
    sta <zTemp00
    xba
    cmp #$03
    bcs @at0
    cmp #$01
    bne @at1
    lda <zTemp00
    cmp #$C0
    bcs @at1
@at2:
    sec
    rts
@at0:
    lda <zTemp00
    cmp #$C0
    bcs @at2
@at1:
    clc
    rts

; @original StartSplitterHigh 70:B196
; WHAT IT DOES: Starts a falling splitter at Y low $48: its X speed is picked from a table at $B1BF by two bits of the
; player's distance sum, OBJ_WORK_I is cleared, OBJ_SUBSTATE moves on, and when the object is on the player's left its X speed is
; reversed.
; HOW: PlayerDistanceSum, SideOfPlayer, NegateVelocityX.
; Untraced: the reversal (B1BB).
; Entry: X object, C passed to PlayerDistanceSum. Exit: the last load, AND or subtract.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes StartSplitterHighVxLo 70:B1BF 8
StartSplitterHigh:
.a8
.i8
    CALL VecPlayerDistanceSum
    and #$03
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda StartSplitterHighVxLo,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    lda #$48
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sta OBJ_Y,y
    YKEEP
    stz OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original SwingAndPick 70:B1C7
; WHAT IT DOES: Sets the object's Y speed to the cosine of its OBJ_WORK_I count (multiplier $0150), moves it, counts OBJ_WORK_I up and goes on as PickGroundSpeedInWindow.
; HOW: ScaleByCosine, ApplyVelocity, a tail jump into PickGroundSpeedInWindow.
; Entry: X object. Exit: as PickGroundSpeedInWindow.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept.
SwingAndPick:
.a8
.i8
    rep #$20
.a16
    lda #$0150
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_I,x
    CALL VecScaleByCosine
    SLOT2X
    rep #$20
.a16
    lda <SpriteFlipMask
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    CALL VecApplyVelocity
    inc OBJ_WORK_I,x
    jmp PickGroundSpeedInWindow

; @original StartSplitterLow 70:B1E8
; WHAT IT DOES: StartSplitterHigh with the Y low byte $58.
; HOW: As StartSplitterHigh.
; Untraced: the reversal (B20D).
; Entry and exit: as StartSplitterHigh.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes StartSplitterLowVxLo 70:B1BF 8
StartSplitterLow:
.a8
.i8
    CALL VecPlayerDistanceSum
    and #$03
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda StartSplitterLowVxLo,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    lda #$58
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sta OBJ_Y,y
    YKEEP
    stz OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original ShootMoveAndPickSpeed 70:B211
; WHAT IT DOES: MaybeShootAhead, a move in X (ApplyVelocityX), and a tail jump into PickGroundSpeedInWindow.
; HOW: Two calls and a tail jump.
; Entry: X object. Exit: as PickGroundSpeedInWindow.
ShootMoveAndPickSpeed:
.a8
.i8
    jsr MaybeShootAhead
    CALL VecApplyVelocityX
    jmp PickGroundSpeedInWindow

; @original MaybeShootAhead 70:B21A
; WHAT IT DOES: Every 32nd count of the object's OBJ_WORK_G, with a chance of three in four, starts a kind $2A object at its place in
; the first free slot from $30 and gives it the object's facing.
; HOW: NextRandom, FindFreeSlotFrom30, StartObjectAtPlace.
; Untraced: one byte.
; Entry: X object. Exit: the last load, AND or INC.
MaybeShootAhead:
.a8
.i8
    lda OBJ_WORK_G,x
    and #$1F
    bne @at0
    CALL VecNextRandom
    and #$03
    beq @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$2A
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
@at0:
    rts

; @original PickWaterOnTenth 70:B4FF
; WHAT IT DOES: Runs the code the state table names (JumpByStateTableE); then, for object $10 in a state of 2 or more, picks the water level (PickWaterLevel), sets PlayerStartPose to 2 and gives
; object 0 the angle word $0003 (OBJ_WORK_E 3, OBJ_WORK_F 0).
; HOW: JumpByStateTableE, PickWaterLevel.
; Entry: X object. Exit: the compare of X with $10, of the state with 2, or the last store's load.
PickWaterOnTenth:
.a8
.i8
    jsr JumpByStateTableE
    cpx #$10
    bne @at0
    lda OBJ_STATE,x
    cmp #$02
    bcc @at0
    jsr PickWaterLevel
    lda #$02
    sta PlayerStartPose
    lda #$03
    sta OBJ_WORK_E
    stz OBJ_WORK_F
@at0:
    rts

; @original PickWaterLevel 70:B51E
; WHAT IT DOES: Sets the water the stage wants (RasterWaterWanted and LevelYHi) to a two-byte pair from a table at $B531 picked by
; two bits of the wave counter.
; HOW: Reads the wave counter and the table (bank 70).
; Entry: nothing. Exit: A the second byte, Y the index, N and Z from A, C 0.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes PickWaterLevelRasterwaterwanted 70:B531 8
PickWaterLevel:
.a8
.i8
    lda <zWaveCounter
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda PickWaterLevelRasterwaterwanted,y
    sta RasterWaterWanted
    sep #$20
.a8
    rts

; @original JumpByStateTableE 70:B539
; WHAT IT DOES: Goes to the code a table at $B54B names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
; SNES: its tables are read from the disc into this file (@disc); the jump goes through a table of this file's routines (near stubs for other files').
; @disc load stage 22
; @disc code JumpByStateTableEHandlers 70:B54B 7 pick=B559:LoadRecordThenRecordEvent,B55F:WaitForPage2,B578:LaunchOnTimer,B5BB:RiseUntilAboveGround,B5DD:WaitForSlot10State4,B5ED:AdvanceOnTimer,B654:FinalSpinAndEnd
JumpByStateTableE:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTableEHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original WaitForPage2 70:B55F
; WHAT IT DOES: When the level position's high byte is 2, the object's timer is set to $40 and it enters its next state; the
; object in slot $10 also plays sound $A2.
; HOW: A compare of ScrollXHiScreen, an INC, SoundCommand.
; Entry: X object, Y pushed by the sound driver. Exit: see the wrapper.
WaitForPage2:
.a8
.i8
    lda ScrollXHiScreen
    cmp #$02
    bne @at0
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    cpx #$10
    bne @at0
    lda #$A2
    CALL VecSoundCommand
@at0:
    rts

; @original RiseUntilAboveGround 70:B5BB
; WHAT IT DOES: Moves the object, takes $0040 off its Y speed (it climbs), and when its Y position has passed from negative
; to a low byte under $80 it enters its next state.
; HOW: ApplyVelocity, a 16-bit subtract.
; Entry: X object. Exit: the last load or INC.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept.
RiseUntilAboveGround:
.a8
.i8
    CALL VecApplyVelocity
    SLOT2X
    rep #$20
.a16
    sec
    lda OBJ_VY,x
    sbc #$0040
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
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
    bpl @at0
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
    bmi @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original WaitForSlot10State4 70:B5DD
; WHAT IT DOES: Once the object in slot $10 has reached state 4, this object's timer becomes $40 and it enters its next state.
; HOW: A compare of that state.
; Entry: X object. Exit: the last compare, load or INC.
WaitForSlot10State4:
.a8
.i8
    lda OBJ_STATE+16
    cmp #$04
    bcc @at0
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; @original FinalSpinAndEnd 70:B654
; WHAT IT DOES: The last object of the stage's final scene: it is held at X $00B0, Y $0098, its speed follows its angle (OBJ_WORK_F, with the length OBJ_WORK_E) and it moves; the angle turns on by
; OBJ_WORK_H and the length shrinks by OBJ_WORK_G; when the length runs out, if this is slot $10, the music plays again, script slot 3 starts, sound $A1 plays, the object becomes kind $21 in state 0,
; the water line and the scroll limit are set ($0000 and $027E) and slots $11 to $1F are cleared.
; HOW: SetVelocityFromAngle, ApplyVelocity, 8-bit subtract, CdPlayAgain, StartSoleScriptSlot, SoundCommand, ClearObjectInY.
; Entry: X object, Y the sound driver's. Exit: see the wrapper.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept.
FinalSpinAndEnd:
.a8
.i8
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
    stz OBJ_X+1,x
    XKEEP
    lda #$B0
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
    php
    pha
    txa
    asl a
    tax
    pla
    plp
    stz OBJ_Y+1,x
    XKEEP
    lda #$98
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sta OBJ_Y,y
    YKEEP
    stz <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_F,x
    clc
    adc OBJ_WORK_H,x
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    sec
    sbc OBJ_WORK_G,x
    sta OBJ_WORK_E,x
    bcs FinalSpinAndEnd_at0
    stz OBJ_WORK_E,x
    cpx #$10
    bne FinalSpinAndEnd_at0
    phx
    RMB_KEEP 3, <zField8E
    RMB_KEEP 4, <zField8E
    CALL VecCdPlayAgain
    lda #$00
    ldx #$03
    CALL VecStartSoleScriptSlot
    plx
    lda #$A1
    CALL VecSoundCommand
    lda #$21
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    stz LevelYHi
    stz RasterWaterWanted
    lda #$02
    sta ScrollXMaxHi
    lda #$7E
    sta ScrollXMaxLo
    lda #$01
    sta OBJ_FRAME,x
    ldy #$11
FinalSpinAndEnd_E70:
    CALL VecClearObjectInY
    iny
    cpy #$20
    bcc FinalSpinAndEnd_E70
FinalSpinAndEnd_at0:
    rts

; @original StartOnPlayerAnimation 70:B6CD
; WHAT IT DOES: In state 0 loads the object's record and sets its hitbox offsets to $15 and $14; later it takes the place and facing of slot $10 and steps the animation list that
; a table at $B707 names for slot $10's state (the list index from the table at $B6FF).
; HOW: LoadObjectRecord, CopyObjectPlaceBack, table reads (bank 70), a tail jump into StepObjectFrames.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless a callee sets it. Exit: state 0: A $14 from the store; else as StepObjectFrames.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes StartOnPlayerAnimationListPointer 70:B6FF 8
; @disc ptrs StartOnPlayerAnimationListPointer2 70:B707 2
StartOnPlayerAnimation:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$15
    sta OBJ_HITBOX_DX,x
    lda #$14
    sta OBJ_HITBOX_DY,x
    rts
@at0:
    ldy #$10
    CALL VecCopyObjectPlaceBack
    lda OBJ_FACING_LEFT+16
    sta OBJ_FACING_LEFT,x
    ldy OBJ_STATE+16
    lda StartOnPlayerAnimationListPointer,y
    tay
    rep #$20
.a16
    lda StartOnPlayerAnimationListPointer2,y
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @original StartFallingSpark09 70:B725
; WHAT IT DOES: In state 0 loads the object's record, sets its hitbox offsets to $E0 and $F8, takes its X speed from a table at $B74E by its facing and a Y speed of 3; in any other state it
; goes on as StepFallingSpark (the code after the table).
; HOW: LoadObjectRecord and stores, table reads (bank 70).
; Untraced: the table (B74E to B751).
; Entry: X object, Y kept unless a callee sets it. Exit: state 0: A 3, Y the facing doubled; else as StepFallingSpark.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes StartFallingSpark09VxLo 70:B74E 4
StartFallingSpark09:
.a8
.i8
    lda OBJ_STATE,x
    bne StepFallingSpark
    CALL VecLoadObjectRecord
    lda #$E0
    sta OBJ_HITBOX_DX,x
    lda #$F8
    sta OBJ_HITBOX_DY,x
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda StartFallingSpark09VxLo,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    lda #$03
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
    rts

; @original StepFallingSpark 70:B752
; WHAT IT DOES: Steps the animation list at $B781; when it ends the object is cleared; otherwise it moves, takes $0018 off its Y speed and, from frame $10, turns its hitbox off (the part of the
; routine at $B725 that comes after its table).
; HOW: StepObjectFrames, ApplyVelocity, a 16-bit subtract, a tail jump into ClearObject.
; Entry: X object, Y kept unless the step sets it. Exit: ended: as the step; else the last compare or subtract.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepFallingSpark:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LB781)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    CALL VecApplyVelocity
    SLOT2X
    rep #$20
.a16
    sec
    lda OBJ_VY,x
    sbc #$0018
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    lda OBJ_FRAME,x
    cmp #$10
    bcc @at1
    stz OBJ_HITBOX_ON,x
@at1:
    rts

; @original FollowPlayerHitbox 70:B7A4
; WHAT IT DOES: In state 0 loads the object's record; later it takes the player's place and sets its hitbox from a four-byte row of the
; table at $BC8B picked by the player's frame less 5.
; HOW: LoadObjectRecord (a tail jump), CopyObjectPlaceBack from slot $10, the table (bank 70).
; Entry: X object. Exit: state 0: as LoadObjectRecord; else A the last table byte, Y the row, N and Z from A, C and V from the subtract.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes FollowPlayerHitboxHitboxDx 70:BC8B 134
FollowPlayerHitbox:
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
    sbc #$05
    asl a
    asl a
    tay
    lda FollowPlayerHitboxHitboxDx,y
    sta OBJ_HITBOX_DX,x
    lda FollowPlayerHitboxHitboxDx+1,y
    sta OBJ_HITBOX_DY,x
    lda FollowPlayerHitboxHitboxDx+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda FollowPlayerHitboxHitboxDx+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original StartNumberedPiece 70:B7EB
; WHAT IT DOES: Loads the object's record; its timer comes from a table at $B801 by the slot less $18; its frame is that number plus
; $12.
; HOW: LoadObjectRecord and an add.
; Entry: X object. Exit: A the frame, N, Z, C and V from the add, Y the number.
StartNumberedPiece:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    sec
    sbc #$18
    tay
    lda SoundEffectTable_T+6,y
    sta OBJ_WORK_D,x
    tya
    clc
    adc #$12
    sta OBJ_FRAME,x
    rts

; @original RiseAndClear 70:B81A
; WHAT IT DOES: Moves the object, takes $0040 off its Y speed (it climbs) and clears it once its Y position has passed from negative
; to a low byte under $80.
; HOW: ApplyVelocity, a 16-bit subtract, a tail jump into ClearObject.
; Entry: X object. Exit: the last load or subtract.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept.
RiseAndClear:
.a8
.i8
    CALL VecApplyVelocity
    SLOT2X
    rep #$20
.a16
    sec
    lda OBJ_VY,x
    sbc #$0040
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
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
    bpl @at0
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
    bmi @at0
    JUMP VecClearObject
@at0:
    rts

; @original RaiseStateAfterSlot10 70:B859
; WHAT IT DOES: Once the object in slot $10 is in state $0A or later, an object below state 3 enters state 3.
; HOW: Two compares.
; Untraced: the whole arm after the first compare (B864 to B86C).
; Entry: X object. Exit: the last compare or load.
RaiseStateAfterSlot10:
.a8
.i8
    lda OBJ_STATE+16
    cmp #$0A
    bcc @at0
    lda OBJ_STATE,x
    cmp #$03
    bcs @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original StartChainLink 70:B86D
; WHAT IT DOES: Loads the object's record, sets OBJ_WORK_E to $41 and its timer from a table at $B888 by the slot less $12; the object in slot
; $19 also moves to its next frame.
; HOW: LoadObjectRecord and an INC.
; Entry: X object. Exit: slot $19: N and Z of the new frame; else the compare of X with $19.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes StartChainLinkWorkD 70:B888 8
StartChainLink:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$41
    sta OBJ_WORK_E,x
    txa
    sec
    sbc #$12
    tay
    lda StartChainLinkWorkD,y
    sta OBJ_WORK_D,x
    cpx #$19
    bne StartChainLink_E1A
    inc OBJ_FRAME,x
StartChainLink_E1A:
    rts

; @original ChainCountdown 70:B890
; WHAT IT DOES: A link of the chain follows the one before it (ChainFollowsPrevious); its timer counts down and at zero it enters its next state.
; HOW: ChainFollowsPrevious, DEC, INC.
; Entry: X object. Exit: as ChainFollowsPrevious, then N and Z of the count or of the new state.
ChainCountdown:
.a8
.i8
    jsr ChainFollowsPrevious
    dec OBJ_WORK_D,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original ChainSwings 70:B89C
; WHAT IT DOES: A link follows the one before it, takes slot $10's facing, and swings: the cosine of its angle OBJ_WORK_G (multiplier $0200) is added to OBJ_WORK_F and OBJ_WORK_E as
; a 16-bit pair, and a 16-bit step from a table at $B8E4 (by OBJ_WORK_I and 7) is added to OBJ_WORK_H and OBJ_WORK_G; a carry out of that goes up one on OBJ_WORK_I.
; HOW: ChainFollowsPrevious, ScaleByCosine, table reads (bank 70).
; Entry: X object. Exit: the last add or INC.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes ChainSwingsSteps 70:B8E4 16
ChainSwings:
.a8
.i8
    jsr ChainFollowsPrevious
    lda OBJ_FACING_LEFT+16
    sta OBJ_FACING_LEFT,x
    rep #$20
.a16
    lda #$0200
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
    adc <zProduct2
    sta OBJ_WORK_E,x
    lda OBJ_WORK_I,x
    and #$07
    asl a
    tay
    lda OBJ_WORK_H,x
    clc
    adc ChainSwingsSteps,y
    sta OBJ_WORK_H,x
    lda OBJ_WORK_G,x
    adc ChainSwingsSteps+1,y
    sta OBJ_WORK_G,x
    bcc @at0
    inc OBJ_WORK_I,x
@at0:
    rts

; @original ChainFollowsPrevious 70:B8F4
; WHAT IT DOES: A link of a chain: object $12 takes the place of slot $10 and moves sideways by a table byte ($B923) picked by that
; slot's facing, with Y speed 8; any other link takes the place of the link before it and takes its speed from its angle OBJ_WORK_E with a
; length of $0A00; both then move.
; HOW: CopyObjectPlaceBack, SetVelocityFromAngle, and a tail jump into ApplyVelocity.
; Entry: X object. Exit: as ApplyVelocity, Y the table index or the slot before.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes ChainFollowsPreviousVxHi 70:B923 2
ChainFollowsPrevious:
.a8
.i8
    cpx #$12
    bne @at0
    ldy #$10
    CALL VecCopyObjectPlaceBack
    ldy OBJ_FACING_LEFT+16
    lda ChainFollowsPreviousVxHi,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    lda #$08
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VY+1,y
    JUMP VecApplyVelocity
@at0:
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    rep #$20
.a16
    lda #$0A00
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    JUMP VecApplyVelocity

; @original StartKickedPiece 70:B9A5
; WHAT IT DOES: Loads the object's record, gives it an X speed from a table at $B9BD by its facing and a Y speed of $10, moves it once and
; stops its Y speed.
; HOW: LoadObjectRecord, ApplyVelocity.
; Entry: X object. Exit: as ApplyVelocity with Y the facing.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes StartKickedPieceVxHi 70:B9BD 2
StartKickedPiece:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    lda StartKickedPieceVxHi,y
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sta OBJ_VX+1,y
    YKEEP
    lda #$10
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
    CALL VecApplyVelocity
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
    stz OBJ_VY+1,x
    XKEEP
    rts

; @original FallStepAndLeave 70:B9BF
; WHAT IT DOES: Steps the animation list at $B9F2, adds $0010 to the Y speed and moves down; once Y low is $C0 or more the hitbox goes off, the animation resets and the
; object enters its next state.
; HOW: StepObjectFrames, ApplyVelocityY.
; Entry: X object, Y kept unless the step sets it. Exit: the last compare or INC.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
FallStepAndLeave:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LB9F2)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    SLOT2X
    rep #$20
.a16
    clc
    lda OBJ_VY,x
    adc #$0010
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    CALL VecApplyVelocityY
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
    bcc @at0
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StepThenClear 70:BA03
; WHAT IT DOES: Steps the animation list at $BA14; when it ends the object is cleared.
; HOW: StepObjectFrames and a tail jump into ClearObject.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: as the step.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepThenClear:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LBA14)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original JumpByStateTable 70:BFBC
; WHAT IT DOES: Goes to the code a table at $BFCE names for the object's state.
; HOW: The table's two bytes go to zTemp10-11 and the code is jumped through them.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
; SNES: its tables are read from the disc into this file (@disc); the jump goes through a table of this file's routines (near stubs for other files').
; @disc load stage 22
; @disc code JumpByStateTableListPointer 70:BFCE 5 pick=BFD8:StartTracker,BFF2:SwayThenReact,BFFE:SwayOrAdvance,C00C:SwayThenFlip,C01F:SwayThenRestart
JumpByStateTable:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTableListPointer,y
    sta <zTemp10
    sep #$20
.a8
    jmp (zTemp10)

; @original StartTracker 70:BFD8
; WHAT IT DOES: Loads the object's record, sets its sprite set to 6 and its frame to 2, and notes its Y low byte in OBJ_WORK_G and its next kind in OBJ_WORK_H.
; HOW: LoadObjectRecord and four stores.
; Entry: X object. Exit: A the next kind, N and Z from it, Y 11, C from the record.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept.
StartTracker:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$02
    sta OBJ_FRAME,x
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
    sta OBJ_WORK_G,x
    lda OBJ_START_ARG,x
    sta OBJ_WORK_H,x
    rts

; @original SwayThenReact 70:BFF2
; WHAT IT DOES: Steps the animation by phase, sets the sway speed, bobs and moves, then reacts at the window edge.
; HOW: StepListByPhase, SetSwaySpeed, BobAndMove, a tail jump into ReactAtWindowEdge.
; Entry: X object. Exit: as ReactAtWindowEdge.
SwayThenReact:
.a8
.i8
    jsr StepListByPhase
    jsr SetSwaySpeed
    jsr BobAndMove
    jmp ReactAtWindowEdge

; @original SwayOrAdvance 70:BFFE
; WHAT IT DOES: Counts the object's angle byte down; at zero it goes on as EnterNextAndReset, otherwise it sways (SwayStep).
; HOW: DEC, then the tail calls.
; Entry: X object. Exit: as EnterNextAndReset or BobAndMove.
SwayOrAdvance:
.a8
.i8
    dec OBJ_WORK_F,x
    beq EnterNextAndReset
SwayOrAdvance_at0:
    jsr StepListByPhase
    jsr SetSwaySpeed
    jmp BobAndMove

; @original SwayThenFlip 71:C00C
; WHAT IT DOES: Counts the angle byte down; at zero it flips the side, goes on as EnterNextAndReset and sets OBJ_WORK_E to 1; otherwise it sways.
; HOW: DEC, FlipSide, EnterNextAndReset, or SwayStep.
; Entry: X object. Exit: at zero A 1 from the load; else as BobAndMove.
SwayThenFlip:
.a8
.i8
    dec OBJ_WORK_F,x
    beq @at0
    bne SwayOrAdvance_at0
@at0:
    jsr FlipSide
    jsr EnterNextAndReset
    lda #$01
    sta OBJ_WORK_E,x
    rts

; @original SwayThenRestart 71:C01F
; WHAT IT DOES: Counts the angle byte down; at zero it goes on as EnterNextAndReset, puts the object in state 1 and OBJ_WORK_E at 0; otherwise it sways.
; HOW: DEC, EnterNextAndReset, or SwayStep.
; Entry: X object. Exit: at zero A 1 from the load; else as BobAndMove.
SwayThenRestart:
.a8
.i8
    dec OBJ_WORK_F,x
    beq @at0
    bne SwayOrAdvance_at0
@at0:
    jsr EnterNextAndReset
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_WORK_E,x
    rts

; @original ClearAnimation 71:C032
; WHAT IT DOES: Restarts the object's animation: step and timer 0.
; HOW: Two stores.
; Entry: X object. Exit: every register and flag kept.
ClearAnimation:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts

; @original StepListByPhase 71:C039
; WHAT IT DOES: The object faces as its life timer says and steps the animation list that a table at $C103 names for its OBJ_WORK_E.
; HOW: Reads the list's address into zTemp10-11; a tail jump into StepObjectFrames.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: as StepObjectFrames, Y kept unless the step sets it (the index otherwise).
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc ptrs StepListByPhaseListPointer 71:C103 3
StepListByPhase:
.a8
.i8
    lda OBJ_WORK_D,x
    sta OBJ_FACING_LEFT,x
    lda OBJ_WORK_E,x
    asl a
    tay
    rep #$20
.a16
    lda StepListByPhaseListPointer,y
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @original ReactAtWindowEdge 71:C051
; WHAT IT DOES: When the object's X plus the scroll is at the edge its side (life timer 0 or 1) names ($E0 or more for 0, under $20 for 1) and it
; is in state 1, it goes on as EnterNextAndReset.
; HOW: ScrollXLo and two compares; the last step runs on into the next routine's bytes.
; Untraced: one byte (the fall-through branch).
; Entry: X object. Exit: the last compare or the load; Y the side.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept.
ReactAtWindowEdge:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_X,y
    clc
    adc ScrollX
    ldy OBJ_WORK_D,x
    beq @at0
    cmp #$20
    bcc @at1
    rts
@at0:
    cmp #$E0
    bcs @at1
    rts
@at1:
    lda OBJ_STATE,x
    cmp #$01
    bne EnterNextAndReset_at0
    ; runs on into the next routine

; @original EnterNextAndReset 71:C06E
; WHAT IT DOES: Moves the object on one state and its OBJ_WORK_E on one, restarts its animation and gives it a countdown of $20 in
; its angle byte.
; HOW: Two INCs, ClearAnimation, a store.
; Entry: X object. Exit: A $20, N and Z from it.
EnterNextAndReset:
.a8
.i8
    inc OBJ_STATE,x
    inc OBJ_WORK_E,x
    jsr ClearAnimation
    lda #$20
    sta OBJ_WORK_F,x
EnterNextAndReset_at0:
    rts

; @original FlipSide 71:C07D
; WHAT IT DOES: Flips bit 0 of the object's life timer (the side it works on).
; HOW: An EOR.
; Entry: X object. Exit: A the new value, N and Z from it.
FlipSide:
.a8
.i8
    lda OBJ_WORK_D,x
    eor #$01
    sta OBJ_WORK_D,x
    rts

; @original BobAndMove 71:C086
; WHAT IT DOES: Makes the object bob: OBJ_WORK_H counts up and its sine (scaled by 3FF) added to OBJ_WORK_G is its Y low byte; between
; Y $B0 and the right place on screen (X from $80 to $9F once the scroll is added) a random wobble of -1 to 2 is added; then it moves.
; HOW: ScaleBySine, NextRandom, a tail jump into ApplyVelocity.
; Entry: X object. Exit: as ApplyVelocity, Y 0 as the sine's exit leaves it.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept.
BobAndMove:
.a8
.i8
    lda #$FF
    sta <zTemp00
    lda #$03
    sta <zTemp01
    inc OBJ_WORK_H,x
    lda OBJ_WORK_H,x
    CALL VecScaleBySine
    lda <zProduct2
    clc
    adc OBJ_WORK_G,x
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_Y,y
    cmp #$B0
    bcs @at0
    txa
    asl a
    tay
    lda OBJ_X,y
    clc
    adc ScrollX
    cmp #$80
    bcc @at0
    cmp #$A0
    bcs @at0
    CALL VecNextRandom
    and #$03
    dec a
    clc
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    adc OBJ_Y,y
    YKEEP
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_Y,y
@at0:
    JUMP VecApplyVelocity

; @original SetSwaySpeed 71:C0C3
; WHAT IT DOES: Sets the object's X speed from a word of a table at $C0DE, picked by OBJ_WORK_E times 4 plus life timer times 2.
; HOW: Two shifts, an add with carry, two table reads (bank 71).
; Entry: X object. Exit: A the high byte, Y the index, N and Z from A, C and V from the add.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes SetSwaySpeedVxLo 71:C0DE 12
SetSwaySpeed:
.a8
.i8
    lda OBJ_WORK_E,x
    asl a
    asl a
    sta <zTemp10
    lda OBJ_WORK_D,x
    asl a
    adc <zTemp10
    tay
    SLOT2X
    rep #$20
.a16
    lda SetSwaySpeedVxLo,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    rts

; @original StartThenStepList 71:C0EA
; WHAT IT DOES: In state 0 loads the object's record and sets its sprite set to 6; every frame it steps the animation list at $C112.
; HOW: LoadObjectRecord, StepObjectFrames.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless a callee sets it. Exit: as the step.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StartThenStepList:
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
    lda #.loword(AnimList_LC112)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rts

