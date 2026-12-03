; asm/rondo/object/stage0a_objects_c.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md; house style:
; snes/game/object_loop.s and player_input.s. The words of a slot (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached with the
; slot doubled in an index register around the instructions that touch them (macros below, slot.inc, batch1.inc).
; The tables the routines read are the disc's own bytes (the @disc lines); pointers in them, and the animation
; lists the routines hand to StepObjectFrames (zTemp10-11), are the SNES's own addresses of copies in this file.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export SetUpStageScrollTwice100E, SlowPlayB971AndLand101B, LandSlowPlayB913_101B, LandByRow16ThenLand101B
.export FacePlayerIntoState8_101B, PlayB8E2ThenRestart101B, LandTwiceThenChoose101B, PlayerMovesAsFacing101B
.export FacePlayerNextIfNear101C, WalkOnFrameChange101C, CountWorkFThenState3_101C, ToState3_101C
.export CountDownWorkF101C, BySubstateUnlessWorkL101C, CountAnimTimerThenNextState101C, HopBackOrWalk101C
.export SetSpeedAwayFromPlayer101D, MoveXAndAccelerate101D, StartBySlotThenFall101D, PlayC792AndFall101D
.export StartInState0_101D, RestartAndCountWorkN101E, ByStateWhileSlot10IsC1_101E, StartBySlotFrom11_101E
.export SpawnInTurnAndFall101E, ShiftAwayFromPlayer101F, BurstAfterHitsThenBecomeKind101F, StartWithFrameFromArg101F
.export TriggerWithHalfHeight4_101F, CrossFromRandomSide101F, StartAtOffsetByWorkG1020, DriftUpWavingUntilTile1020

.segment "CODE"
.a8
.i8

; --- helpers of this file -------------------------------------------------------------------------------------------
; Words of a slot (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached with the slot doubled in an index register, around a run
; of instructions that touch them. The register that is doubled is saved on the stack and put back after the run, with
; the accumulator and every flag the original's next instruction may read kept (YKEEP, XKEEP: slot.inc; SLOT_Y2:
; batch1.inc). Where the run starts with a load into A and no carry is read before it is set, the lighter forms are
; used (A, N, Z and C are lost across the prologue, N and Z across the epilogue).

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

; @disc load stage 10

; @original SetUpStageScrollTwice100E 6B:88FB
; WHAT IT DOES: Keeps the camera's X (ScrollXHiScreen and ScrollXLo) in zBiosAl-Ah, clears the scroll state, the
; column blocks and the player's sprite flip, loads the section's entry (zField8E kept), maps overlay bank 7 and
; runs StageSetUpScroll; when the table gives 1 for zRasterEffect, clears and loads again and runs
; StageSetUpScrollByEffect; then clears the scroll state once more and falls into LoadStageEntryQ (Stage 0A's
; overlay).
; HOW: TAI block clears from KernelZeros, LoadStageEntryQ between a PHA and PLA of zField8E, MapOverlayBank7,
; StageSetUpScroll, a table read by zRasterEffect, StageSetUpScrollByEffect.
; Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
; @disc bytes SetUpStageScrollTwice100EEffects 6B:88CE 30
SetUpStageScrollTwice100E:
    .a8
    .i8
    lda ScrollX
    xba
    lda ScrollXHiScreen
    rep #$20
    .a16
    sta <zBiosAl                ; zBiosAl-zBiosAh, adjacent: the screen byte low, the scroll's low byte high
    sep #$20
    .a8
    ZERO_FILL ScrollXFrac, $30
    ZERO_FILL ScrollColumnBlocks, $88
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    CALL LoadStageEntryQ
    pla
    sta <zField8E
    CALL MapOverlayBank7
    CALL StageSetUpScroll
    ldy <zRasterEffect
    lda SetUpStageScrollTwice100EEffects,y
    beq @at0
    ZERO_FILL ScrollXFrac, $30
    ZERO_FILL ScrollColumnBlocks, $88
    lda <zField8E
    pha
    CALL LoadStageEntryQ
    pla
    sta <zField8E
    CALL StageSetUpScrollByEffect
@at0:
    ZERO_FILL ScrollXFrac, $30
    ZERO_FILL ScrollColumnBlocks, $88
    JUMP LoadStageEntryQ    ; the original falls into it

; @original SlowPlayB971AndLand101B 70:B4F0
; WHAT IT DOES: Takes the facing's step off the X speed (SlowByFacing101B) and plays the frame list at $B971
; (ListByRowThenBox101C); when it ends restarts in state 2 (RestartIntoStateTwo101B), else moves and lands with
; probe height 4 (Stage 0A's overlay).
; HOW: Two calls, then a jump or MoveAndLand.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SlowPlayB971AndLand101B:
    .a8
    .i8
    CALL SlowByFacing101B
    ldy #$14
    CALL ListByRowThenBox101C
    bne @at0
    JUMP RestartIntoStateTwo101B
@at0:
    lda #$04
    CALL VecMoveAndLand
    rts

; @original LandSlowPlayB913_101B 70:B56D
; WHAT IT DOES: Moves and lands with probe height 4, takes the facing's step off the X speed (SlowByFacing101B) and
; plays the frame list at $B913; when it ends restarts in state 2 (RestartIntoStateTwo101B) (Stage 0A's overlay).
; HOW: MoveAndLand, two calls, a call on Z.
; Entry: X the object; Y and C as the caller left them (MoveAndLand takes them). Exit: X kept; no caller reads more
; (it ends an object's handler).
LandSlowPlayB913_101B:
    .a8
    .i8
    lda #$04
    CALL VecMoveAndLand
    CALL SlowByFacing101B
    ldy #$08
    CALL ListByRowThenBox101C
    bne @at0
    CALL RestartIntoStateTwo101B
@at0:
    rts

; @original LandByRow16ThenLand101B 70:B59F
; WHAT IT DOES: In substate 0 plays list row $10 and lands as LandInTwoSteps101B does from $B5B5; in any other
; substate runs PlayRow14ThenRestart101B (Stage 0A's overlay).
; HOW: A test of OBJ_SUBSTATE and a branch into LandInTwoSteps101B's pieces.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LandByRow16ThenLand101B:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    beq @s1
    JUMP PlayRow14ThenRestart101B
@s1:
    ldy #$10
    CALL ListByRowThenBox101C
    JUMP StopOnLandingThenStep101B

; @original FacePlayerIntoState8_101B 70:B5D0
; WHAT IT DOES: Sets OBJ_WORK_E 6, faces the player with that side's X speed (SpeedByPlayerSide101B) and starts
; state 8 with its animation from the start (Stage 0A's overlay).
; HOW: A store, a call, stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FacePlayerIntoState8_101B:
    .a8
    .i8
    lda #$06
    sta OBJ_WORK_E,x
    CALL SpeedByPlayerSide101B
    lda #$08
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts

; @original PlayB8E2ThenRestart101B 70:B657
; WHAT IT DOES: Plays the frame list at $B8E2; when it ends restarts in state 2 (RestartIntoStateTwo101B) (Stage
; 0A's overlay).
; HOW: ListByRowThenBox101C, then a call on Z.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PlayB8E2ThenRestart101B:
    .a8
    .i8
    ldy #$06
    CALL ListByRowThenBox101C
    bne @at0
    CALL RestartIntoStateTwo101B
@at0:
    rts

; @original LandTwiceThenChoose101B 70:B67A
; WHAT IT DOES: Plays list row 0; when it ends counts OBJ_SUBSTATE up and, at 2, OBJ_WORK_E and sets the speed
; again; then moves on as LandThenChoose101B does (Stage 0A's overlay).
; HOW: CLY, the list, compares and branches into LandThenChoose101B's pieces.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LandTwiceThenChoose101B:
    .a8
    .i8
    CLY_KEEP
    CALL ListByRowThenBox101C
    beq @at0
    bcs @s2
    JUMP ChooseByPlayer101B
@s2:
    JUMP MoveThenPounceOrChoose101B
@at0:
    inc OBJ_SUBSTATE,x
    lda OBJ_SUBSTATE,x
    cmp #$02
    beq @s3
    JUMP MoveThenPounceOrChoose101B
@s3:
    inc OBJ_WORK_E,x
    CALL SpeedByPlayerSide101B
    JUMP MoveThenPounceOrChoose101B

; @original PlayerMovesAsFacing101B 70:B725
; WHAT IT DOES: Says whether the player (slot 0) has an X speed and whether its sign matches the object's facing
; (Stage 0A's overlay).
; HOW: An ORA of slot 0's X speed bytes, two ROLs of the high byte, an EOR with OBJ_FACING_LEFT, AND #$01. 16-bit runs (rep #$20 / sep #$20): OBJ_VX.
; Entry: X the object. Exit: C clear (false) when the player's X speed is 0; else C set and A (differs) 0 (Z set)
; when the speed is negative and the object faces left or the speed is positive and it faces right, 1 otherwise.
; Callers (ChooseByPlayer101B, PounceChoice101B) read C and Z.
PlayerMovesAsFacing101B:
    .a8
    .i8
    rep #$20
    .a16
    lda OBJ_VX                  ; zero test of the word (Z)
    sep #$20
    .a8
    beq @at0
    rep #$20
    .a16
    rol a                       ; the two ROLs of the word leave the sign in bit 0
    rol a
    sep #$20
    .a8
    eor OBJ_FACING_LEFT,x
    and #$01
    sec
    rts
@at0:
    clc
    rts

; @original FacePlayerNextIfNear101C 70:BB10
; WHAT IT DOES: Turns the object to face the player; with the player less than $50 away steps the state on, else
; runs CountWorkFThenState3_101C (Stage 0A's overlay).
; HOW: SideOfPlayer's bit 0 into OBJ_FACING_LEFT, DistanceXToPlayer and a compare, INC or a jump.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FacePlayerNextIfNear101C:
    .a8
    .i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    CALL VecDistanceXToPlayer
    cmp #$50
    bcc @at0
    jmp CountWorkFThenState3_101C
@at0:
    inc OBJ_STATE,x
    rts

; @original WalkOnFrameChange101C 70:BB26
; WHAT IT DOES: Plays the frame list at $BB62; on each frame change sets the X speed its facing gives and moves
; with BounceAtWalls (zProduct1 6); on turning at a wall goes to state 3 (ToState3_101C), and once the player is
; $5C or more away shows frame $74, sets OBJ_WORK_F $10 and steps the state back (Stage 0A's overlay).
; HOW: StepObjectFrames, a speed read by twice the facing, BounceAtWalls, DistanceXToPlayer, stores and DEC. 16-bit runs (rep #$20 / sep #$20): zTemp10, OBJ_VX.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes WalkOnFrameChange101CSpeeds 70:BB6B 4
WalkOnFrameChange101C:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_70_BB62)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at0
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda WalkOnFrameChange101CSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$06
    sta <SpriteFlipMask
    CALL BounceAtWalls
    bcs ToState3_101C
    CALL VecDistanceXToPlayer
    cmp #$5C
    bcc @at0
    lda #$74
    sta OBJ_FRAME,x
    lda #$10
    sta OBJ_WORK_F,x
    dec OBJ_STATE,x
@at0:
    rts

; @original CountWorkFThenState3_101C 70:BB6F
; WHAT IT DOES: Counts OBJ_WORK_F down (CountDownWorkF101C); when it is already 0 falls into ToState3_101C (Stage
; 0A's overlay).
; HOW: A test, then one of the two pieces.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountWorkFThenState3_101C:
    .a8
    .i8
    lda OBJ_WORK_F,x
    bne CountDownWorkF101C

; @original ToState3_101C 70:BB74
; WHAT IT DOES: Puts the object in state 3, substate 0 (Stage 0A's overlay).
; HOW: Two stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ToState3_101C:
    .a8
    .i8
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original CountDownWorkF101C 70:BB7D
; WHAT IT DOES: Counts OBJ_WORK_F down by one (Stage 0A's overlay).
; HOW: DEC.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountDownWorkF101C:
    .a8
    .i8
    dec OBJ_WORK_F,x
    rts

; @original BySubstateUnlessWorkL101C 70:BE86
; WHAT IT DOES: With OBJ_WORK_L not 0 runs FacePlayerNextIfNear101C; else runs the routine for the object's
; substate (Stage 0A's overlay).
; HOW: A test, then a jump or a jump table by the substate. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the routine it goes to.
; @disc code BySubstateUnlessWorkL101CJumps 70:BEA0 4 pick=BEA8:SubstateUnlessEvent101C,BEC0:FlyOffWhenSourceGone101C,BEED:LandThenFrame74_101C,BF02:CountAnimTimerThenNextState101C
BySubstateUnlessWorkL101C:
    .a8
    .i8
    lda OBJ_WORK_L,x
    beq @at0
    jmp FacePlayerNextIfNear101C
@at0:
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BySubstateUnlessWorkL101CJumps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original CountAnimTimerThenNextState101C 70:BF02
; WHAT IT DOES: Counts OBJ_ANIM_TIMER down; at zero sets OBJ_WORK_L 1 and steps the state on with substate 0 and
; the animation from the start (Stage 0A's overlay).
; HOW: DEC, then stores and INC.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountAnimTimerThenNextState101C:
    .a8
    .i8
    dec OBJ_ANIM_TIMER,x
    beq @s4
    rts
@s4:
    lda #$01
    sta OBJ_WORK_L,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts

; @original HopBackOrWalk101C 70:BF19
; WHAT IT DOES: In substate 0: with the X low byte from $18 to $E7, faces the player and runs
; WalkOnFrameChange101C; else sets a Y speed of $FA00 and an X speed of $FE40 (turned round when facing left),
; frame $81, and steps the substate on. In substate 1 runs LandThenFrame74_101C; later counts OBJ_ANIM_TIMER down
; and at zero goes back to substate 0 with the animation from the start (Stage 0A's overlay).
; HOW: Compares of OBJ_X_LO, SideOfPlayer, a jump; stores and NegateVelocityX; DEC and stores. 16-bit runs (rep #$20 / sep #$20): OBJ_VY, OBJ_VX.
; Entry: X the object; Y and C as the caller left them (LandThenFrame74_101C takes them). Exit: X kept; no caller
; reads more (it ends an object's handler).
HopBackOrWalk101C:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    bne @at0
    phy
    txa
    asl a
    tay
    lda OBJ_X,y
    ply
    cmp #$E8
    bcs @at1
    cmp #$18
    bcc @at1
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    jmp WalkOnFrameChange101C
@at1:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FA00
    sta OBJ_VY,y
    lda #$FE40
    sta OBJ_VX,y
    sep #$20
    .a8
    lda OBJ_FACING_LEFT,x
    beq @at2
    CALL VecNegateVelocityX
@at2:
    lda #$81
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
    rts
@at0:
    dec a
    bne @at3
    JUMP LandThenFrame74_101C
@at3:
    dec OBJ_ANIM_TIMER,x
    bne @at4
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
@at4:
    rts

; @original SetSpeedAwayFromPlayer101D 71:C58A
; WHAT IT DOES: Plays the frame list at $C5F0; in substate 0 keeps the side of the player in OBJ_WORK_H, takes an X
; speed of 4 pixels away from the player, sets OBJ_WORK_G $40 and steps the substate on; in any other substate runs
; MoveXAndAccelerate101D (Stage 0A's overlay).
; HOW: StepObjectFrames, SideOfPlayer's bit 0, a word read by it, stores and INC; or the piece. 16-bit runs (rep #$20 / sep #$20): zTemp10, OBJ_VX.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes SetSpeedAwayFromPlayer101DSpeeds 71:C5B9 4
SetSpeedAwayFromPlayer101D:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_C5F0)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_SUBSTATE,x
    bne MoveXAndAccelerate101D
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_WORK_H,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda SetSpeedAwayFromPlayer101DSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$40
    sta OBJ_WORK_G,x
    inc OBJ_SUBSTATE,x
    rts

; @original MoveXAndAccelerate101D 71:C5BD
; WHAT IT DOES: Moves the object along X and adds to its X speed the step its side of the player (OBJ_WORK_H)
; gives, back toward the player; when OBJ_WORK_G counts to zero sets OBJ_HITBOX_ON 2, restarts the animation and
; steps the state back (Stage 0A's overlay).
; HOW: ApplyVelocityX, a 16-bit add of a word by twice OBJ_WORK_H, DEC, stores.
; Entry: X the object; D clear. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes MoveXAndAccelerate101DSteps 71:C5EC 4
MoveXAndAccelerate101D:
    .a8
    .i8
    CALL VecApplyVelocityX
    lda OBJ_WORK_H,x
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
    adc MoveXAndAccelerate101DSteps,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    dec OBJ_WORK_G,x
    bne @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    dec OBJ_STATE,x
@at0:
    rts

; @original StartBySlotThenFall101D 71:C6F3
; WHAT IT DOES: In state 0 starts the object from its record, moves it once by the offset its slot ($10 to $18)
; gives, which sets the nine slots in a three by three square, and gives it the speed its slot gives; in any other
; state runs PlayC792AndFall101D (Stage 0A's overlay).
; HOW: LoadObjectRecord, four reads by four times the slot less $10, ApplyVelocity, four more reads. 16-bit runs (rep #$20 / sep #$20): OBJ_VX, OBJ_VY.
; Entry: X the object; D clear. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes StartBySlotThenFall101DOffsets 71:C739 36
; @disc bytes StartBySlotThenFall101DSpeeds 71:C75D 36
StartBySlotThenFall101D:
    .a8
    .i8
    lda OBJ_STATE,x
    beq @at0
    jmp PlayC792AndFall101D
@at0:
    CALL VecLoadObjectRecord
    txa
    sec
    sbc #$10
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StartBySlotThenFall101DOffsets,y
    sta OBJ_VX,x
    lda StartBySlotThenFall101DOffsets+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StartBySlotThenFall101DSpeeds,y
    sta OBJ_VX,x
    lda StartBySlotThenFall101DSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; @original PlayC792AndFall101D 71:C781
; WHAT IT DOES: Plays the frame list at $C792, then falls under gravity and moves (Stage 0A's overlay).
; HOW: StepObjectFrames, ApplyGravity, then a jump to ApplyVelocity. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PlayC792AndFall101D:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_C792)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyGravity
    JUMP VecApplyVelocity

; @original StartInState0_101D 71:C7D1
; WHAT IT DOES: In state 0 starts the object from its record; in any other state does nothing (Stage 0A's overlay).
; HOW: A test and a jump to LoadObjectRecord.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartInState0_101D:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    rts

; @original RestartAndCountWorkN101E 71:CA4E
; WHAT IT DOES: Restarts the animation, clears OBJ_WORK_P, steps the substate and OBJ_WORK_N on and sets OBJ_WORK_M
; 1 (Stage 0A's overlay).
; HOW: Stores and two INCs.
; Entry: X the object. Exit: X kept; no caller reads more.
RestartAndCountWorkN101E:
    .a8
    .i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_WORK_P,x
    inc OBJ_SUBSTATE,x
    inc OBJ_WORK_N,x
    lda #$01
    sta OBJ_WORK_M,x
    rts

; @original ByStateWhileSlot10IsC1_101E 71:CB85
; WHAT IT DOES: While slot $10 holds kind $C1 runs the routine for the object's state; else turns the object into
; kind $9C in state 0 (Stage 0A's overlay).
; HOW: A compare of slot $10's kind, two stores or a jump table by the state. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc code ByStateWhileSlot10IsC1_101EJumps 71:CBA7 4 pick=CBAF:LoadFrameByWorkD101E,CBE5:OrbitByTrail101E,CCA5:LeadOrLaunch101E,CCF5:OrbitUntilLanding101E
ByStateWhileSlot10IsC1_101E:
    .a8
    .i8
    lda OBJ_KIND+16
    cmp #$C1
    beq @at0
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ByStateWhileSlot10IsC1_101EJumps,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original StartBySlotFrom11_101E 71:CD79
; WHAT IT DOES: In state 0 starts the object from its record with sprite set 7, sprite attribute $10 and frame $14
; plus its slot less $11, moves it once by the speed high bytes its slot gives, then gives it the full speed its
; slot gives; in any other state runs SpawnInTurnAndFall101E (Stage 0A's overlay).
; HOW: LoadObjectRecord, stores, two reads by twice the slot less $11, ApplyVelocity, four reads by four times it. 16-bit runs (rep #$20 / sep #$20): OBJ_VX, OBJ_VY.
; Entry: X the object; D clear. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes StartBySlotFrom11_101EMoves 71:CC82 18
; @disc bytes StartBySlotFrom11_101ESpeeds 71:CDCB 32
StartBySlotFrom11_101E:
    .a8
    .i8
    lda OBJ_STATE,x
    beq @at0
    jmp SpawnInTurnAndFall101E
@at0:
    CALL VecLoadObjectRecord
    lda #$07
    sta OBJ_SPRITE_SET,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    txa
    sec
    sbc #$11
    pha
    clc
    adc #$14
    sta OBJ_FRAME,x
    pla
    asl a
    tay
    lda StartBySlotFrom11_101EMoves,y
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    ply
    lda StartBySlotFrom11_101EMoves+1,y
    phy
    SLOT_Y2
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocity
    txa
    sec
    sbc #$11
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StartBySlotFrom11_101ESpeeds,y
    sta OBJ_VX,x
    lda StartBySlotFrom11_101ESpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; @original SpawnInTurnAndFall101E 71:CDEB
; WHAT IT DOES: Runs SpawnInTurn101E, then falls under gravity and moves (Stage 0A's overlay).
; HOW: A call, ApplyGravity, then a jump to ApplyVelocity.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SpawnInTurnAndFall101E:
    .a8
    .i8
    CALL SpawnInTurn101E
    CALL VecApplyGravity
    JUMP VecApplyVelocity

; @original ShiftAwayFromPlayer101F 71:D047
; WHAT IT DOES: In state 0 starts the object from its record, counts OBJ_WORK_E up, sets OBJ_WORK_F from a table by
; OBJ_START_ARG and draws tile script OBJ_WORK_F plus 1. In state 1, with its X from -$40 on, draws tile script
; OBJ_WORK_F plus OBJ_WORK_E; then, when the object is on the side of the player OBJ_START_ARG gives, less than $10
; away in Y and $46 to $51 in X, with the player in state 1, counts OBJ_WORK_D up, and at $10 sets X speed high
; bytes $F8, counts OBJ_WORK_E and steps states on for this slot and its neighbours (the slot after it for
; OBJ_START_ARG 0, the slot before it otherwise), then moves them along X with ApplyVelocityX (only itself when the
; next slot's state is 2 or more): with OBJ_START_ARG 0 only while OBJ_WORK_E is below the limit the table gives by
; the slot below's OBJ_WORK_D (by 2 when bit 2 of zField8F is set), with it not 0 only while OBJ_WORK_E is not 0;
; any failed test clears OBJ_WORK_D. In state 2 draws tile script $0F (OBJ_START_ARG 0) and tile script OBJ_WORK_F
; plus OBJ_WORK_E, and steps the state back (Stage 0A's overlay).
; HOW: LoadObjectRecord and DrawTileScript; compares of the X bytes, SideOfPlayer, DistanceYToPlayer,
; DistanceXToPlayer, a compare of slot 0's state, INC and DEC of the slots' OBJ_WORK_E and states, X speed high
; bytes of $08 or $F8, ApplyVelocityX on each slot.
; Entry: X the object; D clear. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes ShiftAwayFromPlayer101FLimits 71:D145 3
; @disc bytes ShiftAwayFromPlayer101FScripts 71:D148 2
ShiftAwayFromPlayer101F:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    inc OBJ_WORK_E,x
    ldy OBJ_START_ARG,x
    lda ShiftAwayFromPlayer101FScripts,y
    sta OBJ_WORK_F,x
    inc a
    CLY_KEEP
    JUMP VecDrawTileScript
@at6:
    jmp @at1
@at3:
    lda OBJ_START_ARG,x
    bne @at2
    lda #$0F
    CLY_KEEP
    CALL VecDrawTileScript
@at2:
    lda OBJ_WORK_F,x
    clc
    adc OBJ_WORK_E,x
    CLY_KEEP
    CALL VecDrawTileScript
    dec OBJ_STATE,x
@at5:
    rts
@at0:
    dec a
    bne @at3
    phy
    SLOT_Y2
    lda OBJ_X+1,y
    YKEEP
    bpl @at4
    cmp #$FF
    bne @at5
    phy
    txa
    asl a
    tay
    lda OBJ_X,y
    ply
    cmp #$C0
    bcc @at5
@at4:
    lda OBJ_WORK_F,x
    clc
    adc OBJ_WORK_E,x
    CLY_KEEP
    CALL VecDrawTileScript
    CALL VecSideOfPlayer
    and #$01
    cmp OBJ_START_ARG,x
    bne @at6
    CALL VecDistanceYToPlayer
    cmp #$10
    bcs @at6
    CALL VecDistanceXToPlayer
    cmp #$46
    bcc @at6
    cmp #$52
    bcs @at6
    lda OBJ_STATE
    cmp #$01
    beq @lb6
    jmp @at6
@lb6:
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp #$10
    beq @lb5
    jmp @at7
@lb5:
    lda OBJ_START_ARG,x
    beq @at8
    lda OBJ_WORK_E,x
    bne @lb4
    jmp @at1
@lb4:
    dec OBJ_WORK_E,x
    dec OBJ_WORK_E+1,x
    lda #$F8
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    sta OBJ_VX-1,y
    sta OBJ_VX+3,y
    YKEEP
    inc OBJ_STATE,x
    inc OBJ_STATE-1,x
    lda OBJ_STATE+1,x
    cmp #$02
    bcs @at9
    dec OBJ_WORK_E-1,x
    dex
    CALL VecApplyVelocityX
    inx
    CALL VecApplyVelocityX
    inx
    CALL VecApplyVelocityX
    dex
    bra @at1
@at9:
    CALL VecApplyVelocityX
    bra @at1
@at8:
    ldy OBJ_WORK_D-1,x
    lda <zField8F
    and #$04
    beq @at10
    ldy #$02
@at10:
    lda OBJ_WORK_E,x
    cmp ShiftAwayFromPlayer101FLimits,y
    bcs @at1
    inc OBJ_WORK_E,x
    inc OBJ_WORK_E+1,x
    inc OBJ_WORK_E+2,x
    lda #$08
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    sta OBJ_VX+3,y
    sta OBJ_VX+5,y
    YKEEP
    inc OBJ_STATE,x
    inc OBJ_STATE+1,x
    CALL VecApplyVelocityX
    inx
    CALL VecApplyVelocityX
    inx
    CALL VecApplyVelocityX
    dex
    dex
@at1:
    stz OBJ_WORK_D,x
@at7:
    rts

; @original BurstAfterHitsThenBecomeKind101F 71:D1A8
; WHAT IT DOES: In state 0 starts the object from its record with OBJ_WORK_D $10. In state 1, on each damaging hit,
; plays sound $10, jolts it by a random move and back, starts a debris burst (StartDebrisBurst, timer 1), sets its
; invulnerability timer $18 and counts OBJ_WORK_D down; at zero draws tile script 0, puts $13 in
; StageVramBuffer+98, records its event, plays sound $4E, starts kind $9E at its place in a free slot from $50,
; sets OBJ_WORK_E $50 and steps the state on. In state 2 counts OBJ_WORK_E down and on each count of 16 plays sound
; $4E and starts kind $9E at a random place up to $10 around it; when that count is 0 and a slot was found, becomes
; the kind the table gives by zField92 (which steps on) in state 0, with an X speed of $0100, a Y speed of $FB00
; and invulnerability timer $16 (Stage 0A's overlay).
; HOW: LoadObjectRecord; a compare of OBJ_HIT_TAKEN, SoundCommand, NextRandom, ApplyVelocity, StartDebrisBurst,
; negates, DrawTileScript, RecordObjectEvent, FindFreeSlotFrom50, StartObjectAtPlace; 16-bit adds of random
; offsets, a table read by zField92. A store of kind $93 just before the table read is overwritten.
; Entry: X the object; Y as the caller left it (the sound command and the debris burst save it); D clear. Exit: X
; kept; no caller reads more (it ends an object's handler).
; @disc bytes BurstAfterHitsThenBecomeKind101FKinds 71:D2B3 8
BurstAfterHitsThenBecomeKind101F:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$10
    sta OBJ_WORK_D,x
    rts
@at0:
    dec a
    beq @lb3
    jmp @at1
@lb3:
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcs @lb2
    jmp @at2
@lb2:
    lda #$10
    CALL VecSoundCommand
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    phy
    SLOT_Y2
    sta OBJ_VX+1,y
    YKEEP
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    phy
    SLOT_Y2
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocity
    lda #$01
    CALL StartDebrisBurst
    CLA_KEEP
    sec
    phy
    SLOT_Y2
    sbc OBJ_VX+1,y
    sta OBJ_VX+1,y
    YKEEP
    CLA_KEEP
    sec
    phy
    SLOT_Y2
    sbc OBJ_VY+1,y
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocity
    lda #$18
    sta OBJ_INVULN_TIMER,x
    dec OBJ_WORK_D,x
    bne @at2
    CLY_KEEP
    CLA_KEEP
    CALL VecDrawTileScript
    lda #$13
    sta StageVramBuffer+98
    CALL VecRecordObjectEvent
    lda #$4E
    CALL VecSoundCommand
    CALL VecFindFreeSlotFrom50
    bcc @at2
    lda #$9E
    CALL VecStartObjectAtPlace
    lda #$50
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@at2:
    rts
@at1:
    dec OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    and #$0F
    bne @at2
    lda #$4E
    CALL VecSoundCommand
    CALL VecFindFreeSlotFrom50
    bcc @at2
    lda #$9E
    CALL VecStartObjectAtPlace
    stz <zTemp01
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    sta <zTemp00
    bcs @at3
    dec <zTemp01
@at3:
    phy
    tya
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    clc
    adc <zTemp00                ; zTemp00-01 the signed offset as a word
    sta OBJ_X,y
    sep #$20
    .a8
    ply
    stz <zTemp01
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    sta <zTemp00
    bcs @at4
    dec <zTemp01
@at4:
    phy
    tya
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_Y,y
    clc
    adc <zTemp00                ; zTemp00-01 the signed offset as a word
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    lda OBJ_WORK_E,x
    bne @at2
    lda #$93
    sta OBJ_KIND,x
    lda <zField92
    and #$07
    tay
    lda BurstAfterHitsThenBecomeKind101FKinds,y
    sta OBJ_KIND,x
    inc <zField92
    stz OBJ_STATE,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$0100
    sta OBJ_VX,x
    lda #$FB00
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$16
    sta OBJ_INVULN_TIMER,x
    rts

; @original StartWithFrameFromArg101F 71:D2BB
; WHAT IT DOES: In state 0 starts the object from its record with frame OBJ_START_ARG and sprite set 6; in any
; other state does nothing (Stage 0A's overlay).
; HOW: LoadObjectRecord and two stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartWithFrameFromArg101F:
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

; @original TriggerWithHalfHeight4_101F 71:D649
; WHAT IT DOES: Runs StageTriggerObjectB, then sets the hit box's half height to 4 (Stage 0A's overlay).
; HOW: A call and a store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
TriggerWithHalfHeight4_101F:
    .a8
    .i8
    CALL StageTriggerObjectB
    lda #$04
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original CrossFromRandomSide101F 71:D73E
; WHAT IT DOES: In state 0 starts the object from its record with sprite flip $80, OBJ_WORK_D $10 to $13, a random
; substate 0 to 3, a Y low byte of $99 to $D8, its facing from bit 0 of the substate, the X place and X speed that
; facing gives and sprite set 6, then plays its frame list (StepListByWorkF1020). In state 1 plays the list and,
; each time it ends with substate bit 1 set, counts OBJ_WORK_D down and at zero steps OBJ_WORK_F and the state on;
; in state 2 plays the list and, when it ends, flips substate bit 0 (clearing the others) and its facing, clears
; OBJ_WORK_F and steps the state back, else adds the X speed step that substate bit 0 gives. Unless it stepped the
; state back, it then moves along X and with the scroll (MoveWithScrollY1020) (Stage 0A's overlay).
; HOW: LoadObjectRecord, NextRandom three times, word reads by twice the facing or substate bit,
; StepListByWorkF1020, TST, DEC and INC, a 16-bit add, ApplyVelocityX, a jump to MoveWithScrollY1020.
; Entry: X the object; D clear. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes CrossFromRandomSide101FSpeeds 71:D7F3 4
; @disc bytes CrossFromRandomSide101FPlaces 71:D7F7 4
; @disc bytes CrossFromRandomSide101FSteps 71:D7FB 4
CrossFromRandomSide101F:
    .a8
    .i8
    lda OBJ_STATE,x
    beq @lb1
    jmp @at0
@lb1:
    CALL VecLoadObjectRecord
    lda #$80
    sta OBJ_SPRITE_FLIP,x
    CALL VecNextRandom
    and #$03
    clc
    adc #$10
    sta OBJ_WORK_D,x
    CALL VecNextRandom
    and #$03
    sta OBJ_SUBSTATE,x
    CALL VecNextRandom
    and #$3F
    sec
    sbc #$1F
    clc
    adc #$B8
    phy
    SLOT_Y2
    sta OBJ_Y,y
    ply
    lda OBJ_SUBSTATE,x
    and #$01
    sta OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda CrossFromRandomSide101FPlaces,y
    sta OBJ_X,x
    lda CrossFromRandomSide101FSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$06
    sta OBJ_SPRITE_SET,x
    JUMP StepListByWorkF1020
@at0:
    dec a
    bne @at1
    CALL StepListByWorkF1020
    bne @at2
    TST_KEEP $02, {OBJ_SUBSTATE,x}
    beq @at2
    dec OBJ_WORK_D,x
    bne @at2
    inc OBJ_WORK_F,x
    inc OBJ_STATE,x
@at2:
    CALL VecApplyVelocityX
    JUMP MoveWithScrollY1020
@at1:
    CALL StepListByWorkF1020
    bne @at3
    lda OBJ_SUBSTATE,x
    eor #$01
    and #$01
    sta OBJ_SUBSTATE,x
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_FACING_LEFT,x
    stz OBJ_WORK_F,x
    dec OBJ_STATE,x
    rts
@at3:
    lda OBJ_SUBSTATE,x
    and #$01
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
    adc CrossFromRandomSide101FSteps,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocityX
    JUMP MoveWithScrollY1020

; @original StartAtOffsetByWorkG1020 71:D863
; WHAT IT DOES: Starts the object from its record (sprite flip $80 when OBJ_WORK_H bit 0 is clear) with, by the low
; three bits of OBJ_WORK_G, its OBJ_WORK_F, an X offset added to its place and its OBJ_WORK_I-J from tables, a Y
; low byte of $DC, then falls into StepListByWorkF1020; in any other state runs DriftUpWavingUntilTile1020 (Stage
; 0A's overlay).
; HOW: LoadObjectRecord, a store, three table reads by OBJ_WORK_G and twice it, a 16-bit add.
; Entry: X the object; Y as the caller left it. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes StartAtOffsetByWorkG1020Lists 71:D962 8
; @disc bytes StartAtOffsetByWorkG1020Offsets 71:D970 16
; @disc bytes StartAtOffsetByWorkG1020Steps 71:D980 16
StartAtOffsetByWorkG1020:
    .a8
    .i8
    lda OBJ_STATE,x
    bne DriftUpWavingUntilTile1020
    CALL VecLoadObjectRecord
    lda OBJ_WORK_H,x
    and #$01
    bne @at0
    lda #$80
    sta OBJ_SPRITE_FLIP,x
@at0:
    lda OBJ_WORK_G,x
    and #$07
    tay
    lda StartAtOffsetByWorkG1020Lists,y
    sta OBJ_WORK_F,x
    lda #$DC
    phy
    SLOT_Y2
    sta OBJ_Y,y
    ply
    tya
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X,x
    clc
    adc StartAtOffsetByWorkG1020Offsets,y
    sta OBJ_X,x
    sep #$20
    .a8
    plx
    lda StartAtOffsetByWorkG1020Steps,y
    sta OBJ_WORK_I,x
    lda StartAtOffsetByWorkG1020Steps+1,y
    sta OBJ_WORK_J,x
    JUMP StepListByWorkF1020    ; the original falls into it

; @original DriftUpWavingUntilTile1020 71:D8BD
; WHAT IT DOES: With OBJ_WORK_H 0, clears the object when the terrain tile $10 below it is not 0 (TerrainTileRead
; through StageVec8006_050D, Y high byte 0 only); with OBJ_WORK_H bit 0 set and its Y above $58, clears OBJ_WORK_H
; and sets sprite flip $80. Clears it when its Y is negative or its X high byte is not 0 with the low byte $30 to
; $CF. Else plays its frame list (StepListByWorkF1020), moves by an X speed of $FEC0 and with the scroll
; (MoveWithScrollY1020), then by an X speed of $20 times the sine of OBJ_WORK_D and a Y speed of $FE40, and adds
; OBJ_WORK_I-J to the angle OBJ_WORK_D-E (Stage 0A's overlay).
; HOW: A tile read and AND #$FF, compares of the Y and X bytes, ClearObject, two calls, ApplyVelocityX,
; ScaleBySine, ApplyVelocity, a 16-bit add.
; Entry: X the object; Y as the caller left it (the tile read is entered with it); D clear. Exit: X kept; no caller
; reads more (it ends an object's handler).
DriftUpWavingUntilTile1020:
    .a8
    .i8
    lda OBJ_WORK_H,x
    bne @at0
    phy
    txa
    asl a
    tay
    lda OBJ_X,y
    sta <zTemp00
    stz <zTemp01
    rep #$20
    .a16
    lda OBJ_Y,y
    clc
    adc #$0010                  ; Y plus $10 as a word: low byte to zTemp02, high byte to zTemp01
    sep #$20
    .a8
    ply
    sta <zTemp02
    xba
    sta <zTemp01
    bne @at0                    ; Z the high byte's, as the original's ADC leaves it
    CALL StageVec8006_050D
    and #$FF
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_WORK_H,x
    and #$01
    beq @at1
    phy
    SLOT_Y2
    lda OBJ_Y+1,y
    YKEEP
    bne @at1
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y
    ply
    cmp #$58
    bcs @at1
    stz OBJ_WORK_H,x
    lda #$80
    sta OBJ_SPRITE_FLIP,x
@at1:
    phy
    SLOT_Y2
    rep #$20
    .a16
    lda OBJ_Y,y
    sep #$20
    .a8
    YKEEP
    bmi @at2                    ; N the word's sign
    phy
    SLOT_Y2
    lda OBJ_X+1,y
    YKEEP
    beq @at3
    phy
    txa
    asl a
    tay
    lda OBJ_X,y
    ply
    cmp #$D0
    bcs @at3
    cmp #$30
    bcc @at3
@at2:
    JUMP VecClearObject
@at3:
    CALL StepListByWorkF1020
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FEC0
    sta OBJ_VX,y
    sep #$20
    .a8
    CALL VecApplyVelocityX
    CALL MoveWithScrollY1020
    rep #$20
    .a16
    lda #$0020
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_D,x
    CALL VecScaleBySine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <SpriteFlipMask         ; the product's middle and high bytes (adjacent): OBJ_VX in one load
    sta OBJ_VX,y
    lda #$FE40
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocity
    lda OBJ_WORK_E,x
    clc
    adc OBJ_WORK_I,x
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    adc OBJ_WORK_J,x
    sta OBJ_WORK_D,x
    rts

; AnimList_70_BB62: an animation list the routines point at
; @disc bytes AnimList_70_BB62 70:BB62 9
; AnimList_71_C5F0: an animation list the routines point at
; @disc bytes AnimList_71_C5F0 71:C5F0 87
; AnimList_71_C792: an animation list the routines point at
; @disc bytes AnimList_71_C792 71:C792 17
