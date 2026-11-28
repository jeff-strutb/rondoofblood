; @routine 160E:0FB ResetScrollAndSetUpSection160E
; @run 6B:88FB
; WHAT IT DOES: Keeps ScrollXHiScreen and ScrollXLo in zBiosAl-Ah, clears the scroll bytes from ScrollXFrac and the
; column blocks and the player's sprite flip, loads the section's entry (LoadStageEntryU, zField8E kept), maps
; overlay bank 7 and runs StageSetUpScroll; when the table says the raster effect needs it, clears again, loads the
; entry again and runs StageSetUpScrollByEffect; then clears once more and runs into LoadStageEntryU (Stage 0E's
; overlay).
; HOW: TAI fills from KernelZeros ($30 and $88 bytes), PHA/PLA of zField8E around the loads, a table read by
; zRasterEffect.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
ResetScrollAndSetUpSection160EByEffect = $88CE ; 1 when the raster effect needs the second set-up, 0 not, for each zRasterEffect
ResetScrollAndSetUpSection160E:
    lda a:ScrollXHiScreen
    sta z:zBiosAl
    lda a:ScrollXLo
    sta z:zBiosAh
    tai KernelZeros,ScrollXFrac,$0030
    tai KernelZeros,ScrollColumnBlocks,$0088
    stz a:OBJ_SPRITE_FLIP
    lda z:zField8E
    pha
    bsr LoadStageEntryU
    pla
    sta z:zField8E
    jsr MapOverlayBank7
    jsr StageSetUpScroll
    ldy z:zRasterEffect
    lda a:ResetScrollAndSetUpSection160EByEffect,y
    beq ResetScrollAndSetUpSection160E_at0
    tai KernelZeros,ScrollXFrac,$0030
    tai KernelZeros,ScrollColumnBlocks,$0088
    lda z:zField8E
    pha
    bsr LoadStageEntryU
    pla
    sta z:zField8E
    jsr StageSetUpScrollByEffect
ResetScrollAndSetUpSection160E_at0:
    tai KernelZeros,ScrollXFrac,$0030
    tai KernelZeros,ScrollColumnBlocks,$0088

; @routine 161B:3B7 HeadForRandomPoint161B
; @run 70:B3B7
; WHAT IT DOES: Counts OBJ_WORK_K down; at zero reloads it with $60 to $9F at random, sets OBJ_WORK_D $30 and steps
; the state on (substate 0). Otherwise animates, every 32 counts of OBJ_WORK_E turns by its side of the player,
; every $30 to $6F frames picks one of eight points at random (OBJ_WORK_I), moves at angle OBJ_WORK_F with speed
; OBJ_WORK_G-H, turns that angle two steps toward the point, and speeds up by $10/256 to $1C0 while within 4 of the
; point's angle, else slows by $10/256 to $80 (Stage 0E's overlay).
; HOW: DEC and NextRandom; StepObjectFrames with the list at $B52A, SideOfPlayer, SetVelocityFromAngle and
; ApplyVelocity, a four-byte table read by OBJ_WORK_I, AngleToPoint, TurnAngleToward (even angles), 16-bit adds and
; subtracts.
; WAITS: no.
; Entry: X the object; A as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
HeadForRandomPoint161BPoints = $B49E ; a point's X then Y, a word each, for each OBJ_WORK_I 0 to 7
HeadForRandomPoint161B:
    dec a:OBJ_WORK_K,x
    bne HeadForRandomPoint161B_at0
    jsr VecNextRandom
    and #$3F
    clc
    adc #$60
    sta a:OBJ_WORK_K,x
    lda #$30
    sta a:OBJ_WORK_D,x
    inc a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts
HeadForRandomPoint161B_at0:
    lda a:OBJ_WORK_E,x
    and #$1F
    bne HeadForRandomPoint161B_at1
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
HeadForRandomPoint161B_at1:
    lda #$2A
    sta z:zTemp10
    lda #$B5
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_WORK_J,x
    bne HeadForRandomPoint161B_at2
    jsr VecNextRandom
    and #$3F
    clc
    adc #$30
    sta a:OBJ_WORK_J,x
    jsr VecNextRandom
    and #$07
    sta a:OBJ_WORK_I,x
HeadForRandomPoint161B_at2:
    dec a:OBJ_WORK_J,x
    lda a:OBJ_WORK_H,x
    sta z:zTemp00
    lda a:OBJ_WORK_G,x
    sta z:zTemp01
    lda a:OBJ_WORK_F,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_I,x
    asl a
    asl a
    tay
    lda a:HeadForRandomPoint161BPoints,y
    sta z:zTemp08
    lda a:HeadForRandomPoint161BPoints+1,y
    sta z:zTemp09
    lda a:HeadForRandomPoint161BPoints+2,y
    sta z:zTemp0A
    lda a:HeadForRandomPoint161BPoints+3,y
    sta z:zTemp0B
    jsr VecAngleToPoint
    sta z:zTemp02
    lda #$02
    sta z:zTemp00
    lda a:OBJ_WORK_F,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$FE
    sta a:OBJ_WORK_F,x
    sec
    sbc z:zTemp02
    clc
    adc #$04
    cmp #$08
    bcs HeadForRandomPoint161B_at3
    lda a:OBJ_WORK_G,x
    cmp #$01
    bcc HeadForRandomPoint161B_at4
    lda a:OBJ_WORK_H,x
    cmp #$C0
    bcc HeadForRandomPoint161B_at4
    lda #$01
    sta a:OBJ_WORK_G,x
    lda #$C0
    sta a:OBJ_WORK_H,x
    rts
HeadForRandomPoint161B_at4:
    lda a:OBJ_WORK_H,x
    clc
    adc #$10
    sta a:OBJ_WORK_H,x
    lda a:OBJ_WORK_G,x
    adc #$00
    sta a:OBJ_WORK_G,x
HeadForRandomPoint161B_at6:
    rts
HeadForRandomPoint161B_at3:
    lda a:OBJ_WORK_G,x
    bne HeadForRandomPoint161B_at5
    lda a:OBJ_WORK_H,x
    cmp #$80
    bcc HeadForRandomPoint161B_at6
HeadForRandomPoint161B_at5:
    lda a:OBJ_WORK_H,x
    sec
    sbc #$10
    sta a:OBJ_WORK_H,x
    lda a:OBJ_WORK_G,x
    sbc #$00
    sta a:OBJ_WORK_G,x
    rts

; @routine 161B:7C6 State6WhenBit7_161B
; @run 70:B7C6
; WHAT IT DOES: With bit 7 of the object's hit flags set, goes to state 6 (Stage 0E's overlay).
; HOW: LDA, AND, STA.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
State6WhenBit7_161B:
    lda a:OBJ_HIT_STATUS,x
    and #$80
    beq State6WhenBit7_161B_at0
    lda #$06
    sta a:OBJ_STATE,x
State6WhenBit7_161B_at0:
    rts

; @routine 161B:7D3 StartWorkD50_161B
; @run 70:B7D3
; WHAT IT DOES: Starts the object with OBJ_WORK_D $50 and OBJ_WORK_E and OBJ_WORK_F 0 (Stage 0E's overlay).
; HOW: LoadObjectRecord and stores.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartWorkD50_161B:
    jsr VecLoadObjectRecord
    lda #$50
    sta a:OBJ_WORK_D,x
    stz a:OBJ_WORK_E,x
    stz a:OBJ_WORK_F,x
    rts

; @routine 161B:7E2 LandThenNextState161B
; @run 70:B7E2
; WHAT IT DOES: Falls and lands with probe height 4, stepping the state on when it lands (Stage 0E's overlay).
; HOW: StopOnLanding's carry, INC.
; WAITS: no.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
LandThenNextState161B:
    lda #$04
    jsr VecStopOnLanding
    bcc LandThenNextState161B_at0
    inc a:OBJ_STATE,x
LandThenNextState161B_at0:
    rts

; @routine 161B:7ED DriftTowardUntilNear161B
; @run 70:B7ED
; WHAT IT DOES: Moves (AnimateThenDrift161C) with OBJ_WORK_E the side of the player, goes to state 3 once the
; player is less than $4C away, then checks the ground ahead (CheckGroundAhead161C) (Stage 0E's overlay).
; HOW: A call, SideOfPlayer, DistanceXToPlayer and a compare, then the piece.
; WAITS: no.
; Entry: X as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
DriftTowardUntilNear161B:
    jsr AnimateThenDrift161C
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_WORK_E,x
    jsr VecDistanceXToPlayer
    cmp #$4C
    bcs DriftTowardUntilNear161B_at0
    lda #$03
    sta a:OBJ_STATE,x
DriftTowardUntilNear161B_at0:
    jmp CheckGroundAhead161C

; @routine 161C:097 CheckGroundAhead161C
; @run 70:B897
; WHAT IT DOES: Probes the floor; unless all three columns have floor, or when a wall probe finds a wall, restarts
; the animation in state 5, substate 0; otherwise counts OBJ_WORK_D down and at zero restarts the animation in
; state 4 (Stage 0E's overlay).
; HOW: ProbeTerrain request 9, an AND of the three TileHit bytes, ProbeTerrain request $22, stores or DEC.
; WAITS: no.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
CheckGroundAhead161C:
    lda #$04
    sta z:SpriteFlipMask
    lda #$09
    jsr VecProbeTerrain
    lda a:TileHit
    and a:TileDepthX-3
    and a:TileDepthX-2
    and #$01
    beq CheckGroundAhead161C_at0
    lda #$04
    sta z:SpriteFlipMask
    lda #$22
    jsr VecProbeTerrain
    and #$02
    beq CheckGroundAhead161C_at1
CheckGroundAhead161C_at0:
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_SUBSTATE,x
    lda #$05
    sta a:OBJ_STATE,x
    rts
CheckGroundAhead161C_at1:
    dec a:OBJ_WORK_D,x
    bne CheckGroundAhead161C_at2
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$04
    sta a:OBJ_STATE,x
CheckGroundAhead161C_at2:
    rts

; @routine 161C:0DA DriftAwayUntilFar161C
; @run 70:B8DA
; WHAT IT DOES: Moves (AnimateThenDrift161C) with OBJ_WORK_E away from the player, goes to state 2 once the player
; is $6C or more away, then checks the ground ahead (CheckGroundAhead161C) (Stage 0E's overlay).
; HOW: A call, SideOfPlayer flipped, DistanceXToPlayer and a compare, then the piece.
; WAITS: no.
; Entry: X as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
DriftAwayUntilFar161C:
    jsr AnimateThenDrift161C
    jsr VecSideOfPlayer
    and #$01
    eor #$01
    sta a:OBJ_WORK_E,x
    jsr VecDistanceXToPlayer
    cmp #$6C
    bcc DriftAwayUntilFar161C_at0
    lda #$02
    sta a:OBJ_STATE,x
DriftAwayUntilFar161C_at0:
    jmp CheckGroundAhead161C

; @routine 161C:17D LandThenNextSubstate161C
; @run 70:B97D
; WHAT IT DOES: Falls and lands with probe height 4, stepping the substate on when it lands (Stage 0E's overlay).
; HOW: StopOnLanding's carry, INC.
; WAITS: no.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
LandThenNextSubstate161C:
    lda #$04
    jsr VecStopOnLanding
    bcc LandThenNextSubstate161C_at0
    inc a:OBJ_SUBSTATE,x
LandThenNextSubstate161C_at0:
    rts

; @routine 161C:41A StepTowardUntilNear161C
; @run 70:BC1A
; WHAT IT DOES: Moves (ListByStateThenProbe161C) facing by its side of the player with OBJ_WORK_E the same, goes to
; state 5 once the player is less than $4C away, then counts down (CountDownToState6_161C) (Stage 0E's overlay).
; HOW: A call, SideOfPlayer, DistanceXToPlayer and a compare, then the piece.
; WAITS: no.
; Entry: X as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
StepTowardUntilNear161C:
    jsr ListByStateThenProbe161C
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    sta a:OBJ_WORK_E,x
    jsr VecDistanceXToPlayer
    cmp #$4C
    bcs StepTowardUntilNear161C_at0
    lda #$05
    sta a:OBJ_STATE,x
StepTowardUntilNear161C_at0:
    jmp CountDownToState6_161C

; @routine 161C:47F CountDownToState6_161C
; @run 70:BC7F
; WHAT IT DOES: Counts OBJ_WORK_D down; once it is 0 goes to state 6, substate 0 (Stage 0E's overlay).
; HOW: DEC or stores.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CountDownToState6_161C:
    lda a:OBJ_WORK_D,x
    beq CountDownToState6_161C_at0
    dec a:OBJ_WORK_D,x
    rts
CountDownToState6_161C_at0:
    lda #$06
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts

; @routine 161C:491 StepAwayUntilFar161C
; @run 70:BC91
; WHAT IT DOES: Moves (ListByStateThenProbe161C) facing by its side of the player with OBJ_WORK_E away from the
; player, goes to state 4 once the player is $6C or more away, then counts down (CountDownToState6_161C) (Stage
; 0E's overlay).
; HOW: A call, SideOfPlayer and its flip, DistanceXToPlayer and a compare, then the piece.
; WAITS: no.
; Entry: X as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
StepAwayUntilFar161C:
    jsr ListByStateThenProbe161C
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_WORK_E,x
    jsr VecDistanceXToPlayer
    cmp #$6C
    bcc StepAwayUntilFar161C_at0
    lda #$04
    sta a:OBJ_STATE,x
StepAwayUntilFar161C_at0:
    jmp CountDownToState6_161C

; @routine 161C:4C8 AlternateSubstate1Or2_161C
; @run 70:BCC8
; WHAT IT DOES: Restarts the animation and goes to substate 1 or 2 by OBJ_WORK_G's bit 0, counting OBJ_WORK_G up
; (Stage 0E's overlay).
; HOW: Stores, an AND and INC.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
AlternateSubstate1Or2_161C:
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda a:OBJ_WORK_G,x
    and #$01
    inc a
    sta a:OBJ_SUBSTATE,x
    inc a:OBJ_WORK_G,x
    rts

; @routine 161C:7DA FindObjectNear161C
; @run 70:BFDA
; WHAT IT DOES: Looks through slots 1 to $F for an object on the first screen whose hit box point (its X plus
; OBJ_HITBOX_DX turned by its facing) is less than $3C across and $30 up or down from this object; the first found
; goes in OBJ_WORK_L (Stage 0E's overlay).
; HOW: A loop over Y with absolute differences of the low bytes.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: C set and OBJ_WORK_L the slot when one is found, C clear (Y
; $10) when none.
FindObjectNear161C:
    ldy #$01
FindObjectNear161C_at4:
    lda a:OBJ_KIND,y
    beq FindObjectNear161C_at0
    lda a:OBJ_X_HI,y
    ora a:OBJ_Y_HI,y
    bne FindObjectNear161C_at0
    lda a:OBJ_HITBOX_DX,y
    sta z:zTemp00
    lda a:OBJ_FACING_LEFT,y
    beq FindObjectNear161C_at1
    lda z:zTemp00
    eor #$FF
    inc a
    sta z:zTemp00
FindObjectNear161C_at1:
    lda a:OBJ_X_LO,y
    clc
    adc z:zTemp00
    sec
    sbc a:OBJ_X_LO,x
    bcs FindObjectNear161C_at2
    eor #$FF
    inc a
FindObjectNear161C_at2:
    cmp #$3C
    bcs FindObjectNear161C_at0
    lda a:OBJ_Y_LO,y
    sec
    sbc a:OBJ_Y_LO,x
    bcs FindObjectNear161C_at3
    eor #$FF
    inc a
FindObjectNear161C_at3:
    cmp #$30
    bcs FindObjectNear161C_at0
    tya
    sta a:OBJ_WORK_L,x
    sec
    rts
FindObjectNear161C_at0:
    iny
    cpy #$10
    bcc FindObjectNear161C_at4
    clc
    rts

; @routine 161D:089 WaitLevelWithPlayer161D
; @run 71:C089
; @stop C0B2
; WHAT IT DOES: Turns by its side of the player; in substate 0 animates, and once the player is less than $18 away
; along Y restarts the animation and steps the substate on; in any other substate runs StartKind4BAtListEnd161D
; (Stage 0E's overlay).
; HOW: SideOfPlayer, StepObjectFrames with the list at $C0B2, DistanceYToPlayer and a compare.
; WAITS: no.
; Entry: X the object; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
WaitLevelWithPlayer161D:
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    lda a:OBJ_SUBSTATE,x
    bne StartKind4BAtListEnd161D
    lda #$B2
    sta z:zTemp10
    lda #$C0
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr VecDistanceYToPlayer
    cmp #$18
    bcs WaitLevelWithPlayer161D_at0
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
WaitLevelWithPlayer161D_at0:
    rts

; @routine 161D:0BD StartKind4BAtListEnd161D
; @run 71:C0BD
; WHAT IT DOES: Animates; when the list ends, starts an object of kind $4B at its place in slot $12 and steps the
; state on, substate 0 (Stage 0E's overlay).
; HOW: StepObjectFrames with the list at $C0DB, ClearObjectInY and StartObjectAtPlace, stores.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartKind4BAtListEnd161D:
    lda #$DB
    sta z:zTemp10
    lda #$C0
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne StartKind4BAtListEnd161D_at0
    ldy #$12
    jsr VecClearObjectInY
    lda #$4B
    jsr VecStartObjectAtPlace
    inc a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
StartKind4BAtListEnd161D_at0:
    rts

; @routine 161D:0F0 CountDownThenState3_161D
; @run 71:C0F0
; WHAT IT DOES: Every eighth count of OBJ_WORK_E plays sound $22 when on the first screen; counts OBJ_WORK_K down,
; at zero restarts the animation with OBJ_WORK_K $C0 in state 3, substate 4, else runs HeadForPointByArg161D (Stage
; 0E's overlay).
; HOW: An AND, SoundIfOnFirstScreen, DEC, stores or the branch.
; WAITS: no.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
CountDownThenState3_161D:
    lda a:OBJ_WORK_E,x
    and #$07
    bne CountDownThenState3_161D_at0
    lda #$22
    jsr VecSoundIfOnFirstScreen
CountDownThenState3_161D_at0:
    dec a:OBJ_WORK_K,x
    bne HeadForPointByArg161D
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$C0
    sta a:OBJ_WORK_K,x
    lda #$03
    sta a:OBJ_STATE,x
    lda #$04
    sta a:OBJ_SUBSTATE,x
    rts

; @routine 161D:117 HeadForPointByArg161D
; @run 71:C117
; WHAT IT DOES: Turns by its side of the player and animates, moves at angle OBJ_WORK_F with speed OBJ_WORK_G-H,
; turns that angle four steps toward a point OBJ_START_ARG picks (a level place less the scroll's Y), and speeds up
; by $18/256 to $240 while within 4 of the point's angle, else slows by $10/256 to $E0 (Stage 0E's overlay).
; HOW: SideOfPlayer, StepObjectFrames with the list at $C1D0, SetVelocityFromAngle and ApplyVelocity, a four-byte
; table read less ScrollYLo and ScrollYHiScreen, AngleToPoint, TurnAngleToward (multiples of 4), 16-bit adds and
; subtracts.
; WAITS: no.
; Entry: X the object; A as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
HeadForPointByArg161DPoints = $C1C8 ; the point's X then Y in the level, a word each, per OBJ_START_ARG
HeadForPointByArg161D:
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    lda #$D0
    sta z:zTemp10
    lda #$C1
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_WORK_H,x
    sta z:zTemp00
    lda a:OBJ_WORK_G,x
    sta z:zTemp01
    lda a:OBJ_WORK_F,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_START_ARG,x
    asl a
    asl a
    tay
    lda a:HeadForPointByArg161DPoints,y
    sta z:zTemp08
    lda a:HeadForPointByArg161DPoints+1,y
    sta z:zTemp09
    lda a:HeadForPointByArg161DPoints+2,y
    sec
    sbc a:ScrollYLo
    sta z:zTemp0A
    lda a:HeadForPointByArg161DPoints+3,y
    sec
    sbc a:ScrollYHiScreen
    sta z:zTemp0B
    jsr VecAngleToPoint
    sta z:zTemp02
    lda #$04
    sta z:zTemp00
    lda a:OBJ_WORK_F,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$FC
    sta a:OBJ_WORK_F,x
    sec
    sbc z:zTemp02
    clc
    adc #$04
    cmp #$08
    bcs HeadForPointByArg161D_at0
    lda a:OBJ_WORK_G,x
    cmp #$02
    bcc HeadForPointByArg161D_at1
    lda a:OBJ_WORK_H,x
    cmp #$40
    bcc HeadForPointByArg161D_at1
    lda #$02
    sta a:OBJ_WORK_G,x
    lda #$40
    sta a:OBJ_WORK_H,x
    rts
HeadForPointByArg161D_at1:
    lda a:OBJ_WORK_H,x
    clc
    adc #$18
    sta a:OBJ_WORK_H,x
    lda a:OBJ_WORK_G,x
    adc #$00
    sta a:OBJ_WORK_G,x
HeadForPointByArg161D_at3:
    rts
HeadForPointByArg161D_at0:
    lda a:OBJ_WORK_G,x
    bne HeadForPointByArg161D_at2
    lda a:OBJ_WORK_H,x
    cmp #$E0
    bcc HeadForPointByArg161D_at3
HeadForPointByArg161D_at2:
    lda a:OBJ_WORK_H,x
    sec
    sbc #$10
    sta a:OBJ_WORK_H,x
    lda a:OBJ_WORK_G,x
    sbc #$00
    sta a:OBJ_WORK_G,x
    rts

; @routine 161D:1FB ClearHoldSetRise161D
; @run 71:C1FB
; WHAT IT DOES: Clears OBJ_WORK_N (the hold of HoldPlayerOnLightHit161D), sets OBJ_WORK_K $C0 and Y speed $FC00 and
; steps the substate on (Stage 0E's overlay).
; HOW: Stores and INC.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ClearHoldSetRise161D:
    stz a:OBJ_WORK_N,x
    lda #$C0
    sta a:OBJ_WORK_K,x
    lda #$00
    sta a:OBJ_VY_LO,x
    lda #$FC
    sta a:OBJ_VY_HI,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 161D:243 MoveWhileAbovePlayer161D
; @run 71:C243
; WHAT IT DOES: Animates, runs HoldPlayerOnLightHit161D and moves; once it holds the player sets OBJ_WORK_D $30 and
; substate 5; otherwise, when it is not above the player or OBJ_WORK_D counts down to zero, restarts the animation
; with OBJ_WORK_D $18 and steps the substate on (Stage 0E's overlay).
; HOW: StepObjectFrames with the list at $C238, a call, ApplyVelocity, a test of OBJ_WORK_N, SideOfPlayer's bit 1,
; DEC.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
MoveWhileAbovePlayer161D:
    lda #$38
    sta z:zTemp10
    lda #$C2
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr HoldPlayerOnLightHit161D
    jsr VecApplyVelocity
    lda a:OBJ_WORK_N,x
    beq MoveWhileAbovePlayer161D_at0
    lda #$30
    sta a:OBJ_WORK_D,x
    lda #$05
    sta a:OBJ_SUBSTATE,x
    rts
MoveWhileAbovePlayer161D_at0:
    jsr VecSideOfPlayer
    and #$02
    beq MoveWhileAbovePlayer161D_at1
    dec a:OBJ_WORK_D,x
    bne MoveWhileAbovePlayer161D_at2
MoveWhileAbovePlayer161D_at1:
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$18
    sta a:OBJ_WORK_D,x
    inc a:OBJ_SUBSTATE,x
MoveWhileAbovePlayer161D_at2:
    rts

; @routine 161D:292 HeadForPointThenState2_161D
; @run 71:C292
; WHAT IT DOES: Runs HeadForPointByArg161D and counts OBJ_WORK_D down; at zero goes to state 2, substate 0 (Stage
; 0E's overlay).
; HOW: A call, DEC, stores.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
HeadForPointThenState2_161D:
    jsr HeadForPointByArg161D
    dec a:OBJ_WORK_D,x
    bne HeadForPointThenState2_161D_at0
    lda #$02
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
HeadForPointThenState2_161D_at0:
    rts

; @routine 161D:2D5 RiseFacingByArg161D
; @run 71:C2D5
; WHAT IT DOES: Animates, runs HoldPlayerOnLightHit161D, faces as OBJ_START_ARG picks and moves up a pixel; counts
; OBJ_WORK_D down and at zero restarts the animation and steps the substate on (Stage 0E's overlay).
; HOW: StepObjectFrames with the list at $C238, a call, a table read, ApplyVelocityY with speed $FF00, DEC.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
RiseFacingByArg161DFacings = $C308 ; OBJ_FACING_LEFT for each OBJ_START_ARG
RiseFacingByArg161D:
    lda #$38
    sta z:zTemp10
    lda #$C2
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr HoldPlayerOnLightHit161D
    ldy a:OBJ_START_ARG,x
    lda a:RiseFacingByArg161DFacings,y
    sta a:OBJ_FACING_LEFT,x
    lda #$FF
    sta a:OBJ_VY_HI,x
    lda #$00
    sta a:OBJ_VY_LO,x
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseFacingByArg161D_at0
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
RiseFacingByArg161D_at0:
    rts

; @routine 161D:30A LaunchPlayerAtStep3_161D
; @run 71:C30A
; WHAT IT DOES: Before animation step 3 runs HoldPlayerOnLightHit161D; animates, and when the list moves to step 3
; gives the player an X speed OBJ_START_ARG picks and Y speed $F900; when the list ends sets OBJ_WORK_D $40 and
; substate 3 (Stage 0E's overlay).
; HOW: A compare of OBJ_ANIM_STEP, StepObjectFrames with the list at $C351 and its flags, stores into slot 0's
; speed.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
LaunchPlayerAtStep3_161DSpeeds = $C362 ; the player's X speed for each OBJ_START_ARG, a word each
LaunchPlayerAtStep3_161D:
    lda a:OBJ_ANIM_STEP,x
    cmp #$03
    bcs LaunchPlayerAtStep3_161D_at0
    jsr HoldPlayerOnLightHit161D
LaunchPlayerAtStep3_161D_at0:
    lda #$51
    sta z:zTemp10
    lda #$C3
    sta z:zTemp11
    jsr VecStepObjectFrames
    beq LaunchPlayerAtStep3_161D_at1
    bcc LaunchPlayerAtStep3_161D_at2
    lda a:OBJ_ANIM_STEP,x
    cmp #$03
    bne LaunchPlayerAtStep3_161D_at2
    lda a:OBJ_START_ARG,x
    asl a
    tay
    lda a:LaunchPlayerAtStep3_161DSpeeds,y
    sta a:OBJ_VX_LO
    lda a:LaunchPlayerAtStep3_161DSpeeds+1,y
    sta a:OBJ_VX_HI
    lda #$F9
    sta a:OBJ_VY_HI
    lda #$00
    sta a:OBJ_VY_LO
    rts
LaunchPlayerAtStep3_161D_at1:
    lda #$40
    sta a:OBJ_WORK_D,x
    lda #$03
    sta a:OBJ_SUBSTATE,x
LaunchPlayerAtStep3_161D_at2:
    rts

; @routine 161D:507 HoldPlayerOnLightHit161D
; @run 71:C507
; WHAT IT DOES: Outside sub-mode 4: with OBJ_WORK_N clear, a hit of 1 to 4 taken this frame stores the player's X
; and Y offsets from the object in OBJ_WORK_O-P and sets OBJ_WORK_N; with OBJ_WORK_N set, puts the player at the
; object's place moved by those offsets, steps the X offset a pixel toward the value OBJ_START_ARG picks and the Y
; offset toward $20, gives the player slot $16's X speed and Y speed $FF00, and forces its pad to 0 for 2 frames
; (Stage 0E's overlay).
; HOW: Low-byte subtracts from slot 0; CopyObjectPlace into slot 0, the offsets as its speed high bytes and
; ApplyVelocity, steps of +1 or -1 by sign, stores into slot 0's OBJ_WORK_E (OBJ_PAD_FORCE_FRAMES) and OBJ_WORK_F
; (OBJ_PAD_FORCED).
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
HoldPlayerOnLightHit161DTargets = $C59A ; added to the X offset for the test, per OBJ_START_ARG: the offset aimed at, negated
HoldPlayerOnLightHit161DSteps = $C5A2 ; the step for an offset not yet there: -1 when above it, +1 when below
HoldPlayerOnLightHit161D:
    lda z:zGameSubMode
    cmp #$04
    beq HoldPlayerOnLightHit161D_at0
    lda a:OBJ_WORK_N,x
    bne HoldPlayerOnLightHit161D_at1
    lda a:OBJ_HIT_TAKEN,x
    beq HoldPlayerOnLightHit161D_at0
    cmp #$05
    bcs HoldPlayerOnLightHit161D_at0
    lda a:OBJ_X_LO
    sec
    sbc a:OBJ_X_LO,x
    sta a:OBJ_WORK_O,x
    lda a:OBJ_Y_LO
    sec
    sbc a:OBJ_Y_LO,x
    sta a:OBJ_WORK_P,x
    lda #$01
    sta a:OBJ_WORK_N,x
HoldPlayerOnLightHit161D_at0:
    rts
HoldPlayerOnLightHit161D_at1:
    ldy #$00
    jsr VecCopyObjectPlace
    lda a:OBJ_WORK_O,x
    sta a:OBJ_VX_HI
    lda a:OBJ_WORK_P,x
    sta a:OBJ_VY_HI
    sxy
    jsr VecApplyVelocity
    sxy
    ldy a:OBJ_START_ARG,x
    lda a:OBJ_WORK_O,x
    clc
    adc a:HoldPlayerOnLightHit161DTargets,y
    beq HoldPlayerOnLightHit161D_at2
    rol a
    rol a
    and #$01
    tay
    lda a:OBJ_WORK_O,x
    clc
    adc a:HoldPlayerOnLightHit161DSteps,y
    sta a:OBJ_WORK_O,x
HoldPlayerOnLightHit161D_at2:
    lda a:OBJ_WORK_P,x
    sec
    sbc #$20
    beq HoldPlayerOnLightHit161D_at3
    rol a
    rol a
    and #$01
    tay
    lda a:OBJ_WORK_P,x
    clc
    adc a:HoldPlayerOnLightHit161DSteps,y
    sta a:OBJ_WORK_P,x
HoldPlayerOnLightHit161D_at3:
    lda a:OBJ_VX_HI+22
    sta a:OBJ_VX_HI
    lda a:OBJ_VX_LO+22
    sta a:OBJ_VX_LO
    lda #$FF
    sta a:OBJ_VY_HI
    stz a:OBJ_VY_LO
    lda #$02
    sta a:OBJ_WORK_E
    stz a:OBJ_WORK_F
    rts

; @routine 161D:701 SubstateByCount161D
; @run 71:C701
; WHAT IT DOES: Restarts the animation and goes to the substate a table gives by OBJ_WORK_G's low three bits,
; counting OBJ_WORK_G up (Stage 0E's overlay).
; HOW: Stores, a table read, INC.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SubstateByCount161DSubstates = $C717 ; the substate for each count 0 to 7
SubstateByCount161D:
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda a:OBJ_WORK_G,x
    and #$07
    tay
    lda a:SubstateByCount161DSubstates,y
    sta a:OBJ_SUBSTATE,x
    inc a:OBJ_WORK_G,x
    rts

; @routine 161D:78D SpeedByFacing161D
; @run 71:C78D
; WHAT IT DOES: Sets the X speed by the facing and steps the substate on (Stage 0E's overlay).
; HOW: A word table read by OBJ_FACING_LEFT, INC.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SpeedByFacing161DSpeeds = $C7A2 ; the X speed for facing right, then left, a word each
SpeedByFacing161D:
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:SpeedByFacing161DSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:SpeedByFacing161DSpeeds+1,y
    sta a:OBJ_VX_HI,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 161E:125 StartDelayedFallByArg161E
; @run 71:C925
; @stop C943
; WHAT IT DOES: In state 0 starts the object with attribute $10, frame $74 plus OBJ_START_ARG and a wait in
; OBJ_WORK_D by OBJ_START_ARG; in any other state runs FallSpawningKind9B161E (Stage 0E's overlay).
; HOW: LoadObjectRecord, a table read, an add.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
StartDelayedFallByArg161EWaits = $C943 ; OBJ_WORK_D, the frames before the fall, for each OBJ_START_ARG
StartDelayedFallByArg161E:
    lda a:OBJ_STATE,x
    bne FallSpawningKind9B161E
    jsr VecLoadObjectRecord
    lda #$10
    sta a:OBJ_SPRITE_ATTR,x
    ldy a:OBJ_START_ARG,x
    lda a:StartDelayedFallByArg161EWaits,y
    sta a:OBJ_WORK_D,x
    tya
    clc
    adc #$74
    sta a:OBJ_FRAME,x
    rts

; @routine 161E:149 FallSpawningKind9B161E
; @run 71:C949
; WHAT IT DOES: Counts OBJ_WORK_D down; once it is 0 adds $10/256 to the Y speed and moves down by it, and when
; zWaveCounter's low three bits equal OBJ_START_ARG starts an object of kind $9B at its place in a free slot from
; $30, with its facing, moved once by a pixel offset OBJ_START_ARG picks, turned by the facing (Stage 0E's
; overlay).
; HOW: DEC, a 16-bit add, ApplyVelocityY, FindFreeSlotFrom30, StartObjectAtPlace, two table reads into the new
; object's speed high bytes, SXY around NegateVelocityX and ApplyVelocity.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as
; its last instruction or call left them.
FallSpawningKind9B161EOffsets = $C9A0 ; the new object's X then Y offset in pixels, a pair per OBJ_START_ARG
FallSpawningKind9B161E:
    lda a:OBJ_WORK_D,x
    beq FallSpawningKind9B161E_at0
    dec a:OBJ_WORK_D,x
    rts
FallSpawningKind9B161E_at0:
    lda a:OBJ_VY_LO,x
    clc
    adc #$10
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    lda z:zWaveCounter
    and #$07
    cmp a:OBJ_START_ARG,x
    bne FallSpawningKind9B161E_at1
    jsr VecFindFreeSlotFrom30
    bcc FallSpawningKind9B161E_at1
    lda #$9B
    jsr VecStartObjectAtPlace
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_FACING_LEFT,y
    phx
    lda a:OBJ_START_ARG,x
    asl a
    tax
    lda a:FallSpawningKind9B161EOffsets,x
    sta a:OBJ_VX_HI,y
    lda a:FallSpawningKind9B161EOffsets+1,x
    sta a:OBJ_VY_HI,y
    sxy
    lda a:OBJ_FACING_LEFT,x
    beq FallSpawningKind9B161E_at2
    jsr VecNegateVelocityX
FallSpawningKind9B161E_at2:
    jsr VecApplyVelocity
    sxy
    plx
FallSpawningKind9B161E_at1:
    rts

; @routine 161E:277 CountDownSpawning161E
; @run 71:CA77
; WHAT IT DOES: Counts OBJ_WORK_E down; past 0 runs Frame5NextState161E; at $20 and every eighth count below it
; runs into StartKindA2AtCountHeight161E (Stage 0E's overlay).
; HOW: DEC, compares with $FF and $21, an AND of the low three bits.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CountDownSpawning161E:
    dec a:OBJ_WORK_E,x
    lda a:OBJ_WORK_E,x
    cmp #$FF
    beq Frame5NextState161E
    cmp #$21
    bcs Frame5NextState161E+11
    and #$07
    bne Frame5NextState161E+11

; @routine 161E:289 StartKindA2AtCountHeight161E
; @run 71:CA89
; WHAT IT DOES: Starts an object of kind $A2 at its place in a free slot from $30, its Y low byte from a table by
; OBJ_WORK_E over 8; the piece CountDownSpawning161E runs into and CountDownThenSpreadStates161E jumps to (Stage
; 0E's overlay).
; HOW: FindFreeSlotFrom30, StartObjectAtPlace, a table read by OBJ_WORK_E shifted right three times.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
CountDownSpawning161EHeights = $CBD4 ; Y by the count over 8
StartKindA2AtCountHeight161E:
    jsr VecFindFreeSlotFrom30
    bcc Frame5NextState161E+11
    lda #$A2
    jsr VecStartObjectAtPlace
    lda a:OBJ_WORK_E,x
    lsr a
    lsr a
    lsr a
    phx
    tax
    lda a:CountDownSpawning161EHeights,x
    sta a:OBJ_Y_LO,y
    plx
    rts

; @routine 161E:2A3 Frame5NextState161E
; @run 71:CAA3
; WHAT IT DOES: Sets frame 5, steps the state on and clears OBJ_WORK_E (Stage 0E's overlay).
; HOW: Stores and INC.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
Frame5NextState161E:
    lda #$05
    sta a:OBJ_FRAME,x
    inc a:OBJ_STATE,x
    stz a:OBJ_WORK_E,x
    rts

; @routine 161E:2AF SinkSpawningKindA2_161E
; @run 71:CAAF
; WHAT IT DOES: With OBJ_WORK_E 0 fills its tile block (FillFourColumns161E); adds 2/256 to the Y speed and moves
; down, counts OBJ_WORK_E up and every 64 counts steps the frame on to at most 7; is a block $19 wide and $36 high
; the player can stand on; every eighth count starts an object of kind $A2 in a free slot from $30 at its place
; plus 8 to $17 across and $18 to $27 down at random; is cleared once its Y high byte is not 0 (Stage 0E's
; overlay).
; HOW: A call, a 16-bit add, ApplyVelocityY, INC, ContactWithPlayer, FindFreeSlotFrom30, StartObjectAtPlace,
; NextRandom twice and 16-bit adds to the new object's place.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as
; its last instruction or call left them.
SinkSpawningKindA2_161E:
    lda a:OBJ_WORK_E,x
    bne SinkSpawningKindA2_161E_at0
    jsr FillFourColumns161E
SinkSpawningKindA2_161E_at0:
    lda #$02
    clc
    adc a:OBJ_VY_LO,x
    sta a:OBJ_VY_LO,x
    cla
    adc a:OBJ_VY_HI,x
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    inc a:OBJ_WORK_E,x
    lda a:OBJ_WORK_E,x
    and #$3F
    bne SinkSpawningKindA2_161E_at1
    inc a:OBJ_FRAME,x
    lda a:OBJ_FRAME,x
    cmp #$08
    bne SinkSpawningKindA2_161E_at1
    dec a:OBJ_FRAME,x
SinkSpawningKindA2_161E_at1:
    lda #$19
    sta z:zTemp08
    lda #$36
    sta z:zTemp09
    jsr ContactWithPlayer
    lda a:OBJ_WORK_E,x
    and #$07
    bne SinkSpawningKindA2_161E_at2
    jsr VecFindFreeSlotFrom30
    bcc SinkSpawningKindA2_161E_at2
    lda #$A2
    jsr VecStartObjectAtPlace
    jsr VecNextRandom
    and #$0F
    clc
    adc #$08
    sta z:zTemp00
    jsr VecNextRandom
    and #$0F
    clc
    adc #$18
    sta z:zTemp01
    lda a:OBJ_X_LO,y
    clc
    adc z:zTemp00
    sta a:OBJ_X_LO,y
    lda a:OBJ_X_HI,y
    adc #$00
    sta a:OBJ_X_HI,y
    lda a:OBJ_Y_LO,y
    clc
    adc z:zTemp01
    sta a:OBJ_Y_LO,y
    lda a:OBJ_Y_HI,y
    adc #$00
    sta a:OBJ_Y_HI,y
SinkSpawningKindA2_161E_at2:
    lda a:OBJ_Y_HI,x
    beq LoadColumnOfFour161E+80
    jmp VecClearObject

; @routine 161E:38C WaitPlayerNearThenCount161E
; @run 71:CB8C
; WHAT IT DOES: Runs DrawColumnWhenReady161E; with OBJ_WORK_D 2 and the player less than $24 away along X, sets
; OBJ_WORK_E $21 and steps the state on (Stage 0E's overlay).
; HOW: A call, compares, DistanceXToPlayer.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
WaitPlayerNearThenCount161E:
    jsr DrawColumnWhenReady161E
    lda a:OBJ_WORK_D,x
    cmp #$02
    bne LoadColumnOfFour161E+80
    jsr VecDistanceXToPlayer
    cmp #$24
    bcs LoadColumnOfFour161E+80
    lda #$21
    sta a:OBJ_WORK_E,x
    inc a:OBJ_STATE,x
    rts

; @routine 161E:3E8 SinkAsSlopedBlock161E
; @run 71:CBE8
; WHAT IT DOES: On its first frame sets Y low $9A, moves left a pixel, sets frame 9, starts list channel 1 as kind
; 2 with list $85 plus bits 2 and 3 of OBJ_START_ARG and sends sound command $86, and with OBJ_WORK_G negative
; clears SaveBuffer+$6B to +$6E (bytes of the backup file in RAM with no names of their own). Then each frame adds
; 2/256 to its Y speed and moves down, steps the frame on every 64 counts of OBJ_WORK_E (moving down 4 at frame $0A
; and $18 at $0B, cleared past $0B), and is a block the player can stand on whose height follows the player's X
; distance by a slope set by the frame, with no wall push (Stage 0E's overlay).
; HOW: Stores, StartListChannelKind2, SoundCommand, a 16-bit add, ApplyVelocityY, INC; per frame OBJ_HITBOX_DX 7 or
; 4, DistanceXToPlayer signed by SideOfPlayer, clamps or a division by 5 by subtract loop, ContactWithPlayer,
; zPlayerPush bits 1 and 2 cleared and zPlayerPushDepth 0.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as
; its last instruction or call left them.
SinkAsSlopedBlock161E:
    lda a:OBJ_WORK_H,x
    bne SinkAsSlopedBlock161E_at0
    lda a:OBJ_WORK_E,x
    bne SinkAsSlopedBlock161E_at1
    lda #$9A
    sta a:OBJ_Y_LO,x
    dec a:OBJ_X_LO,x
    lda #$09
    sta a:OBJ_FRAME,x
    phx
    lda a:OBJ_START_ARG,x
    lsr a
    lsr a
    and #$03
    clc
    adc #$85
    ldx #$01
    jsr VecStartListChannelKind2
    plx
    lda #$86
    jsr VecSoundCommand
    lda a:OBJ_WORK_G,x
    bpl SinkAsSlopedBlock161E_at1
    stz a:SaveBuffer+$6B
    stz a:SaveBuffer+$6C
    stz a:SaveBuffer+$6D
    stz a:SaveBuffer+$6E
SinkAsSlopedBlock161E_at1:
    lda a:OBJ_WORK_E,x
    cmp #$01
    bne SinkAsSlopedBlock161E_at0
    inc a:OBJ_WORK_H,x
SinkAsSlopedBlock161E_at0:
    inc a:OBJ_WORK_E,x
    lda #$02
    clc
    adc a:OBJ_VY_LO,x
    sta a:OBJ_VY_LO,x
    cla
    adc a:OBJ_VY_HI,x
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    lda a:OBJ_WORK_E,x
    and #$3F
    bne SinkAsSlopedBlock161E_at2
    inc a:OBJ_FRAME,x
    lda a:OBJ_FRAME,x
    cmp #$0A
    beq SinkAsSlopedBlock161E_at3
    cmp #$0B
    bne SinkAsSlopedBlock161E_at2
    lda a:OBJ_Y_LO,x
    clc
    adc #$18
    sta a:OBJ_Y_LO,x
    bra SinkAsSlopedBlock161E_at2
SinkAsSlopedBlock161E_at3:
    lda a:OBJ_Y_LO,x
    clc
    adc #$04
    sta a:OBJ_Y_LO,x
SinkAsSlopedBlock161E_at2:
    lda a:OBJ_FRAME,x
    cmp #$0B
    beq SinkAsSlopedBlock161E_at4
    bcs SinkAsSlopedBlock161E_at5
    lda a:OBJ_FRAME,x
    cmp #$0A
    beq SinkAsSlopedBlock161E_at6
    jmp SinkAsSlopedBlock161E_at7
SinkAsSlopedBlock161E_at5:
    jmp VecClearObject
SinkAsSlopedBlock161E_at4:
    lda #$07
    sta a:OBJ_HITBOX_DX,x
    jsr VecDistanceXToPlayer
    sta a:OBJ_WORK_F,x
    jsr VecSideOfPlayer
    lsr a
    bcc SinkAsSlopedBlock161E_at8
    cla
    sbc a:OBJ_WORK_F,x
    sta a:OBJ_WORK_F,x
    bra SinkAsSlopedBlock161E_at9
SinkAsSlopedBlock161E_at8:
    lda a:OBJ_WORK_F,x
    cmp #$16
    bcc SinkAsSlopedBlock161E_at10
    lda #$2C
    sec
    sbc a:OBJ_WORK_F,x
    sta a:OBJ_WORK_F,x
SinkAsSlopedBlock161E_at10:
    lda a:OBJ_WORK_F,x
    cmp #$08
    bcc SinkAsSlopedBlock161E_at9
    lda #$08
    sta a:OBJ_WORK_F,x
SinkAsSlopedBlock161E_at9:
    lda a:OBJ_WORK_F,x
    clc
    adc #$3D
    sta z:zTemp09
    lda #$36
    sta z:zTemp08
    bra SinkAsSlopedBlock161E_at11
SinkAsSlopedBlock161E_at6:
    lda #$07
    sta a:OBJ_HITBOX_DX,x
    jsr VecDistanceXToPlayer
    cmp #$20
    bcc SinkAsSlopedBlock161E_at12
    lda #$20
SinkAsSlopedBlock161E_at12:
    sta a:OBJ_WORK_F,x
    jsr VecSideOfPlayer
    lsr a
    bcc SinkAsSlopedBlock161E_at13
    cla
    sbc a:OBJ_WORK_F,x
    sta a:OBJ_WORK_F,x
SinkAsSlopedBlock161E_at13:
    lda a:OBJ_WORK_F,x
    clc
    adc #$3D
    asl a
    ldy #$FF
SinkAsSlopedBlock161E_at14:
    iny
    sbc #$05
    bcs SinkAsSlopedBlock161E_at14
    tya
    clc
    adc #$0E
    sta z:zTemp09
    lda #$36
    sta z:zTemp08
    bra SinkAsSlopedBlock161E_at11
SinkAsSlopedBlock161E_at7:
    lda #$04
    sta a:OBJ_HITBOX_DX,x
    jsr VecDistanceXToPlayer
    sta a:OBJ_WORK_F,x
    jsr VecSideOfPlayer
    lsr a
    bcc SinkAsSlopedBlock161E_at15
    cla
    sbc a:OBJ_WORK_F,x
    sta a:OBJ_WORK_F,x
SinkAsSlopedBlock161E_at15:
    lda a:OBJ_WORK_F,x
    clc
    adc #$3C
    ldy #$FF
SinkAsSlopedBlock161E_at16:
    iny
    sbc #$05
    bcs SinkAsSlopedBlock161E_at16
    tya
    clc
    adc #$1B
    sta z:zTemp09
    lda #$38
    sta z:zTemp08
SinkAsSlopedBlock161E_at11:
    jsr ContactWithPlayer
    lda z:zPlayerPush
    and #$F9
    sta z:zPlayerPush
    stz z:zPlayerPushDepth
    rts

; @routine 161E:799 HitCountdownThenTileRows161E
; @run 71:CF99
; WHAT IT DOES: In state 0 starts the object. In state 1, on a hit of exactly 5 sets the invulnerability timer $10
; and steps the frame down (to $36 when under $31); at $31 sends sound command $85 and steps the state on. In state
; 2 plays StepList161F_03A and on each new frame writes two VRAM words $0111 at the address OBJ_WORK_D picks,
; counting it up; at OBJ_WORK_D 7 starts an object of kind $C0 (sprite set 6, frame $36) at its place in a free
; slot from $30, sets its own frame 0, steps the state on and draws tile script 0, item $0F. In later states draws
; that tile script while its Y is from $FF80 to $FFFF (Stage 0E's overlay).
; HOW: DEC of the state for the branches; a compare of OBJ_HIT_TAKEN, DEC of the frame, SoundCommand; the list's
; carry, SelectVramWriteAddress, a word table read, SelectVramData, ST1/ST2; FindFreeSlotFrom30,
; StartObjectAtPlace; DrawTileScript.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
HitCountdownThenTileRows161EAddresses = $D02C ; the VRAM address for each OBJ_WORK_D 0 to 6, a word each
HitCountdownThenTileRows161E:
    lda a:OBJ_STATE,x
    bne HitCountdownThenTileRows161E_at0
    jmp VecLoadObjectRecord
HitCountdownThenTileRows161E_at0:
    dec a
    bne HitCountdownThenTileRows161E_at1
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bne HitCountdownThenTileRows161E_at2
    lda #$10
    sta a:OBJ_INVULN_TIMER,x
    dec a:OBJ_FRAME,x
    lda a:OBJ_FRAME,x
    cmp #$31
    beq HitCountdownThenTileRows161E_at3
    bcs HitCountdownThenTileRows161E_at2
    lda #$36
    sta a:OBJ_FRAME,x
HitCountdownThenTileRows161E_at2:
    rts
HitCountdownThenTileRows161E_at3:
    lda #$85
    jsr VecSoundCommand
    inc a:OBJ_STATE,x
    rts
HitCountdownThenTileRows161E_at1:
    dec a
    bne HitCountdownThenTileRows161E_at4
    jsr StepList161F_03A
    bcc HitCountdownThenTileRows161E_at2
    lda a:OBJ_WORK_D,x
    cmp #$07
    beq HitCountdownThenTileRows161E_at5
    jsr VecSelectVramWriteAddress
    lda a:OBJ_WORK_D,x
    asl a
    tay
    lda a:HitCountdownThenTileRows161EAddresses,y
    sta a:VDC_DATA_LO
    lda a:HitCountdownThenTileRows161EAddresses+1,y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    st1 #$11
    st2 #$01
    st1 #$11
    st2 #$01
    inc a:OBJ_WORK_D,x
    rts
HitCountdownThenTileRows161E_at5:
    jsr VecFindFreeSlotFrom30
    bcc HitCountdownThenTileRows161E_at6
    lda #$C0
    jsr VecStartObjectAtPlace
    lda #$06
    sta a:OBJ_SPRITE_SET,y
    lda #$36
    sta a:OBJ_FRAME,y
    stz a:OBJ_FRAME,x
HitCountdownThenTileRows161E_at6:
    inc a:OBJ_STATE,x
    bra HitCountdownThenTileRows161E_at7
HitCountdownThenTileRows161E_at4:
    lda a:OBJ_Y_HI,x
    cmp #$FF
    bne HitCountdownThenTileRows161E_at2
    lda a:OBJ_Y_LO,x
    bpl HitCountdownThenTileRows161E_at2
HitCountdownThenTileRows161E_at7:
    lda #$0F
    cly
    jsr VecDrawTileScript
    rts

; @routine 161F:292 StartOnly161F
; @run 71:D292
; WHAT IT DOES: In state 0 starts the object; in any other state does nothing (Stage 0E's overlay).
; HOW: LoadObjectRecord.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartOnly161F:
    lda a:OBJ_STATE,x
    bne StartOnly161F_at0
    jsr VecLoadObjectRecord
StartOnly161F_at0:
    rts

; @routine 161F:29B CopySlotsFlipped161F
; @run 71:D29B
; WHAT IT DOES: In state 0 starts the object with frame 0 and animation timer 9. Otherwise: with the scroll on
; screen 0 or 4 clears itself and every slot after it to $4E (ClearSlotsToEnd161F); with the scroll in the window
; of ScrollInWindow161F runs AnimateCopyOfPlayer161F; else fills the slots after it, to $4E, with flipped copies of
; the objects in slots 0 to $F that IsCopiedSlot161F passes (CopySlotSpriteFlipped161F), the rest blanked
; (BlankFramesToEnd161F) (Stage 0E's overlay).
; HOW: LoadObjectRecord and stores, or compares of ScrollXHiScreen, a call's carry, a loop of X over the slots
; after it and Y over 0 to $F, X kept on the stack.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
CopySlotsFlipped161F:
    lda a:OBJ_STATE,x
    bne CopySlotsFlipped161F_at0
    jsr VecLoadObjectRecord
    stz a:OBJ_FRAME,x
    lda #$09
    sta a:OBJ_ANIM_TIMER,x
    rts
CopySlotsFlipped161F_at0:
    lda a:ScrollXHiScreen
    cmp #$04
    beq ClearSlotsToEnd161F
    cmp #$00
    beq ClearSlotsToEnd161F
    jsr ScrollInWindow161F
    bcc CopySlotsFlipped161F_at1
    jmp AnimateCopyOfPlayer161F
CopySlotsFlipped161F_at1:
    phx
    inx
    cly
CopySlotsFlipped161F_at3:
    jsr CopySlotSpriteFlipped161F
    bcc CopySlotsFlipped161F_at2
    inx
    cpx #$4F
    beq RestoreXReturn161F
CopySlotsFlipped161F_at2:
    iny
    cpy #$10
    beq BlankFramesToEnd161F
    bra CopySlotsFlipped161F_at3

; @routine 161F:2D3 RestoreXReturn161F
; @run 71:D2D3
; WHAT IT DOES: Takes X back from the stack and returns: the end of CopySlotsFlipped161F's loops (Stage 0E's
; overlay).
; HOW: PLX and RTS.
; WAITS: no.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
RestoreXReturn161F:
    plx
    rts

; @routine 161F:2D5 ClearSlotsToEnd161F
; @run 71:D2D5
; WHAT IT DOES: Clears the object in X and every slot after it to $4E (Stage 0E's overlay).
; HOW: A loop of ClearObjectInY.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
ClearSlotsToEnd161F:
    txa
    tay
ClearSlotsToEnd161F_at0:
    jsr VecClearObjectInY
    iny
    cpy #$4F
    bne ClearSlotsToEnd161F_at0
    rts

; @routine 161F:2E0 BlankFramesToEnd161F
; @run 71:D2E0
; WHAT IT DOES: Sets frame 0 in slot X and every slot after it to $4E, then takes X back (RestoreXReturn161F)
; (Stage 0E's overlay).
; HOW: A loop of stores.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
BlankFramesToEnd161F:
    stz a:OBJ_FRAME,x
    inx
    cpx #$4F
    beq RestoreXReturn161F
    bra BlankFramesToEnd161F

; @routine 161F:2EA ScrollInWindow161F
; @run 71:D2EA
; WHAT IT DOES: Says whether the scroll is on screen 1 with ScrollXLo from $A8 to $E7 (Stage 0E's overlay).
; HOW: Compares of ScrollXHiScreen and ScrollXLo.
; WAITS: no.
; Entry: nothing in the registers. Exit: C set when it is, C clear when not.
ScrollInWindow161F:
    lda a:ScrollXHiScreen
    cmp #$01
    bne ScrollInWindow161F_at0
    lda a:ScrollXLo
    cmp #$A8
    bcc ScrollInWindow161F_at0
    cmp #$E8
    bcs ScrollInWindow161F_at0
    sec
    rts
ScrollInWindow161F_at0:
    clc
    rts

; @routine 161F:300 AnimateCopyOfPlayer161F
; @run 71:D300
; WHAT IT DOES: Gives the slot after the object a frame by its animation step and sprite set 8, steps the animation
; by the table's holds (back to step 0 and hold 9 at a hold of 0), copies the player's place to that slot flipped
; (CopyPlaceFlipped161F) and turns it the other way, then blanks the slots after it (BlankFramesToEnd161F) (Stage
; 0E's overlay).
; HOW: Table reads by twice OBJ_ANIM_STEP, DEC of OBJ_ANIM_TIMER, a call with Y 0, an EOR of the facing.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
AnimateCopyOfPlayer161FSteps = $D33E ; pairs per step: frames to hold, then the slot's frame (1 to 6); a hold of 0 restarts
AnimateCopyOfPlayer161F:
    lda a:OBJ_ANIM_STEP,x
    asl a
    tay
    lda a:AnimateCopyOfPlayer161FSteps+1,y
    sta a:OBJ_FRAME+1,x
    lda #$08
    sta a:OBJ_SPRITE_SET+1,x
    dec a:OBJ_ANIM_TIMER,x
    bne AnimateCopyOfPlayer161F_at0
    inc a:OBJ_ANIM_STEP,x
    lda a:OBJ_ANIM_STEP,x
    asl a
    tay
    lda a:AnimateCopyOfPlayer161FSteps,y
    sta a:OBJ_ANIM_TIMER,x
    bne AnimateCopyOfPlayer161F_at0
    lda #$09
    sta a:OBJ_ANIM_TIMER,x
    stz a:OBJ_ANIM_STEP,x
AnimateCopyOfPlayer161F_at0:
    phx
    inx
    cly
    jsr CopyPlaceFlipped161F
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_FACING_LEFT,x
    inx
    bra BlankFramesToEnd161F

; @routine 161F:34B CopySlotSpriteFlipped161F
; @run 71:D34B
; WHAT IT DOES: When IsCopiedSlot161F passes slot Y, takes slot X's hit box off and copies slot Y's frame and, with
; a frame, its sprite set, then runs into CopyPlaceFlipped161F; otherwise blanks slot X (BlankFrameClearCarry161F)
; (Stage 0E's overlay).
; HOW: A call, stores.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it. Exit: C set when the copy is on screen, else C clear with
; slot X's frame 0.
CopySlotSpriteFlipped161F:
    jsr IsCopiedSlot161F
    beq BlankFrameClearCarry161F
    stz a:OBJ_HITBOX_ON,x
    lda a:OBJ_FRAME,y
    sta a:OBJ_FRAME,x
    beq BlankFrameClearCarry161F
    lda a:OBJ_SPRITE_SET,y
    sta a:OBJ_SPRITE_SET,x

; @routine 161F:361 CopyPlaceFlipped161F
; @run 71:D361
; WHAT IT DOES: Copies slot Y's Y place to slot X; with it on the first screen from $50 down, copies the X place
; too and, with that on the first screen, gives slot X slot Y's attribute ORed with $10, sprite flip $80 and slot
; Y's facing, and moves it 8 right and 4 up; otherwise blanks slot X (BlankFrameClearCarry161F) (Stage 0E's
; overlay).
; HOW: Copies, compares, 16-bit adds.
; WAITS: no.
; Entry: X the object; Y as the caller set it; D as the caller left it. Exit: C set when placed, else C clear with
; slot X's frame 0.
CopyPlaceFlipped161F:
    lda a:OBJ_Y_LO,y
    sta a:OBJ_Y_LO,x
    lda a:OBJ_Y_HI,y
    sta a:OBJ_Y_HI,x
    bne BlankFrameClearCarry161F
    lda a:OBJ_Y_LO,x
    cmp #$50
    bcc BlankFrameClearCarry161F
    lda a:OBJ_X_LO,y
    sta a:OBJ_X_LO,x
    lda a:OBJ_X_HI,y
    sta a:OBJ_X_HI,x
    bne BlankFrameClearCarry161F
    lda a:OBJ_SPRITE_ATTR,y
    ora #$10
    sta a:OBJ_SPRITE_ATTR,x
    lda #$80
    sta a:OBJ_SPRITE_FLIP,x
    lda a:OBJ_FACING_LEFT,y
    sta a:OBJ_FACING_LEFT,x
    lda #$08
    clc
    adc a:OBJ_X_LO,x
    sta a:OBJ_X_LO,x
    lda #$00
    adc a:OBJ_X_HI,x
    sta a:OBJ_X_HI,x
    lda #$FC
    clc
    adc a:OBJ_Y_LO,x
    sta a:OBJ_Y_LO,x
    lda #$FF
    adc a:OBJ_Y_HI,x
    sta a:OBJ_Y_HI,x
    sec
    rts

; @routine 161F:3BB BlankFrameClearCarry161F
; @run 71:D3BB
; WHAT IT DOES: Sets frame 0 and returns C clear (Stage 0E's overlay).
; HOW: A store and CLC.
; WAITS: no.
; Entry: X the object. Exit: C clear.
BlankFrameClearCarry161F:
    stz a:OBJ_FRAME,x
    clc
    rts

; @routine 161F:3C0 IsCopiedSlot161F
; @run 71:D3C0
; WHAT IT DOES: Says whether slot Y is copied: the player's slot 0, kinds 1 and 7, and with zCharacter not 0 kinds
; $0C and $12 (Stage 0E's overlay).
; HOW: Compares of OBJ_KIND.
; WAITS: no.
; Entry: Y as the caller set it. Exit: A 1 (Z clear) when copied, A 0 (Z set) when not.
IsCopiedSlot161F:
    tya
    beq IsCopiedSlot161F_at0
    lda a:OBJ_KIND,y
    cmp #$01
    beq IsCopiedSlot161F_at0
    cmp #$07
    beq IsCopiedSlot161F_at0
    lda z:zCharacter
    beq IsCopiedSlot161F_at1
    lda a:OBJ_KIND,y
    cmp #$0C
    beq IsCopiedSlot161F_at0
    cmp #$12
    beq IsCopiedSlot161F_at0
IsCopiedSlot161F_at1:
    lda #$00
    rts
IsCopiedSlot161F_at0:
    lda #$01
    rts

; @routine 161F:403 Frame39_161F
; @run 71:D403
; WHAT IT DOES: Sets frame $39 (Stage 0E's overlay).
; HOW: A store.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
Frame39_161F:
    lda #$39
    sta a:OBJ_FRAME,x
    rts

; @routine 161F:49A SwingAngleBySine161F
; @run 71:D49A
; WHAT IT DOES: Counts OBJ_WORK_E up and sets the angle OBJ_WORK_K to $40 plus $1E times the sine of it (rounded),
; points the speed $0F00 along that angle and runs into FrameByAngle161F (Stage 0E's overlay).
; HOW: An add, ScaleBySine, bit 7 of the product's middle byte as the rounding carry, SetVelocityFromAngle.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
SwingAngleBySine161F:
    lda #$1E
    sta z:zTemp01
    stz z:zTemp00
    lda a:OBJ_WORK_P,x
    clc
    adc #$00
    sta a:OBJ_WORK_P,x
    lda #$01
    adc a:OBJ_WORK_E,x
    sta a:OBJ_WORK_E,x
    jsr VecScaleBySine
    lda #$0F
    sta z:zTemp01
    stz z:zTemp00
    lda z:SpriteFlipMask
    asl a
    lda z:zPlaneRowsLeft
    adc #$40
    sta a:OBJ_WORK_K,x
    jsr VecSetVelocityFromAngle

; @routine 161F:4C7 FrameByAngle161F
; @run 71:D4C7
; WHAT IT DOES: Sets the frame to $3A plus (OBJ_WORK_K less $1C) over 8 (Stage 0E's overlay).
; HOW: An add, three LSR, an add.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
FrameByAngle161F:
    lda a:OBJ_WORK_K,x
    clc
    adc #$E4
    lsr a
    lsr a
    lsr a
    clc
    adc #$3A
    sta a:OBJ_FRAME,x
    rts

; @routine 161F:4D7 FollowChainLink161F
; @run 71:D4D7
; WHAT IT DOES: With OBJ_WORK_D 0 runs SwingAngleBySine161F. Otherwise takes the speed and OBJ_WORK_K that slot
; OBJ_WORK_F had a frame before (kept in OBJ_WORK_L-O and OBJ_WORK_I), puts itself at that slot's place and moves
; by that speed; with OBJ_WORK_D 1 sets its frame by the angle (FrameByAngle161F); with 2 takes its X move as its X
; speed and is a block $17 wide the player can stand on, its height $16 plus a table by the X distance, pushing the
; player along X by that move; with 3 or more does nothing more (Stage 0E's overlay).
; HOW: Copies and a swap through the stack, CopyObjectPlace and SXY, ApplyVelocity; 16-bit subtract of the saved X,
; DistanceXToPlayer less 6 clamped to 0 to $F, ContactWithPlayer's carry, zPlayerPush bits 0 and 4, zPushXLo-Hi.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
FollowChainLink161FHeights = $D5B0 ; the height added for each pixel of X distance past 6, 0 to $F
FollowChainLink161F:
    lda a:OBJ_WORK_D,x
    beq SwingAngleBySine161F
    lda a:OBJ_X_LO,x
    sta a:OBJ_WORK_H,x
    lda a:OBJ_X_FRAC,x
    sta a:OBJ_WORK_G,x
    ldy a:OBJ_WORK_F,x
    lda a:OBJ_VX_LO,y
    sta a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,y
    sta a:OBJ_VX_HI,x
    lda a:OBJ_VY_LO,y
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,y
    sta a:OBJ_VY_HI,x
    lda a:OBJ_WORK_K,y
    sta a:OBJ_WORK_K,x
    lda a:OBJ_WORK_L,x
    pha
    lda a:OBJ_WORK_M,x
    pha
    lda a:OBJ_WORK_N,x
    pha
    lda a:OBJ_WORK_O,x
    pha
    lda a:OBJ_WORK_I,x
    pha
    lda a:OBJ_VX_LO,x
    sta a:OBJ_WORK_L,x
    lda a:OBJ_VX_HI,x
    sta a:OBJ_WORK_M,x
    lda a:OBJ_VY_LO,x
    sta a:OBJ_WORK_N,x
    lda a:OBJ_VY_HI,x
    sta a:OBJ_WORK_O,x
    lda a:OBJ_WORK_K,x
    sta a:OBJ_WORK_I,x
    pla
    sta a:OBJ_WORK_K,x
    pla
    sta a:OBJ_VY_HI,x
    pla
    sta a:OBJ_VY_LO,x
    pla
    sta a:OBJ_VX_HI,x
    pla
    sta a:OBJ_VX_LO,x
    txa
    tay
    lda a:OBJ_WORK_F,x
    tax
    jsr VecCopyObjectPlace
    sxy
    jsr VecApplyVelocity
    lda a:OBJ_WORK_D,x
    cmp #$02
    beq FollowChainLink161F_at0
    bcs FollowChainLink161F_at1
    jmp FrameByAngle161F
FollowChainLink161F_at0:
    lda a:OBJ_X_FRAC,x
    sec
    sbc a:OBJ_WORK_G,x
    sta a:OBJ_VX_LO,x
    lda a:OBJ_X_LO,x
    sbc a:OBJ_WORK_H,x
    sta a:OBJ_VX_HI,x
    jsr VecDistanceXToPlayer
    sec
    sbc #$06
    bcc FollowChainLink161F_at2
    cmp #$10
    bcc FollowChainLink161F_at3
    lda #$0F
    bra FollowChainLink161F_at3
FollowChainLink161F_at2:
    cla
FollowChainLink161F_at3:
    tay
    lda a:FollowChainLink161FHeights,y
    clc
    adc #$16
    sta z:zTemp09
    lda #$17
    sta z:zTemp08
    jsr ContactWithPlayer
    bcc FollowChainLink161F_at1
    lda z:zPlayerPush
    ora #$11
    sta z:zPlayerPush
    lda a:OBJ_VX_HI,x
    sta z:zPushXHi
    lda a:OBJ_VX_LO,x
    sta z:zPushXLo
    rts
FollowChainLink161F_at1:
    rts

; @routine 161F:650 SetField8CFromArg161F
; @run 71:D650
; WHAT IT DOES: Unless zField8C is negative: steps the state on with OBJ_WORK_D 4, with ProgressCharacter's bit 3
; set makes OBJ_START_ARG's top four bits $C, and sets zField8C to OBJ_START_ARG plus 1 (Stage 0E's overlay).
; HOW: A sign test, INC, stores, an AND and ORA, INC.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SetField8CFromArg161F:
    lda z:zField8C
    bmi SetField8CFromArg161F_at0
    inc a:OBJ_STATE,x
    lda #$04
    sta a:OBJ_WORK_D,x
    lda a:ProgressCharacter
    and #$08
    beq SetField8CFromArg161F_at1
    lda a:OBJ_START_ARG,x
    and #$0F
    ora #$C0
    sta a:OBJ_START_ARG,x
SetField8CFromArg161F_at1:
    lda a:OBJ_START_ARG,x
    inc a
    sta z:zField8C
SetField8CFromArg161F_at0:
    rts

; @routine 161F:6B4 StartFrameByArg161F
; @run 71:D6B4
; WHAT IT DOES: In state 0 starts the object with frame OBJ_START_ARG and sprite set 6; in any other state does
; nothing (Stage 0E's overlay).
; HOW: LoadObjectRecord and stores.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartFrameByArg161F:
    lda a:OBJ_STATE,x
    bne StartFrameByArg161F_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
StartFrameByArg161F_at0:
    rts
