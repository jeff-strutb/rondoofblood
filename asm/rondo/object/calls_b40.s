; @routine 088D:18D ScatterFromWork088D
; @run 71:C18D
; @stop C1E7
; WHAT IT DOES: Takes the place of the object in OBJ_WORK_D, steps at random, then random speeds; state on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ScatterFromWork088DSpeedsX = $C1E7 ; random vx
ScatterFromWork088DSpeedsY = $C1EF ; random vy
ScatterFromWork088D:
    ldy a:OBJ_WORK_D,x
    sxy
    jsr VecCopyObjectPlace
    sxy
    jsr VecNextRandom
    and #$1F
    sec
    sbc #$10
    sta a:OBJ_VX_HI,x
    jsr VecNextRandom
    and #$1F
    sec
    sbc #$18
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    jsr VecNextRandom
    and #$03
    inc a
    sta a:OBJ_WORK_E,x
    jsr VecNextRandom
    and #$03
    asl a
    tay
    lda a:ScatterFromWork088DSpeedsX+1,y
    sta a:OBJ_VX_HI,x
    lda a:ScatterFromWork088DSpeedsX,y
    sta a:OBJ_VX_LO,x
    jsr VecNextRandom
    and #$03
    asl a
    tay
    lda a:ScatterFromWork088DSpeedsY+1,y
    sta a:OBJ_VY_HI,x
    lda a:ScatterFromWork088DSpeedsY,y
    sta a:OBJ_VY_LO,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_STATE,x
    rts

; @routine 09EB:465 RideWaterThrowing09EB
; @run 70:B465
; @stop B4AB
; WHAT IT DOES: Rides the water, pushing no more, throwing and spawning; below the screen starts kind $31 in slot $11 and goes.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
RideWaterThrowing09EB:
    lda #$8D
    sta a:OBJ_SPRITE_ATTR,x
    lda #$1C
    sta z:zTemp10
    lda #$B3
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda #$20
    sta z:zTemp08
    lda #$2C
    sta z:zTemp09
    jsr ContactWithPlayer
    lda z:zPlayerPush
    and #$F9
    sta z:zPlayerPush
    jsr PickWaterLevel
    jsr ThrowOnCounts09EB
    jsr SpawnEveryFew09EB_3C4
    jsr VecApplyVelocityY
    lda a:OBJ_Y_HI,x
    beq RideWaterThrowing09EB_at0
    ldy #$11
    jsr VecClearObjectInY
    lda #$31
    jsr VecStartObjectAtPlace
    stz a:LevelYHi
    stz a:RasterWaterWanted
    jsr VecClearObject
RideWaterThrowing09EB_at0:
    rts

; @routine 0CAC:19C AimUpUntilTop0CAC
; @run 70:B99C
; @stop B9DF
; WHAT IT DOES: Flies up above the player; at the top stops with sound $BE and substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
AimUpUntilTop0CAC:
    lda a:OBJ_X_HI
    sta z:zTemp09
    lda a:OBJ_X_LO
    sta z:zTemp08
    stz z:zTemp0B
    lda #$20
    sta z:zTemp0A
    jsr VecAngleToPoint
    pha
    stz z:zTemp00
    lda #$03
    sta z:zTemp01
    pla
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_Y_LO,x
    cmp #$28
    bcs AimUpUntilTop0CAC_at0
    lda #$BE
    jsr VecSoundCommand
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    inc a:OBJ_SUBSTATE,x
AimUpUntilTop0CAC_at0:
    rts

; @routine 0E0C:381 LoadRandomFall0E0C
; @run 70:BB81
; @stop BBC0
; WHAT IT DOES: Loads above the screen with a random X speed, frame and box.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
LoadRandomFall0E0CLooks = $BBC0 ; frame and box size by chance
LoadRandomFall0E0CSpeeds = $BBC8 ; random vx
LoadRandomFall0E0C:
    lda a:OBJ_STATE,x
    bne FallUntilFloor0E0C
    jsr VecLoadObjectRecord
    stz a:OBJ_X_HI,x
    lda #$FF
    sta a:OBJ_Y_HI,x
    lda #$F0
    sta a:OBJ_Y_LO,x
    jsr VecNextRandom
    and #$0F
    asl a
    tay
    lda a:LoadRandomFall0E0CSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:LoadRandomFall0E0CSpeeds,y
    sta a:OBJ_VX_LO,x
    jsr VecNextRandom
    and #$03
    asl a
    tay
    lda a:LoadRandomFall0E0CLooks,y
    sta a:OBJ_FRAME,x
    lda a:LoadRandomFall0E0CLooks+1,y
    sta a:OBJ_HITBOX_HALF_W,x
    sta a:OBJ_HITBOX_HALF_H,x
    rts

; @routine 0E0C:3E8 FallUntilFloor0E0C
; @run 70:BBE8
; @stop BC12
; WHAT IT DOES: Falls; on the floor becomes kind $9B.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
FallUntilFloor0E0C:
    lda a:OBJ_VY_LO,x
    clc
    adc #$20
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    lda #$06
    sta z:zProduct1
    lda #$09
    jsr VecProbeTerrain
    and #$01
    beq FallUntilFloor0E0C_at0
    lda #$9B
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
FallUntilFloor0E0C_at0:
    rts

; @routine 101D:18F HomeForAWhile101D
; @run 71:C18F
; @stop C203
; WHAT IT DOES: Heads for a point beside the player, speeding up, for 96 frames, then the state back.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
HomeForAWhile101DOffsets = $C203 ; X offset word by argument
HomeForAWhile101D:
    lda a:OBJ_SUBSTATE,x
    bne HomeForAWhile101D_at0
    jsr VecAngleToPlayer
    sta a:OBJ_WORK_D,x
    lda #$01
    sta a:OBJ_WORK_E,x
    stz a:OBJ_WORK_F,x
    lda #$60
    sta a:OBJ_WORK_J,x
    inc a:OBJ_SUBSTATE,x
    rts
HomeForAWhile101D_at0:
    lda a:OBJ_WORK_F,x
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_START_ARG,x
    and #$01
    asl a
    tay
    lda a:HomeForAWhile101DOffsets,y
    sta z:zTemp08
    lda a:HomeForAWhile101DOffsets+1,y
    sta z:zTemp09
    lda #$10
    sta z:zTemp0A
    stz z:zTemp0B
    jsr VecAngleToPlayerOffset
    sta z:zTemp02
    lda #$01
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    sta a:OBJ_WORK_D,x
    lda a:OBJ_WORK_F,x
    clc
    adc #$06
    sta a:OBJ_WORK_F,x
    lda a:OBJ_WORK_E,x
    adc #$00
    sta a:OBJ_WORK_E,x
    dec a:OBJ_WORK_J,x
    bne HomeForAWhile101D_at1
    dec a:OBJ_STATE,x
HomeForAWhile101D_at1:
    rts

; @routine 101D:207 FallShedByArg101D
; @run 71:C207
; @stop C285
; WHAT IT DOES: Falls (or rises with OBJ_WORK_N) shedding pieces by argument; off screen it is cleared.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
FallShedByArg101D:
    lda a:OBJ_SPRITE_ATTR,x
    ora #$10
    sta a:OBJ_SPRITE_ATTR,x
    lda a:OBJ_Y_HI,x
    beq FallShedByArg101D_at0
    lda a:OBJ_START_ARG,x
    bne FallShedByArg101D_at1
    lda #$06
    sta a:ScrollXMaxHi
FallShedByArg101D_at1:
    jmp VecClearObject
FallShedByArg101D_at0:
    lda a:OBJ_WORK_N,x
    bne FallShedByArg101D_at2
    lda a:OBJ_VY_LO,x
    clc
    adc #$20
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    lda z:zWaveCounter
    and #$03
    sta z:zTemp00
    lda a:OBJ_START_ARG,x
    and #$03
    cmp z:zTemp00
    bne FallShedByArg101D_at3
    jsr VecFindFreeSlotFrom30
    bcc FallShedByArg101D_at3
    lda a:OBJ_START_ARG,x
    beq FallShedByArg101D_at4
    lda #$9B
    jsr VecStartObjectAtPlace
    bra FallShedByArg101D_at5
FallShedByArg101D_at4:
    lda #$9C
    jsr VecStartObjectAtPlace
FallShedByArg101D_at5:
    jsr VecNextRandom
    and #$0F
    sec
    sbc #$08
    sta a:OBJ_VX_HI,y
    sxy
    jsr VecApplyVelocityX
    sxy
FallShedByArg101D_at3:
    rts
FallShedByArg101D_at2:
    lda a:OBJ_VY_LO,x
    sec
    sbc #$20
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    sbc #$00
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    rts

; @routine 101F:6AD SpillThenEnd101F
; @run 71:D6AD
; @stop D6F7
; WHAT IT DOES: Spills kind $9B pieces until OBJ_WORK_D runs out; then a script, the event recorded, the doors released.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
SpillThenEnd101F:
    dec a:OBJ_WORK_D,x
    beq SpillThenEnd101F_at0
    tst #$07,z:zWaveCounter
    bne SpillThenEnd101F_at1
    lda #$15
    jsr VecSoundCommand
SpillThenEnd101F_at1:
    jsr VecFindFreeSlotFrom30
    bcc SpillThenEnd101F_at2
    lda #$9B
    jsr VecStartObjectAtPlace
    jsr VecNextRandom
    and #$3F
    sec
    sbc #$20
    sta a:OBJ_VY_HI,y
    jsr VecNextRandom
    and #$0F
    clc
    adc #$E8
    sta a:OBJ_VX_HI,y
    sxy
    jsr VecApplyVelocityY
    jsr VecApplyVelocityX
    sxy
SpillThenEnd101F_at2:
    rts
SpillThenEnd101F_at0:
    phx
    lda #$81
    ldx #$05
    jsr VecStartScriptSlotKind1
    plx
    jsr VecRecordObjectEvent
    stz a:StageDoorHeld
    jmp VecClearObject

; @routine 10CD:23E LoadArcBySlot10CD
; @run 71:C23E
; @stop C275
; WHAT IT DOES: Loads a first step and heading by slot; speed 3.0.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
LoadArcBySlot10CDArcs = $C275 ; first speed and heading by slot
LoadArcBySlot10CD:
    lda a:OBJ_STATE,x
    bne HomeArc10CD
    jsr VecLoadObjectRecord
    txa
    sec
    sbc #$13
    asl a
    asl a
    tay
    lda a:LoadArcBySlot10CDArcs,y
    sta a:OBJ_VX_HI,x
    lda a:LoadArcBySlot10CDArcs+1,y
    sta a:OBJ_VY_HI,x
    lda a:LoadArcBySlot10CDArcs+2,y
    sta a:OBJ_WORK_D,x
    lda a:OBJ_FACING_LEFT,x
    beq LoadArcBySlot10CD_at0
    jsr VecNegateVelocityX
LoadArcBySlot10CD_at0:
    jsr VecApplyVelocity
    lda #$03
    sta a:OBJ_WORK_E,x
    lda #$00
    sta a:OBJ_WORK_F,x
    rts

; @routine 10CD:28D HomeArc10CD
; @run 71:C28D
; @stop C314
; WHAT IT DOES: Flies on its heading turning to the player, speeding up to 3.75 while on target, else slowing to 0.5.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
HomeArc10CD:
    lda #$14
    sta z:zTemp10
    lda #$C3
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_WORK_F,x
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    jsr VecAngleToPlayer
    sta z:zTemp02
    lda #$04
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$FC
    sta a:OBJ_WORK_D,x
    sec
    sbc z:zTemp02
    clc
    adc #$08
    cmp #$10
    bcs HomeArc10CD_at0
    lda a:OBJ_WORK_E,x
    cmp #$03
    bcc HomeArc10CD_at1
    lda a:OBJ_WORK_F,x
    cmp #$C0
    bcc HomeArc10CD_at1
    lda #$03
    sta a:OBJ_WORK_E,x
    lda #$C0
    sta a:OBJ_WORK_F,x
    rts
HomeArc10CD_at1:
    lda a:OBJ_WORK_F,x
    clc
    adc #$10
    sta a:OBJ_WORK_F,x
    lda a:OBJ_WORK_E,x
    adc #$00
    sta a:OBJ_WORK_E,x
HomeArc10CD_at3:
    rts
HomeArc10CD_at0:
    lda a:OBJ_WORK_E,x
    bne HomeArc10CD_at2
    lda a:OBJ_WORK_F,x
    cmp #$50
    bcc HomeArc10CD_at3
HomeArc10CD_at2:
    lda a:OBJ_WORK_F,x
    sec
    sbc #$10
    sta a:OBJ_WORK_F,x
    lda a:OBJ_WORK_E,x
    sbc #$00
    sta a:OBJ_WORK_E,x
    rts

; @routine 117B:0D2 LoadCarrier117B
; @run 70:B0D2
; @stop B112
; WHAT IT DOES: Rises to the line; once loaded keeps its level place and range by argument.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
LoadCarrier117BRanges = $B112 ; range word by argument
LoadCarrier117B:
    jsr RiseToLine117B
    lda a:OBJ_STATE,x
    bne RunCarrier117B
    jsr VecLoadObjectRecord
    lda #$FF
    sta a:OBJ_VX_HI,x
    lda #$60
    sta a:OBJ_VX_LO,x
    lda a:OBJ_X_LO,x
    clc
    adc a:ScrollXLo
    sta a:OBJ_WORK_K,x
    lda a:OBJ_X_HI,x
    adc a:ScrollXHiScreen
    sta a:OBJ_WORK_J,x
    lda a:OBJ_Y_LO,x
    sta a:OBJ_WORK_E,x
    lda a:OBJ_START_ARG,x
    asl a
    tay
    lda a:LoadCarrier117BRanges,y
    sta a:OBJ_WORK_H,x
    lda a:LoadCarrier117BRanges+1,y
    sta a:OBJ_WORK_G,x
    rts

; @routine 117B:132 RunCarrier117B
; @run 70:B132
; @stop B14A
; WHAT IT DOES: The carrier's frame, with a second step when far off screen.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
RunCarrier117B:
    jsr PlaceAtLevelWhenCount117B
    jsr CarrierPlatform117B
    jsr SpeedXTowardTarget117B
    jsr PaceBackAndForth117B
    jsr FarOffScreenX117B
    bcc RunCarrier117B_at0
    jsr SpeedXTowardTarget117B
    jsr PaceBackAndForth117B
RunCarrier117B_at0:
    rts

; @routine 117D:097 WalkByList117D
; @run 71:C097
; @stop C0CF
; WHAT IT DOES: Plays the list at $C0D1; on its steps walks by OBJ_WORK_E and probes ahead; at its end state 3.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
WalkByList117DSpeeds = $C0CF ; vx_hi by direction
WalkByList117D:
    stz a:OBJ_WORK_I,x
    lda #$C0
    sta z:zTemp11
    lda #$D1
    sta z:zTemp10
    jsr VecStepObjectFrames
    beq WalkByList117D_at0
    bcc WalkByList117D_at1
    lda a:OBJ_FRAME,x
    cmp #$2D
    bne WalkByList117D_at2
    lda #$46
    jsr VecSoundCommand
WalkByList117D_at2:
    ldy a:OBJ_WORK_E,x
    lda a:WalkByList117DSpeeds,y
    sta a:OBJ_VX_HI,x
    jsr ProbeHeight12Tail117C
    bcs DropOnFrame117D
    rts
WalkByList117D_at0:
    lda #$01
    sta a:OBJ_WORK_I,x
    lda #$03
    sta a:OBJ_STATE,x
WalkByList117D_at1:
    rts

; @routine 117D:0E4 DropOnFrame117D
; @run 71:C0E4
; @stop C102
; WHAT IT DOES: From frame $2D starts a kind $2E piece with the facing and frame.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
DropOnFrame117D:
    lda a:OBJ_FRAME,x
    cmp #$2D
    bcc DropOnFrame117D_at0
    jsr VecFindFreeSlotFrom30
    bcc DropOnFrame117D_at0
    lda #$2E
    jsr VecStartObjectAtPlace
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_FACING_LEFT,y
    lda a:OBJ_FRAME,x
    sta a:OBJ_WORK_D,y
DropOnFrame117D_at0:
    rts

; @routine 117D:742 ThrowAndRise117D
; @run 71:C742
; @stop C782
; WHAT IT DOES: Throws on its counts and hops higher step by step on frame $5C; cleared after OBJ_WORK_D frames.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ThrowAndRise117DHops = $C782 ; vy word by step
ThrowAndRise117D:
    lda #$C7
    sta z:zTemp11
    lda #$90
    sta z:zTemp10
    jsr VecStepObjectFrames
    dec a:OBJ_WORK_D,x
    bne ThrowAndRise117D_at0
    jmp VecClearObject
ThrowAndRise117D_at0:
    jsr ThrowOnCounts117D
    lda #$06
    jsr VecStopOnLanding
    bcc ThrowAndRise117D_at1
    lda a:OBJ_FRAME,x
    cmp #$5C
    bne ThrowAndRise117D_at1
    lda a:OBJ_WORK_H,x
    asl a
    tay
    lda a:ThrowAndRise117DHops+1,y
    sta a:OBJ_VY_HI,x
    lda a:ThrowAndRise117DHops,y
    sta a:OBJ_VY_LO,x
    lda a:OBJ_WORK_H,x
    cmp #$06
    beq ThrowAndRise117D_at1
    inc a:OBJ_WORK_H,x
ThrowAndRise117D_at1:
    rts

; @routine 117F:0CF HomeBobbing117F
; @run 71:D0CF
; @stop D128
; WHAT IT DOES: Heads for the point 32 above the player with a speed that swells and falls.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
HomeBobbing117F:
    lda #$28
    sta z:zTemp10
    lda #$D1
    sta z:zTemp11
    jsr VecStepObjectFrames
    stz z:zTemp08
    stz z:zTemp09
    lda #$E0
    sta z:zTemp0A
    lda #$FF
    sta z:zTemp0B
    jsr VecAngleToPlayerOffset
    sta z:zTemp02
    lda #$01
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    sta a:OBJ_WORK_D,x
    lda #$C0
    sta z:zTemp00
    lda #$00
    sta z:zTemp01
    lda a:OBJ_WORK_H,x
    jsr VecScaleByCosine
    lda a:OBJ_WORK_H,x
    clc
    adc #$02
    sta a:OBJ_WORK_H,x
    lda z:zProduct1
    clc
    adc #$40
    sta z:zTemp00
    lda z:zProduct2
    adc #$01
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    rts

; @routine 12DB:33C ThrowWhileCounting12DB
; @run 70:B33C
; @stop B387
; WHAT IT DOES: Throws kind $9E pieces on its counts; at the end draws tile script 7 and is cleared.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ThrowWhileCounting12DBCounts = $B387 ; counts that throw
ThrowWhileCounting12DBSpeeds = $B38F ; vx_hi, vy_hi by entry
ThrowWhileCounting12DB:
    dec a:OBJ_WORK_E,x
    bne ThrowWhileCounting12DB_at0
    lda #$07
    cly
    jsr VecDrawTileScript
    jsr VecClearObject
    rts
ThrowWhileCounting12DB_at0:
    cly
ThrowWhileCounting12DB_at2:
    lda a:OBJ_WORK_E,x
    and #$3F
    cmp a:ThrowWhileCounting12DBCounts,y
    beq ThrowWhileCounting12DB_at1
    iny
    cpy #$08
    bcc ThrowWhileCounting12DB_at2
    rts
ThrowWhileCounting12DB_at1:
    stx z:zRichterObject
    sty z:zHitSlot
    jsr VecFindFreeSlotFrom30
    bcc ThrowWhileCounting12DB_at3
    lda #$9E
    jsr VecStartObjectAtPlace
    lda #$15
    jsr VecSoundCommand
    lda z:zHitSlot
    asl a
    tax
    lda a:ThrowWhileCounting12DBSpeeds,x
    sta a:OBJ_VX_HI,y
    lda a:ThrowWhileCounting12DBSpeeds+1,x
    sta a:OBJ_VY_HI,y
    sxy
    jsr VecApplyVelocity
    sxy
    ldx z:zRichterObject
ThrowWhileCounting12DB_at3:
    rts

; @routine 12DB:39F LoadSplash12DB
; @run 70:B39F
; @stop B3ED
; WHAT IT DOES: Loads, scatters a random first step, then takes random speeds.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
LoadSplash12DBSpeedsX = $B3ED ; random vx
LoadSplash12DBSpeedsY = $B3F5 ; random vy
LoadSplash12DB:
    lda a:OBJ_STATE,x
    bne ListSink12DB
    jsr VecLoadObjectRecord
    jsr VecNextRandom
    and #$1F
    sec
    sbc #$18
    sta a:OBJ_VX_HI,x
    jsr VecNextRandom
    and #$0F
    sec
    sbc #$20
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    jsr VecNextRandom
    and #$03
    asl a
    tay
    lda a:LoadSplash12DBSpeedsX+1,y
    sta a:OBJ_VX_HI,x
    lda a:LoadSplash12DBSpeedsX,y
    sta a:OBJ_VX_LO,x
    jsr VecNextRandom
    and #$03
    asl a
    tay
    lda a:LoadSplash12DBSpeedsY+1,y
    sta a:OBJ_VY_HI,x
    lda a:LoadSplash12DBSpeedsY,y
    sta a:OBJ_VY_LO,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    rts

; @routine 12DB:3FD ListSink12DB
; @run 70:B3FD
; @stop B411
; WHAT IT DOES: Plays the list at $B411 moving along Y; cleared at its end.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ListSink12DB:
    lda #$11
    sta z:zTemp10
    lda #$B4
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne ListSink12DB_at0
    jmp VecClearObject
ListSink12DB_at0:
    jsr VecApplyVelocityY
    rts

; @routine 12DB:5F4 RiseThenAim12DB
; @run 70:B5F4
; @stop B643
; WHAT IT DOES: Rises speeding up; at the top aims at point (slot 0's X, 120) and substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
RiseThenAim12DB:
    lda #$82
    sta z:zTemp10
    lda #$B6
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr VecApplyVelocity
    lda a:OBJ_VY_LO,x
    sec
    sbc #$18
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    sbc #$00
    sta a:OBJ_VY_HI,x
    lda a:OBJ_Y_HI,x
    bne RiseThenAim12DB_at0
    lda a:OBJ_Y_LO,x
    cmp #$30
    bcs RiseThenAim12DB_at1
RiseThenAim12DB_at0:
    lda a:OBJ_X_LO
    sta z:zTemp08
    lda a:OBJ_X_HI
    sta z:zTemp09
    lda #$78
    sta z:zTemp0A
    stz z:zTemp0B
    jsr VecAngleToPoint
    pha
    lda #$00
    sta z:zTemp00
    lda #$03
    sta z:zTemp01
    pla
    jsr VecSetVelocityFromAngle
    inc a:OBJ_SUBSTATE,x
RiseThenAim12DB_at1:
    rts

; @routine 12DD:20F ScatterFromSlot16_12DD
; @run 71:C20F
; @stop C255
; WHAT IT DOES: Placed ahead of slot $10; once loaded takes a random heading and speed by its facing.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ScatterFromSlot16_12DDSteps = $C255 ; first vx_hi by facing
ScatterFromSlot16_12DDHeadings = $C257 ; heading base by facing
ScatterFromSlot16_12DD:
    ldy #$10
    jsr VecCopyObjectPlaceBack
    ldy a:OBJ_FACING_LEFT+16
    lda a:ScatterFromSlot16_12DDSteps,y
    sta a:OBJ_VX_HI,x
    lda #$E8
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    lda a:OBJ_STATE,x
    bne SlowingFlight12DD
    jsr VecLoadObjectRecord
    ldy a:OBJ_FACING_LEFT+16
    jsr VecNextRandom
    and #$7F
    clc
    adc a:ScatterFromSlot16_12DDHeadings,y
    sta a:OBJ_WORK_D,x
    jsr VecNextRandom
    and #$1F
    clc
    adc #$08
    sta a:OBJ_WORK_E,x
    sta z:zTemp01
    stz z:zTemp00
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    rts

; @routine 12DD:259 SlowingFlight12DD
; @run 71:C259
; @stop C27D
; WHAT IT DOES: Flies on its heading slower each frame; cleared at 0.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
SlowingFlight12DD:
    lda #$7D
    sta z:zTemp10
    lda #$C2
    sta z:zTemp11
    jsr VecStepObjectFrames
    stz z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    dec a:OBJ_WORK_E,x
    bne SlowingFlight12DD_at0
    jmp VecClearObject
SlowingFlight12DD_at0:
    rts

; @routine 13FC:14D LoadScatter13FC
; @run 70:B94D
; @stop B99E
; WHAT IT DOES: Loads and scatters at random, stepping from slot $10 first with an argument.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
LoadScatter13FCSteps = $B99E ; first vx_hi by facing
LoadScatter13FCSpeeds = $B9A0 ; random vy
LoadScatter13FC:
    lda a:OBJ_STATE,x
    bne ListMoveY13FC
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    beq LoadScatter13FC_at0
    ldy a:OBJ_FACING_LEFT+16
    lda a:LoadScatter13FCSteps,y
    sta a:OBJ_VX_HI,x
    lda #$20
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
LoadScatter13FC_at0:
    jsr VecNextRandom
    and #$1F
    sec
    sbc #$10
    sta a:OBJ_VX_HI,x
    jsr VecNextRandom
    and #$0F
    sec
    sbc #$20
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    jsr VecNextRandom
    and #$03
    asl a
    tay
    lda a:LoadScatter13FCSpeeds+1,y
    sta a:OBJ_VY_HI,x
    lda a:LoadScatter13FCSpeeds,y
    sta a:OBJ_VY_LO,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    rts

; @routine 13FC:1A8 ListMoveY13FC
; @run 70:B9A8
; @stop B9BB
; WHAT IT DOES: Plays the list at $B9BB moving along Y; cleared at its end.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ListMoveY13FC:
    lda #$BB
    sta z:zTemp10
    lda #$B9
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne ListMoveY13FC_at0
    jmp VecClearObject
ListMoveY13FC_at0:
    jmp VecApplyVelocityY

; @routine 161C:66E LoadShard161C
; @run 70:BE6E
; @stop BEB0
; WHAT IT DOES: Loads a shard with its frame and speed by argument.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
LoadShard161CSpeeds = $BEB0 ; speed by argument
LoadShard161C:
    lda a:OBJ_STATE,x
    bne FallShedding161C
    jsr VecLoadObjectRecord
    lda #$08
    sta a:OBJ_SPRITE_SET,x
    lda #$10
    sta a:OBJ_SPRITE_ATTR,x
    lda a:OBJ_START_ARG,x
    clc
    adc #$28
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG,x
    asl a
    asl a
    tay
    lda a:LoadShard161CSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:LoadShard161CSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:LoadShard161CSpeeds+3,y
    sta a:OBJ_VY_HI,x
    lda a:LoadShard161CSpeeds+2,y
    sta a:OBJ_VY_LO,x
    lda a:OBJ_FACING_LEFT,x
    beq LoadShard161C_at0
    jsr VecNegateVelocityX
LoadShard161C_at0:
    rts

; @routine 161C:6D4 FallShedding161C
; @run 70:BED4
; @stop BF20
; WHAT IT DOES: Falls; at random sheds a kind $9B piece with a speed by argument.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
FallShedding161CSheds = $BF20 ; shed speed by argument
FallShedding161C:
    lda a:OBJ_VY_LO,x
    clc
    adc #$20
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    jsr VecNextRandom
    and #$07
    bne FallShedding161C_at0
    jsr VecFindFreeSlotFrom30
    bcc FallShedding161C_at0
    lda #$9B
    jsr VecStartObjectAtPlace
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_FACING_LEFT,y
    phx
    lda a:OBJ_START_ARG,x
    asl a
    tax
    lda a:FallShedding161CSheds,x
    sta a:OBJ_VX_HI,y
    lda a:FallShedding161CSheds+1,x
    sta a:OBJ_VY_HI,y
    sxy
    lda a:OBJ_FACING_LEFT,x
    beq FallShedding161C_at1
    jsr VecNegateVelocityX
FallShedding161C_at1:
    jsr VecApplyVelocity
    sxy
    plx
FallShedding161C_at0:
    rts

; @routine 16CC:4F5 LoadByArgTables16CC
; @run 70:BCF5
; @stop BD2A
; WHAT IT DOES: Loads, frame and speed by argument.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
LoadByArgTables16CCFrames = $BD2A ; frame by argument
LoadByArgTables16CCSpeeds = $BD30 ; speed by argument
LoadByArgTables16CC:
    lda a:OBJ_STATE,x
    bne SpawnFallThenWait16CC
    jsr VecLoadObjectRecord
    lda #$10
    sta a:OBJ_SPRITE_ATTR,x
    ldy a:OBJ_START_ARG,x
    lda a:LoadByArgTables16CCFrames,y
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG,x
    asl a
    asl a
    tay
    lda a:LoadByArgTables16CCSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:LoadByArgTables16CCSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:LoadByArgTables16CCSpeeds+2,y
    sta a:OBJ_VY_LO,x
    lda a:LoadByArgTables16CCSpeeds+3,y
    sta a:OBJ_VY_HI,x
    rts

; @routine 16CC:548 SpawnFallThenWait16CC
; @run 70:BD48
; @stop BD83
; WHAT IT DOES: With A the state: 1 falls to Y $BC spawning, then waits 64 spawning and is cleared.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
SpawnFallThenWait16CC:
    dec a
    bne SpawnFallThenWait16CC_at0
    jsr SpawnAtRandom16CC
    lda a:OBJ_VY_LO,x
    clc
    adc #$18
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    lda a:OBJ_Y_LO,x
    cmp #$BC
    bcc SpawnFallThenWait16CC_at1
    lda #$BC
    sta a:OBJ_Y_LO,x
    lda #$40
    sta a:OBJ_WORK_D,x
    inc a:OBJ_STATE,x
SpawnFallThenWait16CC_at1:
    rts
SpawnFallThenWait16CC_at0:
    jsr SpawnAtRandom16CC
    dec a:OBJ_WORK_D,x
    bne SpawnFallThenWait16CC_at2
    jmp VecClearObject
SpawnFallThenWait16CC_at2:
    rts

; @routine 18DC:486 LoadWaver18DC
; @run 70:BC86
; @stop BCDA
; WHAT IT DOES: Loads, steps by facing and takes a heading by slot, facing and how near the player stands.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
LoadWaver18DCSteps = $BCDA ; first vx_hi by facing
LoadWaver18DCHeadings = $BCDC ; heading by slot and side
LoadWaver18DC:
    inc a:OBJ_WORK_E,x
    lda a:OBJ_STATE,x
    bne Waver18DC
    jsr VecLoadObjectRecord
    lda #$02
    sta a:OBJ_WORK_F,x
    lda #$40
    sta a:OBJ_WORK_G,x
    ldy a:OBJ_FACING_LEFT,x
    lda a:LoadWaver18DCSteps,y
    sta a:OBJ_VX_HI,x
    lda #$20
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    txa
    sec
    sbc #$30
    sta z:zTemp00
    lda a:OBJ_FACING_LEFT,x
    asl a
    asl a
    clc
    adc z:zTemp00
    sta z:zTemp00
    jsr VecDistanceXToPlayer
    cmp #$30
    bcs LoadWaver18DC_at0
    lda a:OBJ_Y_LO
    cmp #$AA
    bne LoadWaver18DC_at0
    lda z:zTemp00
    clc
    adc #$08
    sta z:zTemp00
LoadWaver18DC_at0:
    ldy z:zTemp00
    lda a:LoadWaver18DCHeadings,y
    sta a:OBJ_WORK_D,x
    rts

; @routine 18DC:4EE Waver18DC
; @run 70:BCEE
; @stop BD3C
; WHAT IT DOES: Flies on its heading speeding up, turning every eighth frame to a heading by facing.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
Waver18DCAims = $BCEC ; heading by facing
Waver18DC:
    lda #$3C
    sta z:zTemp10
    lda #$BD
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_WORK_G,x
    sta z:zTemp00
    lda a:OBJ_WORK_F,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_G,x
    clc
    adc #$08
    sta a:OBJ_WORK_G,x
    lda a:OBJ_WORK_F,x
    adc #$00
    sta a:OBJ_WORK_F,x
    lda a:OBJ_WORK_E,x
    and #$07
    bne Waver18DC_at0
    ldy a:OBJ_FACING_LEFT,x
    lda a:Waver18DCAims,y
    sta z:zTemp02
    lda #$01
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    sta a:OBJ_WORK_D,x
Waver18DC_at0:
    rts
