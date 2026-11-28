; @routine 116E:0FB SetUpStageScrollTwice116E
; @run 6B:88FB
; WHAT IT DOES: Keeps the camera's X (ScrollXHiScreen and ScrollXLo) in zBiosAl-Ah, clears the scroll state, the
; column blocks and the player's sprite flip, loads the section's entry (zField8E kept), maps overlay bank 7 and
; runs StageSetUpScroll; when the table gives 1 for zRasterEffect, clears and loads again and runs
; StageSetUpScrollByEffect; then clears the scroll state once more and falls into LoadStageEntryS (Stage 0B's
; overlay).
; HOW: TAI block clears from KernelZeros, LoadStageEntryS between a PHA and PLA of zField8E, MapOverlayBank7,
; StageSetUpScroll, a table read by zRasterEffect, StageSetUpScrollByEffect.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
SetUpStageScrollTwice116EEffects = $88CE ; 1 for each raster effect ($00 to $1D) that has the second set-up, else 0
SetUpStageScrollTwice116E:
    lda a:ScrollXHiScreen
    sta z:zBiosAl
    lda a:ScrollXLo
    sta z:zBiosAh
    tai KernelZeros,ScrollXFrac,$0030
    tai KernelZeros,ScrollColumnBlocks,$0088
    stz a:OBJ_SPRITE_FLIP
    lda z:zField8E
    pha
    bsr LoadStageEntryS
    pla
    sta z:zField8E
    jsr MapOverlayBank7
    jsr StageSetUpScroll
    ldy z:zRasterEffect
    lda a:SetUpStageScrollTwice116EEffects,y
    beq SetUpStageScrollTwice116E_at0
    tai KernelZeros,ScrollXFrac,$0030
    tai KernelZeros,ScrollColumnBlocks,$0088
    lda z:zField8E
    pha
    bsr LoadStageEntryS
    pla
    sta z:zField8E
    jsr StageSetUpScrollByEffect
SetUpStageScrollTwice116E_at0:
    tai KernelZeros,ScrollXFrac,$0030
    tai KernelZeros,ScrollColumnBlocks,$0088

; @routine 1173:110 RunThrowerByState1171
; @run 6C:9110
; WHAT IT DOES: In state 0 loads the object's record (LoadObjectRecordFromTable) and, for start argument 0, starts
; two pieces (StartPieceInSlotsFrom28 for 0 and 1); otherwise runs WaitThenThrowByArg1171 (Stage 0B's bank-four
; program).
; HOW: A test of OBJ_STATE and a loop with Y kept on the stack.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
RunThrowerByState1171:
    lda a:OBJ_STATE,x
    beq RunThrowerByState1171_at0
    jmp WaitThenThrowByArg1171
RunThrowerByState1171_at0:
    jsr LoadObjectRecordFromTable
    lda a:OBJ_START_ARG,x
    bne RunThrowerByState1171_at1
    cly
RunThrowerByState1171_at2:
    phy
    jsr StartPieceInSlotsFrom28
    ply
    iny
    cpy #$02
    bcc RunThrowerByState1171_at2
RunThrowerByState1171_at1:
    rts

; @routine 1173:199 WaitThenThrowByArg1171
; @run 6C:9199
; WHAT IT DOES: Does nothing while slot $54 has frame 4. Counts the 16-bit OBJ_WORK_D:OBJ_WORK_E down to 0; at 0
; runs the routine the table gives for the start argument (Stage 0B's bank-four program).
; HOW: A 16-bit SBC and a jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
WaitThenThrowByArg1171Jumps = $91CC ; the routine for each start argument 0 to 4
WaitThenThrowByArg1171:
    lda a:OBJ_FACING_LEFT-4
    cmp #$04
    beq WaitThenThrowByArg1171_at0
    lda a:OBJ_WORK_D,x
    ora a:OBJ_WORK_E,x
    beq WaitThenThrowByArg1171_at1
    lda a:OBJ_WORK_E,x
    sec
    sbc #$01
    sta a:OBJ_WORK_E,x
    lda a:OBJ_WORK_D,x
    sbc #$00
    sta a:OBJ_WORK_D,x
WaitThenThrowByArg1171_at0:
    rts
WaitThenThrowByArg1171_at1:
    lda a:OBJ_START_ARG,x
    asl a
    tay
    lda a:WaitThenThrowByArg1171Jumps,y
    sta z:zTemp00
    lda a:WaitThenThrowByArg1171Jumps+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1173:22A ThrowByArg1171
; @run 6C:922A
; WHAT IT DOES: With a slot from $30 free (FindFreeSlotFrom30), starts a kind $38 object in it at this place, gives
; it the start argument less 2 and reloads OBJ_WORK_E with a random 0 to $7F plus the table's byte for that value
; (Stage 0B's bank-four program).
; HOW: StartObjectAtPlace, NextRandom and a table read.
; WAITS: no.
; Entry: X the object; Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
ThrowByArg1171Waits = $924B ; the least wait for start argument 2 and 3: $48, $60
ThrowByArg1171:
    jsr VecFindFreeSlotFrom30
    bcc ThrowByArg1171_at0
    lda #$38
    jsr VecStartObjectAtPlace
    lda a:OBJ_START_ARG,x
    sec
    sbc #$02
    sta a:OBJ_START_ARG,y
    tay
    jsr VecNextRandom
    and #$7F
    clc
    adc a:ThrowByArg1171Waits,y
    sta a:OBJ_WORK_E,x
ThrowByArg1171_at0:
    rts

; @routine 1173:24D RunLeaperByState1171
; @run 6C:924D
; WHAT IT DOES: Checks the hit (KnockedUpWhenHitB) and runs the routine the table gives for the state (Stage 0B's
; bank-four program).
; HOW: A JSR and a jump table through zTemp00-01.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
RunLeaperByState1171Jumps = $9262 ; states 0 to 2: StartAtRandomSpeedAndHeight, SwingOnCosineThenLeapAtPlayer, FallAnimated1171
RunLeaperByState1171:
    jsr KnockedUpWhenHitB
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RunLeaperByState1171Jumps,y
    sta z:zTemp00
    lda a:RunLeaperByState1171Jumps+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1173:36F FallAnimated1171
; @run 6C:936F
; WHAT IT DOES: Steps the frame list at $9346, lands or breaks (LandOnRowThenDebris117C), adds $20/256 to the Y
; speed and moves (Stage 0B's bank-four program).
; HOW: StepObjectFrames, a 16-bit add and ApplyVelocity.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
FallAnimated1171:
    lda #$93
    sta z:zTemp11
    lda #$46
    sta z:zTemp10
    jsr VecStepObjectFrames
    jsr LandOnRowThenDebris117C
    lda a:OBJ_VY_LO,x
    clc
    adc #$20
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jmp VecApplyVelocity

; @routine 117A:3F8 RunLeaperInBank4_117A
; @run 70:ABF8
; WHAT IT DOES: Maps the bank four above zMmuBase at $8000, runs the stage's bank-four routine
; RunLeaperByState1171, and maps bank three above zMmuBase back (Stage 0B's overlay).
; HOW: TAM #$10 around a JSR.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
RunLeaperInBank4_117A:
    lda #$04
    clc
    adc z:zRamBaseBank
    tam #$10
    jsr RunLeaperByState1171

; @routine 117A:402 MapBankThreeBack117A
; @run 70:AC02
; WHAT IT DOES: Maps the bank three above zMmuBase back at $8000: the end of RunLeaperInBank4_117A and
; RunThrowerInBank4_117A (Stage 0B's overlay).
; HOW: LDA, ADC, TAM #$10.
; WAITS: no.
; Entry: D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left them.
MapBankThreeBack117A:
    lda #$03
    clc
    adc z:zRamBaseBank
    tam #$10
    rts

; @routine 117A:40A RunThrowerInBank4_117A
; @run 70:AC0A
; WHAT IT DOES: Maps the bank four above zMmuBase at $8000, runs RunThrowerByState1171 and goes on into
; RunLeaperInBank4_117A's end, which maps bank three above zMmuBase back (Stage 0B's overlay).
; HOW: TAM #$10, a JSR and a branch to $AC02.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
RunThrowerInBank4_117A:
    lda #$04
    clc
    adc z:zRamBaseBank
    tam #$10
    jsr RunThrowerByState1171
    bra MapBankThreeBack117A

; @routine 117B:722 HalveSpeeds117B
; @run 70:B722
; WHAT IT DOES: Halves the signed X and Y speeds (Stage 0B's overlay).
; HOW: ASL of the high byte into C, then ROR of both bytes.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
HalveSpeeds117B:
    lda a:OBJ_VX_HI,x
    asl a
    ror a:OBJ_VX_HI,x
    ror a:OBJ_VX_LO,x
    lda a:OBJ_VY_HI,x
    asl a
    ror a:OBJ_VY_HI,x
    ror a:OBJ_VY_LO,x
    rts

; @routine 117B:7CC ClampSpeedX117B
; @run 70:B7CC
; WHAT IT DOES: Keeps the X speed within -2 to 2 pixels: a high byte of 2 or more becomes 2, a negative one below
; $FE becomes $FE, and then the low byte is cleared (Stage 0B's overlay).
; HOW: Compares of OBJ_VX_HI by its sign.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ClampSpeedX117B:
    lda a:OBJ_VX_HI,x
    bmi ClampSpeedX117B_at0
    lda a:OBJ_VX_HI,x
    cmp #$02
    bcc ClampSpeedX117B_at1
    lda #$02
    sta a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
ClampSpeedX117B_at1:
    rts
ClampSpeedX117B_at0:
    lda a:OBJ_VX_HI,x
    cmp #$FE
    bcs ClampSpeedX117B_at1
    lda #$FE
    sta a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    rts

; @routine 117B:7F1 CapRiseSpeed117B
; @run 70:B7F1
; WHAT IT DOES: When OBJ_VY_HI is below $FE as an unsigned byte, sets the Y speed to $FD00 (Stage 0B's overlay).
; HOW: A compare and two stores.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CapRiseSpeed117B:
    lda a:OBJ_VY_HI,x
    cmp #$FE
    bcs CapRiseSpeed117B_at0
    lda #$FD
    sta a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
CapRiseSpeed117B_at0:
    rts

; @routine 117C:10A OrbitStepBack117C
; @run 70:B90A
; WHAT IT DOES: Moves the object 1 pixel at angle OBJ_WORK_F and turns the angle back by 4; when it reaches $E0 it
; starts again at $40 and the state steps on (Stage 0B's overlay).
; HOW: SetVelocityFromAngle with speed $0100, ApplyVelocity, a subtract and a compare.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
OrbitStepBack117C:
    stz z:zTemp00
    lda #$01
    sta z:zTemp01
    lda a:OBJ_WORK_F,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_F,x
    sec
    sbc #$04
    sta a:OBJ_WORK_F,x
    cmp #$E0
    bne OrbitStepBack117C_at0
    lda #$40
    sta a:OBJ_WORK_F,x
    inc a:OBJ_STATE,x
OrbitStepBack117C_at0:
    rts

; @routine 117C:12F OrbitStepForward117C
; @run 70:B92F
; WHAT IT DOES: Moves the object 1 pixel at angle OBJ_WORK_F and turns the angle on by 4; when it reaches $A0 it
; starts again at $40 and the state steps back (Stage 0B's overlay).
; HOW: SetVelocityFromAngle with speed $0100, ApplyVelocity, an add and a compare.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
OrbitStepForward117C:
    stz z:zTemp00
    lda #$01
    sta z:zTemp01
    lda a:OBJ_WORK_F,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_F,x
    clc
    adc #$04
    sta a:OBJ_WORK_F,x
    cmp #$A0
    bne OrbitStepForward117C_at0
    lda #$40
    sta a:OBJ_WORK_F,x
    dec a:OBJ_STATE,x
OrbitStepForward117C_at0:
    rts

; @routine 117C:450 ToState3WhenOffFloor117C
; @run 70:BC50
; WHAT IT DOES: Probes the terrain with height 8 (floor and walls, lifted out and pushed out); with no floor under
; it stops the object dead and puts it in state 3, then falls into NoOpStateA (Stage 0B's overlay).
; HOW: ProbeTerrain with request $2B, a test of bit 0, four stores of 0 and a store.
; WAITS: no.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
ToState3WhenOffFloor117C:
    lda #$08
    sta z:SpriteFlipMask
    lda #$2B
    jsr VecProbeTerrain
    and #$01
    bne NoOpStateA
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    lda #$03
    sta a:OBJ_STATE,x

; @routine 117C:46F StepAlongXUntilWorkE117C
; @run 70:BC6F
; @stop BC96
; WHAT IT DOES: Plays the frame list at $BC47 and counts OBJ_WORK_E down; at 0 runs PickNextMoveByRandom117C;
; otherwise moves along X by the speed its facing gives and checks the floor (ToState3WhenOffFloor117C) (Stage 0B's
; overlay).
; HOW: StepObjectFrames, DEC, a table read by twice OBJ_FACING_LEFT, ApplyVelocityX, a jump.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StepAlongXUntilWorkE117CSpeeds = $BC96 ; the X speed for each facing, a word each: $FF40 facing right, $00C0 facing left
StepAlongXUntilWorkE117C:
    lda #$47
    sta z:zTemp10
    lda #$BC
    sta z:zTemp11
    jsr VecStepObjectFrames
    dec a:OBJ_WORK_E,x
    beq PickNextMoveByRandom117C
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:StepAlongXUntilWorkE117CSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:StepAlongXUntilWorkE117CSpeeds,y
    sta a:OBJ_VX_LO,x
    jsr VecApplyVelocityX
    jmp ToState3WhenOffFloor117C

; @routine 117C:49A PickNextMoveByRandom117C
; @run 70:BC9A
; WHAT IT DOES: Sets OBJ_FACING_LEFT from SideOfPlayer's bit 0, stops along X and picks by a random number: state
; 6; state 4, substate 0; or a Y speed of -2, hit box half sizes $16 by 8, frame $16, OBJ_WORK_K 0 and state 7,
; substate 0, falling into SetXSpeedFromFacing (Stage 0B's overlay).
; HOW: SideOfPlayer, NextRandom shifted right four times indexing the table, a DEC to tell 1 from 2, stores.
; WAITS: no.
; Entry: X the object; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
PickNextMoveByRandom117CChoices = $BCFF ; the choice for each of 16 random values: 0 state 6 (nine of them), 1 state 4 (three), 2 the rise into state 7 (four)
PickNextMoveByRandom117C:
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    jsr VecNextRandom
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda a:PickNextMoveByRandom117CChoices,y
    beq PickNextMoveByRandom117C_at0
    dec a
    beq PickNextMoveByRandom117C_at1
    bra PickNextMoveByRandom117C_at2
PickNextMoveByRandom117C_at0:
    lda #$06
    sta a:OBJ_STATE,x
    rts
PickNextMoveByRandom117C_at1:
    lda #$04
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts
PickNextMoveByRandom117C_at2:
    lda #$FE
    sta a:OBJ_VY_HI,x
    lda #$00
    sta a:OBJ_VY_LO,x
    lda #$16
    sta a:OBJ_HITBOX_HALF_W,x
    lda #$08
    sta a:OBJ_HITBOX_HALF_H,x
    lda #$16
    sta a:OBJ_FRAME,x
    stz a:OBJ_WORK_K,x
    lda #$07
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x

; @routine 117C:548 BounceTwiceOnLanding117C
; @run 70:BD48
; @stop BD77
; WHAT IT DOES: In substate 0 falls and stops dead on landing with probe height $0A; on landing sets the X speed by
; its facing (SetXSpeedFromFacing) and, for its first two landings, gives it the Y speed the table gives by
; OBJ_WORK_K; after that steps the substate on. In any other substate runs SlowSlideThenState3_117C (Stage 0B's
; overlay).
; HOW: StopOnLanding's carry, a call, a compare of OBJ_WORK_K and a table read by twice it, INC.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as
; its last instruction or call left them.
BounceTwiceOnLanding117CSpeeds = $BD77 ; the Y speed for each bounce, a word each: $FF00, then $FF80
BounceTwiceOnLanding117C:
    lda a:OBJ_SUBSTATE,x
    bne SlowSlideThenState3_117C
    lda #$0A
    jsr VecStopOnLanding
    bcc BounceTwiceOnLanding117C_at0
    jsr SetXSpeedFromFacing
    lda a:OBJ_WORK_K,x
    cmp #$02
    bcs BounceTwiceOnLanding117C_at1
    lda a:OBJ_WORK_K,x
    asl a
    tay
    lda a:BounceTwiceOnLanding117CSpeeds+1,y
    sta a:OBJ_VY_HI,x
    lda a:BounceTwiceOnLanding117CSpeeds,y
    sta a:OBJ_VY_LO,x
    inc a:OBJ_WORK_K,x
BounceTwiceOnLanding117C_at0:
    rts
BounceTwiceOnLanding117C_at1:
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 117C:57B SlowSlideThenState3_117C
; @run 70:BD7B
; WHAT IT DOES: Adds the step its facing gives to the X speed; while the speed is not 0 moves and lands with probe
; height $0A, and once off the floor stops dead in state 3, substate 0. When the speed reaches 0 or it meets a
; wall, restarts its animation, stops along X, gets Y speed -3, hit box half sizes $0C by $10 and state 3 (Stage
; 0B's overlay).
; HOW: A 16-bit add from the table by twice OBJ_FACING_LEFT, MoveAndLand's carry and bit 0, stores.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
SlowSlideThenState3_117CSteps = $BDDD ; the X speed's step for each facing, a word each: $0004 facing right, $FFFC facing left
SlowSlideThenState3_117C:
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:OBJ_VX_LO,x
    clc
    adc a:SlowSlideThenState3_117CSteps,y
    sta a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,x
    adc a:SlowSlideThenState3_117CSteps+1,y
    sta a:OBJ_VX_HI,x
    ora a:OBJ_VX_LO,x
    beq SlowSlideThenState3_117C_at0
    lda #$0A
    jsr VecMoveAndLand
    bcs SlowSlideThenState3_117C_at0
    and #$01
    beq SlowSlideThenState3_117C_at1
    rts
SlowSlideThenState3_117C_at0:
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    lda #$FD
    sta a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    lda #$0C
    sta a:OBJ_HITBOX_HALF_W,x
    lda #$10
    sta a:OBJ_HITBOX_HALF_H,x
    lda #$03
    sta a:OBJ_STATE,x
    rts
SlowSlideThenState3_117C_at1:
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    lda #$03
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts

; @routine 117C:721 WalkForwardUntilNear117C
; @run 70:BF21
; WHAT IT DOES: Walks with the lists at offset 0 (WalkWhileFrameChangesD), sets OBJ_WORK_E to its facing, goes to
; state 3 once the player is less than $4C away along X, and checks the ground (StopAtEdgeOrWall117C) (Stage 0B's
; overlay).
; HOW: CLY and a call, a store, DistanceXToPlayer and a compare, a jump.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
WalkForwardUntilNear117C:
    cly
    jsr WalkWhileFrameChangesD
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_WORK_E,x
    jsr VecDistanceXToPlayer
    cmp #$4C
    bcs WalkForwardUntilNear117C_at0
    lda #$03
    sta a:OBJ_STATE,x
WalkForwardUntilNear117C_at0:
    jmp StopAtEdgeOrWall117C

; @routine 117C:775 StopAtEdgeOrWall117C
; @run 70:BF75
; WHAT IT DOES: Probes the floor with height $0C: unless all three columns under it are floor, and then the walls
; with height $0C: if the side OBJ_WORK_E picks has a wall bit, restarts its animation in state 4, substate 0.
; Otherwise counts OBJ_WORK_D down and at 0 restarts its animation in state 5, substate 0, falling into NoOpStateB
; (Stage 0B's overlay).
; HOW: ProbeTerrain with request 9 and an AND of TileHit's first three bytes, ProbeTerrain with request $22 and an
; ORA of two TileHit bytes by twice OBJ_WORK_E, DEC.
; WAITS: no.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
StopAtEdgeOrWall117C:
    lda #$0C
    sta z:SpriteFlipMask
    lda #$09
    jsr VecProbeTerrain
    lda a:TileHit
    and a:TileDepthX-3
    and a:TileDepthX-2
    and #$01
    beq StopAtEdgeOrWall117C_at0
    lda #$0C
    sta z:SpriteFlipMask
    lda #$22
    jsr VecProbeTerrain
    lda a:OBJ_WORK_E,x
    asl a
    tay
    lda a:TileHit,y
    ora a:TileDepthX-3,y
    and #$02
    beq StopAtEdgeOrWall117C_at1
StopAtEdgeOrWall117C_at0:
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$04
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts
StopAtEdgeOrWall117C_at1:
    dec a:OBJ_WORK_D,x
    bne NoOpStateB
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$05
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x

; @routine 117C:7C6 WalkBackUntilFar117C
; @run 70:BFC6
; WHAT IT DOES: Walks with the lists at offset 2 (WalkWhileFrameChangesD), sets OBJ_WORK_E to its facing flipped,
; goes to state 2 once the player is $6C or more away along X, and checks the ground (StopAtEdgeOrWall117C) (Stage
; 0B's overlay).
; HOW: LDY #2 and a call, an EOR and a store, DistanceXToPlayer and a compare, a jump.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
WalkBackUntilFar117C:
    ldy #$02
    jsr WalkWhileFrameChangesD
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_WORK_E,x
    jsr VecDistanceXToPlayer
    cmp #$6C
    bcc WalkBackUntilFar117C_at0
    lda #$02
    sta a:OBJ_STATE,x
WalkBackUntilFar117C_at0:
    jmp StopAtEdgeOrWall117C

; @routine 117D:33E FrameByWorkDThenFall117D
; @run 71:C33E
; @stop C35A
; WHAT IT DOES: In state 0 starts the object from its record with the frame the table gives by OBJ_WORK_D, its X
; speed turned round when it is left of the player; in any other state runs FallThenBecomeKind9B117D (Stage 0B's
; overlay).
; HOW: LoadObjectRecord, a table read, SideOfPlayer, NegateVelocityX.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FrameByWorkDThenFall117DFrames = $C35A ; the frame for OBJ_WORK_D 0 to 4: $3C to $40
FrameByWorkDThenFall117D:
    lda a:OBJ_STATE,x
    bne FallThenBecomeKind9B117D
    jsr VecLoadObjectRecord
    ldy a:OBJ_WORK_D,x
    lda a:FrameByWorkDThenFall117DFrames,y
    sta a:OBJ_FRAME,x
    jsr VecSideOfPlayer
    and #$01
    beq FrameByWorkDThenFall117D_at0
    jsr VecNegateVelocityX
FrameByWorkDThenFall117D_at0:
    rts

; @routine 117D:35F FallThenBecomeKind9B117D
; @run 71:C35F
; WHAT IT DOES: Counts OBJ_WORK_E down; at 0 turns the object into kind $9B in state 0; otherwise runs
; LandOnRowThenDebris117C and falls under gravity (Stage 0B's overlay).
; HOW: DEC, stores, a call, ApplyGravity and ApplyVelocity.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
FallThenBecomeKind9B117D:
    dec a:OBJ_WORK_E,x
    bne FallThenBecomeKind9B117D_at0
    lda #$9B
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
FallThenBecomeKind9B117D_at0:
    jsr LandOnRowThenDebris117C
    jsr VecApplyGravity
    jmp VecApplyVelocity

; @routine 117D:376 BlinkWorkDFrameThenClear117D
; @run 71:C376
; WHAT IT DOES: In state 0 starts the object from its record with OBJ_WORK_E $10; after that counts OBJ_WORK_E down
; and clears the object at 0, otherwise shows frame 0, or frame OBJ_WORK_D on every fourth count (Stage 0B's
; overlay).
; HOW: LoadObjectRecord, DEC, ClearObject, an AND of the count.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BlinkWorkDFrameThenClear117D:
    lda a:OBJ_STATE,x
    bne BlinkWorkDFrameThenClear117D_at0
    jsr VecLoadObjectRecord
    lda #$10
    sta a:OBJ_WORK_E,x
    rts
BlinkWorkDFrameThenClear117D_at0:
    dec a:OBJ_WORK_E,x
    bne BlinkWorkDFrameThenClear117D_at1
    jmp VecClearObject
BlinkWorkDFrameThenClear117D_at1:
    stz a:OBJ_FRAME,x
    lda a:OBJ_WORK_E,x
    and #$03
    bne BlinkWorkDFrameThenClear117D_at2
    lda a:OBJ_WORK_D,x
    sta a:OBJ_FRAME,x
BlinkWorkDFrameThenClear117D_at2:
    rts

; @routine 117D:444 ActByStateHoldingKind33_117D
; @run 71:C444
; WHAT IT DOES: Counts OBJ_WORK_G up, faces the player in some states (FacePlayerInStates117D_496), handles a hit
; (KnockedLoose117D), sets its hit box width (HitBoxWidthByFrame117D) and runs its state's routine
; (JumpByStateTable117D4F7); then, while the slot before it holds kind $33 in state 0 or 1, puts that slot at its
; place with its facing and moves it once by the X and Y speed high bytes the table gives by its frame less $42, X
; turned round when facing left (Stage 0B's overlay).
; HOW: INC, four calls, compares of the slot before, CopyObjectPlace, a table read by twice the frame less $42, an
; 8-bit negate, ApplyVelocity with X and Y swapped.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
ActByStateHoldingKind33_117DOffsets = $C95B ; the X then Y speed high byte for each frame from $42, two bytes each, e.g. $F6 0 for $42, $F6 8 for $4B, $14 4 for $53
ActByStateHoldingKind33_117D:
    inc a:OBJ_WORK_G,x
    jsr FacePlayerInStates117D_496
    jsr KnockedLoose117D
    jsr HitBoxWidthByFrame117D
    jsr JumpByStateTable117D4F7
    lda a:OBJ_KIND-1,x
    cmp #$33
    bne ActByStateHoldingKind33_117D_at0
    lda a:OBJ_STATE-1,x
    cmp #$02
    bcs ActByStateHoldingKind33_117D_at0
    txa
    tay
    dey
    jsr VecCopyObjectPlace
    stx z:zClimbStepBefore
    lda a:OBJ_FRAME,x
    sec
    sbc #$42
    asl a
    tax
    lda a:ActByStateHoldingKind33_117DOffsets,x
    sta a:OBJ_VX_HI,y
    lda a:ActByStateHoldingKind33_117DOffsets+1,x
    sta a:OBJ_VY_HI,y
    ldx z:zClimbStepBefore
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_FACING_LEFT-1,x
    beq ActByStateHoldingKind33_117D_at1
    lda a:OBJ_VX_HI,y
    eor #$FF
    inc a
    sta a:OBJ_VX_HI,y
ActByStateHoldingKind33_117D_at1:
    sxy
    jsr VecApplyVelocity
    sxy
ActByStateHoldingKind33_117D_at0:
    rts

; @routine 117D:4E5 HitBoxWidthByFrame117D
; @run 71:C4E5
; WHAT IT DOES: Sets the object's hit box half width to 8, or to $13 at frame $53 (Stage 0B's overlay).
; HOW: Stores and a compare.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
HitBoxWidthByFrame117D:
    lda #$08
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:OBJ_FRAME,x
    cmp #$53
    bne HitBoxWidthByFrame117D_at0
    lda #$13
    sta a:OBJ_HITBOX_HALF_W,x
HitBoxWidthByFrame117D_at0:
    rts

; @routine 117D:53D LandThenStateOn117D
; @run 71:C53D
; WHAT IT DOES: Falls and stops dead on landing with probe height 6; on landing steps the state on (Stage 0B's
; overlay).
; HOW: StopOnLanding and INC.
; WAITS: no.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
LandThenStateOn117D:
    lda #$06
    jsr VecStopOnLanding
    bcc LandThenStateOn117D_at0
    inc a:OBJ_STATE,x
LandThenStateOn117D_at0:
    rts

; @routine 117D:548 WalkForwardUntilNear117D
; @run 71:C548
; WHAT IT DOES: Walks by ListSpeedProbe117D (with OBJ_WORK_F as last set), then sets OBJ_WORK_F to its facing for
; the next frame; while waiting on its pattern (WaitThenStepPattern117D C clear), goes to state 3 once the player
; is less than $4E away along X (Stage 0B's overlay).
; HOW: A call, a store, a call, DistanceXToPlayer and a compare.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
WalkForwardUntilNear117D:
    jsr ListSpeedProbe117D
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_WORK_F,x
    jsr WaitThenStepPattern117D
    bcs WalkForwardUntilNear117D_at0
    jsr VecDistanceXToPlayer
    cmp #$4E
    bcs WalkForwardUntilNear117D_at0
    lda #$03
    sta a:OBJ_STATE,x
WalkForwardUntilNear117D_at0:
    rts

; @routine 117D:598 WaitThenStepPattern117D
; @run 71:C598
; WHAT IT DOES: Counts OBJ_WORK_D down, returning with C clear; once it is 0, takes the next wait from the table by
; OBJ_WORK_I, restarts the animation in state 4, substate 0 and returns with C set (Stage 0B's overlay).
; HOW: DEC, or OBJ_WORK_I's low three bits indexing the waits.
; WAITS: no.
; Entry: X the object. Exit: C set when the pattern stepped (A 4, Y the wait's index); C clear while waiting (A
; OBJ_WORK_D before the count, N and Z from the DEC); X kept.
WaitThenStepPattern117DWaits = $C5BE ; eight waits for OBJ_WORK_D: $40, $28, $30, $20, $30, $28, $40, $30
WaitThenStepPattern117D:
    lda a:OBJ_WORK_D,x
    beq WaitThenStepPattern117D_at0
    dec a:OBJ_WORK_D,x
    clc
    rts
WaitThenStepPattern117D_at0:
    lda a:OBJ_WORK_I,x
    and #$07
    tay
    lda a:WaitThenStepPattern117DWaits,y
    sta a:OBJ_WORK_D,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$04
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    sec
    rts

; @routine 117D:5C6 WalkBackUntilFar117D
; @run 71:C5C6
; WHAT IT DOES: Walks by ListSpeedProbe117D (with OBJ_WORK_F as last set), then sets OBJ_WORK_F to its facing
; flipped for the next frame; while waiting on its pattern (WaitThenStepPattern117D C clear), goes to state 2 once
; the player is $60 or more away along X (Stage 0B's overlay).
; HOW: A call, an EOR and a store, a call, DistanceXToPlayer and a compare.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
WalkBackUntilFar117D:
    jsr ListSpeedProbe117D
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_WORK_F,x
    jsr WaitThenStepPattern117D
    bcs WalkBackUntilFar117D_at0
    jsr VecDistanceXToPlayer
    cmp #$60
    bcc WalkBackUntilFar117D_at0
    lda #$02
    sta a:OBJ_STATE,x
WalkBackUntilFar117D_at0:
    rts

; @routine 117D:668 PlayC684AndStartKind32_117D
; @run 71:C668
; WHAT IT DOES: Plays the frame list at $C684; when it ends goes to state 3 (ToState3_117D), and when the frame
; changes runs StartKind32AtStep5_117D (Stage 0B's overlay).
; HOW: StepObjectFrames, then a jump or the piece.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayC684AndStartKind32_117D:
    lda #$84
    sta z:zTemp10
    lda #$C6
    sta z:zTemp11
    jsr VecStepObjectFrames
    beq ToState3_117D
    bcc PlayC684AndStartKind32_117D_at0
    jmp StartKind32AtStep5_117D
PlayC684AndStartKind32_117D_at0:
    rts

; @routine 117D:67B ToState3_117D
; @run 71:C67B
; WHAT IT DOES: Puts the object in state 3, substate 0 (Stage 0B's overlay).
; HOW: Two stores.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ToState3_117D:
    lda #$03
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts

; @routine 117D:691 StartKind32AtStep5_117D
; @run 71:C691
; WHAT IT DOES: At step 5 of the object's frame list, plays sound 6 and starts an object of kind $32 at its place
; in a free slot from $30, with its facing and the substate less 1 in OBJ_WORK_E (Stage 0B's overlay).
; HOW: A compare, SoundCommand, FindFreeSlotFrom30, StartObjectAtPlace, stores.
; WAITS: no.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
StartKind32AtStep5_117D:
    lda a:OBJ_ANIM_STEP,x
    cmp #$05
    bne StartKind32AtStep5_117D_at0
    lda #$06
    jsr VecSoundCommand
    jsr VecFindFreeSlotFrom30
    bcc StartKind32AtStep5_117D_at0
    lda #$32
    jsr VecStartObjectAtPlace
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_FACING_LEFT,y
    lda a:OBJ_SUBSTATE,x
    dec a
    sta a:OBJ_WORK_E,y
StartKind32AtStep5_117D_at0:
    rts

; @routine 117D:6B5 PlayC6C8AndStartKind32_117D
; @run 71:C6B5
; WHAT IT DOES: Plays the frame list at $C6C8; when it ends goes to state 3 (ToState3_117D), and when the frame
; changes runs StartKind32AtStep5_117D (Stage 0B's overlay).
; HOW: StepObjectFrames, then a jump or the piece.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayC6C8AndStartKind32_117D:
    lda #$C8
    sta z:zTemp10
    lda #$C6
    sta z:zTemp11
    jsr VecStepObjectFrames
    beq ToState3_117D
    bcc PlayC6C8AndStartKind32_117D_at0
    jmp StartKind32AtStep5_117D
PlayC6C8AndStartKind32_117D_at0:
    rts

; @routine 117D:6D3 PlayC6E6AndStartKind32_117D
; @run 71:C6D3
; WHAT IT DOES: Plays the frame list at $C6E6; when it ends goes to state 3 (ToState3_117D), and when the frame
; changes runs StartKind32AtStep5_117D (Stage 0B's overlay).
; HOW: StepObjectFrames, then a jump or the piece.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayC6E6AndStartKind32_117D:
    lda #$E6
    sta z:zTemp10
    lda #$C6
    sta z:zTemp11
    jsr VecStepObjectFrames
    beq ToState3_117D
    bcc PlayC6E6AndStartKind32_117D_at0
    jmp StartKind32AtStep5_117D
PlayC6E6AndStartKind32_117D_at0:
    rts

; @routine 117D:6F5 PlayC725MovingAlongX117D
; @run 71:C6F5
; WHAT IT DOES: Plays the frame list at $C725; when it ends goes to state 3 (ToState3_117D); otherwise sets the X
; speed its facing gives and, from step 2 of the list, moves along X with probe height 6, turning round at walls
; (BounceAtWalls) (Stage 0B's overlay).
; HOW: StepObjectFrames, a table read by twice OBJ_FACING_LEFT, a compare of OBJ_ANIM_STEP, BounceAtWalls.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayC725MovingAlongX117DSpeeds = $C73E ; the X speed for each facing, a word each: $FE00 facing right, $0200 facing left
PlayC725MovingAlongX117D:
    lda #$25
    sta z:zTemp10
    lda #$C7
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne PlayC725MovingAlongX117D_at0
    jmp ToState3_117D
PlayC725MovingAlongX117D_at0:
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:PlayC725MovingAlongX117DSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:PlayC725MovingAlongX117DSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:OBJ_ANIM_STEP,x
    cmp #$02
    bcc PlayC725MovingAlongX117D_at1
    lda #$06
    sta z:SpriteFlipMask
    jsr BounceAtWalls
PlayC725MovingAlongX117D_at1:
    rts

; @routine 117E:189 LeapByNextFacing117E
; @run 71:C989
; WHAT IT DOES: Gives the object a Y speed high byte of -2 and an X speed high byte by the facing of the next slot,
; and steps the state on (Stage 0B's overlay).
; HOW: A store, a table read by the next slot's OBJ_FACING_LEFT, INC.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LeapByNextFacing117ESpeeds = $C99B ; the X speed's high byte for each facing of the next slot: 2 facing right, $FE facing left
LeapByNextFacing117E:
    lda #$FE
    sta a:OBJ_VY_HI,x
    ldy a:OBJ_FACING_LEFT+1,x
    lda a:LeapByNextFacing117ESpeeds,y
    sta a:OBJ_VX_HI,x
    inc a:OBJ_STATE,x
    rts

; @routine 117E:19D FallUnlimited117E
; @run 71:C99D
; WHAT IT DOES: Adds gravity to the object's Y speed with no limit and moves it by its speed (Stage 0B's overlay).
; HOW: ApplyGravityUnlimited and ApplyVelocity.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
FallUnlimited117E:
    jsr VecApplyGravityUnlimited
    jmp VecApplyVelocity

; @routine 117E:1A3 CountFaceBreakAndAct117E
; @run 71:C9A3
; WHAT IT DOES: Counts OBJ_WORK_D up, faces the player in some states (FacePlayerInStates117E_1AF), breaks once
; dead (BreakWhenDead117E), then runs its state's routine (JumpByState117E) (Stage 0B's overlay).
; HOW: INC, two calls, a jump.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
CountFaceBreakAndAct117E:
    inc a:OBJ_WORK_D,x
    jsr FacePlayerInStates117E_1AF
    jsr BreakWhenDead117E
    jmp JumpByState117E

; @routine 117E:1D0 BreakWhenDead117E
; @run 71:C9D0
; WHAT IT DOES: An object in a state below $0B with OBJ_HIT_STATUS bit 7 set clears the slot after it, stops being
; hit-tested, restarts its animation, sets OBJ_WORK_L to $40 and goes to state $0B (Stage 0B's overlay).
; HOW: A compare of the state, a test of bit 7, ClearObject on the next slot, stores.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
BreakWhenDead117E:
    lda a:OBJ_STATE,x
    cmp #$0B
    bcs BreakWhenDead117E_at0
    lda a:OBJ_HIT_STATUS,x
    and #$80
    beq BreakWhenDead117E_at0
    inx
    jsr VecClearObject
    dex
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$40
    sta a:OBJ_WORK_L,x
    lda #$0B
    sta a:OBJ_STATE,x
BreakWhenDead117E_at0:
    rts

; @routine 117E:1F7 JumpByState117E
; @run 71:C9F7
; WHAT IT DOES: Runs the routine the table gives for the object's state (Stage 0B's overlay).
; HOW: A jump table by the state through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
JumpByState117EJumps = $CA09 ; the routine for each state 0 to $0B, a word each: $CA21, $CA4B, $CA5C, $CB1F, $CB40 (GuardThenRush117E), $CB6D (ListCheckThenRush117E), $CBE6, $CC25, $CC5E, $CCD9, $CD21, $CD95 (ShedKind9CThenClear117E)
JumpByState117E:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByState117EJumps,y
    sta z:zTemp00
    lda a:JumpByState117EJumps+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 117E:2CF SlowToPlayer117E
; @run 71:CACF
; WHAT IT DOES: When the player is less than 5 pixels away along X, sets the X speed to that many pixels and
; OBJ_WORK_H to SideOfPlayer's bit 0 flipped (Stage 0B's overlay).
; HOW: DistanceXToPlayer and a compare, stores, SideOfPlayer and an EOR.
; WAITS: no.
; Entry: X the object; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
SlowToPlayer117E:
    jsr VecDistanceXToPlayer
    cmp #$05
    bcs SlowToPlayer117E_at0
    sta a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    jsr VecSideOfPlayer
    and #$01
    eor #$01
    sta a:OBJ_WORK_H,x
SlowToPlayer117E_at0:
    rts

; @routine 117E:2EF State4Or7ByPlayerNear117E
; @run 71:CAEF
; WHAT IT DOES: When the player is less than $20 away along Y, restarts the animation with OBJ_WORK_K 1 in state 4;
; else when less than $18 away along X, restarts it with OBJ_WORK_K 2 in state 7 (Stage 0B's overlay).
; HOW: DistanceYToPlayer, DistanceXToPlayer, compares and stores.
; WAITS: no.
; Entry: X the object; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
State4Or7ByPlayerNear117E:
    jsr VecDistanceYToPlayer
    cmp #$20
    bcs State4Or7ByPlayerNear117E_at0
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$01
    sta a:OBJ_WORK_K,x
    lda #$04
    sta a:OBJ_STATE,x
    rts
State4Or7ByPlayerNear117E_at0:
    jsr VecDistanceXToPlayer
    cmp #$18
    bcs State4Or7ByPlayerNear117E_at1
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$02
    sta a:OBJ_WORK_K,x
    lda #$07
    sta a:OBJ_STATE,x
State4Or7ByPlayerNear117E_at1:
    rts

; @routine 117E:446 State8WhenWorkFEnds117E
; @run 71:CC46
; WHAT IT DOES: Counts OBJ_WORK_F down; at 0 restarts the animation, sets OBJ_WORK_I to SideOfPlayer's bit 1 (above
; the player) and goes to state 8 (Stage 0B's overlay).
; HOW: DEC, stores, SideOfPlayer and an LSR.
; WAITS: no.
; Entry: X the object; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
State8WhenWorkFEnds117E:
    dec a:OBJ_WORK_F,x
    bne State8WhenWorkFEnds117E_at0
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    jsr VecSideOfPlayer
    lsr a
    sta a:OBJ_WORK_I,x
    lda #$08
    sta a:OBJ_STATE,x
State8WhenWorkFEnds117E_at0:
    rts

; @routine 117E:595 ShedKind9CThenClear117E
; @run 71:CD95
; @stop CDBC
; WHAT IT DOES: Sets sprite attribute $8F, plays the frame list at $CDBC and counts OBJ_WORK_L down, clearing the
; object at 0; when the count matches one of eight values runs StartKind9CByIndex117E (Stage 0B's overlay).
; HOW: A store, StepObjectFrames, DEC, ClearObject, a search of the counts by Y.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ShedKind9CThenClear117ECounts = $CDF6 ; the eight counts: $3F, $38, $30, $28, $20, $18, $10, $08
ShedKind9CThenClear117E:
    lda #$8F
    sta a:OBJ_SPRITE_ATTR,x
    lda #$BC
    sta z:zTemp10
    lda #$CD
    sta z:zTemp11
    jsr VecStepObjectFrames
    dec a:OBJ_WORK_L,x
    bne ShedKind9CThenClear117E_at0
    jmp VecClearObject
ShedKind9CThenClear117E_at0:
    cly
ShedKind9CThenClear117E_at1:
    lda a:OBJ_WORK_L,x
    cmp a:ShedKind9CThenClear117ECounts,y
    beq StartKind9CByIndex117E
    iny
    cpy #$08
    bcc ShedKind9CThenClear117E_at1
    rts

; @routine 117E:5CB StartKind9CByIndex117E
; @run 71:CDCB
; WHAT IT DOES: Starts an object of kind $9C at the object's place in a free slot from $30, plays sound $15, gives
; the new object the X and Y speed high bytes of the pair for index Y and moves it once by its speed (Stage 0B's
; overlay).
; HOW: FindFreeSlotFrom30, StartObjectAtPlace, SoundCommand, a table read by twice the index, ApplyVelocity with X
; and Y swapped; X kept in zClimbStepBefore, the index in zBurstCount.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
StartKind9CByIndex117ESpeeds = $CDFE ; the X then Y speed high byte for each of the eight counts, two bytes each, e.g. $F8 $FC for the first
StartKind9CByIndex117E:
    stx z:zClimbStepBefore
    sty z:zBurstCount
    jsr VecFindFreeSlotFrom30
    bcc StartKind9CByIndex117E_at0
    lda #$9C
    jsr VecStartObjectAtPlace
    lda #$15
    jsr VecSoundCommand
    lda z:zBurstCount
    asl a
    tax
    lda a:StartKind9CByIndex117ESpeeds,x
    sta a:OBJ_VX_HI,y
    lda a:StartKind9CByIndex117ESpeeds+1,x
    sta a:OBJ_VY_HI,y
    sxy
    jsr VecApplyVelocity
    sxy
    ldx z:zClimbStepBefore
StartKind9CByIndex117E_at0:
    rts

; @routine 117E:724 CrossScreenOnWave117E
; @run 71:CF24
; WHAT IT DOES: In state 0 starts the object from its record at Y $C0 (OBJ_START_ARG not 0) or the player's Y plus
; $0C, and by the player's X and facing either at X $FFF0 facing left with X speed $0110 or at X $0110 with X speed
; $FEF0; when PlayerDistanceSum's low two bits are 0 also sets OBJ_WORK_C $21, OBJ_WORK_F 1 and sprite attribute
; $8C. After that plays the frame list at $CFF2 (2 added to a new frame while moving up), moves along X and along Y
; by $0240 scaled by the cosine of OBJ_WORK_D, and adds $0280 to OBJ_WORK_D-E (Stage 0B's overlay).
; HOW: LoadObjectRecord, reads of slot 0's Y, X and facing with compares of X against $78 and $88,
; PlayerDistanceSum; then StepObjectFrames, ApplyVelocityX, ScaleByCosine, ApplyVelocityY and a 16-bit add.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
CrossScreenOnWave117E:
    lda a:OBJ_STATE,x
    bne CrossScreenOnWave117E_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    beq CrossScreenOnWave117E_at1
    stz a:OBJ_Y_HI,x
    lda #$C0
    sta a:OBJ_Y_LO,x
    bra CrossScreenOnWave117E_at2
CrossScreenOnWave117E_at1:
    lda a:OBJ_Y_LO
    clc
    adc #$0C
    sta a:OBJ_Y_LO,x
    lda a:OBJ_Y_HI
    adc #$00
    sta a:OBJ_Y_HI,x
CrossScreenOnWave117E_at2:
    lda a:OBJ_X_LO
    cmp #$78
    bcc CrossScreenOnWave117E_at3
    cmp #$88
    bcs CrossScreenOnWave117E_at4
    lda a:OBJ_FACING_LEFT
    beq CrossScreenOnWave117E_at3
CrossScreenOnWave117E_at4:
    lda #$01
    sta a:OBJ_FACING_LEFT,x
    lda #$FF
    sta a:OBJ_X_HI,x
    lda #$F0
    sta a:OBJ_X_LO,x
    lda #$01
    sta a:OBJ_VX_HI,x
    lda #$10
    sta a:OBJ_VX_LO,x
    bra CrossScreenOnWave117E_at5
CrossScreenOnWave117E_at3:
    lda #$01
    sta a:OBJ_X_HI,x
    lda #$10
    sta a:OBJ_X_LO,x
    lda #$FE
    sta a:OBJ_VX_HI,x
    lda #$F0
    sta a:OBJ_VX_LO,x
CrossScreenOnWave117E_at5:
    jsr VecPlayerDistanceSum
    and #$03
    bne CrossScreenOnWave117E_at6
    lda #$21
    sta a:OBJ_WORK_C,x
    lda #$01
    sta a:OBJ_WORK_F,x
    lda #$8C
    sta a:OBJ_SPRITE_ATTR,x
CrossScreenOnWave117E_at6:
    rts
CrossScreenOnWave117E_at0:
    lda #$CF
    sta z:zTemp11
    lda #$F2
    sta z:zTemp10
    jsr VecStepObjectFrames
    bcc CrossScreenOnWave117E_at7
    lda a:OBJ_VY_HI,x
    bpl CrossScreenOnWave117E_at7
    lda a:OBJ_FRAME,x
    clc
    adc #$02
    sta a:OBJ_FRAME,x
CrossScreenOnWave117E_at7:
    jsr VecApplyVelocityX
    lda #$40
    sta z:zTemp00
    lda #$02
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecScaleByCosine
    lda z:zPlaneRowsLeft
    sta a:OBJ_VY_HI,x
    lda z:SpriteFlipMask
    sta a:OBJ_VY_LO,x
    jsr VecApplyVelocityY
    lda a:OBJ_WORK_F,x
    asl a
    tay
    lda a:OBJ_WORK_E,x
    clc
    adc #$80
    sta a:OBJ_WORK_E,x
    lda a:OBJ_WORK_D,x
    adc #$02
    sta a:OBJ_WORK_D,x
    rts

; @routine 117F:152 StartFromRecord117F
; @run 71:D152
; WHAT IT DOES: Starts the object from its record (Stage 0B's overlay).
; HOW: LoadObjectRecord.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartFromRecord117F:
    jsr VecLoadObjectRecord
    rts

; @routine 117F:266 ActByStateThenHoldPrevious117F
; @run 71:D266
; WHAT IT DOES: Counts OBJ_WORK_I up, faces the player in some states (FacePlayerInStates117F_296), goes to state 5
; once dead (State5WhenDead117F), takes its frame's hit box (HitBoxByFrameRow117F), runs its state's routine
; (JumpByStateTable117F278) and then HoldPreviousWhileHealth17_117F (Stage 0B's overlay).
; HOW: INC, four calls, a jump.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
ActByStateThenHoldPrevious117F:
    inc a:OBJ_WORK_I,x
    jsr FacePlayerInStates117F_296
    jsr State5WhenDead117F
    jsr HitBoxByFrameRow117F
    jsr JumpByStateTable117F278
    jmp HoldPreviousWhileHealth17_117F

; @routine 117F:2B7 State5WhenDead117F
; @run 71:D2B7
; WHAT IT DOES: An object in a state below 5 with OBJ_HIT_STATUS bit 7 set restarts its animation in state 5,
; substate 0 (Stage 0B's overlay).
; HOW: A compare of the state, a test of bit 7, stores.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
State5WhenDead117F:
    lda a:OBJ_STATE,x
    cmp #$05
    bcs State5WhenDead117F_at0
    lda a:OBJ_HIT_STATUS,x
    and #$80
    beq State5WhenDead117F_at0
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$05
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
State5WhenDead117F_at0:
    rts

; @routine 117F:328 HoldPreviousWhileHealth17_117F
; @run 71:D328
; WHAT IT DOES: With OBJ_WORK_J 0: while its health is $17 or more, puts the slot before it at its place with its
; facing and sprite attribute and moves that slot once by the X and Y speed high bytes the table gives by its frame
; less 2 (X turned round when facing left); once its health is below $17, steps that slot's state on, sets
; OBJ_WORK_J to 1 and clears bits 0 and 1 of its OBJ_PACE (Stage 0B's overlay).
; HOW: A compare of OBJ_HEALTH, INC, an AND, CopyObjectPlace, a table read by twice the frame less 2,
; NegateVelocityX and ApplyVelocity with X and Y swapped.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
HoldPreviousWhileHealth17_117FOffsets = $D810 ; the X then Y speed high byte for each frame from 2, two bytes each, e.g. $F2 5 for frame 2, $FE 7 for frame 3
HoldPreviousWhileHealth17_117F:
    lda a:OBJ_WORK_J,x
    bne HoldPreviousWhileHealth17_117F_at0
    lda a:OBJ_HEALTH,x
    cmp #$17
    bcs HoldPreviousWhileHealth17_117F_at1
    inc a:OBJ_STATE-1,x
    inc a:OBJ_WORK_J,x
    lda a:OBJ_PACE,x
    and #$FC
    sta a:OBJ_PACE,x
    rts
HoldPreviousWhileHealth17_117F_at1:
    txa
    tay
    dey
    jsr VecCopyObjectPlace
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_FACING_LEFT,y
    lda a:OBJ_SPRITE_ATTR,x
    sta a:OBJ_SPRITE_ATTR,y
    phx
    lda a:OBJ_FRAME,x
    sec
    sbc #$02
    asl a
    tax
    lda a:HoldPreviousWhileHealth17_117FOffsets,x
    sta a:OBJ_VX_HI,y
    lda a:HoldPreviousWhileHealth17_117FOffsets+1,x
    sta a:OBJ_VY_HI,y
    plx
    sxy
    lda a:OBJ_FACING_LEFT,x
    beq HoldPreviousWhileHealth17_117F_at2
    jsr VecNegateVelocityX
HoldPreviousWhileHealth17_117F_at2:
    jsr VecApplyVelocity
    sxy
HoldPreviousWhileHealth17_117F_at0:
    rts

; @routine 117F:3BE LockScrollAtScreen3_117F
; @run 71:D3BE
; WHAT IT DOES: Once ScrollXHiScreen is 3, sets the scroll's start along X (ScrollXMinHi) to 3, OBJ_WORK_D to $60
; and HitAttackFlags to 2, and steps the substate on (Stage 0B's overlay).
; HOW: A compare, stores, INC.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LockScrollAtScreen3_117F:
    lda a:ScrollXHiScreen
    cmp #$03
    bne LockScrollAtScreen3_117F_at0
    lda #$03
    sta a:ScrollXMinHi
    lda #$60
    sta a:OBJ_WORK_D,x
    lda #$02
    sta a:HitAttackFlags
    inc a:OBJ_SUBSTATE,x
LockScrollAtScreen3_117F_at0:
    rts

; @routine 117F:6AB PlayD6D2ShedKind9E117F
; @run 71:D6AB
; WHAT IT DOES: Sets sprite attribute $10 and plays the frame list at $D6D2; while it runs counts OBJ_WORK_D down
; and starts its $9E objects on their counts (StartKind9EOnCount117F); when it ends clears the object with
; OBJ_START_ARG not 0, or else sets frame 0 and steps the substate on (Stage 0B's overlay).
; HOW: A store, StepObjectFrames, DEC and a jump, or ClearObject, or stores.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
PlayD6D2ShedKind9E117F:
    lda #$10
    sta a:OBJ_SPRITE_ATTR,x
    lda #$D2
    sta z:zTemp10
    lda #$D6
    sta z:zTemp11
    jsr VecStepObjectFrames
    beq PlayD6D2ShedKind9E117F_at0
    dec a:OBJ_WORK_D,x
    jmp StartKind9EOnCount117F
PlayD6D2ShedKind9E117F_at0:
    lda a:OBJ_START_ARG,x
    beq PlayD6D2ShedKind9E117F_at1
    jmp VecClearObject
PlayD6D2ShedKind9E117F_at1:
    stz a:OBJ_FRAME,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 117F:6DD StartKind9EOnCount117F
; @run 71:D6DD
; WHAT IT DOES: When OBJ_WORK_D matches one of eight counts, starts an object of kind $9E at the object's place in
; a free slot from $30, plays sound $18, gives the new object the X and Y speed high bytes of that count's pair and
; moves it once by its speed (Stage 0B's overlay).
; HOW: A search of the counts by Y, FindFreeSlotFrom30, StartObjectAtPlace, SoundCommand, a table read by twice the
; index, ApplyVelocity with X and Y swapped; X kept in zClimbStepBefore, the index in zBurstCount.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartKind9EOnCount117FCounts = $D717 ; the eight counts: $3F, $38, $30, $28, $20, $18, $10, $08
StartKind9EOnCount117FSpeeds = $D71F ; the X then Y speed high byte for each count, two bytes each, e.g. $F8 4 for $3F
StartKind9EOnCount117F:
    cly
StartKind9EOnCount117F_at1:
    lda a:OBJ_WORK_D,x
    cmp a:StartKind9EOnCount117FCounts,y
    beq StartKind9EOnCount117F_at0
    iny
    cpy #$08
    bcc StartKind9EOnCount117F_at1
    rts
StartKind9EOnCount117F_at0:
    stx z:zClimbStepBefore
    sty z:zBurstCount
    jsr VecFindFreeSlotFrom30
    bcc StartKind9EOnCount117F_at2
    lda #$9E
    jsr VecStartObjectAtPlace
    lda #$18
    jsr VecSoundCommand
    lda z:zBurstCount
    asl a
    tax
    lda a:StartKind9EOnCount117FSpeeds,x
    sta a:OBJ_VX_HI,y
    lda a:StartKind9EOnCount117FSpeeds+1,x
    sta a:OBJ_VY_HI,y
    sxy
    jsr VecApplyVelocity
    sxy
    ldx z:zClimbStepBefore
StartKind9EOnCount117F_at2:
    rts

; @routine 117F:764 StartOffsetByFacing117F
; @run 71:D764
; @stop D77E
; WHAT IT DOES: In state 0 starts the object from its record, sets its X speed's high byte by its facing and its Y
; speed's high byte to $1B, and moves it once by its speed; in any other state runs PlayD7B2HitBoxByFrame117F
; (Stage 0B's overlay).
; HOW: LoadObjectRecord, a table read by OBJ_FACING_LEFT, a store, ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartOffsetByFacing117FSpeeds = $D77E ; the X speed's high byte for each facing: $E0 facing right, $20 facing left
StartOffsetByFacing117F:
    lda a:OBJ_STATE,x
    bne PlayD7B2HitBoxByFrame117F
    jsr VecLoadObjectRecord
    ldy a:OBJ_FACING_LEFT,x
    lda a:StartOffsetByFacing117FSpeeds,y
    sta a:OBJ_VX_HI,x
    lda #$1B
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts

; @routine 117F:780 PlayD7B2HitBoxByFrame117F
; @run 71:D780
; WHAT IT DOES: Plays the frame list at $D7B2, clearing the object when it ends; otherwise gives it the hit box
; offsets and half sizes of the record its frame less $2C picks (Stage 0B's overlay).
; HOW: StepObjectFrames, ClearObject, four table reads by four times the frame less $2C.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
PlayD7B2HitBoxByFrame117FBoxes = $D966 ; for each frame from $2C to $33, four bytes: OBJ_HITBOX_DX, OBJ_HITBOX_DY, OBJ_HITBOX_HALF_W, OBJ_HITBOX_HALF_H, e.g. 0 4 4 4 for $2C, $EF 4 $0B 4 for $2D
PlayD7B2HitBoxByFrame117F:
    lda #$B2
    sta z:zTemp10
    lda #$D7
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne PlayD7B2HitBoxByFrame117F_at0
    jmp VecClearObject
PlayD7B2HitBoxByFrame117F_at0:
    lda a:OBJ_FRAME,x
    sec
    sbc #$2C
    asl a
    asl a
    tay
    lda a:PlayD7B2HitBoxByFrame117FBoxes,y
    sta a:OBJ_HITBOX_DX,x
    lda a:PlayD7B2HitBoxByFrame117FBoxes+1,y
    sta a:OBJ_HITBOX_DY,x
    lda a:PlayD7B2HitBoxByFrame117FBoxes+2,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:PlayD7B2HitBoxByFrame117FBoxes+3,y
    sta a:OBJ_HITBOX_HALF_H,x
    rts

; @routine 117F:7DF LeapByFacing117F
; @run 71:D7DF
; @stop D806
; WHAT IT DOES: In substate 0 sets the X speed its facing gives and the Y speed's high byte to -2, clears bit 1 of
; OBJ_LOOP_FLAGS (so it can be cleared far off screen) and steps the substate on; in any other substate runs
; FallUnderGravity1180 (Stage 0B's overlay).
; HOW: A table read by twice OBJ_FACING_LEFT, stores, an AND, INC.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LeapByFacing117FSpeeds = $D806 ; the X speed for each facing, a word each: $0180 facing right, $FE80 facing left
LeapByFacing117F:
    lda a:OBJ_SUBSTATE,x
    bne FallUnderGravity1180
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:LeapByFacing117FSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:LeapByFacing117FSpeeds,y
    sta a:OBJ_VX_LO,x
    lda #$FE
    sta a:OBJ_VY_HI,x
    lda a:OBJ_LOOP_FLAGS,x
    and #$FD
    sta a:OBJ_LOOP_FLAGS,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 1180:00A FallUnderGravity1180
; @run 71:D80A
; WHAT IT DOES: Adds gravity to the object's Y speed and moves it by its speed (Stage 0B's overlay).
; HOW: ApplyGravity and ApplyVelocity.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
FallUnderGravity1180:
    jsr VecApplyGravity
    jmp VecApplyVelocity

; @routine 1180:18E FrameByStartArg1180
; @run 71:D98E
; WHAT IT DOES: In state 0 starts the object from its record with frame OBJ_START_ARG and sprite set 6 (Stage 0B's
; overlay).
; HOW: LoadObjectRecord and stores.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FrameByStartArg1180:
    lda a:OBJ_STATE,x
    bne FrameByStartArg1180_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
FrameByStartArg1180_at0:
    rts
