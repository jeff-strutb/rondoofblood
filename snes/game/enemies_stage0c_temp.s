; The enemy routines of asm/rondo/object/enemies_stage0c_temp.s converted for the SA-1: object routines of the stage overlays whose enemy kinds the
; original lists together. Conventions: snes/game/player_input.s's head; macros: huc.inc.
;
; The tables and animation lists the routines read are the disc's own, as the overlay held them, declared by @disc lines (the lists
; the routines hand to StepObjectFrames in zTemp10-11 are local tables of this file: the callee reads them in the data bank it was called
; with). The words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit runs by the slot doubled in Y (or X); a byte of one used alone is an 8-bit access.

.p816
.include "state.inc"
.include "huc.inc"

.export StartTileScriptByKind, CountThenTileScript, FallingWithGravity
.export StepWithGuardTable, StartWhenHurt, EnterStateSevenOnFlag
.export JumpByStateTableD, StartWithGuard, CountThenCue
.export SlideTurnByTable, SlideAngleDown, SlideAngleUp
.export StepPhaseThenPause, JumpByPhaseTable, AimAtPlayerThenArm
.export MoveAlongAndSlow, InsideScreenBox, CountThenStop
.export PickNextMoveBySide, StepThenSpawnShot, StartShotsUnlessThere
.export ResetToStateThree, StartThreeShots, StepThenWaitLonger
.export FlickerAndStartPieces, StartTwoPieces, StepThenRest
.export StepThenThrowShot, SinkWhenPartnerGone, SinkToLimit
.export SinkAndShootThenRestart, ShootEveryFourth, StepThenThrowSlowShot
.export SetLongWait, SinkThenRestart, DropShotWhenSlotFree
.export StepThenRestB, LaunchThenFall, FollowAndFacePlayer
.export StartSoundedPiece, StepOrClearByKind, StartSideDrifter
.export StepListAndMove, StartScatteringPiece, StepMoveOrClear
.export StartThrownPiece, BounceSparkOffWalls, StepCountClear
.export StartFallingSpark, TrackThenAimAtPlayer, TrackPointOrLand
.export StartFromTable, OrbitThenLeave, ShatterOnHits
.export StepPartList, DoNothing, WatchVramForMark

.segment "CODE"
.a8
.i8

; The animation lists and records the routines point at (listed before the other tables: a pointer takes the first table that holds it).
; @disc load stage 24
; @disc bytes AnimList_LB187 70:B187 7
; @disc bytes AnimList_LB3E0 70:B3E0 5
; @disc bytes AnimList_LB582 70:B582 15
; @disc bytes AnimList_LB5E6 70:B5E6 11
; @disc bytes AnimList_LB65B 70:B65B 11
; @disc bytes AnimList_LB7C4 70:B7C4 9
; @disc bytes AnimList_LB829 70:B829 9
; @disc bytes AnimList_LBC6F 70:BC6F 11
; @disc bytes AnimList_LBD51 70:BD51 39
; @disc bytes AnimList_LC196 71:C196 15
; @disc bytes StepOrClearByKindListPointer_LBB33 70:BB33 9
; @disc bytes StepOrClearByKindListPointer_LBB3C 70:BB3C 9
; @disc bytes StepOrClearByKindListPointer_LBB45 70:BB45 9
; @disc bytes StepListAndMoveListPointer_LBBB2 70:BBB2 5
; @disc bytes StepListAndMoveListPointer_LBBB7 70:BBB7 5
; @disc bytes StepListAndMoveListPointer_LBBBC 70:BBBC 5
; @disc bytes OrbitThenLeaveListPointer_LBF76 70:BF76 9
; @disc bytes OrbitThenLeaveListPointer_LBF7F 70:BF7F 9
; @disc bytes OrbitThenLeaveListPointer_LBF88 70:BF88 9
; @disc bytes OrbitThenLeaveListPointer_LBF91 70:BF91 9
; @disc bytes OrbitThenLeaveListPointer_LBF9A 70:BF9A 9
; @disc bytes OrbitThenLeaveListPointer_LBFA3 70:BFA3 9
; @disc bytes OrbitThenLeaveListPointer_LBFAC 70:BFAC 9
; @disc bytes OrbitThenLeaveListPointer_LBFB5 70:BFB5 9

; @disc load stage 24
; @disc bytes AnimationLists_T 70:BC1B 65

; @original StartTileScriptByKind 70:B147
; WHAT IT DOES: Loads the object's record and sets its timer from a table at $B15D by its next kind; for kind 0 it draws the tile script 6 of group 0 (DrawTileScript).
; HOW: LoadObjectRecord, a table read (bank 70), DrawTileScript.
; Entry: X object. Exit: kind 0: as DrawTileScript's; else the compare with 0.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes StartTileScriptByKindWorkD 70:B15D 4
StartTileScriptByKind:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartTileScriptByKindWorkD,y
    sta OBJ_WORK_D,x
    cpy #$00
    bne @at0
    lda #$06
    CALL VecDrawTileScript
@at0:
    rts

; @original CountThenTileScript 70:B161
; WHAT IT DOES: Counts the object's timer down; at zero it draws the tile script of group 0 numbered the next kind plus 7 (DrawTileScript) and goes on to the next state.
; HOW: DEC, DrawTileScript, INC.
; Entry: X object. Exit: the count; at zero, the state's count.
CountThenTileScript:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    lda OBJ_START_ARG,x
    clc
    adc #$06
    inc a
    ldy #$00
    CALL VecDrawTileScript
    inc OBJ_STATE,x
@at0:
    rts

; @original FallingWithGravity 70:B175
; WHAT IT DOES: Steps the animation list at $B187, applies unlimited gravity and moves the object.
; HOW: StepObjectFrames, ApplyGravityUnlimited, ApplyVelocity.
; Entry: X object, Y kept unless the step sets it. Exit: as ApplyVelocity, Y as the step left it.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
FallingWithGravity:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LB187)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocity
    rts

; @original StepWithGuardTable 70:B18E
; WHAT IT DOES: One frame of an object with the guard states: OBJ_WORK_H goes up, StartWhenHurt, EnterStateSevenOnFlag, EnterStateFiveOnPlayerState9 and SetHitboxFromFrame run, then
; the code the state table at $B2F4 names (JumpByStateTableD); afterwards a sound list from a table at $B1B3 by the frame, when not 0, starts on channel 5 (StartListChannelKind2, list plus $81).
; HOW: INC, five calls, a call through the state table, a table read (bank 70), StartListChannelKind2.
; Entry: X object. Exit: the list start's, or the table load's.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes StepWithGuardTableTerms 70:B1B3 80
StepWithGuardTable:
.a8
.i8
    inc OBJ_WORK_H,x
    jsr StartWhenHurt
    jsr EnterStateSevenOnFlag
    CALL EnterStateFiveOnPlayerState9
    CALL SetHitboxFromFrame
    jsr JumpByStateTableD
    ldy OBJ_FRAME,x
    lda StepWithGuardTableTerms,y
    beq @at0
    phx
    clc
    adc #$81
    ldx #$05
    CALL VecStartListChannelKind2
    plx
@at0:
    rts

; @original StartWhenHurt 70:B203
; WHAT IT DOES: An object in state 3 that has taken a hit of 5 or more resets its animation, enters state 6 and clears OBJ_SUBSTATE.
; HOW: Two compares.
; Entry: X object. Exit: the last compare or load.
StartWhenHurt:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$03
    bne @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original EnterStateSevenOnFlag 70:B220
; WHAT IT DOES: When bit 7 of the object's status flags is set and its state is below 7, it faces right, resets its animation, enters state 7 and clears OBJ_SUBSTATE.
; HOW: Two compares.
; Untraced: every arm past the flag test (B227 to B23E).
; Entry: X object. Exit: the last AND, compare or load.
EnterStateSevenOnFlag:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$07
    bcs @at0
    stz OBJ_FACING_LEFT,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$07
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original JumpByStateTableD 70:B2E2
; WHAT IT DOES: Goes to the code a table at $B2F4 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
; SNES: its tables are read from the disc into this file (@disc); the jump goes through a table of this file's routines (near stubs for other files').
; @disc load stage 24
; @disc code JumpByStateTableDHandlers 70:B2F4 8 pick=B304:StartWithGuard,B31C:CountThenCue,B339:SlideTurnByTable,B3E5:StepPhaseThenPause,B4D7:JumpByPhaseTable0CAB4D7,B7A9:StepThenRestB,B7CD:LaunchThenFall,B832:JumpByPhaseKeepingPoint0CAC032
JumpByStateTableD:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByStateTableDHandlers,y
    sta <zTemp00
    sep #$20
.a8
    lda <zTemp01
    jmp (zTemp00)

; @original StartWithGuard 70:B304
; WHAT IT DOES: Loads the object's record and starts a kind $25 object at its place in slot $11; its timer ends as $80.
; HOW: LoadObjectRecord, ClearObjectInY, StartObjectAtPlace.
; Entry: X object. Exit: A $80, Y $11, C from the record, N set.
StartWithGuard:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy #$11
    CALL VecClearObjectInY
    lda #$25
    CALL VecStartObjectAtPlace
    lda #$E0
    sta OBJ_WORK_D,x
    lda #$80
    sta OBJ_WORK_D,x
    rts

; @original CountThenCue 70:B31C
; WHAT IT DOES: Counts the object's timer down; at zero it clears bits 3 and 4 of zField8E, plays the music again (CdPlayAgain), sends sound $BF, sets the angle word to
; $8000 (OBJ_WORK_F $80, OBJ_WORK_G 0) and enters its next state.
; HOW: DEC, two memory bit clears, CdPlayAgain, SoundCommand, INC.
; Entry: X object, Y kept unless a callee sets it. Exit: see the wrapper.
CountThenCue:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    RMB_KEEP 3, <zField8E
    RMB_KEEP 4, <zField8E
    CALL VecCdPlayAgain
    lda #$BF
    CALL VecSoundCommand
    lda #$80
    sta OBJ_WORK_F,x
    stz OBJ_WORK_G,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SlideTurnByTable 70:B339
; WHAT IT DOES: Steps the animation list at $B3E0, sets the object's Y to $0070 and its Y speed to the cosine of the angle OBJ_WORK_E scaled by the 16-bit
; length OBJ_WORK_F:OBJ_WORK_G, moves it in Y, turns the angle half a circle, and runs the code a table at $B383 names for OBJ_SUBSTATE (SlideAngleDown,
; SlideAngleUp, TurnAngleBack).
; HOW: StepObjectFrames, ScaleByCosine, ApplyVelocityY, then a jump through the table.
; Entry: X object. Exit: as the code jumped to; Y the doubled OBJ_SUBSTATE.
; HOW (16-bit): OBJ_Y is one 16-bit store of $0070; OBJ_VY one 16-bit copy of SpriteFlipMask/zProduct2 (the product's two bytes are adjacent); the handler pointer is one 16-bit copy into zTemp00-01, then A the high byte (lda zTemp01) as the original leaves it.
; Left byte-at-a-time: the length zTemp00-01 built from OBJ_WORK_G and OBJ_WORK_F (two separate byte arrays, not adjacent).
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file; its tables are read from the disc into this file (@disc); the jump goes through a table of this file's routines (near stubs for other files').
; @disc load stage 24
; @disc code SlideTurnByTableWords 70:B383 3 pick=B389:SlideAngleDown,B3A0:SlideAngleUp,B3B9:TurnAngleBack
SlideTurnByTable:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LB3E0)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0070
    sta OBJ_Y,y
    sep #$20
.a8
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_E,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
.a16
    lda <SpriteFlipMask
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocityY
    lda OBJ_WORK_E,x
    eor #$80
    sta OBJ_WORK_E,x
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda SlideTurnByTableWords,y
    sta <zTemp00
    sep #$20
.a8
    lda <zTemp01
    jmp (zTemp00)

; @original SlideAngleDown 70:B389
; WHAT IT DOES: Takes one off the 16-bit angle word (OBJ_WORK_F high, OBJ_WORK_G low, in steps of $0100 less 0 on the low byte as the code subtracts $0100); when the high byte
; reaches 0 the object's OBJ_SUBSTATE goes up one.
; HOW: A 16-bit subtract.
; Entry: X object. Exit: the last subtract or INC.
SlideAngleDown:
.a8
.i8
    lda OBJ_WORK_G,x
    sec
    sbc #$00
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    sbc #$01
    sta OBJ_WORK_F,x
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SlideAngleUp 70:B3A0
; WHAT IT DOES: Adds $00C0 to the 16-bit angle word (OBJ_WORK_F high, OBJ_WORK_G low); once the high byte reaches $10 the object's OBJ_SUBSTATE goes up one.
; HOW: A 16-bit add and a compare.
; Entry: X object. Exit: the compare or the INC.
SlideAngleUp:
.a8
.i8
    lda OBJ_WORK_G,x
    clc
    adc #$C0
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    adc #$00
    sta OBJ_WORK_F,x
    cmp #$10
    bcc @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepPhaseThenPause 70:B3E5
; WHAT IT DOES: Runs the code OBJ_SUBSTATE names (JumpByPhaseTable); afterwards a pause counter OBJ_WORK_J counts down, and at zero it is set from a table at $B406 picked at random, the state is 4
; and OBJ_SUBSTATE is 0.
; HOW: JumpByPhaseTable, NextRandom, a table read (bank 70).
; Entry: X object. Exit: the count; at zero, the OBJ_SUBSTATE clear.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes StepPhaseThenPauseWorkJ 70:B406 4
StepPhaseThenPause:
.a8
.i8
    jsr JumpByPhaseTable
    lda OBJ_WORK_J,x
    beq @at0
    dec OBJ_WORK_J,x
    rts
@at0:
    CALL VecNextRandom
    and #$03
    tay
    lda StepPhaseThenPauseWorkJ,y
    sta OBJ_WORK_J,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original JumpByPhaseTable 70:B40A
; WHAT IT DOES: Goes to the code a table at $B41C names for OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
; SNES: its tables are read from the disc into this file (@disc); the jump goes through a table of this file's routines (near stubs for other files').
; @disc load stage 24
; @disc code JumpByPhaseTableHandlers 70:B41C 3 pick=B422:AimAtPlayerThenArm,B457:MoveAlongAndSlow,B4CE:CountThenStop
JumpByPhaseTable:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda JumpByPhaseTableHandlers,y
    sta <zTemp00
    sep #$20
.a8
    lda <zTemp01
    jmp (zTemp00)

; @original AimAtPlayerThenArm 70:B422
; WHAT IT DOES: Takes OBJ_WORK_E as the angle to the player (a random one on three counts out of four, by OBJ_WORK_I and 3), sets the angle word from a table at $B44F by
; OBJ_WORK_I and 3, and moves OBJ_WORK_I and OBJ_SUBSTATE on.
; HOW: AngleToPlayer, NextRandom, table reads (bank 70).
; Entry: X object. Exit: N and Z of the new OBJ_SUBSTATE; A the table's low byte, Y the table index, C 0.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes AimAtPlayerThenArmWorkG 70:B44F 8
AimAtPlayerThenArm:
.a8
.i8
    CALL VecAngleToPlayer
    sta OBJ_WORK_E,x
    lda OBJ_WORK_I,x
    and #$03
    beq @at0
    CALL VecNextRandom
    sta OBJ_WORK_E,x
@at0:
    lda OBJ_WORK_I,x
    and #$03
    asl a
    tay
    lda AimAtPlayerThenArmWorkG+1,y
    sta OBJ_WORK_F,x
    lda AimAtPlayerThenArmWorkG,y
    sta OBJ_WORK_G,x
    inc OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
    rts

; @original MoveAlongAndSlow 70:B457
; WHAT IT DOES: Moves the object along its angle OBJ_WORK_E by the 16-bit length OBJ_WORK_F:OBJ_WORK_G. Outside the screen box (InsideScreenBox) it clears OBJ_WORK_I
; and OBJ_SUBSTATE and stops. Inside, it takes a byte of a table at $B4A0 (picked by OBJ_WORK_I and 7) off the length, and when the length runs out
; it sets the timer from a table at $B4A8 picked at random and goes on to the next OBJ_SUBSTATE.
; HOW: SetVelocityFromAngle, ApplyVelocity, InsideScreenBox, a 16-bit subtract, NextRandom, table reads (bank 70).
; Untraced: the outside arm (B46F).
; Entry: X object. Exit: the last count, subtract or load.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes MoveAlongAndSlowSteps 70:B4A0 12
; @disc bytes MoveAlongAndSlowWorkD 70:B4A8 4
MoveAlongAndSlow:
.a8
.i8
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    jsr InsideScreenBox
    bcc @at0
    stz OBJ_WORK_I,x
    stz OBJ_SUBSTATE,x
    rts
@at0:
    lda OBJ_WORK_I,x
    and #$07
    tay
    lda OBJ_WORK_G,x
    sec
    sbc MoveAlongAndSlowSteps,y
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    sbc #$00
    sta OBJ_WORK_F,x
    bcs @at1
    CALL VecNextRandom
    and #$03
    tay
    lda MoveAlongAndSlowWorkD,y
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original InsideScreenBox 70:B4AC
; WHAT IT DOES: Says whether the object is inside the box X $20 to $DF, Y $20 to $BF on the first screen: C clear when inside, set when not.
; HOW: Four 16-bit compares of the words OBJ_X and OBJ_Y (the original ORs the high bytes and tests them for 0, then compares the low bytes: the same box). C is the same as the original's; A, N and Z are not the original's (the only caller, MoveAlongAndSlow, reads C alone); Y is kept.
; Untraced: the outside answer (B4CC).
; Curated cases: tools/rondo/curated/inside_screen_box.txt (150 inside cases; the draft reaches the untraced outside answer on the seeded ones).
; Entry: X object. Exit: C clear when inside; A and the flags as the last compare or load left them.
InsideScreenBox:
.a8
.i8
    phy
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    cmp #$0020
    bcc @outside
    cmp #$00E0
    bcs @outside
    lda OBJ_Y,y
    cmp #$0020
    bcc @outside
    cmp #$00C0
    bcs @outside
    sep #$20
.a8
    ply
    clc
    rts
@outside:
.a16
    sep #$20
.a8
    ply
    sec
    rts

; @original CountThenStop 70:B4CE
; WHAT IT DOES: Counts the object's timer down; at zero it clears OBJ_SUBSTATE.
; HOW: DEC and a store.
; Entry: X object. Exit: N and Z from the count.
CountThenStop:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original PickNextMoveBySide 70:B509
; WHAT IT DOES: Faces the player (bit 0 of SideOfPlayer), picks OBJ_SUBSTATE from a table at $B52C by the object's hit points halved (the high nibble) and a counter OBJ_WORK_K (the low
; nibble), and counts the counter up.
; HOW: SideOfPlayer, table read (bank 70).
; Entry: X object. Exit: N and Z of the new counter.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes PickNextMoveBySideSubstate 70:B52C 48
PickNextMoveBySide:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda OBJ_HEALTH,x
    lsr a
    and #$F0
    sta <zTemp00
    lda OBJ_WORK_K,x
    and #$0F
    clc
    adc <zTemp00
    tay
    lda PickNextMoveBySideSubstate,y
    sta OBJ_SUBSTATE,x
    inc OBJ_WORK_K,x
    rts

; @original StepThenSpawnShot 70:B55C
; WHAT IT DOES: Steps the animation list at $B582; when it ends, starts a kind $28 object at its place in slot $12 with a timer of 1 and its facing, and moves OBJ_SUBSTATE on.
; HOW: StepObjectFrames, ClearObjectInY, StartObjectAtPlace.
; Entry: X object, Y kept unless a callee sets it. Exit: list running: as the step; ended: N and Z of the new OBJ_SUBSTATE.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepThenSpawnShot:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LB582)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    ldy #$12
    CALL VecClearObjectInY
    lda #$28
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_D,y
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StartShotsUnlessThere 70:B591
; WHAT IT DOES: Unless slot $12's kind is $28, starts the three shots (StartThreeShots) and plays sound $2E; then goes on as ResetToStateThree.
; HOW: A compare, StartThreeShots, SoundCommand, the next routine's bytes.
; Entry: X object. Exit: as ResetToStateThree, or the compare's flags when the shots are already there.
StartShotsUnlessThere:
.a8
.i8
    lda OBJ_KIND+18
    cmp #$28
    beq ResetToStateThree_at0
    jsr StartThreeShots
    lda #$2E
    CALL VecSoundCommand
    ; runs on into the next routine

; @original ResetToStateThree 70:B5A0
; WHAT IT DOES: Sets the object's frame to 1, its state to 3 and clears OBJ_SUBSTATE.
; HOW: Three stores.
; Entry: X object. Exit: A 3, N and Z from it.
ResetToStateThree:
.a8
.i8
    lda #$01
    sta OBJ_FRAME,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
ResetToStateThree_at0:
    rts

; @original StartThreeShots 70:B5AE
; WHAT IT DOES: Starts three kind $26 objects at this object's place in slots $13 to $15, each with this object's facing and its number 0 to 2 as its timer.
; HOW: A loop of ClearObjectInY and StartObjectAtPlace.
; Entry: X object. Exit: A the last number, Y $16, N, Z and C from the compare of Y with $16.
StartThreeShots:
.a8
.i8
    stz <zTemp00
    ldy #$13
@at0:
    CALL VecClearObjectInY
    lda #$26
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda <zTemp00
    sta OBJ_WORK_D,y
    inc <zTemp00
    iny
    cpy #$16
    bcc @at0
    rts

; @original StepThenWaitLonger 70:B5CD
; WHAT IT DOES: Steps the animation list at $B5E6; when it ends the object's frame is 0, its timer $30 and OBJ_SUBSTATE goes on.
; HOW: StepObjectFrames and stores.
; Entry: X object, Y kept unless the step sets it. Exit: list running: as the step; ended: N and Z of the new OBJ_SUBSTATE.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepThenWaitLonger:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LB5E6)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    stz OBJ_FRAME,x
    lda #$30
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original FlickerAndStartPieces 70:B5F1
; WHAT IT DOES: Counts the object's timer down; while it runs it starts up to two pieces (StartTwoPieces) and, when the timer is $18, moves the object to a random
; place (X and Y low bytes from a table at $B623, high bytes 0); at zero OBJ_SUBSTATE moves on.
; HOW: DEC, StartTwoPieces, NextRandom twice, table reads (bank 70). OBJ_X and OBJ_Y are each one 16-bit store of the table byte (high byte 0); Y is the doubled slot at exit (the dispatcher does not read it).
; Entry: X object. Exit: the last compare, load or INC.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes FlickerAndStartPiecesXLo 70:B623 8
FlickerAndStartPieces:
.a8
.i8
    dec OBJ_WORK_D,x
    beq FlickerAndStartPieces_at0
    jsr StartTwoPieces
    lda OBJ_WORK_D,x
    cmp #$18
    bne FlickerAndStartPieces_E31
    CALL VecNextRandom
    and #$07
    tay
    lda FlickerAndStartPiecesXLo,y
    pha
    txa
    asl a
    tay
    pla
    rep #$20
.a16
    and #$00FF
    sta OBJ_X,y
    sep #$20
.a8
    CALL VecNextRandom
    and #$07
    tay
    lda FlickerAndStartPiecesXLo,y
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
FlickerAndStartPieces_at0:
    inc OBJ_SUBSTATE,x
FlickerAndStartPieces_E31:
    rts

; @original StartTwoPieces 70:B62B
; WHAT IT DOES: Starts up to two kind $29 objects at this object's place in free slots from $20 (each only if a slot is free).
; HOW: FindFreeSlotFrom20 and StartObjectAtPlace, twice.
; Entry: X object. Exit: as the last search or start.
StartTwoPieces:
.a8
.i8
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$29
    CALL VecStartObjectAtPlace
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$29
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original StepThenRest 70:B640
; WHAT IT DOES: Steps the animation list at $B65B; when it ends the object shows frame 1, enters state 3 and clears OBJ_SUBSTATE.
; HOW: StepObjectFrames and three stores.
; Entry: X object, Y kept unless the step sets it. Exit: list running: as the step; ended: A 3.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepThenRest:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LB65B)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_FRAME,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original StepThenThrowShot 70:B666
; WHAT IT DOES: Steps the animation list at $B582; when it ends, starts a kind $28 object at its place in slot $12 with its facing and moves OBJ_SUBSTATE on.
; HOW: StepObjectFrames, ClearObjectInY, StartObjectAtPlace.
; Entry: X object, Y kept unless a callee sets it. Exit: list running: as the step; ended: N and Z of the new OBJ_SUBSTATE.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepThenThrowShot:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LB582)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    ldy #$12
    CALL VecClearObjectInY
    lda #$28
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SinkWhenPartnerGone 70:B687
; WHAT IT DOES: When slot $12's kind is not $28 the object sinks (SinkToLimit), its timer becomes $30 and OBJ_SUBSTATE moves on.
; HOW: A compare, SinkToLimit, two stores.
; Entry: X object. Exit: the compare's flags, or N and Z of the new OBJ_SUBSTATE.
SinkWhenPartnerGone:
.a8
.i8
    lda OBJ_KIND+18
    cmp #$28
    beq @at0
    jsr SinkToLimit
    lda #$30
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SinkToLimit 70:B69A
; WHAT IT DOES: Takes 3 off the object's Y low byte while it is $30 or more.
; HOW: A compare and a subtract on OBJ_Y's low byte alone (byte data: nothing is carried into the high byte, so an 8-bit access to the byte of the word); Y kept. A, N, Z, C at exit are not read by its two callers (SinkWhenPartnerGone, SinkAndShootThenRestart).
; Entry: X object. Exit: under $30: the compare's flags; else the subtract's.
SinkToLimit:
.a8
.i8
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp #$30
    bcc @at0
    sec
    sbc #$03
    sta OBJ_Y,y
@at0:
    ply
    rts

; @original SinkAndShootThenRestart 70:B6AB
; WHAT IT DOES: ShootEveryFourth and SinkToLimit; the timer counts down and at zero the object shows frame 1, enters state 3 and clears OBJ_SUBSTATE.
; HOW: The two calls, a DEC and three stores.
; Entry: X object, Y the sound driver's. Exit: see the wrapper.
SinkAndShootThenRestart:
.a8
.i8
    jsr ShootEveryFourth
    jsr SinkToLimit
    dec OBJ_WORK_D,x
    bne @at0
    lda #$01
    sta OBJ_FRAME,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original ShootEveryFourth 70:B6C4
; WHAT IT DOES: Every fourth count of OBJ_WORK_H, while Y is under $A0, starts a kind $27 object at its place in the first free slot from $20 (sound $26 first), with the
; object's facing and its OBJ_WORK_L count (low three bits) as its next kind; the count goes up.
; HOW: FindFreeSlotFrom20, SoundCommand, StartObjectAtPlace.
; Untraced: two bytes.
; HOW (port): OBJ_Y's low byte alone is compared (byte data, 8-bit access to the word's byte); Y and the compare's flags are as the original's.
; Entry: X object, Y pushed by the sound driver. Exit: see the wrapper.
ShootEveryFourth:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$03
    bne @at0
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y
    ply
    cmp #$A0
    bcs @at0
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$26
    CALL VecSoundCommand
    lda #$27
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda OBJ_WORK_L,x
    and #$07
    sta OBJ_START_ARG,y
    inc OBJ_WORK_L,x
@at0:
    rts

; @original StepThenThrowSlowShot 70:B6F3
; WHAT IT DOES: As StepThenThrowShot, but the shot's timer is 2.
; HOW: StepObjectFrames, ClearObjectInY, StartObjectAtPlace.
; Entry and exit: as StepThenThrowShot.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepThenThrowSlowShot:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LB582)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    ldy #$12
    CALL VecClearObjectInY
    lda #$28
    CALL VecStartObjectAtPlace
    lda #$02
    sta OBJ_WORK_D,y
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SetLongWait 70:B719
; WHAT IT DOES: Sets the object's timer to $40 and moves OBJ_SUBSTATE on.
; HOW: A store and an INC.
; Entry: X object. Exit: N and Z from the new OBJ_SUBSTATE, A $40.
SetLongWait:
.a8
.i8
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
    rts

; @original SinkThenRestart 70:B722
; WHAT IT DOES: Drops a shot when a slot is free (DropShotWhenSlotFree), counts its timer down and at zero shows frame 1, enters state 3 and clears OBJ_SUBSTATE.
; HOW: DropShotWhenSlotFree, DEC, three stores.
; Entry: X object. Exit: the count's N and Z, or A 3 at zero.
SinkThenRestart:
.a8
.i8
    jsr DropShotWhenSlotFree
    dec OBJ_WORK_D,x
    bne @at0
    lda #$01
    sta OBJ_FRAME,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original DropShotWhenSlotFree 70:B738
; WHAT IT DOES: Every 16th count of OBJ_WORK_H, searches slots $30 to $35 for a free one and starts a kind $2A object there at its place.
; HOW: A search by kind, ClearObjectInY, StartObjectAtPlace.
; Entry: X object. Exit: the last compare or load.
DropShotWhenSlotFree:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$0F
    bne @at0
    ldy #$30
@at2:
    lda OBJ_KIND,y
    beq @at1
    iny
    cpy #$36
    bcc @at2
    rts
@at1:
    CALL VecClearObjectInY
    lda #$2A
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original StepThenRestB 70:B7A9
; WHAT IT DOES: As StepThenRest with the list at $B7C4.
; HOW: As StepThenRest.
; Entry and exit: as StepThenRest.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepThenRestB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LB7C4)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_FRAME,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original LaunchThenFall 70:B7CD
; WHAT IT DOES: State 0: plays sound $C0, quarters OBJ_WORK_J, takes the angle to the player plus $80 as the object's angle with the length $0080 and goes on to the next
; OBJ_SUBSTATE. Later: when it has been hit five times (OBJ_HIT_TAKEN) it sets OBJ_2EE0 to 3, its state to 4 and OBJ_SUBSTATE to 9; else it moves and steps the animation list at $B829, and when the
; list ends it sets its frame to 1, its state to 3 and OBJ_SUBSTATE to 0.
; HOW: SoundCommand, LSR (twice), AngleToPlayer, SetVelocityFromAngle, ApplyVelocity, StepObjectFrames.
; Untraced: the hit arm (B7FB to B80A).
; Entry: X object, Y kept unless a callee sets it. Exit: see abi_sound_end.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
LaunchThenFall:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    lda #$C0
    CALL VecSoundCommand
    lsr OBJ_WORK_J,x
    lsr OBJ_WORK_J,x
    CALL VecAngleToPlayer
    clc
    adc #$80
    pha
    rep #$20
.a16
    lda #$0080
    sta <zTemp00
    sep #$20
.a8
    pla
    CALL VecSetVelocityFromAngle
    inc OBJ_SUBSTATE,x
    rts
@at0:
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at1
    lda #$03
    sta OBJ_WORK_A,x
    lda #$04
    sta OBJ_STATE,x
    lda #$09
    sta OBJ_SUBSTATE,x
    rts
@at1:
    CALL VecApplyVelocity
    rep #$20
.a16
    lda #.loword(AnimList_LB829)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at2
    lda #$01
    sta OBJ_FRAME,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at2:
    rts

; @original FollowAndFacePlayer 70:BA82
; WHAT IT DOES: In state 0 loads the object's record; later it sets its frame to 0 and, when a table at $BAAF by slot $10's frame says so, copies slot $10's flash flag, takes
; its place and shows the frame $29 plus the angle to the player in thirty-seconds.
; HOW: LoadObjectRecord (a tail jump), CopyObjectPlaceBack, AngleToPlayer, table read (bank 70).
; Entry: X object. Exit: state 0: as LoadObjectRecord; else the last load or add.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes FollowAndFacePlayerSpriteAttr 70:BAAF 64
FollowAndFacePlayer:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    stz OBJ_FRAME,x
    ldy OBJ_FRAME+16
    lda FollowAndFacePlayerSpriteAttr,y
    beq @at1
    lda OBJ_SPRITE_ATTR+16
    sta OBJ_SPRITE_ATTR,x
    ldy #$10
    CALL VecCopyObjectPlaceBack
    CALL VecAngleToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc #$29
    sta OBJ_FRAME,x
@at1:
    rts

; @original StartSoundedPiece 70:BAEF
; WHAT IT DOES: In state 0 loads the object's record, plays the sound a table at $BB12 names for its timer-index, takes an X speed from a table at $BB10 by its facing, moves
; along X once and faces right; in any other state it goes on as StepOrClearByKind (the code after the table).
; HOW: LoadObjectRecord, SoundCommand, ApplyVelocityX.
; Untraced: the tables at $BB10 are data the run only read.
; HOW (port): only the high byte of OBJ_VX is stored (byte data, an 8-bit store to the word's high byte); Y is the doubled slot after it (the dispatcher does not read it).
; Entry: X object, Y the sound driver's. Exit: see the wrapper.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes StartSoundedPieceVxHi 70:BB10 5
StartSoundedPiece:
.a8
.i8
    lda OBJ_STATE,x
    bne StepOrClearByKind
    CALL VecLoadObjectRecord
    ldy OBJ_WORK_D,x
    lda StartSoundedPieceVxHi+2,y
    CALL VecSoundCommand
    ldy OBJ_FACING_LEFT,x
    lda StartSoundedPieceVxHi,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    CALL VecApplyVelocityX
    stz OBJ_FACING_LEFT,x
    rts

; @original StepOrClearByKind 70:BB15
; WHAT IT DOES: Steps the animation list that a table at $BB2D names for the object's timer-index (OBJ_WORK_D doubled); when it ends the object is cleared.
; HOW: A table read (bank 70), StepObjectFrames, a tail jump into ClearObject. (The part of the routine at $BAEF that comes after its table.)
; Entry: X object, Y kept unless the step sets it. Exit: as the step.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc ptrs StepOrClearByKindListPointer 70:BB2D 3
StepOrClearByKind:
.a8
.i8
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
.a16
    lda StepOrClearByKindListPointer,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original StartSideDrifter 70:BB4E
; WHAT IT DOES: In state 0 loads the object's record, takes an X speed from a table at $BB89 by its facing, moves along X once, takes a four-byte speed row from the table at $BB8B by its
; timer-index and reverses its X speed when it faces left; in any other state it goes on as StepListAndMove.
; HOW: LoadObjectRecord, ApplyVelocityX, NegateVelocityX, table reads (bank 70).
; Untraced: the tables at $BB89 and $BB8B are data the run only read.
; HOW (port): the first speed stores OBJ_VX's high byte alone (byte data); the speed row is two 16-bit copies into OBJ_VX and OBJ_VY (the slot doubled in X for the stores and put back; Y stays the table index).
; Entry: X object, Y kept unless a callee sets it. Exit: state 0: the last load or negate; else as StepListAndMove.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes StartSideDrifterVxHi 70:BB89 14
; @disc bytes StartSideDrifterVyLo 70:BB8D 10
StartSideDrifter:
.a8
.i8
    lda OBJ_STATE,x
    bne StepListAndMove
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    lda StartSideDrifterVxHi,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    CALL VecApplyVelocityX
    lda OBJ_WORK_D,x
    asl a
    asl a
    tay
    rep #$20
.a16
    lda StartSideDrifterVxHi+2,y
    pha
    lda StartSideDrifterVyLo,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY,x
    pla
    sta OBJ_VX,x
    txa
    lsr a
    tax
    sep #$20
.a8
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original StepListAndMove 70:BB97
; WHAT IT DOES: Steps the animation list that a table at $BBAC names for the object's timer-index (doubled) and moves the object (the part of the routine at $BB4E after its table).
; HOW: A table read (bank 70), StepObjectFrames, a tail jump into ApplyVelocity.
; Entry: X object, Y kept unless the step sets it. Exit: as ApplyVelocity, Y from the step.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc ptrs StepListAndMoveListPointer 70:BBAC 3
StepListAndMove:
.a8
.i8
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
.a16
    lda StepListAndMoveListPointer,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    JUMP VecApplyVelocity

; @original StartScatteringPiece 70:BBC1
; WHAT IT DOES: In any state but 0 it goes on as StepMoveOrClear. In state 0 it loads its record, takes a random X and Y speed from a table at $BC1C (sixteen bytes: eight
; words), moves once, then takes a second random X speed from $BC2C and Y speed from $BC3C.
; HOW: LoadObjectRecord, NextRandom four times, ApplyVelocity, table reads (bank 70).
; HOW (port): each speed is one 16-bit copy of the table's word into OBJ_VX / OBJ_VY (slot doubled in X for the store and put back; Y stays the table index).
; Entry: X object, Y kept unless a callee sets it. Exit: the last random's pick and table read.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes StartScatteringPieceVxLo 70:BC2C 48
; @disc bytes StartScatteringPieceVyLo 70:BC3C 32
StartScatteringPiece:
.a8
.i8
    lda OBJ_STATE,x
    beq @at0
    jmp StepMoveOrClear
@at0:
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$07
    asl a
    tay
    rep #$20
.a16
    lda AnimationLists_T+1,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX,x
    txa
    lsr a
    tax
    sep #$20
.a8
    CALL VecNextRandom
    and #$07
    asl a
    tay
    rep #$20
.a16
    lda AnimationLists_T+1,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY,x
    txa
    lsr a
    tax
    sep #$20
.a8
    CALL VecApplyVelocity
    CALL VecNextRandom
    and #$07
    asl a
    tay
    rep #$20
.a16
    lda StartScatteringPieceVxLo,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX,x
    txa
    lsr a
    tax
    sep #$20
.a8
    CALL VecNextRandom
    and #$07
    asl a
    tay
    rep #$20
.a16
    lda StartScatteringPieceVyLo,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY,x
    txa
    lsr a
    tax
    sep #$20
.a8
    rts

; @original StepMoveOrClear 70:BC5C
; WHAT IT DOES: Steps the animation list at $BC6F; while it runs the object moves by its velocity, and when it ends the object is cleared.
; HOW: StepObjectFrames, then a tail jump into ApplyVelocity or ClearObject.
; Entry: X object, Y kept unless the step sets it. Exit: running: as ApplyVelocity; ended: as the step.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepMoveOrClear:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LBC6F)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    JUMP VecApplyVelocity

; @original StartThrownPiece 70:BC92
; WHAT IT DOES: Loads the object's record, turns on bit 7 of its hitbox flag, gives it an X speed from a table at $BCD1 by its facing and a Y speed of $18, moves it, then picks
; a random length from a table at $BCD3 and sets its speed from the angle a table at $BCE3 names for its next kind (SetVelocityFromAngle); a left-facing object is reversed.
; HOW: LoadObjectRecord, ApplyVelocity, NextRandom, SetVelocityFromAngle.
; Untraced: the reversal (BCCD).
; HOW (port): the speeds' high bytes are 8-bit stores to the words' high bytes (byte data); the length zTemp00-01 is one 16-bit copy from the table.
; Curated cases: tools/rondo/curated/start_thrown_piece.txt (right-facing objects, the traced arm).
; Entry: X object. Exit: the last load; C, V and Y as the angle scale left them.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes StartThrownPieceVxHi 70:BCD1 26
; @disc bytes StartThrownPieceTable 70:BCE3 8
StartThrownPiece:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_HITBOX_ON,x
    ora #$80
    sta OBJ_HITBOX_ON,x
    ldy OBJ_FACING_LEFT,x
    lda StartThrownPieceVxHi,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    lda #$18
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    CALL VecNextRandom
    and #$07
    asl a
    tay
    rep #$20
.a16
    lda StartThrownPieceVxHi+2,y
    sta <zTemp00
    sep #$20
.a8
    ldy OBJ_START_ARG,x
    lda StartThrownPieceTable,y
    CALL VecSetVelocityFromAngle
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original BounceSparkOffWalls 70:BCEB
; WHAT IT DOES: Steps the animation list at $BD51; an object not on the first Y page is cleared; its hitbox half height comes from a table at $BD78 by the frame less $17; it moves, $0008 is added to
; its Y speed (gravity), and it asks the terrain: a wall (request $22, height 4) halves its X speed and reverses it (the shift of the 16-bit speed through the carry, then NegateVelocityX); else a floor
; (request 9) stops its X speed, sets its timer to $40 and moves OBJ_SUBSTATE on.
; HOW: StepObjectFrames, ApplyVelocity, ProbeTerrain twice, table read (bank 70), a tail jump into NegateVelocityX or ClearObject.
; HOW (port): OBJ_Y's high byte alone is tested (8-bit access); the gravity add to OBJ_VY is one 16-bit add; the wall's halving is `cmp #$8000 / ror` of OBJ_VX; the floor's stop is one 16-bit zero store.
; Entry: X object, Y kept unless the step sets it. Exit: see abi_chain.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file; its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes BounceSparkOffWallsHitboxHalfH 70:BD78 4
BounceSparkOffWalls:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LBD51)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_FRAME,x
    sec
    sbc #$17
    tay
    lda BounceSparkOffWallsHitboxHalfH,y
    sta OBJ_HITBOX_HALF_H,x
    CALL VecApplyVelocity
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
    lda #$04
    sta <SpriteFlipMask
    lda #$22
    CALL VecProbeTerrain
    and #$02
    beq @at1
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VX,y
    cmp #$8000
    ror a
    sta OBJ_VX,y
    sep #$20
.a8
    JUMP VecNegateVelocityX
@at1:
    lda #$09
    CALL VecProbeTerrain
    and #$01
    beq @at2
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
.a8
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at2:
    rts

; @original StepCountClear 70:BD7C
; WHAT IT DOES: Steps the animation list at $BD51; counts the object's timer down and clears it at zero; until then its hitbox half height comes from a table at $BD78 by the
; frame less $17.
; HOW: StepObjectFrames, DEC, a table read (bank 70).
; Entry: X object, Y kept unless the step sets it. Exit: cleared: N and Z of the count; else A the table byte, Y the index, C and V from the subtract.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file; its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes StepCountClearHitboxHalfH 70:BD78 4
StepCountClear:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LBD51)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_D,x
    bne @at0
    JUMP VecClearObject
@at0:
    lda OBJ_FRAME,x
    sec
    sbc #$17
    tay
    lda StepCountClearHitboxHalfH,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original StartFallingSpark 70:BDB5
; WHAT IT DOES: Loads the object's record, gives OBJ_WORK_E a random byte, its angle low byte one of four from a table at $BDE1, a random X low byte, X high 0, Y $0100 and a
; timer of $C0.
; HOW: LoadObjectRecord, NextRandom three times, a table read (bank 70).
; HOW (port): OBJ_X is one 16-bit store of the random byte (high byte 0), OBJ_Y one of $0100. A $C0 and N, Z are as the original; Y, C, V are not the random's (the dispatcher does not read them).
; Entry: X object. Exit: A $C0, N set, Z clear; Y the table index, C and V as the last random left them.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes StartFallingSparkWorkG 70:BDE1 4
StartFallingSpark:
.a8
.i8
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    sta OBJ_WORK_E,x
    CALL VecNextRandom
    and #$03
    tay
    lda StartFallingSparkWorkG,y
    sta OBJ_WORK_G,x
    CALL VecNextRandom
    pha
    txa
    asl a
    tay
    pla
    rep #$20
.a16
    and #$00FF
    sta OBJ_X,y
    lda #$0100
    sta OBJ_Y,y
    sep #$20
.a8
    lda #$C0
    sta OBJ_WORK_D,x
    rts

; @original TrackThenAimAtPlayer 70:BDE5
; WHAT IT DOES: Runs TrackPointOrLand, adds the speed OBJ_WORK_G to the angle OBJ_WORK_E and counts the timer down; at zero it takes the angle to the player and
; the speed OBJ_WORK_G along it, and goes on to the next state.
; HOW: TrackPointOrLand, AngleToPlayer, SetVelocityFromAngle.
; Entry: X object. Exit: the timer's count, or the state's count after the step.
TrackThenAimAtPlayer:
.a8
.i8
    jsr TrackPointOrLand
    lda OBJ_WORK_E,x
    clc
    adc OBJ_WORK_G,x
    sta OBJ_WORK_E,x
    dec OBJ_WORK_D,x
    bne TrackThenAimAtPlayer_E24
    CALL VecAngleToPlayer
    pha
    stz <zTemp01
    lda OBJ_WORK_G,x
    sta <zTemp01
    pla
    CALL VecSetVelocityFromAngle
    inc OBJ_STATE,x
TrackThenAimAtPlayer_E24:
    rts

; @original TrackPointOrLand 70:BE0A
; WHAT IT DOES: Puts object $16 at the place of object $10, one length $30 along the object's angle OBJ_WORK_E, and moves it. If the object has landed
; (OBJ_WORK_H set), or is within 8 of object $16 on both axes, it lands: frame 2, OBJ_WORK_B $12, flags OBJ_2EE0 and OBJ_WORK_H set, and object $16
; is placed and moved again along the angle. Otherwise it takes the angle to object $16 and moves at the speed OBJ_WORK_G along it.
; HOW: CopyObjectPlaceBack, SetVelocityFromAngle, ApplyVelocity, AngleToPoint, 16-bit subtract and add. Each axis is one 16-bit `sec/sbc/clc/adc #8/cmp #$10` (the original's high-byte `adc #0 / bne` and low-byte `cmp #$10` are the same unsigned test); the length $3000 and the two points are 16-bit stores/copies. C of the test is the original's, A and Z are not read.
; Left byte-at-a-time: the length OBJ_WORK_G into zTemp01 (a byte array element).
; Entry: X object. Exit: as ApplyVelocity.
TrackPointOrLand:
.a8
.i8
    lda OBJ_WORK_E,x
    sta <zTemp02
    phx
    ldx #$16
    ldy #$10
    CALL VecCopyObjectPlaceBack
    rep #$20
.a16
    lda #$3000
    sta <zTemp00
    sep #$20
.a8
    lda <zTemp02
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    plx
    lda OBJ_WORK_H,x
    bne @at0
    txa
    asl a
    tay
    rep #$20
.a16
    sec
    lda OBJ_X,y
    sbc OBJ_X+44
    clc
    adc #$0008
    sta <zTemp00
    cmp #$0010
    sep #$20
.a8
    bcs @at1
    rep #$20
.a16
    sec
    lda OBJ_Y,y
    sbc OBJ_Y+44
    clc
    adc #$0008
    sta <zTemp00
    cmp #$0010
    sep #$20
.a8
    bcs @at1
@at0:
    lda #$02
    sta OBJ_WORK_C,x
    lda #$12
    sta OBJ_WORK_B,x
    lda #$01
    sta OBJ_WORK_A,x
    lda #$01
    sta OBJ_WORK_H,x
    ldy #$10
    CALL VecCopyObjectPlaceBack
    rep #$20
.a16
    lda #$3000
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts
@at1:
    rep #$20
.a16
    lda OBJ_X+44
    sta <zTemp08
    lda OBJ_Y+44
    sta <zTemp0A
    sep #$20
.a8
    CALL VecAngleToPoint
    pha
    stz <zTemp00
    lda OBJ_WORK_G,x
    sta <zTemp01
    pla
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts

; @original StartFromTable 70:BEDD
; WHAT IT DOES: Loads the object's record, sets its angle low byte to $80 and its angle high byte from a table at $BEF2 by its next kind, less $A0.
; HOW: LoadObjectRecord and a subtract.
; Entry: X object. Exit: A the angle high byte, Y the next kind, C and V from the subtract.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes StartFromTableWorkF 70:BEF2 8
StartFromTable:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$80
    sta OBJ_WORK_G,x
    ldy OBJ_START_ARG,x
    lda StartFromTableWorkF,y
    sec
    sbc #$A0
    sta OBJ_WORK_F,x
    rts

; @original OrbitThenLeave 70:BF03
; WHAT IT DOES: Steps the animation list that a table at $BF66 names for the object's next kind, puts the object at X $0080, Y $0070 relative
; to its screen and moves it along its angle OBJ_WORK_F by the length held in OBJ_WORK_E and the timer; then adds $80 to that 16-bit length,
; turns the angle by one and, once the high byte of the length reaches $50, takes the speed from the turned-about angle with length $0400 and goes on to the next state.
; HOW: A table read (bank 70), StepObjectFrames, SetVelocityFromAngle, ApplyVelocity. OBJ_X and OBJ_Y are one 16-bit store each; the list pointer and the length $0400 are 16-bit stores into zTemp10-11 / zTemp00-01.
; Left byte-at-a-time: the length OBJ_WORK_E/OBJ_WORK_D (and the copy of it into zTemp00-01): two separate byte arrays, not adjacent.
; Entry: X object. Exit: the state's count when it goes on, else the compare.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc ptrs OrbitThenLeaveListPointer 70:BF66 8
OrbitThenLeave:
.a8
.i8
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
.a16
    lda OrbitThenLeaveListPointer,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0080
    sta OBJ_X,y
    lda #$0070
    sta OBJ_Y,y
    sep #$20
.a8
    lda OBJ_WORK_E,x
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    lda OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_E,x
    clc
    adc #$80
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    adc #$00
    sta OBJ_WORK_D,x
    inc OBJ_WORK_F,x
    lda OBJ_WORK_D,x
    cmp #$50
    bcc @at0
    rep #$20
.a16
    lda #$0400
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_F,x
    clc
    adc #$80
    CALL VecSetVelocityFromAngle
    inc OBJ_STATE,x
@at0:
    rts

; @original ShatterOnHits 71:C0BC
; WHAT IT DOES: An object that breaks into a piece when hit often. State 0 loads its record and sets sprite set 6, frame 1 and X speed high 4. Once its hits taken reach 5 it
; records its event, takes a kind from the table at $C160 by the player's stock (at most 4), clears its state, speeds and parts, sets Y speed high $FB and its timer
; to $16 and starts a kind $9B object at its place from a free slot from $50. Before that it steps the part list (StepPartList) in state 1 and
; goes on at $C11F once the scroll X low is $80 or more; other states go on at $C135 (neither ever ran in a script).
; HOW: LoadObjectRecord, RecordObjectEvent, FindFreeSlotFrom50, StartObjectAtPlace, StepPartList.
; HOW (port): the state-0 speed is an 8-bit store to OBJ_VX's high byte; the hit sets OBJ_VX to 0 and OBJ_VY to $FB00 with two 16-bit stores. ScrollX's low byte is tested alone (byte data).
; Entry: X object. Exit: see the wrapper.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes ShatterOnHitsKind 71:C160 5
ShatterOnHits:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$01
    sta OBJ_FRAME,x
    txa
    asl a
    tay
    lda #$04
    sta OBJ_VX+1,y
    rts
@at0:
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at1
    CALL VecRecordObjectEvent
    ldy <zStock
    cpy #$04
    bcc @at2
    ldy #$04
@at2:
    lda ShatterOnHitsKind,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    lda #$FB00
    sta OBJ_VY,y
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$16
    sta OBJ_INVULN_TIMER,x
    CALL VecFindFreeSlotFrom50
    bcc DoNothing
    lda #$9B
    JUMP VecStartObjectAtPlace
@at1:
    lda OBJ_STATE,x
    dec a
    beq :+
    JUMP ShatterLaterStates0CAD
    :
    jsr StepPartList
    lda ScrollX
    bpl DoNothing
    JUMP ShatterStartParts0CAD   ; runs on into the code at $C11F

; @original StepPartList 71:C12A
; WHAT IT DOES: Steps the animation list at $C196.
; HOW: The list's address goes to zTemp10-11; a tail jump into StepObjectFrames.
; Entry: X object, Y kept unless the step sets it. Exit: as StepObjectFrames.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepPartList:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LC196)
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @original DoNothing 71:C15F
; WHAT IT DOES: Returns at once (a state handler that has nothing to do).
; HOW: RTS.
; Entry: nothing. Exit: every register and flag kept.
DoNothing:
.a8
.i8
    rts

; @original WatchVramForMark 71:C165
; WHAT IT DOES: In state 0 loads the object's record and sets its sprite set to 6 and its frame to 7. Each frame it reads the VDC's video RAM at $05FB and, unless the
; word is a $43 byte, records the object's event and clears the object.
; HOW: LoadObjectRecord, SelectVramReadAddress, two data writes, SelectVramData, two reads of the VDC's data port, RecordObjectEvent, ClearObject.
; Entry: X object. Exit: see the wrapper.
WatchVramForMark:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$07
    sta OBJ_FRAME,x
@at0:
    CALL ReadVramWord05FB
    cmp #$43
    beq DoNothing
    CALL VecRecordObjectEvent
    JUMP VecClearObject

