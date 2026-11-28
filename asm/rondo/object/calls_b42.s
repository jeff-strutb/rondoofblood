; @routine 0E0C:235 HomeAboveSlot16_0E0C
; @run 70:BA35
; @stop BAE0
; WHAT IT DOES: Homes on the point 24 above slot $10; cleared on reaching it or after OBJ_WORK_E frames.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HomeAboveSlot16_0E0C:
    lda #$FA
    sta z:zTemp10
    lda #$B9
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_VX_HI,x
    rol a
    rol a
    and #$01
    eor #$01
    sta a:OBJ_FACING_LEFT,x
    lda #$C0
    sta z:zTemp00
    lda #$01
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_X_LO+16
    sta z:zTemp08
    lda a:OBJ_X_HI+16
    sta z:zTemp09
    lda a:OBJ_Y_LO+16
    sec
    sbc #$18
    sta z:zTemp0A
    lda a:OBJ_Y_HI+16
    sbc #$00
    sta z:zTemp0B
    jsr VecAngleToPoint
    sta z:zTemp02
    lda #$04
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$FC
    sta a:OBJ_WORK_D,x
    dec a:OBJ_WORK_E,x
    bne HomeAboveSlot16_0E0C_at0
    jmp VecClearObject
HomeAboveSlot16_0E0C_at0:
    lda a:OBJ_X_LO,x
    sec
    sbc a:OBJ_X_LO+16
    sta z:zTemp00
    lda a:OBJ_X_HI,x
    sbc a:OBJ_X_HI+16
    sta z:zTemp01
    lda z:zTemp00
    clc
    adc #$04
    sta z:zTemp00
    lda z:zTemp01
    adc #$00
    bne HomeAboveSlot16_0E0C_at1
    lda z:zTemp00
    cmp #$08
    bcs HomeAboveSlot16_0E0C_at1
    lda a:OBJ_Y_LO,x
    sec
    sbc a:OBJ_Y_LO+16
    sta z:zTemp00
    lda a:OBJ_Y_HI,x
    sbc a:OBJ_Y_HI+16
    sta z:zTemp01
    lda z:zTemp00
    clc
    adc #$1C
    sta z:zTemp00
    lda z:zTemp01
    adc #$00
    bne HomeAboveSlot16_0E0C_at1
    lda z:zTemp00
    cmp #$08
    bcs HomeAboveSlot16_0E0C_at1
    jsr VecClearObject
HomeAboveSlot16_0E0C_at1:
    rts

; @routine 10CD:3F5 LoadAboveByWork10CD
; @run 71:C3F5
; @stop C439
; WHAT IT DOES: Loads above the player's place offset by OBJ_WORK_G, with its list and turning rate, then AnimateByWorkF10CD.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAboveByWork10CDLists = $C4C5 ; list by choice
LoadAboveByWork10CDOffsets = $C4D3 ; X offset by choice
LoadAboveByWork10CDRates = $C4E3 ; angle step word by choice
LoadAboveByWork10CD:
    lda a:OBJ_STATE,x
    bne FlutterUpUntilOff10CD
    jsr VecLoadObjectRecord
    lda a:OBJ_WORK_G,x
    and #$07
    tay
    lda a:LoadAboveByWork10CDLists,y
    sta a:OBJ_WORK_F,x
    lda #$DC
    sta a:OBJ_Y_LO,x
    stz a:OBJ_Y_HI,x
    lda a:OBJ_X_LO
    sta a:OBJ_X_LO,x
    tya
    asl a
    tay
    lda a:LoadAboveByWork10CDOffsets,y
    clc
    adc a:OBJ_X_LO,x
    sta a:OBJ_X_LO,x
    lda a:LoadAboveByWork10CDOffsets+1,y
    adc a:OBJ_X_HI,x
    sta a:OBJ_X_HI,x
    lda a:LoadAboveByWork10CDRates,y
    sta a:OBJ_WORK_I,x
    lda a:LoadAboveByWork10CDRates+1,y
    sta a:OBJ_WORK_J,x

; @routine 10CD:451 FlutterUpUntilOff10CD
; @run 71:C451
; @stop C4C1
; WHAT IT DOES: Rises with a sideways sway; cleared above the band, off its sides or above the screen.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FlutterUpUntilOff10CD:
    lda a:OBJ_Y_HI,x
    bmi FlutterUpUntilOff10CD_at0
    lda a:OBJ_Y_LO,x
    cmp #$68
    bcc FlutterUpUntilOff10CD_at0
    lda a:OBJ_X_HI,x
    beq FlutterUpUntilOff10CD_at1
    lda a:OBJ_X_LO,x
    cmp #$D0
    bcs FlutterUpUntilOff10CD_at1
    cmp #$30
    bcc FlutterUpUntilOff10CD_at1
FlutterUpUntilOff10CD_at0:
    jmp VecClearObject
FlutterUpUntilOff10CD_at1:
    jsr AnimateByWorkF10CD
    lda #$C0
    sta a:OBJ_VX_LO,x
    lda #$FE
    sta a:OBJ_VX_HI,x
    lda a:OBJ_FACING_LEFT,x
    beq FlutterUpUntilOff10CD_at2
    jsr VecNegateVelocityX
FlutterUpUntilOff10CD_at2:
    jsr VecApplyVelocityX
    lda #$20
    sta z:zTemp00
    lda #$00
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecScaleBySine
    lda z:zProduct2
    sta a:OBJ_VX_HI,x
    lda z:zProduct1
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

; @routine 13FC:308 TimeThenOrbit13FC
; @run 70:BB08
; @stop BB23
; WHAT IT DOES: Picks a new point at random as its time runs out, then HomeAroundSlot16_13FC.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
TimeThenOrbit13FC:
    lda a:OBJ_WORK_J,x
    bne TimeThenOrbit13FC_at0
    jsr VecNextRandom
    and #$3F
    clc
    adc #$50
    sta a:OBJ_WORK_J,x
    jsr VecNextRandom
    and #$07
    sta a:OBJ_WORK_G,x
TimeThenOrbit13FC_at0:
    dec a:OBJ_WORK_J,x

; @routine 13FC:323 HomeAroundSlot16_13FC
; @run 70:BB23
; @stop BBBB
; WHAT IT DOES: Flies turning toward a point about slot $10, speeding up to the shared limit on target.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HomeAroundSlot16_13FCPoints = $BBBB ; x and y offsets by choice
HomeAroundSlot16_13FC:
    lda a:OBJ_WORK_F,x
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_G,x
    asl a
    asl a
    tay
    lda a:OBJ_X_LO+16
    clc
    adc a:HomeAroundSlot16_13FCPoints,y
    sta z:zTemp08
    lda a:OBJ_X_HI+16
    adc a:HomeAroundSlot16_13FCPoints+1,y
    sta z:zTemp09
    lda a:OBJ_Y_LO+16
    clc
    adc a:HomeAroundSlot16_13FCPoints+2,y
    sta z:zTemp0A
    lda a:OBJ_Y_HI+16
    adc a:HomeAroundSlot16_13FCPoints+3,y
    sta z:zTemp0B
    jsr VecAngleToPoint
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
    adc #$04
    cmp #$08
    bcs HomeAroundSlot16_13FC_at0
    lda a:OBJ_WORK_E,x
    cmp a:WorkByteA
    bcc HomeAroundSlot16_13FC_at1
    lda a:WorkByteA
    sta a:OBJ_WORK_E,x
    stz a:OBJ_WORK_F,x
    rts
HomeAroundSlot16_13FC_at1:
    lda a:OBJ_WORK_F,x
    clc
    adc a:WorkByteB
    sta a:OBJ_WORK_F,x
    lda a:OBJ_WORK_E,x
    adc #$00
    sta a:OBJ_WORK_E,x
HomeAroundSlot16_13FC_at2:
    rts
HomeAroundSlot16_13FC_at0:
    lda a:OBJ_WORK_E,x
    beq HomeAroundSlot16_13FC_at2
    lda a:OBJ_WORK_F,x
    sec
    sbc a:StreamStepLo
    sta a:OBJ_WORK_F,x
    lda a:OBJ_WORK_E,x
    sbc #$00
    sta a:OBJ_WORK_E,x
    rts

; @routine 16CB:453 TimeThenHome16CB
; @run 70:B453
; @stop B46F
; WHAT IT DOES: Faces the player; counts OBJ_WORK_K down into HomeOnPoint16CB, and at 0 reloads it and steps the state.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
TimeThenHome16CB:
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    lda a:OBJ_WORK_K,x
    bne TimeThenHome16CB_at0
    lda #$E0
    sta a:OBJ_WORK_K,x
    inc a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts
TimeThenHome16CB_at0:
    dec a:OBJ_WORK_K,x

; @routine 16CB:46F HomeOnPoint16CB
; @run 70:B46F
; @stop B510
; WHAT IT DOES: Flies on its heading turning to one of the points, speeding up on target and slowing off it.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HomeOnPoint16CBPoints = $B510 ; x and y words by choice
HomeOnPoint16CB:
    lda #$30
    sta z:zTemp10
    lda #$B5
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_WORK_G,x
    sta z:zTemp00
    lda a:OBJ_WORK_F,x
    sta z:zTemp01
    lda a:OBJ_WORK_E,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_H,x
    asl a
    asl a
    tay
    lda a:HomeOnPoint16CBPoints,y
    sta z:zTemp08
    lda a:HomeOnPoint16CBPoints+1,y
    sta z:zTemp09
    lda a:HomeOnPoint16CBPoints+2,y
    sta z:zTemp0A
    lda a:HomeOnPoint16CBPoints+3,y
    sta z:zTemp0B
    jsr VecAngleToPoint
    sta z:zTemp02
    lda #$02
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$FE
    sta a:OBJ_WORK_E,x
    sec
    sbc z:zTemp02
    clc
    adc #$04
    cmp #$08
    bcs HomeOnPoint16CB_at0
    lda a:OBJ_WORK_F,x
    cmp #$01
    bcc HomeOnPoint16CB_at1
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc HomeOnPoint16CB_at1
    lda #$01
    sta a:OBJ_WORK_F,x
    lda #$C0
    sta a:OBJ_WORK_G,x
    rts
HomeOnPoint16CB_at1:
    lda a:OBJ_WORK_G,x
    clc
    adc #$10
    sta a:OBJ_WORK_G,x
    lda a:OBJ_WORK_F,x
    adc #$00
    sta a:OBJ_WORK_F,x
HomeOnPoint16CB_at3:
    rts
HomeOnPoint16CB_at0:
    lda a:OBJ_WORK_F,x
    bne HomeOnPoint16CB_at2
    lda a:OBJ_WORK_G,x
    cmp #$80
    bcc HomeOnPoint16CB_at3
HomeOnPoint16CB_at2:
    lda a:OBJ_WORK_G,x
    sec
    sbc #$10
    sta a:OBJ_WORK_G,x
    lda a:OBJ_WORK_F,x
    sbc #$00
    sta a:OBJ_WORK_F,x
    rts

; @routine 16CC:297 FollowSlot16ThenHold16CC
; @run 70:BA97
; @stop BAC2
; WHAT IT DOES: Cleared without slot $16's kind $23; else placed beside it, then HoldPlayer16CC.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FollowSlot16ThenHold16CCSides = $BB69 ; vx_hi by slot
FollowSlot16ThenHold16CC:
    lda a:OBJ_KIND+22
    cmp #$23
    beq FollowSlot16ThenHold16CC_at0
    jmp VecClearObject
FollowSlot16ThenHold16CC_at0:
    lda a:OBJ_STATE,x
    bne FollowSlot16ThenHold16CC_at1
    jsr VecLoadObjectRecord
    lda #$23
    sta a:OBJ_VY_HI,x
    rts
FollowSlot16ThenHold16CC_at1:
    ldy #$16
    jsr VecCopyObjectPlaceBack
    txa
    sec
    sbc #$17
    tay
    lda a:FollowSlot16ThenHold16CCSides,y
    sta a:OBJ_VX_HI,x
    jsr VecApplyVelocity

; @routine 16CC:2C2 HoldPlayer16CC
; @run 70:BAC2
; @stop BB69
; WHAT IT DOES: A weak hit takes hold of the player; held on screen it draws him to itself and moves him with its speed.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HoldPlayer16CCSteps = $BB6B ; step by sign
HoldPlayer16CC:
    lda z:zGameSubMode
    cmp #$04
    beq HoldPlayer16CC_at0
    lda a:OBJ_WORK_N,x
    bne HoldPlayer16CC_at1
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    lda a:OBJ_HIT_TAKEN,x
    beq HoldPlayer16CC_at0
    cmp #$05
    bcs HoldPlayer16CC_at0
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
HoldPlayer16CC_at0:
    rts
HoldPlayer16CC_at1:
    lda a:OBJ_Y_LO,x
    cmp #$20
    bcc HoldPlayer16CC_at2
    lda a:OBJ_X_LO,x
    cmp #$30
    bcc HoldPlayer16CC_at2
    cmp #$D0
    bcs HoldPlayer16CC_at2
    ldy #$00
    jsr VecCopyObjectPlace
    lda a:OBJ_WORK_O,x
    sta a:OBJ_VX_HI
    lda a:OBJ_WORK_P,x
    sta a:OBJ_VY_HI
    sxy
    jsr VecApplyVelocity
    sxy
    lda a:OBJ_WORK_O,x
    beq HoldPlayer16CC_at3
    rol a
    rol a
    and #$01
    tay
    lda a:OBJ_WORK_O,x
    clc
    adc a:HoldPlayer16CCSteps,y
    sta a:OBJ_WORK_O,x
HoldPlayer16CC_at3:
    lda a:OBJ_WORK_P,x
    beq HoldPlayer16CC_at4
    rol a
    rol a
    and #$01
    tay
    lda a:OBJ_WORK_P,x
    clc
    adc a:HoldPlayer16CCSteps,y
    sta a:OBJ_WORK_P,x
HoldPlayer16CC_at4:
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
HoldPlayer16CC_at2:
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_WORK_N,x
    rts
