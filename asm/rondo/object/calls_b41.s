; @routine 0B4C:627 RideThrowing0B4C
; @run 70:BE27
; @stop BE76
; WHAT IT DOES: Every fourth count: throws and scripts, hopping higher on landing; at the list's end becomes kind $30.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
RideThrowing0B4CHops = $BE83 ; vy word by hop
RideThrowing0B4C:
    lda a:OBJ_WORK_H,x
    and #$03
    bne RideThrowing0B4C_at0
    lda #$BE
    sta z:zTemp11
    lda #$76
    sta z:zTemp10
    jsr VecStepObjectFrames
    beq RideThrowing0B4C_at1
    dec a:OBJ_WORK_D,x
    jsr ThrowOnCounts0B4C
    jsr ScriptByFrame0B4C
    jsr FallToGroundAt98
    bcc RideThrowing0B4C_at0
    lda a:OBJ_WORK_K,x
    asl a
    tay
    lda a:RideThrowing0B4CHops+1,y
    sta a:OBJ_VY_HI,x
    lda a:RideThrowing0B4CHops,y
    sta a:OBJ_VY_LO,x
    lda a:OBJ_WORK_K,x
    cmp #$02
    beq RideThrowing0B4C_at0
    inc a:OBJ_WORK_K,x
RideThrowing0B4C_at0:
    rts
RideThrowing0B4C_at1:
    stz a:OBJ_WORK_I,x
    ldy #$11
    jsr VecClearObjectInY
    lda #$30
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts

; @routine 101B:503 FaceOrCharge101B
; @run 70:B503
; @stop B56D
; WHAT IT DOES: Facing as the player does it goes into PounceChoice101B's leap; else walks in, slows, and may turn back into state 10.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
FaceOrCharge101B:
    lda a:OBJ_FACING_LEFT
    eor a:OBJ_FACING_LEFT,x
    bne FaceOrCharge101B_at0
    jmp PounceChoice101B+$43
FaceOrCharge101B_at0:
    lda a:OBJ_SUBSTATE,x
    bne FaceOrCharge101B_at1
    ldy #$12
    jsr ListByRowThenBox101C
    jsr VecDistanceXToPlayer
    cmp #$40
    bcs FaceOrCharge101B_at2
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
    bra FaceOrCharge101B_at2
FaceOrCharge101B_at1:
    jsr SlowByFacing101B
    jsr VecSideOfPlayer
    and #$01
    cmp a:OBJ_FACING_LEFT,x
    beq FaceOrCharge101B_at3
    lda a:OBJ_STATE
    cmp #$03
    beq FaceOrCharge101B_at4
FaceOrCharge101B_at3:
    ldy #$04
    jsr ListByRowThenBox101C
    bne FaceOrCharge101B_at2
    jmp RestartIntoStateTwo101B
FaceOrCharge101B_at2:
    lda #$04
    jsr VecMoveAndLand
    rts
FaceOrCharge101B_at4:
    lda #$0B
    sta a:OBJ_WORK_E,x
    jsr SpeedByPlayerSide101B
    lda #$0A
    sta a:OBJ_STATE,x
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_FACING_LEFT,x
    stz a:OBJ_SUBSTATE,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    rts

; @routine 101B:696 LandThenChoose101B
; @run 70:B696
; WHAT IT DOES: Plays row 2 to a landing, then by the distance and the player's state: wait, walk, turn or attack.
; HOW: The calls in turn; runs into MoveThenPounceOrChoose101B.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
LandThenChoose101B:
    ldy #$02
    jsr ListByRowThenBox101C
    beq LandThenChoose101B_at0
    bcc ChooseByPlayer101B
    bra MoveThenPounceOrChoose101B
LandThenChoose101B_at0:
    stz a:OBJ_SUBSTATE,x
    stz a:OBJ_WORK_E,x
    jsr SpeedByPlayerSide101B

; @routine 101B:6AA MoveThenPounceOrChoose101B
; @run 70:B6AA
; WHAT IT DOES: Moves and lands; then by a random bit leaps as PounceChoice101B does, or chooses (ChooseByPlayer101B).
; HOW: The calls in turn; the leap is the code at $B5FD, written out here.
; WAITS: no.
; Entry: X object; Y and C as the caller left them (the landing test takes them). Exit: no caller reads a register after it.
MoveThenPounceOrChoose101B:
    lda #$04
    jsr VecMoveAndLand
    and #$01
    bne ChooseByPlayer101B
    jmp PounceChoice101B+$16

; @routine 101B:6B6 ChooseByPlayer101B
; @run 70:B6B6
; @stop B725
; WHAT IT DOES: By the distance and the player's state: waits, walks, turns or attacks.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ChooseByPlayer101BProbe = $B725 ; a routine of this overlay
ChooseByPlayer101B:
    jsr VecDistanceXToPlayer
    cmp #$28
    bcc ChooseByPlayer101B_at3
    lda a:OBJ_STATE,x
    cmp #$03
    bcs ChooseByPlayer101B_at4
    lda a:OBJ_FACING_LEFT
    eor a:OBJ_FACING_LEFT,x
    bne ChooseByPlayer101B_at5
ChooseByPlayer101B_at4:
    jsr ChooseByPlayer101BProbe
    bcc ChooseByPlayer101B_at6
    beq ChooseByPlayer101B_at7
ChooseByPlayer101B_at6:
    rts
ChooseByPlayer101B_at3:
    stz a:OBJ_WORK_E,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    lda #$03
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    rts
ChooseByPlayer101B_at7:
    stz a:OBJ_WORK_E,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    lda #$40
    sta a:OBJ_WORK_F,x
    lda #$2E
    sta a:OBJ_FRAME,x
    jsr HitBoxByFrameRow101B
    lda #$05
    sta a:OBJ_STATE,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    rts
ChooseByPlayer101B_at5:
    lda #$08
    sta a:OBJ_WORK_E,x
    jsr SpeedByPlayerSide101B
    lda #$09
    sta a:OBJ_STATE,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_SUBSTATE,x
    rts

; @routine 101D:0E1 CircleUntilSignal101D
; @run 71:C0E1
; @stop C16F
; WHAT IT DOES: Circles toward one of eight points with a swelling speed; when slot $11 names it near the top, state on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
CircleUntilSignal101DPoints = $C16F ; x and y words by choice
CircleUntilSignal101D:
    lda a:OBJ_WORK_M+17
    bmi CircleUntilSignal101D_at0
    cmp a:OBJ_START_ARG,x
    bne CircleUntilSignal101D_at0
    lda a:OBJ_Y_HI,x
    bmi CircleUntilSignal101D_at1
    lda a:OBJ_Y_LO,x
    cmp #$40
    bcs CircleUntilSignal101D_at0
CircleUntilSignal101D_at1:
    inc a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts
CircleUntilSignal101D_at0:
    lda a:OBJ_WORK_H,x
    bne CircleUntilSignal101D_at2
    jsr VecNextRandom
    and #$3F
    clc
    adc #$40
    sta a:OBJ_WORK_H,x
    jsr VecNextRandom
    and #$07
    sta a:OBJ_WORK_G,x
CircleUntilSignal101D_at2:
    dec a:OBJ_WORK_H,x
    lda #$C0
    sta z:zTemp00
    stz z:zTemp01
    lda a:OBJ_WORK_K,x
    jsr VecScaleByCosine
    lda z:zProduct1
    clc
    adc #$20
    sta z:zTemp00
    lda z:zProduct2
    adc #$01
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    inc a:OBJ_WORK_K,x
    lda a:OBJ_WORK_G,x
    asl a
    asl a
    tay
    lda a:CircleUntilSignal101DPoints,y
    sta z:zTemp08
    lda a:CircleUntilSignal101DPoints+1,y
    sta z:zTemp09
    lda a:CircleUntilSignal101DPoints+2,y
    sta z:zTemp0A
    lda a:CircleUntilSignal101DPoints+3,y
    sta z:zTemp0B
    jsr VecAngleToPoint
    sta z:zTemp02
    lda #$02
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$FE
    sta a:OBJ_WORK_D,x
    rts

; @routine 101E:26B TurnThenTrail101E
; @run 71:CA6B
; @stop CABC
; WHAT IT DOES: Turns while the list plays; then aims from the next slot beside the player and fills the trail with that angle.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
TurnThenTrail101ETurns = $CAD5 ; turn by facing
TurnThenTrail101EOffsets = $CAD7 ; X offset word
TurnThenTrail101ETrail = $C7FC ; the leader's angles
TurnThenTrail101E:
    ldy a:OBJ_FACING_LEFT,x
    lda a:OBJ_WORK_D,x
    clc
    adc a:TurnThenTrail101ETurns,y
    sta a:OBJ_WORK_D,x
    lda #$BC
    sta z:zTemp10
    lda #$CA
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne TurnThenTrail101E_at0
    lda #$1A
    jsr VecSoundCommand
    stz z:zTemp08
    stz z:zTemp09
    lda a:OBJ_WORK_N,x
    and #$01
    asl a
    tay
    lda a:TurnThenTrail101EOffsets,y
    sta z:zTemp0A
    lda a:TurnThenTrail101EOffsets+1,y
    sta z:zTemp0B
    phx
    inx
    jsr VecAngleToPlayerOffset
    plx
    and #$F8
    sta a:OBJ_WORK_D,x
    cly
TurnThenTrail101E_at1:
    sta a:TurnThenTrail101ETrail,y
    iny
    cpy #$80
    bcc TurnThenTrail101E_at1
    lda #$02
    sta a:OBJ_WORK_M,x
    inc a:OBJ_SUBSTATE,x
TurnThenTrail101E_at0:
    rts

; @routine 101F:7FF RearmInPlay101F
; @run 71:D7FF
; @stop D847
; WHAT IT DOES: While not in sub-mode 3: moves with the scroll and, as its delay runs out, starts copies of its works.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
RearmInPlay101F:
    lda z:zGameSubMode
    cmp #$03
    bne RearmInPlay101F_at0
    rts
RearmInPlay101F_at0:
    lda a:OBJ_STATE,x
    bne RearmInPlay101F_at1
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    and #$F0
    sta a:OBJ_WORK_D,x
    lda a:OBJ_START_ARG,x
    and #$0F
    sta a:OBJ_WORK_E,x
    rts
RearmInPlay101F_at1:
    jsr MoveWithScrollY1020
    lda a:OBJ_WORK_D,x
    bne RearmInPlay101F_at2
    stz z:zTemp00
    bsr StartCopyOfWorks1020_047
    lda z:zTemp00
    beq RearmInPlay101F_at2
    jsr VecNextRandom
    and #$0F
    clc
    adc #$10
    sta a:OBJ_WORK_D,x
    inc a:OBJ_WORK_F,x
    rts
RearmInPlay101F_at2:
    lda a:OBJ_WORK_D,x
    beq RearmInPlay101F_at3
    dec a:OBJ_WORK_D,x
RearmInPlay101F_at3:
    rts

; @routine 12DB:4B2 OrbitTowardPoint12DB
; @run 70:B4B2
; @stop B523
; WHAT IT DOES: Flies turning toward one of four points at random rates; after OBJ_WORK_H frames goes to state 3.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
OrbitTowardPoint12DBPoints = $B523 ; x, y by chance
OrbitTowardPoint12DBRates = $B52B ; turn rate by chance
OrbitTowardPoint12DB:
    lda #$A3
    sta z:zTemp10
    lda #$B4
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_WORK_F,x
    and #$1F
    bne OrbitTowardPoint12DB_at0
    lda #$29
    jsr VecSoundCommand
OrbitTowardPoint12DB_at0:
    lda #$C0
    sta z:zTemp00
    lda #$00
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    jsr VecNextRandom
    and #$03
    asl a
    tay
    lda #$00
    sta z:zTemp09
    lda a:OrbitTowardPoint12DBPoints,y
    sta z:zTemp08
    lda #$00
    sta z:zTemp0B
    lda a:OrbitTowardPoint12DBPoints+1,y
    sta z:zTemp0A
    jsr VecAngleToPoint
    pha
    jsr VecNextRandom
    and #$07
    tay
    lda a:OrbitTowardPoint12DBRates,y
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    pla
    sta z:zTemp02
    jsr VecTurnAngleToward
    sta a:OBJ_WORK_D,x
    dec a:OBJ_WORK_H,x
    bne OrbitTowardPoint12DB_at1
    lda #$80
    sta a:OBJ_WORK_H,x
    lda #$03
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
OrbitTowardPoint12DB_at1:
    rts

; @routine 12DC:670 AimTrailThenSteer12DC
; @run 70:BE70
; @stop BEC2
; WHAT IT DOES: Counts OBJ_WORK_L: turning down while it runs, aiming at the player on its last step, else filling the trail.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y as the caller holds it. Exit: Y and C, which the caller's fall takes.
AimTrailThenSteer12DCTrail = $BA41 ; the leader's angles
AimTrailThenSteer12DC:
    lda a:OBJ_WORK_L,x
    beq AimTrailThenSteer12DC_at0
    dec a:OBJ_WORK_L,x
    bne AimTrailThenSteer12DC_at1
    lda #$1A
    jsr VecSoundCommand
    phx
    inx
    stz z:zTemp08
    stz z:zTemp09
    lda #$F0
    sta z:zTemp0A
    lda #$FF
    sta z:zTemp0B
    jsr VecAngleToPlayerOffset
    plx
    and #$F8
    sta a:OBJ_WORK_D,x
    lda #$01
    sta a:OBJ_WORK_M,x
    rts
AimTrailThenSteer12DC_at0:
    stz a:OBJ_WORK_M,x
    lda a:OBJ_WORK_D,x
    cly
AimTrailThenSteer12DC_at2:
    sta a:AimTrailThenSteer12DCTrail,y
    iny
    cpy #$F0
    bcc AimTrailThenSteer12DC_at2
    rts
AimTrailThenSteer12DC_at1:
    lda #$40
    sta z:zTemp02
    lda #$08
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$F8
    sta a:OBJ_WORK_D,x
    rts

; @routine 161D:37E AimAheadOfOwner161D
; @run 71:C37E
; @stop C3D0
; WHAT IT DOES: Aims at the hit box point of the object in OBJ_WORK_L, off by a random side, and substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
AimAheadOfOwner161DSpreads = $C3D0 ; angle spread by chance
AimAheadOfOwner161D:
    ldy a:OBJ_WORK_L,x
    lda a:OBJ_HITBOX_DX,y
    sta z:zTemp00
    lda a:OBJ_FACING_LEFT,y
    beq AimAheadOfOwner161D_at0
    lda z:zTemp00
    eor #$FF
    inc a
    sta z:zTemp00
AimAheadOfOwner161D_at0:
    lda a:OBJ_X_LO,y
    clc
    adc z:zTemp00
    sta z:zTemp08
    lda a:OBJ_X_HI,y
    adc #$00
    sta z:zTemp09
    lda a:OBJ_Y_HI,y
    sta z:zTemp0B
    lda a:OBJ_Y_LO,y
    sta z:zTemp0A
    jsr VecAngleToPoint
    sta z:zTemp02
    lda #$00
    sta z:zTemp00
    lda #$06
    sta z:zTemp01
    jsr VecNextRandom
    and #$01
    tay
    lda z:zTemp02
    clc
    adc a:AimAheadOfOwner161DSpreads,y
    jsr VecSetVelocityFromAngle
    lda #$0A
    sta a:OBJ_WORK_D,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 161E:55A DrawColumnWhenReady161E
; @run 71:CD5A
; @stop CDA9
; WHAT IT DOES: Once off the left edge and not yet drawn: draws four rows of four cells from the argument's tile list.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
DrawColumnWhenReady161EFirst = $CDC5 ; first row by argument
DrawColumnWhenReady161ERows = $CDC9 ; tile index by row
DrawColumnWhenReady161ETiles = $CDD1 ; tile low bytes
DrawColumnWhenReady161E:
    stz z:zTemp08
    jsr VramReadByArg161E
    lda a:VDC_DATA_LO
    ldy a:VDC_DATA_HI
    cmp #$13
    beq DrawColumnWhenReady161E_at0
    lda a:OBJ_X_HI,x
    cmp #$FF
    bne DrawColumnWhenReady161E_at0
    lda a:OBJ_X_LO,x
    bpl DrawColumnWhenReady161E_at0
    lda #$04
    sta z:zTemp00
    stz z:zTemp08
    ldy a:OBJ_WORK_D,x
    lda a:DrawColumnWhenReady161EFirst,y
    tay
DrawColumnWhenReady161E_at2:
    jsr VramWriteByArg161E
    lda a:DrawColumnWhenReady161ERows,y
    phx
    tax
    lda #$04
    sta z:zTemp01
DrawColumnWhenReady161E_at1:
    lda a:DrawColumnWhenReady161ETiles,x
    sta a:VDC_DATA_LO
    st2 #$B1
    inx
    dec z:zTemp01
    bne DrawColumnWhenReady161E_at1
    plx
    iny
    lda z:zTemp08
    clc
    adc #$40
    sta z:zTemp08
    dec z:zTemp00
    bne DrawColumnWhenReady161E_at2
DrawColumnWhenReady161E_at0:
    rts
