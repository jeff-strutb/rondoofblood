; @routine 088B:2E1 BouncingOrb088B
; @run 70:B2E1
; WHAT IT DOES: Bounces about the screen for OBJ_WORK_G counts, then (sound $54) stops and goes to state 2.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
BouncingOrb088B:
    lda a:OBJ_SUBSTATE,x
    bne BouncingOrb088B_at0
    lda #$2B
    jsr VecSoundCommand
    jsr SetWorkDOfSlots18To21_088B
    jsr SpeedFromRandomRow
    jsr VecNextRandom
    and #$7F
    clc
    adc #$40
    sta a:OBJ_WORK_G,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
    rts
BouncingOrb088B_at0:
    ldy #$06
    jsr StepListByIndex088A
    lda a:OBJ_WORK_J,x
    and #$01
    bne BouncingOrb088B_at1
    lda a:OBJ_Y_HI,x
    bne BouncingOrb088B_at1
    lda a:OBJ_Y_LO,x
    cmp #$90
    bcs BouncingOrb088B_at1
    lda a:OBJ_WORK_G,x
    bne BouncingOrb088B_at2
    jsr SetTimersOf12To15
    lda #$54
    jsr VecSoundCommand
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    lda #$02
    sta a:OBJ_STATE,x
    rts
BouncingOrb088B_at2:
    dec a:OBJ_WORK_G,x
BouncingOrb088B_at1:
    jsr VecApplyVelocity
    lda a:OBJ_X_LO,x
    cmp #$10
    bcs BouncingOrb088B_at3
    lda #$10
    sta a:OBJ_X_LO,x
    jmp VecNegateVelocityX
BouncingOrb088B_at3:
    cmp #$F0
    bcc BouncingOrb088B_at4
    lda #$EF
    sta a:OBJ_X_LO,x
    jmp VecNegateVelocityX
BouncingOrb088B_at4:
    lda a:OBJ_Y_LO,x
    cmp #$10
    bcs BouncingOrb088B_at5
    lda #$10
    sta a:OBJ_Y_LO,x
    jmp VecNegateVelocityY
BouncingOrb088B_at5:
    cmp #$C0
    bcc BouncingOrb088B_at6
    lda #$BE
    sta a:OBJ_Y_LO,x
    jmp VecNegateVelocityY
BouncingOrb088B_at6:
    rts

; @routine 0EBC:201 SwingingPlatform0EBC
; @run 70:BA01
; WHAT IT DOES: Swings at a cosine speed about its anchor (OBJ_WORK_M-N), snapping back to it at each end of the swing.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
SwingingPlatform0EBCAmplitudes = $BAB6 ; by argument
SwingingPlatform0EBCRates = $BABA ; phase rate by argument
SwingingPlatform0EBC:
    lda a:OBJ_START_ARG,x
    asl a
    tay
    lda a:SwingingPlatform0EBCAmplitudes,y
    sta z:zTemp00
    lda a:SwingingPlatform0EBCAmplitudes+1,y
    sta z:zTemp01
    lda a:OBJ_WORK_K,x
    phy
    jsr VecScaleByCosine
    lda z:zProduct2
    sta a:OBJ_VX_HI,x
    lda z:zProduct1
    sta a:OBJ_VX_LO,x
    ply
    lda a:OBJ_START_ARG,x
    bne SwingingPlatform0EBC_at0
    lda a:OBJ_WORK_L,x
    clc
    adc a:SwingingPlatform0EBCRates,y
    sta a:OBJ_WORK_L,x
    lda a:OBJ_WORK_K,x
    adc a:SwingingPlatform0EBCRates+1,y
    sta a:OBJ_WORK_K,x
    bcc SwingingPlatform0EBC_at1
    stz a:OBJ_WORK_L,x
    stz a:OBJ_WORK_K,x
    stz a:OBJ_X_FRAC,x
    lda a:ScrollXLo
    clc
    adc a:OBJ_X_LO,x
    sec
    sbc a:OBJ_WORK_N,x
    sta z:zTemp00
    lda a:ScrollXHiScreen
    adc a:OBJ_X_HI,x
    sbc a:OBJ_WORK_M,x
    sta z:zTemp01
    lda z:zTemp00
    eor #$FF
    inc a
    sta a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
SwingingPlatform0EBC_at1:
    rts
SwingingPlatform0EBC_at0:
    lda a:OBJ_WORK_K,x
    sta z:zTemp00
    lda a:OBJ_WORK_L,x
    clc
    adc a:SwingingPlatform0EBCRates,y
    sta a:OBJ_WORK_L,x
    lda a:OBJ_WORK_K,x
    adc a:SwingingPlatform0EBCRates+1,y
    sta a:OBJ_WORK_K,x
    bpl SwingingPlatform0EBC_at1
    lda z:zTemp00
    bmi SwingingPlatform0EBC_at1
    lda #$80
    sta a:OBJ_WORK_K,x
    stz a:OBJ_WORK_L,x
    stz a:OBJ_X_FRAC,x
    lda a:ScrollXLo
    clc
    adc a:OBJ_X_LO,x
    sec
    sbc a:OBJ_WORK_N,x
    sta z:zTemp00
    lda a:ScrollXHiScreen
    adc a:OBJ_X_HI,x
    sbc a:OBJ_WORK_M,x
    sta z:zTemp01
    lda z:zTemp00
    eor #$FF
    inc a
    sta a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    rts

; @routine 0EBC:30A ThrowBarrels0EBC
; @run 70:BB0A
; WHAT IT DOES: On screens 1-3 one kind $2F in slot $13; from 5, a kind $AA when slots $13-$1F are empty.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y. Exit: Y the last slot looked at, else kept (it reaches a debris sound).
ThrowBarrels0EBC:
    lda a:OBJ_X_LO,x
    bmi ThrowBarrels0EBC_at0
    lda a:OBJ_X_HI,x
    bne ThrowBarrels0EBC_at0
    lda a:OBJ_WORK_I,x
    cmp #$13
    beq ThrowBarrels0EBC_at0
    cmp #$12
    beq ThrowBarrels0EBC_at0
    lda a:ScrollXHiScreen
    cmp #$05
    bcc ThrowBarrels0EBC_at1
    lda a:OBJ_WORK_J,x
    cmp #$02
    bcc ThrowBarrels0EBC_at2
    lda a:ScrollXHiScreen
    cmp #$0C
    bne ThrowBarrels0EBC_at2
    ldy #$39
    jsr ThrowBarrels0EBC_at3
    lda #$01
    sta a:OBJ_START_ARG,y
ThrowBarrels0EBC_at2:
    lda a:OBJ_WORK_I,x
    cmp #$11
    bcs ThrowBarrels0EBC_at0
    ldy #$1F
ThrowBarrels0EBC_at5:
    lda a:OBJ_KIND,y
    bne ThrowBarrels0EBC_at0
    cpy #$13
    beq ThrowBarrels0EBC_at4
    dey
    bra ThrowBarrels0EBC_at5
ThrowBarrels0EBC_at4:
    lda a:OBJ_WORK_L,x
    beq ThrowBarrels0EBC_at6
    dec a:OBJ_WORK_L,x
ThrowBarrels0EBC_at6:
    jsr VecClearObjectInY
    lda #$AA
    jsr VecStartObjectAtPlace
    lda #$80
    sta a:OBJ_WORK_D,y
ThrowBarrels0EBC_at0:
    rts
ThrowBarrels0EBC_at1:
    lda a:ScrollXHiScreen
    beq ThrowBarrels0EBC_at0
    cmp #$04
    beq ThrowBarrels0EBC_at0
    ldy #$13
ThrowBarrels0EBC_at3:
    lda a:OBJ_KIND,y
    bne ThrowBarrels0EBC_at0
    jsr VecClearObjectInY
    lda #$2F
    jsr VecStartObjectAtPlace
    rts

; @routine 101B:5E7 PounceChoice101B
; @run 70:B5E7
; WHAT IT DOES: Nearer than $40, or after waiting, jumps (state 6); with slot 3 in use and the player at a pad, a bigger jump (state 7).
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
PounceChoice101BLowJump = $B5D0 ; the code before it
PounceChoice101BCheck = $B725 ; a routine of this overlay
PounceChoice101B:
    jsr VecDistanceXToPlayer
    cmp #$40
    bcc PounceChoice101B_at0
    ldy a:OBJ_KIND+3
    beq PounceChoice101B_at1
    cmp #$58
    bcs PounceChoice101B_at1
    lda a:BiosPadState
    asl a
    bpl PounceChoice101BLowJump
    lda #$04
    sta a:OBJ_WORK_E,x
    jsr SpeedByPlayerSide101B
    lda #$07
    sta a:OBJ_STATE,x
    lda #$FC
    sta a:OBJ_VY_HI,x
    stz a:OBJ_SUBSTATE,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    rts
PounceChoice101B_at1:
    lda a:OBJ_SUBSTATE,x
    bne PounceChoice101B_at2
    jsr PounceChoice101BCheck
    bcc PounceChoice101B_at3
    bne PounceChoice101B_at3
    dec a:OBJ_WORK_F,x
    bne PounceChoice101B_at4
PounceChoice101B_at0:
    lda #$02
    sta a:OBJ_WORK_E,x
    jsr SpeedByPlayerSide101B
    lda #$06
    sta a:OBJ_STATE,x
    lda #$FA
    sta a:OBJ_VY_HI,x
    stz a:OBJ_SUBSTATE,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
PounceChoice101B_at4:
    rts
PounceChoice101B_at3:
    lda #$50
    sta a:OBJ_WORK_F,x
    inc a:OBJ_SUBSTATE,x
    rts
PounceChoice101B_at2:
    dec a:OBJ_WORK_F,x
    bne PounceChoice101B_at4
    jmp RestartIntoStateTwo101B

; @routine 101C:17E LeapingFish101C
; @run 70:B97E
; WHAT IT DOES: Leaps (flickering) until it lands, then lies spitting kind $2E every eighth count.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
LeapingFish101CLists = $BA08 ; frame lists by argument
LeapingFish101C:
    lda a:OBJ_STATE,x
    bne LeapingFish101C_at0
    jsr VecLoadObjectRecord
    jsr VecSideOfPlayer
    and #$01
    beq LeapingFish101C_at1
    jsr VecNegateVelocityX
LeapingFish101C_at1:
    rts
LeapingFish101C_at0:
    dec a
    bne LeapingFish101C_at2
    dec a:OBJ_WORK_D,x
    bne LeapingFish101C_at3
    lda #$9B
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
LeapingFish101C_at4:
    rts
LeapingFish101C_at6:
    lda #$FF
    sta a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    jmp VecApplyVelocityY
LeapingFish101C_at3:
    lda a:OBJ_WORK_D,x
    lsr a
    bcc LeapingFish101C_at4
    lda a:OBJ_START_ARG,x
    asl a
    tay
    lda a:LeapingFish101CLists,y
    sta z:zTemp10
    lda a:LeapingFish101CLists+1,y
    sta z:zTemp11
    jsr VecStepObjectFrames
    beq LeapingFish101C_at5
    lda a:OBJ_FRAME,x
    cmp #$5E
    bcs LeapingFish101C_at6
    jsr VecApplyGravityUnlimited
    lda #$04
    jsr VecStopOnLanding
    bcc LeapingFish101C_at4
    inc a:OBJ_STATE,x
    lda #$10
    sta a:OBJ_SPRITE_ATTR,x
    clc
    adc a:OBJ_Y_LO,x
    sta a:OBJ_Y_LO,x
    rts
LeapingFish101C_at5:
    jmp VecClearObject
LeapingFish101C_at2:
    dec a:OBJ_WORK_D,x
    beq LeapingFish101C_at5
    lda a:OBJ_WORK_D,x
    and #$07
    bne LeapingFish101C_at4
    jsr VecFindFreeSlotFrom30
    bcc LeapingFish101C_at4
    lda #$2E
    jsr VecStartObjectAtPlace
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_FACING_LEFT,y
    rts

; @routine 12DE:783 ShieldOnSlot10_12DE
; @run 71:CF83
; WHAT IT DOES: A shield on slot $10: struck lightly it carries the player to its edge and bounces them.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ShieldOnSlot10_12DEOffsets = $D010 ; box offset by frame
ShieldOnSlot10_12DE:
    lda a:OBJ_STATE,x
    bne ShieldOnSlot10_12DE_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_HITBOX_ON,x
    ora #$80
    sta a:OBJ_HITBOX_ON,x
    rts
ShieldOnSlot10_12DE_at0:
    lda z:zGameSubMode
    cmp #$04
    beq ShieldOnSlot10_12DE_at1
    ldy #$10
    jsr VecCopyObjectPlaceBack
    jsr Slot16FrameIn74To76_12DF
    bcc ShieldOnSlot10_12DE_at1
    lda a:OBJ_FACING_LEFT+$10
    sta a:OBJ_FACING_LEFT,x
    lda #$82
    sta a:OBJ_HITBOX_ON,x
    lda a:OBJ_FRAME+$10
    sec
    sbc #$74
    asl a
    tay
    lda a:ShieldOnSlot10_12DEOffsets,y
    sta a:OBJ_HITBOX_DX,x
    lda a:ShieldOnSlot10_12DEOffsets+1,y
    sta a:OBJ_HITBOX_DY,x
    lda a:OBJ_WORK_D,x
    bne ShieldOnSlot10_12DE_at2
    lda a:OBJ_HIT_TAKEN,x
    beq ShieldOnSlot10_12DE_at3
    cmp #$05
    bcs ShieldOnSlot10_12DE_at3
    lda #$01
    sta a:OBJ_WORK_D,x
ShieldOnSlot10_12DE_at3:
    rts
ShieldOnSlot10_12DE_at1:
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_WORK_D,x
    rts
ShieldOnSlot10_12DE_at2:
    lda a:OBJ_HITBOX_DX,x
    sta a:OBJ_VX_HI,x
    lda a:OBJ_HITBOX_DY,x
    sta a:OBJ_VY_HI,x
    lda a:OBJ_FACING_LEFT,x
    beq ShieldOnSlot10_12DE_at4
    jsr VecNegateVelocityX
ShieldOnSlot10_12DE_at4:
    jsr VecApplyVelocity
    ldy #$00
    jsr VecCopyObjectPlace
    ldy #$10
    jsr VecCopyObjectPlaceBack
    lda #$FE
    sta a:OBJ_VY_HI
    stz a:OBJ_VY_LO
    lda #$02
    sta a:OBJ_WORK_E
    stz a:OBJ_WORK_F
    rts

; @routine 161E:1AD SwoopingBird161E
; @run 71:C9AD
; WHAT IT DOES: Flies in from the side nearer slot 0, bobbing by a cosine, showing the next frame pair while rising.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
SwoopingBird161E:
    lda a:OBJ_STATE,x
    bne SwoopingBird161E_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_Y_LO
    clc
    adc #$0C
    sta a:OBJ_Y_LO,x
    lda a:OBJ_Y_HI
    adc #$00
    sta a:OBJ_Y_HI,x
    lda a:OBJ_X_LO
    bpl SwoopingBird161E_at1
    lda #$01
    sta a:OBJ_FACING_LEFT,x
    lda #$FF
    sta a:OBJ_X_HI,x
    lda #$F0
    sta a:OBJ_X_LO,x
    lda #$01
    sta a:OBJ_VX_HI,x
    lda #$20
    sta a:OBJ_VX_LO,x
    bra SwoopingBird161E_at2
SwoopingBird161E_at1:
    lda #$01
    sta a:OBJ_X_HI,x
    lda #$10
    sta a:OBJ_X_LO,x
    lda #$FE
    sta a:OBJ_VX_HI,x
    lda #$E0
    sta a:OBJ_VX_LO,x
SwoopingBird161E_at2:
    jsr VecPlayerDistanceSum
    and #$03
    bne SwoopingBird161E_at3
SwoopingBird161E_at3:
    rts
SwoopingBird161E_at0:
    lda #$CA
    sta z:zTemp11
    lda #$52
    sta z:zTemp10
    jsr VecStepObjectFrames
    bcc SwoopingBird161E_at4
    lda a:OBJ_VY_HI,x
    bpl SwoopingBird161E_at4
    lda a:OBJ_FRAME,x
    clc
    adc #$02
    sta a:OBJ_FRAME,x
SwoopingBird161E_at4:
    jsr VecApplyVelocityX
    lda #$40
    sta z:zTemp00
    lda #$02
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecScaleByCosine
    lda z:zProduct2
    sta a:OBJ_VY_HI,x
    lda z:zProduct1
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

; @routine 161F:409 StartRingByArg161F
; @run 71:D409
; WHAT IT DOES: Loads a ring of twelve kind $AA segments (starting its partner on the other side), unless it is one of them.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
StartRingByArg161FShowOne = $D403 ; the code before it: frame $39
StartRingByArg161F:
    jsr VecLoadObjectRecord
    lda a:OBJ_WORK_D,x
    cmp #$02
    beq StartRingByArg161FShowOne
    cmp #$03
    beq StartRingByArg161F-1
    lda #$3A
    sta a:OBJ_FRAME,x
    lda #$0B
    sta a:OBJ_WORK_O,x
    lda #$F5
    sta a:OBJ_WORK_M,x
    lda a:OBJ_WORK_D,x
    bne StartRingByArg161F_at0
    lda #$40
    sta a:OBJ_WORK_E,x
    ldy a:OBJ_START_ARG,x
    lda a:OBJ_KIND,y
    cmp #$AA
    bne StartRingByArg161F_at1
    lda a:OBJ_WORK_E,y
    eor #$80
    sta a:OBJ_WORK_E,x
    bra StartRingByArg161F_at2
StartRingByArg161F_at1:
    ldy #$18
    cpx #$18
    bne StartRingByArg161F_at3
    ldy #$24
StartRingByArg161F_at3:
    jsr VecClearObjectInY
    lda #$AA
    jsr VecStartObjectAtPlace
    txa
    sta a:OBJ_START_ARG,y
    cpx #$18
    bne StartRingByArg161F_at4
    lda a:OBJ_X_HI,y
    inc a
    sta a:OBJ_X_HI,y
    bra StartRingByArg161F_at2
StartRingByArg161F_at4:
    lda a:OBJ_X_HI,y
    dec a
    sta a:OBJ_X_HI,y
StartRingByArg161F_at2:
    lda #$0B
    sta z:zTemp00
    txa
    tay
    iny
StartRingByArg161F_at5:
    jsr VecClearObjectInY
    lda #$AA
    jsr VecStartObjectAtPlace
    lda #$01
    sta a:OBJ_WORK_D,y
    lda #$5C
    sta a:OBJ_WORK_I,y
    tya
    dec a
    sta a:OBJ_WORK_F,y
    iny
    dec z:zTemp00
    bne StartRingByArg161F_at5
    lda #$03
    sta a:OBJ_WORK_D-2,y
    lda #$02
    sta a:OBJ_WORK_D-1,y
StartRingByArg161F_at0:
    rts

; @routine 18DB:735 HopThenFall18DB
; @run 70:B735
; WHAT IT DOES: Faces and hops at the end of its list, falling to Y $78; at the next list's end goes back a state.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
HopThenFall18DBSpeeds = $B6F6 ; vx by facing
HopThenFall18DB:
    jsr SpawnAtRandom18DB
    jsr HealthByFirstHit18DB
    lda a:OBJ_SUBSTATE,x
    bne HopThenFall18DB_at0
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    lda #$CE
    sta z:zTemp10
    lda #$B7
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne HopThenFall18DB_at1
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:HopThenFall18DBSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:HopThenFall18DBSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda #$FB
    sta a:OBJ_VY_HI,x
    lda #$00
    sta a:OBJ_VY_LO,x
    inc a:OBJ_SUBSTATE,x
HopThenFall18DB_at1:
    rts
HopThenFall18DB_at0:
    lda #$D5
    sta z:zTemp10
    lda #$B7
    sta z:zTemp11
    jsr VecStepObjectFrames
    beq HopThenFall18DB_at2
    jsr SpawnInRow64_18DB
    lda a:OBJ_VY_LO,x
    clc
    adc #$1D
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    lda a:OBJ_Y_HI,x
    bne HopThenFall18DB_at3
    lda a:OBJ_Y_LO,x
    cmp #$78
    bcc HopThenFall18DB_at3
    lda #$78
    sta a:OBJ_Y_LO,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    rts
HopThenFall18DB_at2:
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$18
    sta a:OBJ_WORK_E,x
    dec a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
HopThenFall18DB_at3:
    rts
