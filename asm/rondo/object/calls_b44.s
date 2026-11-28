; @routine 05CB:6D0 StopAndFlag05CB
; @run 70:B6D0
; @stop B6E5
; WHAT IT DOES: Sets $3E0F, stops the fall and the animation, substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
StopAndFlag05CB:
    lda #$01
    sta a:ScrollXLo+7
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 05CB:756 SinkThrowThenFall05CB
; @run 70:B756
; @stop B77F
; WHAT IT DOES: Sinks, changing attributes and throwing, until Y $B8; then rises slowly with substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SinkThrowThenFall05CB:
    jsr SinkToB8_05CB
    jsr AttrByWork05CB
    jsr ThrowOnCounts05CB
    lda a:OBJ_WORK_E,x
    beq SinkThrowThenFall05CB_at0
    dec a:OBJ_WORK_E,x
SinkThrowThenFall05CB_at0:
    lda a:OBJ_Y_LO,x
    cmp #$B8
    bcc SinkThrowThenFall05CB_at1
    stz a:OBJ_VY_HI,x
    lda #$40
    sta a:OBJ_VY_LO,x
    lda #$01
    sta a:OBJ_WORK_G,x
    inc a:OBJ_SUBSTATE,x
SinkThrowThenFall05CB_at1:
    rts

; @routine 05CB:77F AttrByWork05CB
; @run 70:B77F
; @stop B795
; WHAT IT DOES: At three counts of OBJ_WORK_E, changes the sprite attribute.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
AttrByWork05CBCounts = $B795 ; counts that change
AttrByWork05CBAttrs = $B798 ; attribute by count
AttrByWork05CB:
    lda a:OBJ_WORK_E,x
    cly
AttrByWork05CB_at1:
    cmp a:AttrByWork05CBCounts,y
    beq AttrByWork05CB_at0
    iny
    cpy #$03
    bcc AttrByWork05CB_at1
    rts
AttrByWork05CB_at0:
    lda a:AttrByWork05CBAttrs,y
    sta a:OBJ_SPRITE_ATTR,x
    rts

; @routine 05CC:362 CarryIfOffSides05CC
; @run 70:BB62
; @stop BB76
; WHAT IT DOES: Carry set when the object is off the first screen or within 16 dots of its sides.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
CarryIfOffSides05CC:
    lda a:OBJ_X_HI,x
    bne CarryIfOffSides05CC_at0
    lda a:OBJ_X_LO,x
    cmp #$F0
    bcs CarryIfOffSides05CC_at0
    cmp #$10
    bcc CarryIfOffSides05CC_at0
    clc
    rts
CarryIfOffSides05CC_at0:
    sec
    rts

; @routine 072C:6BF HideThenFall072C
; @run 70:BEBF
; @stop BEC4
; WHAT IT DOES: Hit box off, then FallAndGo072C.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HideThenFall072C:
    stz a:OBJ_HITBOX_ON,x
    bra FallAndGo072C

; @routine 088A:737 NearElsePatrol088A
; @run 70:AF37
; @stop AF50
; WHAT IT DOES: Within 108 dots of the player state 5, else PatrolThenNextState088A.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
NearElsePatrol088A:
    jsr PushByAnswer088A
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_WORK_H,x
    jsr VecDistanceXToPlayer
    cmp #$6C
    bcc NearElsePatrol088A_at0
    jmp PatrolThenNextState088A
NearElsePatrol088A_at0:
    lda #$05
    sta a:OBJ_STATE,x
    rts

; @routine 088A:788 PatrolThenNextState088A
; @run 70:AF88
; @stop AFDA
; WHAT IT DOES: Off the sides state 9; else after OBJ_WORK_D takes the next time and a state by health and chance.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
PatrolThenNextState088AStates = $AFDA ; states
PatrolThenNextState088ATimes = $AFE2 ; time by round
PatrolThenNextState088AChoices = $AFE6 ; state index by health and chance
PatrolThenNextState088A:
    lda a:OBJ_X_HI,x
    bne PatrolThenNextState088A_at0
    lda a:OBJ_X_LO,x
    cmp #$0E
    bcc PatrolThenNextState088A_at0
    cmp #$F2
    bcc PatrolThenNextState088A_at1
PatrolThenNextState088A_at0:
    lda #$09
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
PatrolThenNextState088A_at2:
    rts
PatrolThenNextState088A_at1:
    dec a:OBJ_WORK_D,x
    bne PatrolThenNextState088A_at2
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_SUBSTATE,x
    inc a:OBJ_WORK_I,x
    lda a:OBJ_WORK_I,x
    and #$03
    tay
    lda a:PatrolThenNextState088ATimes,y
    sta a:OBJ_WORK_D,x
    lda a:OBJ_HEALTH,x
    lsr a
    and #$F0
    sta z:zTemp00
    jsr VecNextRandom
    and #$0F
    clc
    adc z:zTemp00
    tay
    lda a:PatrolThenNextState088AChoices,y
    tay
    lda a:PatrolThenNextState088AStates,y
    sta a:OBJ_STATE,x
    rts

; @routine 088B:016 FarElsePatrol088B
; @run 70:B016
; @stop B031
; WHAT IT DOES: From 176 dots of the player state 4, else PatrolThenNextState088A.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FarElsePatrol088B:
    jsr PushByAnswer088A
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_WORK_H,x
    jsr VecDistanceXToPlayer
    cmp #$B0
    bcs FarElsePatrol088B_at0
    jmp PatrolThenNextState088A
FarElsePatrol088B_at0:
    lda #$04
    sta a:OBJ_STATE,x
    rts

; @routine 088B:179 CircleOrChoose088B
; @run 70:B179
; @stop B203
; WHAT IT DOES: Kept on screen; every 16 counts rises across when low, else a state routine by chance.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
CircleOrChoose088BHandlers = $B203 ; handlers
CircleOrChoose088BChoices = $B20D ; handler by chance
CircleOrChoose088B:
    lda a:OBJ_Y_HI,x
    bne CircleOrChoose088B_at0
    lda a:OBJ_Y_LO,x
    cmp #$10
    bcs CircleOrChoose088B_at1
CircleOrChoose088B_at0:
    stz a:OBJ_Y_HI,x
    lda #$10
    sta a:OBJ_Y_LO,x
    lda #$20
    sta a:OBJ_FRAME,x
    rts
CircleOrChoose088B_at1:
    lda a:OBJ_X_HI,x
    cmp #$01
    beq CircleOrChoose088B_at2
    cmp #$FF
    beq CircleOrChoose088B_at3
    lda a:OBJ_X_LO,x
    cmp #$10
    bcc CircleOrChoose088B_at3
    cmp #$F0
    bcs CircleOrChoose088B_at2
    dec a:OBJ_WORK_E,x
    beq CircleOrChoose088B_at4
    rts
CircleOrChoose088B_at2:
    lda #$1F
    sta a:OBJ_FRAME,x
    stz a:OBJ_FACING_LEFT,x
    stz a:OBJ_X_HI,x
    lda #$EE
    sta a:OBJ_X_LO,x
    rts
CircleOrChoose088B_at3:
    lda #$1F
    sta a:OBJ_FRAME,x
    lda #$01
    sta a:OBJ_FACING_LEFT,x
    stz a:OBJ_X_HI,x
    lda #$10
    sta a:OBJ_X_LO,x
    rts
CircleOrChoose088B_at4:
    lda #$10
    sta a:OBJ_WORK_E,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_SUBSTATE,x
    lda a:OBJ_Y_LO,x
    cmp #$88
    bcc CircleOrChoose088B_at5
    jmp RiseAcross088B
CircleOrChoose088B_at5:
    jsr VecNextRandom
    and #$0F
    tay
    lda a:CircleOrChoose088BChoices,y
    asl a
    tay
    lda a:CircleOrChoose088BHandlers,y
    sta z:zTemp00
    lda a:CircleOrChoose088BHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 088B:238 RiseAcross088B
; @run 70:B238
; @stop B240
; WHAT IT DOES: Starts a rise, then SpeedBySideOfScreen.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RiseAcross088B:
    lda #$F8
    sta a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x

; @routine 088B:2AF FallWithRow6_088B
; @run 70:B2AF
; @stop B2E1
; WHAT IT DOES: Falls on list row 6; on the floor stops with its sounds, state 3.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FallWithRow6_088B:
    ldy #$06
    jsr StepListByIndex088A
    jsr VecApplyVelocity
    lda #$04
    sta z:zProduct1
    lda #$09
    jsr VecProbeTerrain
    and #$01
    beq FallWithRow6_088B_at0
    lda #$54
    jsr VecSoundCommand
    jsr PlaySoundTwo
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    lda #$03
    sta a:OBJ_STATE,x
    rts
FallWithRow6_088B_at0:
    jmp LeaveWhenOff088B

; @routine 088B:37A LeapThenLand088B
; @run 70:B37A
; @stop B396
; WHAT IT DOES: Leaps with a speed from a random row; then LandWithRow4_088B's landing.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LeapThenLand088B:
    lda a:OBJ_SUBSTATE,x
    beq LeapThenLand088B_at0
    jmp LandWithRow4_088B+5
LeapThenLand088B_at0:
    jsr SetTimersOf12To15
    jsr SpeedFromRandomRow
    lda #$F6
    sta a:OBJ_VY_HI,x
    lda #$08
    sta a:OBJ_FRAME,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 088B:3F2 AimAtPlayerAcross088B
; @run 70:B3F2
; @stop B454
; WHAT IT DOES: On list row 14's end aims above the player and takes off, then FlyRow16_088B.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
AimAtPlayerAcross088B:
    lda a:OBJ_SUBSTATE,x
    beq AimAtPlayerAcross088B_at0
    jmp FlyRow16_088B
AimAtPlayerAcross088B_at0:
    ldy #$0E
    jsr StepListByIndex088A
    bne AimAtPlayerAcross088B_at1
    lda a:OBJ_X_LO
    sec
    sbc a:OBJ_X_LO,x
    sta z:zTemp00
    lda a:OBJ_X_HI
    sbc a:OBJ_X_HI,x
    sta z:zTemp01
    lda a:OBJ_Y_LO
    sec
    sbc a:OBJ_Y_LO,x
    sta z:zTemp02
    lda a:OBJ_Y_HI
    sbc a:OBJ_Y_HI,x
    sta z:zTemp03
    lda z:zTemp02
    sec
    sbc #$24
    sta z:zTemp02
    lda z:zTemp03
    sbc #$00
    sta z:zTemp03
    jsr VecAngleFromDelta
    jsr ClampAngle088B
    pha
    lda #$07
    sta z:zTemp01
    lda #$00
    sta z:zTemp00
    pla
    jsr VecSetVelocityFromAngle
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    lda #$2D
    jsr VecSoundCommand
    inc a:OBJ_SUBSTATE,x
AimAtPlayerAcross088B_at1:
    rts

; @routine 088B:477 FlyRow16_088B
; @run 70:B477
; @stop B482
; WHAT IT DOES: Flies on list row 16 until off the screen.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FlyRow16_088B:
    ldy #$10
    jsr StepListByIndex088A
    jsr VecApplyVelocity
    jmp LeaveWhenOff088B

; @routine 088B:50F LandWithBurst088B
; @run 70:B50F
; @stop B543
; WHAT IT DOES: On landing bursts two rows with sound $30.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LandWithBurst088B:
    lda #$0A
    sta a:OBJ_FRAME,x
    lda #$10
    sta a:OBJ_WORK_F,x
    lda #$04
    jsr VecStopOnLanding
    bcc LandWithBurst088B_at0
    jsr StartRow088B_543
    jsr StartRow088B_55B
    jsr ClearStageTimers
    lda #$30
    jsr VecSoundCommand
    lda #$28
    sta a:OBJ_WORK_F,x
    lda #$0B
    sta a:OBJ_FRAME,x
    lda #$12
    sta a:OBJ_WORK_B,x
    inc a:OBJ_SUBSTATE,x
LandWithBurst088B_at0:
    jmp LeaveWhenOff088B

; @routine 088B:584 HopAtPlayer088B
; @run 70:B584
; @stop B5B5
; WHAT IT DOES: Hops toward the player, then LandWithRow4_088B's landing.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HopAtPlayer088BSpeeds = $B5B5 ; vx by side
HopAtPlayer088B:
    lda a:OBJ_SUBSTATE,x
    beq HopAtPlayer088B_at0
    jmp LandWithRow4_088B+5
HopAtPlayer088B_at0:
    lda #$9B
    jsr VecSoundCommand
    jsr VecSideOfPlayer
    and #$01
    asl a
    tay
    lda a:HopAtPlayer088BSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:HopAtPlayer088BSpeeds,y
    sta a:OBJ_VX_LO,x
    lda #$FE
    sta a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    lda #$07
    sta a:OBJ_FRAME,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 088B:60F DotsUntil37_088B
; @run 70:B60F
; @stop B630
; WHAT IT DOES: Every other count raises dots to row $37, then substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
DotsUntil37_088B:
    lda a:OBJ_WORK_J,x
    and #$01
    bne DotsUntil37_088B_at0
    lda a:OBJ_WORK_K,x
    jsr DotsRowByA088C
    inc a:OBJ_WORK_K,x
    lda a:OBJ_WORK_K,x
    cmp #$37
    bne DotsUntil37_088B_at0
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
DotsUntil37_088B_at0:
    rts

; @routine 088B:640 DotsUntilB7ThenHand088B
; @run 70:B640
; @stop B665
; WHAT IT DOES: Every other count raises dots to row $B7, then hands over to a kind $2D in slot $16.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
DotsUntilB7ThenHand088B:
    lda a:OBJ_WORK_J,x
    and #$01
    bne DotsUntilB7ThenHand088B_at0
    lda a:OBJ_WORK_K,x
    jsr DotsRowByA088C
    inc a:OBJ_WORK_K,x
    lda a:OBJ_WORK_K,x
    cmp #$B7
    bne DotsUntilB7ThenHand088B_at0
    ldy #$16
    jsr VecClearObjectInY
    lda #$2D
    jsr VecStartObjectAtPlace
    jmp VecClearObject
DotsUntilB7ThenHand088B_at0:
    rts

; @routine 088C:472 DotsRowByA088C
; @run 70:BC72
; @stop BCB0
; WHAT IT DOES: Masks eight rows of VRAM tiles below row A with a random mask.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
DotsRowByA088CMask = $3B40 ; 8 mask bytes
DotsRowByA088CColumns = $BD0B ; VRAM tile addresses
DotsRowByA088C:
    phx
    clc
    adc #$09
    sta z:zBiosAl
    lsr a
    lsr a
    lsr a
    and #$10
    clc
    adc #$0B
    sta z:zBiosBl
    cla
    adc #$BD
    sta z:zBiosBh
    ldx #$07
DotsRowByA088C_at0:
    jsr VecNextRandom
    ora z:zRandom2
    sta a:DotsRowByA088CMask,x
    dex
    bne DotsRowByA088C_at0
    stz a:DotsRowByA088CMask
    ldx #$07
DotsRowByA088C_at1:
    txa
    clc
    adc z:zBiosAl
    sta z:zBiosDl
    lsr a
    lsr a
    and #$1C
    tay
    jsr FourMaskedRows088C
    iny
    jsr FourMaskedRows088C
    dex
    bpl DotsRowByA088C_at1
    plx
    rts

; @routine 088C:4B0 FourMaskedRows088C
; @run 70:BCB0
; @stop BCDB
; WHAT IT DOES: Masks four VRAM tiles of a column from the address table's entry Y; nothing when its high byte is 0.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
FourMaskedRows088C:
    lda z:zBiosDl
    and #$0F
    clc
    adc (zBiosBl),y
    sta z:zBiosCl
    iny
    lda (zBiosBl),y
    beq DotsRowByA088C+$3D
    sta z:zBiosCh
    bsr AndVramWithMask088C
    lda z:zBiosCl
    clc
    adc #$10
    sta z:zBiosCl
    bsr AndVramWithMask088C
    lda z:zBiosCl
    clc
    adc #$10
    sta z:zBiosCl
    bsr AndVramWithMask088C
    lda z:zBiosCl
    clc
    adc #$10
    sta z:zBiosCl

; @routine 09EC:125 ScatterBySlot09EC
; @run 70:B925
; @stop B950
; WHAT IT DOES: Takes a speed by its slot, hit box off, substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ScatterBySlot09ECSpeeds = $B950 ; speed by slot
ScatterBySlot09EC:
    lda a:OBJ_SUBSTATE,x
    bne FallThenClear09EC_170
    txa
    sec
    sbc #$12
    asl a
    asl a
    tay
    lda a:ScatterBySlot09ECSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:ScatterBySlot09ECSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:ScatterBySlot09ECSpeeds+3,y
    sta a:OBJ_VY_HI,x
    lda a:ScatterBySlot09ECSpeeds+2,y
    sta a:OBJ_VY_LO,x
    stz a:OBJ_HITBOX_ON,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 09EC:170 FallThenClear09EC_170
; @run 70:B970
; @stop B98D
; WHAT IT DOES: Falls; cleared below the screen.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FallThenClear09EC_170:
    lda a:OBJ_VY_LO,x
    clc
    adc #$18
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    lda a:OBJ_Y_HI,x
    beq FallThenClear09EC_170_at0
    jmp VecClearObject
FallThenClear09EC_170_at0:
    rts

; @routine 0B4C:4A2 ListThenState5_0B4C
; @run 70:BCA2
; @stop BCC3
; WHAT IT DOES: Plays the list at $BCC3; at its end state 5.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenState5_0B4C:
    lda #$04
    sta a:OBJ_WORK_A,x
    jsr SoundAndArmourFrom5_0B4C
    lda #$BC
    sta z:zTemp11
    lda #$C3
    sta z:zTemp10
    jsr VecStepObjectFrames
    bne ListThenState5_0B4C_at0
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$05
    sta a:OBJ_STATE,x
ListThenState5_0B4C_at0:
    rts

; @routine 0B4C:4CC SoundAndArmourFrom5_0B4C
; @run 70:BCCC
; @stop BCDB
; WHAT IT DOES: From a hit of 5: sound $11 and OBJ_INVULN_TIMER 6.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SoundAndArmourFrom5_0B4C:
    cmp #$05
    bcc SoundAndArmourFrom5_0B4C_at0
    lda #$11
    jsr VecSoundCommand
    lda #$06
    sta a:OBJ_INVULN_TIMER,x
SoundAndArmourFrom5_0B4C_at0:
    rts

; @routine 0E0B:605 DripShootAndWater0E0B
; @run 70:B605
; @stop B640
; WHAT IT DOES: Drips and moves the water while its list plays; at step 4 shoots a kind $25; at the end state 5.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
DripShootAndWater0E0B:
    jsr DripAtFrame26_0E0B
    jsr WaterLineAtFrame26_0E0B
    lda #$40
    sta z:zTemp10
    lda #$B6
    sta z:zTemp11
    jsr VecStepObjectFrames
    beq DripShootAndWater0E0B_at0
    bcc DripShootAndWater0E0B_at1
    lda a:OBJ_ANIM_STEP,x
    cmp #$04
    bne ListShootAtFrame3B_0E0B+$29
    ldy #$50
    jsr VecClearObjectInY
    lda #$25
    jsr VecStartObjectAtPlace
    lda #$01
    sta a:OBJ_START_ARG,y
    rts
DripShootAndWater0E0B_at0:
    stz a:LevelYHi
    stz a:RasterWaterWanted
    lda #$05
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
DripShootAndWater0E0B_at1:
    rts

; @routine 0E0B:69B WaterLineAtFrame26_0E0B
; @run 70:B69B
; @stop B6BD
; WHAT IT DOES: At frame $26 moves the water line by OBJ_WORK_F, else clears it.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
WaterLineAtFrame26_0E0BLines = $B6BD ; water line word by step
WaterLineAtFrame26_0E0B:
    lda a:OBJ_FRAME,x
    cmp #$26
    bne WaterLineAtFrame26_0E0B_at0
    lda a:OBJ_WORK_F,x
    and #$07
    asl a
    tay
    lda a:WaterLineAtFrame26_0E0BLines,y
    sta a:RasterWaterWanted
    lda a:WaterLineAtFrame26_0E0BLines+1,y
    sta a:LevelYHi
    rts
WaterLineAtFrame26_0E0B_at0:
    stz a:LevelYHi
    stz a:RasterWaterWanted
    rts

; @routine 0E0B:7B4 CountThenRasterOff0E0B
; @run 70:B7B4
; @stop B7C6
; WHAT IT DOES: After OBJ_WORK_D turns the raster effect off, substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenRasterOff0E0B:
    dec a:OBJ_WORK_D,x
    bne CountThenRasterOff0E0B_at0
    stz z:zRasterArg
    stz z:zRasterEffect
    lda #$B0
    sta a:OBJ_WORK_D,x
    inc a:OBJ_SUBSTATE,x
CountThenRasterOff0E0B_at0:
    rts
