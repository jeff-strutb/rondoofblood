; @routine 100E:0FB SetUpStageScrollTwice100E
; @run 6B:88FB
; WHAT IT DOES: Keeps the camera's X (ScrollXHiScreen and ScrollXLo) in zBiosAl-Ah, clears the scroll state, the
; column blocks and the player's sprite flip, loads the section's entry (zField8E kept), maps overlay bank 7 and
; runs StageSetUpScroll; when the table gives 1 for zRasterEffect, clears and loads again and runs
; StageSetUpScrollByEffect; then clears the scroll state once more and falls into LoadStageEntryQ (Stage 0A's
; overlay).
; HOW: TAI block clears from KernelZeros, LoadStageEntryQ between a PHA and PLA of zField8E, MapOverlayBank7,
; StageSetUpScroll, a table read by zRasterEffect, StageSetUpScrollByEffect.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
SetUpStageScrollTwice100EEffects = $88CE ; 1 for each raster effect ($00 to $1D) that has the second set-up, else 0
SetUpStageScrollTwice100E:
    lda a:ScrollXHiScreen
    sta z:zBiosAl
    lda a:ScrollXLo
    sta z:zBiosAh
    tai KernelZeros,ScrollXFrac,$0030
    tai KernelZeros,ScrollColumnBlocks,$0088
    stz a:OBJ_SPRITE_FLIP
    lda z:zField8E
    pha
    bsr LoadStageEntryQ
    pla
    sta z:zField8E
    jsr MapOverlayBank7
    jsr StageSetUpScroll
    ldy z:zRasterEffect
    lda a:SetUpStageScrollTwice100EEffects,y
    beq SetUpStageScrollTwice100E_at0
    tai KernelZeros,ScrollXFrac,$0030
    tai KernelZeros,ScrollColumnBlocks,$0088
    lda z:zField8E
    pha
    bsr LoadStageEntryQ
    pla
    sta z:zField8E
    jsr StageSetUpScrollByEffect
SetUpStageScrollTwice100E_at0:
    tai KernelZeros,ScrollXFrac,$0030
    tai KernelZeros,ScrollColumnBlocks,$0088

; @routine 101B:4F0 SlowPlayB971AndLand101B
; @run 70:B4F0
; WHAT IT DOES: Takes the facing's step off the X speed (SlowByFacing101B) and plays the frame list at $B971
; (ListByRowThenBox101C); when it ends restarts in state 2 (RestartIntoStateTwo101B), else moves and lands with
; probe height 4 (Stage 0A's overlay).
; HOW: Two calls, then a jump or MoveAndLand.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
SlowPlayB971AndLand101B:
    jsr SlowByFacing101B
    ldy #$14
    jsr ListByRowThenBox101C
    bne SlowPlayB971AndLand101B_at0
    jmp RestartIntoStateTwo101B
SlowPlayB971AndLand101B_at0:
    lda #$04
    jsr VecMoveAndLand
    rts

; @routine 101B:56D LandSlowPlayB913_101B
; @run 70:B56D
; WHAT IT DOES: Moves and lands with probe height 4, takes the facing's step off the X speed (SlowByFacing101B) and
; plays the frame list at $B913; when it ends restarts in state 2 (RestartIntoStateTwo101B) (Stage 0A's overlay).
; HOW: MoveAndLand, two calls, a call on Z.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as
; its last instruction or call left them.
LandSlowPlayB913_101B:
    lda #$04
    jsr VecMoveAndLand
    jsr SlowByFacing101B
    ldy #$08
    jsr ListByRowThenBox101C
    bne LandSlowPlayB913_101B_at0
    jsr RestartIntoStateTwo101B
LandSlowPlayB913_101B_at0:
    rts

; @routine 101B:59F LandByRow16ThenLand101B
; @run 70:B59F
; WHAT IT DOES: In substate 0 plays list row $10 and lands as LandInTwoSteps101B does from $B5B5; in any other
; substate runs PlayRow14ThenRestart101B (Stage 0A's overlay).
; HOW: A test of OBJ_SUBSTATE and a branch into LandInTwoSteps101B's pieces.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
LandByRow16ThenLand101B:
    lda a:OBJ_SUBSTATE,x
    bne PlayRow14ThenRestart101B
    ldy #$10
    jsr ListByRowThenBox101C
    bra StopOnLandingThenStep101B

; @routine 101B:5D0 FacePlayerIntoState8_101B
; @run 70:B5D0
; WHAT IT DOES: Sets OBJ_WORK_E 6, faces the player with that side's X speed (SpeedByPlayerSide101B) and starts
; state 8 with its animation from the start (Stage 0A's overlay).
; HOW: A store, a call, stores.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
FacePlayerIntoState8_101B:
    lda #$06
    sta a:OBJ_WORK_E,x
    jsr SpeedByPlayerSide101B
    lda #$08
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    rts

; @routine 101B:657 PlayB8E2ThenRestart101B
; @run 70:B657
; WHAT IT DOES: Plays the frame list at $B8E2; when it ends restarts in state 2 (RestartIntoStateTwo101B) (Stage
; 0A's overlay).
; HOW: ListByRowThenBox101C, then a call on Z.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayB8E2ThenRestart101B:
    ldy #$06
    jsr ListByRowThenBox101C
    bne PlayB8E2ThenRestart101B_at0
    jsr RestartIntoStateTwo101B
PlayB8E2ThenRestart101B_at0:
    rts

; @routine 101B:67A LandTwiceThenChoose101B
; @run 70:B67A
; WHAT IT DOES: Plays list row 0; when it ends counts OBJ_SUBSTATE up and, at 2, OBJ_WORK_E and sets the speed
; again; then moves on as LandThenChoose101B does (Stage 0A's overlay).
; HOW: CLY, the list, compares and branches into LandThenChoose101B's pieces.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
LandTwiceThenChoose101B:
    cly
    jsr ListByRowThenBox101C
    beq LandTwiceThenChoose101B_at0
    bcc ChooseByPlayer101B
    bra MoveThenPounceOrChoose101B
LandTwiceThenChoose101B_at0:
    inc a:OBJ_SUBSTATE,x
    lda a:OBJ_SUBSTATE,x
    cmp #$02
    bne MoveThenPounceOrChoose101B
    inc a:OBJ_WORK_E,x
    jsr SpeedByPlayerSide101B
    bra MoveThenPounceOrChoose101B

; @routine 101B:725 PlayerMovesAsFacing101B
; @run 70:B725
; WHAT IT DOES: Says whether the player (slot 0) has an X speed and whether its sign matches the object's facing
; (Stage 0A's overlay).
; HOW: An ORA of slot 0's X speed bytes, two ROLs of the high byte, an EOR with OBJ_FACING_LEFT, AND #$01.
; WAITS: no.
; Entry: X the object; C as the caller left it. Exit: C clear when the player's X speed is 0; else C set and A 0 (Z
; set) when the speed is negative and the object faces left or the speed is positive and it faces right, A 1 (Z
; clear) otherwise.
PlayerMovesAsFacing101B:
    lda a:OBJ_VX_LO
    ora a:OBJ_VX_HI
    beq PlayerMovesAsFacing101B_at0
    lda a:OBJ_VX_HI
    rol a
    rol a
    eor a:OBJ_FACING_LEFT,x
    and #$01
    sec
    rts
PlayerMovesAsFacing101B_at0:
    clc
    rts

; @routine 101C:310 FacePlayerNextIfNear101C
; @run 70:BB10
; WHAT IT DOES: Turns the object to face the player; with the player less than $50 away steps the state on, else
; runs CountWorkFThenState3_101C (Stage 0A's overlay).
; HOW: SideOfPlayer's bit 0 into OBJ_FACING_LEFT, DistanceXToPlayer and a compare, INC or a jump.
; WAITS: no.
; Entry: X the object; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
FacePlayerNextIfNear101C:
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    jsr VecDistanceXToPlayer
    cmp #$50
    bcc FacePlayerNextIfNear101C_at0
    jmp CountWorkFThenState3_101C
FacePlayerNextIfNear101C_at0:
    inc a:OBJ_STATE,x
    rts

; @routine 101C:326 WalkOnFrameChange101C
; @run 70:BB26
; @stop BB62
; WHAT IT DOES: Plays the frame list at $BB62; on each frame change sets the X speed its facing gives and moves
; with BounceAtWalls (zProduct1 6); on turning at a wall goes to state 3 (ToState3_101C), and once the player is
; $5C or more away shows frame $74, sets OBJ_WORK_F $10 and steps the state back (Stage 0A's overlay).
; HOW: StepObjectFrames, a speed read by twice the facing, BounceAtWalls, DistanceXToPlayer, stores and DEC.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
WalkOnFrameChange101CSpeeds = $BB6B ; the X speed for facing right ($0400) and left ($FC00), a word each
WalkOnFrameChange101C:
    lda #$62
    sta z:zTemp10
    lda #$BB
    sta z:zTemp11
    jsr VecStepObjectFrames
    bcc WalkOnFrameChange101C_at0
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:WalkOnFrameChange101CSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:WalkOnFrameChange101CSpeeds,y
    sta a:OBJ_VX_LO,x
    lda #$06
    sta z:SpriteFlipMask
    jsr BounceAtWalls
    bcs ToState3_101C
    jsr VecDistanceXToPlayer
    cmp #$5C
    bcc WalkOnFrameChange101C_at0
    lda #$74
    sta a:OBJ_FRAME,x
    lda #$10
    sta a:OBJ_WORK_F,x
    dec a:OBJ_STATE,x
WalkOnFrameChange101C_at0:
    rts

; @routine 101C:36F CountWorkFThenState3_101C
; @run 70:BB6F
; WHAT IT DOES: Counts OBJ_WORK_F down (CountDownWorkF101C); when it is already 0 falls into ToState3_101C (Stage
; 0A's overlay).
; HOW: A test, then one of the two pieces.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CountWorkFThenState3_101C:
    lda a:OBJ_WORK_F,x
    bne CountDownWorkF101C

; @routine 101C:374 ToState3_101C
; @run 70:BB74
; WHAT IT DOES: Puts the object in state 3, substate 0 (Stage 0A's overlay).
; HOW: Two stores.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ToState3_101C:
    lda #$03
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts

; @routine 101C:37D CountDownWorkF101C
; @run 70:BB7D
; WHAT IT DOES: Counts OBJ_WORK_F down by one (Stage 0A's overlay).
; HOW: DEC.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CountDownWorkF101C:
    dec a:OBJ_WORK_F,x
    rts

; @routine 101C:686 BySubstateUnlessWorkL101C
; @run 70:BE86
; WHAT IT DOES: With OBJ_WORK_L not 0 runs FacePlayerNextIfNear101C; else runs the routine for the object's
; substate (Stage 0A's overlay).
; HOW: A test, then a jump or a jump table by the substate.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BySubstateUnlessWorkL101CJumps = $BEA0 ; the routine for each substate 0 to 3, a word each ($BEA8, $BEC0, $BEED, $BF02)
BySubstateUnlessWorkL101C:
    lda a:OBJ_WORK_L,x
    beq BySubstateUnlessWorkL101C_at0
    jmp FacePlayerNextIfNear101C
BySubstateUnlessWorkL101C_at0:
    lda a:OBJ_SUBSTATE,x
    asl a
    tay
    lda a:BySubstateUnlessWorkL101CJumps,y
    sta z:zTemp00
    lda a:BySubstateUnlessWorkL101CJumps+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 101C:702 CountAnimTimerThenNextState101C
; @run 70:BF02
; WHAT IT DOES: Counts OBJ_ANIM_TIMER down; at zero sets OBJ_WORK_L 1 and steps the state on with substate 0 and
; the animation from the start (Stage 0A's overlay).
; HOW: DEC, then stores and INC.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CountAnimTimerThenNextState101C:
    dec a:OBJ_ANIM_TIMER,x
    bne LandThenFrame74_101C+20
    lda #$01
    sta a:OBJ_WORK_L,x
    inc a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    rts

; @routine 101C:719 HopBackOrWalk101C
; @run 70:BF19
; WHAT IT DOES: In substate 0: with the X low byte from $18 to $E7, faces the player and runs
; WalkOnFrameChange101C; else sets a Y speed of $FA00 and an X speed of $FE40 (turned round when facing left),
; frame $81, and steps the substate on. In substate 1 runs LandThenFrame74_101C; later counts OBJ_ANIM_TIMER down
; and at zero goes back to substate 0 with the animation from the start (Stage 0A's overlay).
; HOW: Compares of OBJ_X_LO, SideOfPlayer, a jump; stores and NegateVelocityX; DEC and stores.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
HopBackOrWalk101C:
    lda a:OBJ_SUBSTATE,x
    bne HopBackOrWalk101C_at0
    lda a:OBJ_X_LO,x
    cmp #$E8
    bcs HopBackOrWalk101C_at1
    cmp #$18
    bcc HopBackOrWalk101C_at1
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    jmp WalkOnFrameChange101C
HopBackOrWalk101C_at1:
    lda #$00
    sta a:OBJ_VY_LO,x
    lda #$FA
    sta a:OBJ_VY_HI,x
    lda #$40
    sta a:OBJ_VX_LO,x
    lda #$FE
    sta a:OBJ_VX_HI,x
    lda a:OBJ_FACING_LEFT,x
    beq HopBackOrWalk101C_at2
    jsr VecNegateVelocityX
HopBackOrWalk101C_at2:
    lda #$81
    sta a:OBJ_FRAME,x
    inc a:OBJ_SUBSTATE,x
    rts
HopBackOrWalk101C_at0:
    dec a
    bne HopBackOrWalk101C_at3
    jmp LandThenFrame74_101C
HopBackOrWalk101C_at3:
    dec a:OBJ_ANIM_TIMER,x
    bne HopBackOrWalk101C_at4
    stz a:OBJ_SUBSTATE,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
HopBackOrWalk101C_at4:
    rts

; @routine 101D:58A SetSpeedAwayFromPlayer101D
; @run 71:C58A
; @stop C5B9
; WHAT IT DOES: Plays the frame list at $C5F0; in substate 0 keeps the side of the player in OBJ_WORK_H, takes an X
; speed of 4 pixels away from the player, sets OBJ_WORK_G $40 and steps the substate on; in any other substate runs
; MoveXAndAccelerate101D (Stage 0A's overlay).
; HOW: StepObjectFrames, SideOfPlayer's bit 0, a word read by it, stores and INC; or the piece.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SetSpeedAwayFromPlayer101DSpeeds = $C5B9 ; the X speed when right of the player ($0400) and when left ($FC00), a word each
SetSpeedAwayFromPlayer101D:
    lda #$F0
    sta z:zTemp10
    lda #$C5
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_SUBSTATE,x
    bne MoveXAndAccelerate101D
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_WORK_H,x
    asl a
    tay
    lda a:SetSpeedAwayFromPlayer101DSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:SetSpeedAwayFromPlayer101DSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda #$40
    sta a:OBJ_WORK_G,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 101D:5BD MoveXAndAccelerate101D
; @run 71:C5BD
; WHAT IT DOES: Moves the object along X and adds to its X speed the step its side of the player (OBJ_WORK_H)
; gives, back toward the player; when OBJ_WORK_G counts to zero sets OBJ_HITBOX_ON 2, restarts the animation and
; steps the state back (Stage 0A's overlay).
; HOW: ApplyVelocityX, a 16-bit add of a word by twice OBJ_WORK_H, DEC, stores.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
MoveXAndAccelerate101DSteps = $C5EC ; the X speed step when right of the player (-$0020) and when left (+$0020), a word each
MoveXAndAccelerate101D:
    jsr VecApplyVelocityX
    lda a:OBJ_WORK_H,x
    asl a
    tay
    lda a:OBJ_VX_LO,x
    clc
    adc a:MoveXAndAccelerate101DSteps,y
    sta a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,x
    adc a:MoveXAndAccelerate101DSteps+1,y
    sta a:OBJ_VX_HI,x
    dec a:OBJ_WORK_G,x
    bne MoveXAndAccelerate101D_at0
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    dec a:OBJ_STATE,x
MoveXAndAccelerate101D_at0:
    rts

; @routine 101D:6F3 StartBySlotThenFall101D
; @run 71:C6F3
; WHAT IT DOES: In state 0 starts the object from its record, moves it once by the offset its slot ($10 to $18)
; gives, which sets the nine slots in a three by three square, and gives it the speed its slot gives; in any other
; state runs PlayC792AndFall101D (Stage 0A's overlay).
; HOW: LoadObjectRecord, four reads by four times the slot less $10, ApplyVelocity, four more reads.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
StartBySlotThenFall101DOffsets = $C739 ; the first move's X then Y (8.8 words) for each slot $10 to $18: X -6, 0 or 6 and Y -8, 0 or 8
StartBySlotThenFall101DSpeeds = $C75D ; the X then Y speed (8.8 words) for each slot $10 to $18, e.g. $FED0,$FE00 for slot $10
StartBySlotThenFall101D:
    lda a:OBJ_STATE,x
    beq StartBySlotThenFall101D_at0
    jmp PlayC792AndFall101D
StartBySlotThenFall101D_at0:
    jsr VecLoadObjectRecord
    txa
    sec
    sbc #$10
    asl a
    asl a
    tay
    lda a:StartBySlotThenFall101DOffsets+1,y
    sta a:OBJ_VX_HI,x
    lda a:StartBySlotThenFall101DOffsets,y
    sta a:OBJ_VX_LO,x
    lda a:StartBySlotThenFall101DOffsets+3,y
    sta a:OBJ_VY_HI,x
    lda a:StartBySlotThenFall101DOffsets+2,y
    sta a:OBJ_VY_LO,x
    jsr VecApplyVelocity
    lda a:StartBySlotThenFall101DSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:StartBySlotThenFall101DSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:StartBySlotThenFall101DSpeeds+3,y
    sta a:OBJ_VY_HI,x
    lda a:StartBySlotThenFall101DSpeeds+2,y
    sta a:OBJ_VY_LO,x
    rts

; @routine 101D:781 PlayC792AndFall101D
; @run 71:C781
; WHAT IT DOES: Plays the frame list at $C792, then falls under gravity and moves (Stage 0A's overlay).
; HOW: StepObjectFrames, ApplyGravity, then a jump to ApplyVelocity.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayC792AndFall101D:
    lda #$92
    sta z:zTemp10
    lda #$C7
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr VecApplyGravity
    jmp VecApplyVelocity

; @routine 101D:7D1 StartInState0_101D
; @run 71:C7D1
; WHAT IT DOES: In state 0 starts the object from its record; in any other state does nothing (Stage 0A's overlay).
; HOW: A test and a jump to LoadObjectRecord.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartInState0_101D:
    lda a:OBJ_STATE,x
    bne StartInState0_101D_at0
    jmp VecLoadObjectRecord
StartInState0_101D_at0:
    rts

; @routine 101E:24E RestartAndCountWorkN101E
; @run 71:CA4E
; WHAT IT DOES: Restarts the animation, clears OBJ_WORK_P, steps the substate and OBJ_WORK_N on and sets OBJ_WORK_M
; 1 (Stage 0A's overlay).
; HOW: Stores and two INCs.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RestartAndCountWorkN101E:
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_WORK_P,x
    inc a:OBJ_SUBSTATE,x
    inc a:OBJ_WORK_N,x
    lda #$01
    sta a:OBJ_WORK_M,x
    rts

; @routine 101E:385 ByStateWhileSlot10IsC1_101E
; @run 71:CB85
; WHAT IT DOES: While slot $10 holds kind $C1 runs the routine for the object's state; else turns the object into
; kind $9C in state 0 (Stage 0A's overlay).
; HOW: A compare of slot $10's kind, two stores or a jump table by the state.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ByStateWhileSlot10IsC1_101EJumps = $CBA7 ; the routine for each state 0 to 3, a word each ($CBAF, $CBE5, $CCA5, $CCF5)
ByStateWhileSlot10IsC1_101E:
    lda a:OBJ_KIND+16
    cmp #$C1
    beq ByStateWhileSlot10IsC1_101E_at0
    lda #$9C
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
ByStateWhileSlot10IsC1_101E_at0:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:ByStateWhileSlot10IsC1_101EJumps,y
    sta z:zTemp00
    lda a:ByStateWhileSlot10IsC1_101EJumps+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 101E:579 StartBySlotFrom11_101E
; @run 71:CD79
; WHAT IT DOES: In state 0 starts the object from its record with sprite set 7, sprite attribute $10 and frame $14
; plus its slot less $11, moves it once by the speed high bytes its slot gives, then gives it the full speed its
; slot gives; in any other state runs SpawnInTurnAndFall101E (Stage 0A's overlay).
; HOW: LoadObjectRecord, stores, two reads by twice the slot less $11, ApplyVelocity, four reads by four times it.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
StartBySlotFrom11_101EMoves = $CC82 ; the first move's X speed high byte then Y speed high byte for each slot from $11, two bytes each (nine pairs stand before the code at $CC94)
StartBySlotFrom11_101ESpeeds = $CDCB ; the X then Y speed (8.8 words) for each slot $11 to $18, e.g. $FF20,$FE00 for slot $11
StartBySlotFrom11_101E:
    lda a:OBJ_STATE,x
    beq StartBySlotFrom11_101E_at0
    jmp SpawnInTurnAndFall101E
StartBySlotFrom11_101E_at0:
    jsr VecLoadObjectRecord
    lda #$07
    sta a:OBJ_SPRITE_SET,x
    lda #$10
    sta a:OBJ_SPRITE_ATTR,x
    txa
    sec
    sbc #$11
    pha
    clc
    adc #$14
    sta a:OBJ_FRAME,x
    pla
    asl a
    tay
    lda a:StartBySlotFrom11_101EMoves,y
    sta a:OBJ_VX_HI,x
    lda a:StartBySlotFrom11_101EMoves+1,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    txa
    sec
    sbc #$11
    asl a
    asl a
    tay
    lda a:StartBySlotFrom11_101ESpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:StartBySlotFrom11_101ESpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:StartBySlotFrom11_101ESpeeds+3,y
    sta a:OBJ_VY_HI,x
    lda a:StartBySlotFrom11_101ESpeeds+2,y
    sta a:OBJ_VY_LO,x
    rts

; @routine 101E:5EB SpawnInTurnAndFall101E
; @run 71:CDEB
; WHAT IT DOES: Runs SpawnInTurn101E, then falls under gravity and moves (Stage 0A's overlay).
; HOW: A call, ApplyGravity, then a jump to ApplyVelocity.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
SpawnInTurnAndFall101E:
    jsr SpawnInTurn101E
    jsr VecApplyGravity
    jmp VecApplyVelocity

; @routine 101F:047 ShiftAwayFromPlayer101F
; @run 71:D047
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
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
ShiftAwayFromPlayer101FLimits = $D145 ; the highest OBJ_WORK_E for OBJ_START_ARG 0, by the slot below's OBJ_WORK_D 0 to 2: 0, 2, 4
ShiftAwayFromPlayer101FScripts = $D148 ; OBJ_WORK_F, the first tile script, for OBJ_START_ARG 0 ($0A) and 1 ($10)
ShiftAwayFromPlayer101F:
    lda a:OBJ_STATE,x
    bne ShiftAwayFromPlayer101F_at0
    jsr VecLoadObjectRecord
    inc a:OBJ_WORK_E,x
    ldy a:OBJ_START_ARG,x
    lda a:ShiftAwayFromPlayer101FScripts,y
    sta a:OBJ_WORK_F,x
    inc a
    cly
    jmp VecDrawTileScript
ShiftAwayFromPlayer101F_at6:
    jmp ShiftAwayFromPlayer101F_at1
ShiftAwayFromPlayer101F_at3:
    lda a:OBJ_START_ARG,x
    bne ShiftAwayFromPlayer101F_at2
    lda #$0F
    cly
    jsr VecDrawTileScript
ShiftAwayFromPlayer101F_at2:
    lda a:OBJ_WORK_F,x
    clc
    adc a:OBJ_WORK_E,x
    cly
    jsr VecDrawTileScript
    dec a:OBJ_STATE,x
ShiftAwayFromPlayer101F_at5:
    rts
ShiftAwayFromPlayer101F_at0:
    dec a
    bne ShiftAwayFromPlayer101F_at3
    lda a:OBJ_X_HI,x
    bpl ShiftAwayFromPlayer101F_at4
    cmp #$FF
    bne ShiftAwayFromPlayer101F_at5
    lda a:OBJ_X_LO,x
    cmp #$C0
    bcc ShiftAwayFromPlayer101F_at5
ShiftAwayFromPlayer101F_at4:
    lda a:OBJ_WORK_F,x
    clc
    adc a:OBJ_WORK_E,x
    cly
    jsr VecDrawTileScript
    jsr VecSideOfPlayer
    and #$01
    cmp a:OBJ_START_ARG,x
    bne ShiftAwayFromPlayer101F_at6
    jsr VecDistanceYToPlayer
    cmp #$10
    bcs ShiftAwayFromPlayer101F_at6
    jsr VecDistanceXToPlayer
    cmp #$46
    bcc ShiftAwayFromPlayer101F_at6
    cmp #$52
    bcs ShiftAwayFromPlayer101F_at6
    lda a:OBJ_STATE
    cmp #$01
    bne ShiftAwayFromPlayer101F_at6
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp #$10
    bne ShiftAwayFromPlayer101F_at7
    lda a:OBJ_START_ARG,x
    beq ShiftAwayFromPlayer101F_at8
    lda a:OBJ_WORK_E,x
    beq ShiftAwayFromPlayer101F_at1
    dec a:OBJ_WORK_E,x
    dec a:OBJ_WORK_E+1,x
    lda #$F8
    sta a:OBJ_VX_HI,x
    sta a:OBJ_VX_HI-1,x
    sta a:OBJ_VX_HI+1,x
    inc a:OBJ_STATE,x
    inc a:OBJ_STATE-1,x
    lda a:OBJ_STATE+1,x
    cmp #$02
    bcs ShiftAwayFromPlayer101F_at9
    dec a:OBJ_WORK_E-1,x
    dex
    jsr VecApplyVelocityX
    inx
    jsr VecApplyVelocityX
    inx
    jsr VecApplyVelocityX
    dex
    bra ShiftAwayFromPlayer101F_at1
ShiftAwayFromPlayer101F_at9:
    jsr VecApplyVelocityX
    bra ShiftAwayFromPlayer101F_at1
ShiftAwayFromPlayer101F_at8:
    ldy a:OBJ_WORK_D-1,x
    lda z:zField8F
    and #$04
    beq ShiftAwayFromPlayer101F_at10
    ldy #$02
ShiftAwayFromPlayer101F_at10:
    lda a:OBJ_WORK_E,x
    cmp a:ShiftAwayFromPlayer101FLimits,y
    bcs ShiftAwayFromPlayer101F_at1
    inc a:OBJ_WORK_E,x
    inc a:OBJ_WORK_E+1,x
    inc a:OBJ_WORK_E+2,x
    lda #$08
    sta a:OBJ_VX_HI,x
    sta a:OBJ_VX_HI+1,x
    sta a:OBJ_VX_HI+2,x
    inc a:OBJ_STATE,x
    inc a:OBJ_STATE+1,x
    jsr VecApplyVelocityX
    inx
    jsr VecApplyVelocityX
    inx
    jsr VecApplyVelocityX
    dex
    dex
ShiftAwayFromPlayer101F_at1:
    stz a:OBJ_WORK_D,x
ShiftAwayFromPlayer101F_at7:
    rts

; @routine 101F:1A8 BurstAfterHitsThenBecomeKind101F
; @run 71:D1A8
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
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as
; its last instruction or call left them.
BurstAfterHitsThenBecomeKind101FKinds = $D2B3 ; the new kind for each zField92 0 to 7: $93, then $84 seven times
BurstAfterHitsThenBecomeKind101F:
    lda a:OBJ_STATE,x
    bne BurstAfterHitsThenBecomeKind101F_at0
    jsr VecLoadObjectRecord
    lda #$10
    sta a:OBJ_WORK_D,x
    rts
BurstAfterHitsThenBecomeKind101F_at0:
    dec a
    bne BurstAfterHitsThenBecomeKind101F_at1
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcc BurstAfterHitsThenBecomeKind101F_at2
    lda #$10
    jsr VecSoundCommand
    jsr VecNextRandom
    and #$1F
    sec
    sbc #$10
    sta a:OBJ_VX_HI,x
    jsr VecNextRandom
    and #$1F
    sec
    sbc #$10
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    lda #$01
    jsr StartDebrisBurst
    cla
    sec
    sbc a:OBJ_VX_HI,x
    sta a:OBJ_VX_HI,x
    cla
    sec
    sbc a:OBJ_VY_HI,x
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    dec a:OBJ_WORK_D,x
    bne BurstAfterHitsThenBecomeKind101F_at2
    cly
    cla
    jsr VecDrawTileScript
    lda #$13
    sta a:StageVramBuffer+98
    jsr VecRecordObjectEvent
    lda #$4E
    jsr VecSoundCommand
    jsr VecFindFreeSlotFrom50
    bcc BurstAfterHitsThenBecomeKind101F_at2
    lda #$9E
    jsr VecStartObjectAtPlace
    lda #$50
    sta a:OBJ_WORK_E,x
    inc a:OBJ_STATE,x
BurstAfterHitsThenBecomeKind101F_at2:
    rts
BurstAfterHitsThenBecomeKind101F_at1:
    dec a:OBJ_WORK_E,x
    lda a:OBJ_WORK_E,x
    and #$0F
    bne BurstAfterHitsThenBecomeKind101F_at2
    lda #$4E
    jsr VecSoundCommand
    jsr VecFindFreeSlotFrom50
    bcc BurstAfterHitsThenBecomeKind101F_at2
    lda #$9E
    jsr VecStartObjectAtPlace
    stz z:zTemp01
    jsr VecNextRandom
    and #$1F
    sec
    sbc #$10
    sta z:zTemp00
    bcs BurstAfterHitsThenBecomeKind101F_at3
    dec z:zTemp01
BurstAfterHitsThenBecomeKind101F_at3:
    lda a:OBJ_X_LO,y
    clc
    adc z:zTemp00
    sta a:OBJ_X_LO,y
    lda a:OBJ_X_HI,y
    adc z:zTemp01
    sta a:OBJ_X_HI,y
    stz z:zTemp01
    jsr VecNextRandom
    and #$1F
    sec
    sbc #$10
    sta z:zTemp00
    bcs BurstAfterHitsThenBecomeKind101F_at4
    dec z:zTemp01
BurstAfterHitsThenBecomeKind101F_at4:
    lda a:OBJ_Y_LO,y
    clc
    adc z:zTemp00
    sta a:OBJ_Y_LO,y
    lda a:OBJ_Y_HI,y
    adc z:zTemp01
    sta a:OBJ_Y_HI,y
    lda a:OBJ_WORK_E,x
    bne BurstAfterHitsThenBecomeKind101F_at2
    lda #$93
    sta a:OBJ_KIND,x
    lda z:zField92
    and #$07
    tay
    lda a:BurstAfterHitsThenBecomeKind101FKinds,y
    sta a:OBJ_KIND,x
    inc z:zField92
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    lda #$01
    sta a:OBJ_VX_HI,x
    lda #$FB
    sta a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    lda #$16
    sta a:OBJ_INVULN_TIMER,x
    rts

; @routine 101F:2BB StartWithFrameFromArg101F
; @run 71:D2BB
; WHAT IT DOES: In state 0 starts the object from its record with frame OBJ_START_ARG and sprite set 6; in any
; other state does nothing (Stage 0A's overlay).
; HOW: LoadObjectRecord and two stores.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartWithFrameFromArg101F:
    lda a:OBJ_STATE,x
    bne StartWithFrameFromArg101F_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
StartWithFrameFromArg101F_at0:
    rts

; @routine 101F:649 TriggerWithHalfHeight4_101F
; @run 71:D649
; WHAT IT DOES: Runs StageTriggerObjectB, then sets the hit box's half height to 4 (Stage 0A's overlay).
; HOW: A call and a store.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
TriggerWithHalfHeight4_101F:
    jsr StageTriggerObjectB
    lda #$04
    sta a:OBJ_HITBOX_HALF_H,x
    rts

; @routine 101F:73E CrossFromRandomSide101F
; @run 71:D73E
; WHAT IT DOES: In state 0 starts the object from its record with sprite flip $80, OBJ_WORK_D $10 to $13, a random
; substate 0 to 3, a Y low byte of $99 to $D8, its facing from bit 0 of the substate, the X place and X speed that
; facing gives and sprite set 6, then plays its frame list (StepListByWorkF1020). In state 1 plays the list and,
; each time it ends with substate bit 1 set, counts OBJ_WORK_D down and at zero steps OBJ_WORK_F and the state on;
; in state 2 plays the list and, when it ends, flips substate bit 0 (clearing the others) and its facing, clears
; OBJ_WORK_F and steps the state back, else adds the X speed step that substate bit 0 gives. Unless it stepped the
; state back, it then moves along X and with the scroll (MoveWithScrollY1020) (Stage 0A's overlay).
; HOW: LoadObjectRecord, NextRandom three times, word reads by twice the facing or substate bit,
; StepListByWorkF1020, TST, DEC and INC, a 16-bit add, ApplyVelocityX, a jump to MoveWithScrollY1020.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
CrossFromRandomSide101FSpeeds = $D7F3 ; the X speed for facing 0 ($FF00) and 1 ($0100), a word each
CrossFromRandomSide101FPlaces = $D7F7 ; the X place for facing 0 ($0110) and 1 (-$0010), a word each
CrossFromRandomSide101FSteps = $D7FB ; the X speed step for substate bit 0 clear ($0018) and set (-$0018), a word each
CrossFromRandomSide101F:
    lda a:OBJ_STATE,x
    bne CrossFromRandomSide101F_at0
    jsr VecLoadObjectRecord
    lda #$80
    sta a:OBJ_SPRITE_FLIP,x
    jsr VecNextRandom
    and #$03
    clc
    adc #$10
    sta a:OBJ_WORK_D,x
    jsr VecNextRandom
    and #$03
    sta a:OBJ_SUBSTATE,x
    jsr VecNextRandom
    and #$3F
    sec
    sbc #$1F
    clc
    adc #$B8
    sta a:OBJ_Y_LO,x
    lda a:OBJ_SUBSTATE,x
    and #$01
    sta a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:CrossFromRandomSide101FPlaces,y
    sta a:OBJ_X_LO,x
    lda a:CrossFromRandomSide101FPlaces+1,y
    sta a:OBJ_X_HI,x
    lda a:CrossFromRandomSide101FSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:CrossFromRandomSide101FSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
    jmp StepListByWorkF1020
CrossFromRandomSide101F_at0:
    dec a
    bne CrossFromRandomSide101F_at1
    jsr StepListByWorkF1020
    bne CrossFromRandomSide101F_at2
    tst #$02,a:OBJ_SUBSTATE,x
    beq CrossFromRandomSide101F_at2
    dec a:OBJ_WORK_D,x
    bne CrossFromRandomSide101F_at2
    inc a:OBJ_WORK_F,x
    inc a:OBJ_STATE,x
CrossFromRandomSide101F_at2:
    jsr VecApplyVelocityX
    jmp MoveWithScrollY1020
CrossFromRandomSide101F_at1:
    jsr StepListByWorkF1020
    bne CrossFromRandomSide101F_at3
    lda a:OBJ_SUBSTATE,x
    eor #$01
    and #$01
    sta a:OBJ_SUBSTATE,x
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_FACING_LEFT,x
    stz a:OBJ_WORK_F,x
    dec a:OBJ_STATE,x
    rts
CrossFromRandomSide101F_at3:
    lda a:OBJ_SUBSTATE,x
    and #$01
    asl a
    tay
    lda a:OBJ_VX_LO,x
    clc
    adc a:CrossFromRandomSide101FSteps,y
    sta a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,x
    adc a:CrossFromRandomSide101FSteps+1,y
    sta a:OBJ_VX_HI,x
    jsr VecApplyVelocityX
    jmp MoveWithScrollY1020

; @routine 1020:063 StartAtOffsetByWorkG1020
; @run 71:D863
; WHAT IT DOES: Starts the object from its record (sprite flip $80 when OBJ_WORK_H bit 0 is clear) with, by the low
; three bits of OBJ_WORK_G, its OBJ_WORK_F, an X offset added to its place and its OBJ_WORK_I-J from tables, a Y
; low byte of $DC, then falls into StepListByWorkF1020; in any other state runs DriftUpWavingUntilTile1020 (Stage
; 0A's overlay).
; HOW: LoadObjectRecord, a store, three table reads by OBJ_WORK_G and twice it, a 16-bit add.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
StartAtOffsetByWorkG1020Lists = $D962 ; OBJ_WORK_F for each OBJ_WORK_G 0 to 7: 2 or 3
StartAtOffsetByWorkG1020Offsets = $D970 ; the X offset for each OBJ_WORK_G 0 to 7, a word each: 0, -$10, 8, $10, 0, -$18, $10, -8
StartAtOffsetByWorkG1020Steps = $D980 ; OBJ_WORK_I then OBJ_WORK_J for each OBJ_WORK_G 0 to 7: the step of the angle OBJ_WORK_D-E, $0840, $F9C0, $0800 or $F8C0
StartAtOffsetByWorkG1020:
    lda a:OBJ_STATE,x
    bne DriftUpWavingUntilTile1020
    jsr VecLoadObjectRecord
    lda a:OBJ_WORK_H,x
    and #$01
    bne StartAtOffsetByWorkG1020_at0
    lda #$80
    sta a:OBJ_SPRITE_FLIP,x
StartAtOffsetByWorkG1020_at0:
    lda a:OBJ_WORK_G,x
    and #$07
    tay
    lda a:StartAtOffsetByWorkG1020Lists,y
    sta a:OBJ_WORK_F,x
    lda #$DC
    sta a:OBJ_Y_LO,x
    tya
    asl a
    tay
    lda a:StartAtOffsetByWorkG1020Offsets,y
    clc
    adc a:OBJ_X_LO,x
    sta a:OBJ_X_LO,x
    lda a:StartAtOffsetByWorkG1020Offsets+1,y
    adc a:OBJ_X_HI,x
    sta a:OBJ_X_HI,x
    lda a:StartAtOffsetByWorkG1020Steps,y
    sta a:OBJ_WORK_I,x
    lda a:StartAtOffsetByWorkG1020Steps+1,y
    sta a:OBJ_WORK_J,x

; @routine 1020:0BD DriftUpWavingUntilTile1020
; @run 71:D8BD
; WHAT IT DOES: With OBJ_WORK_H 0, clears the object when the terrain tile $10 below it is not 0 (TerrainTileRead
; through StageVec8006_050D, Y high byte 0 only); with OBJ_WORK_H bit 0 set and its Y above $58, clears OBJ_WORK_H
; and sets sprite flip $80. Clears it when its Y is negative or its X high byte is not 0 with the low byte $30 to
; $CF. Else plays its frame list (StepListByWorkF1020), moves by an X speed of $FEC0 and with the scroll
; (MoveWithScrollY1020), then by an X speed of $20 times the sine of OBJ_WORK_D and a Y speed of $FE40, and adds
; OBJ_WORK_I-J to the angle OBJ_WORK_D-E (Stage 0A's overlay).
; HOW: A tile read and AND #$FF, compares of the Y and X bytes, ClearObject, two calls, ApplyVelocityX,
; ScaleBySine, ApplyVelocity, a 16-bit add.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
DriftUpWavingUntilTile1020:
    lda a:OBJ_WORK_H,x
    bne DriftUpWavingUntilTile1020_at0
    lda a:OBJ_X_LO,x
    sta z:zTemp00
    stz z:zTemp01
    lda a:OBJ_Y_LO,x
    clc
    adc #$10
    sta z:zTemp02
    cla
    adc a:OBJ_Y_HI,x
    sta z:zTemp01
    bne DriftUpWavingUntilTile1020_at0
    jsr StageVec8006_050D
    and #$FF
    beq DriftUpWavingUntilTile1020_at0
    jmp VecClearObject
DriftUpWavingUntilTile1020_at0:
    lda a:OBJ_WORK_H,x
    and #$01
    beq DriftUpWavingUntilTile1020_at1
    lda a:OBJ_Y_HI,x
    bne DriftUpWavingUntilTile1020_at1
    lda a:OBJ_Y_LO,x
    cmp #$58
    bcs DriftUpWavingUntilTile1020_at1
    stz a:OBJ_WORK_H,x
    lda #$80
    sta a:OBJ_SPRITE_FLIP,x
DriftUpWavingUntilTile1020_at1:
    lda a:OBJ_Y_HI,x
    bmi DriftUpWavingUntilTile1020_at2
    lda a:OBJ_X_HI,x
    beq DriftUpWavingUntilTile1020_at3
    lda a:OBJ_X_LO,x
    cmp #$D0
    bcs DriftUpWavingUntilTile1020_at3
    cmp #$30
    bcc DriftUpWavingUntilTile1020_at3
DriftUpWavingUntilTile1020_at2:
    jmp VecClearObject
DriftUpWavingUntilTile1020_at3:
    jsr StepListByWorkF1020
    lda #$C0
    sta a:OBJ_VX_LO,x
    lda #$FE
    sta a:OBJ_VX_HI,x
    jsr VecApplyVelocityX
    jsr MoveWithScrollY1020
    lda #$20
    sta z:zTemp00
    lda #$00
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecScaleBySine
    lda z:zPlaneRowsLeft
    sta a:OBJ_VX_HI,x
    lda z:SpriteFlipMask
    sta a:OBJ_VX_LO,x
    lda #$FE
    sta a:OBJ_VY_HI,x
    lda #$40
    sta a:OBJ_VY_LO,x
    jsr VecApplyVelocity
    lda a:OBJ_WORK_E,x
    clc
    adc a:OBJ_WORK_I,x
    sta a:OBJ_WORK_E,x
    lda a:OBJ_WORK_D,x
    adc a:OBJ_WORK_J,x
    sta a:OBJ_WORK_D,x
    rts
