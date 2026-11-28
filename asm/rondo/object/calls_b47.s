; @routine 0F6B:64B RiseOrCircle0F6B
; @run 70:B64B
; @stop B698
; WHAT IT DOES: Rises circling to Y $98 shedding pieces; then lists and substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RiseOrCircle0F6B:
    lda a:OBJ_Y_LO,x
    cmp #$98
    bcc RiseOrCircle0F6B_at0
    lda #$01
    sta a:OBJ_WORK_G+80
    stz a:OBJ_WORK_E,x
    jsr StepListByNumberTable
    inc a:OBJ_SUBSTATE,x
    rts
RiseOrCircle0F6B_at0:
    lda #$00
    sta z:zTemp00
    lda #$01
    sta z:zTemp01
    lda a:OBJ_WORK_F,x
    jsr VecScaleByCosine
    lda z:zProduct2
    sta a:OBJ_VX_HI,x
    lda z:zProduct1
    sta a:OBJ_VX_LO,x
    stz a:OBJ_VY_HI,x
    lda #$80
    sta a:OBJ_VY_LO,x
    lda a:OBJ_WORK_G,x
    clc
    adc #$80
    sta a:OBJ_WORK_G,x
    lda a:OBJ_WORK_F,x
    adc #$02
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocityX
    jsr VecApplyVelocityY

; @routine 0F6C:5B6 StandByFrame3_0F6C
; @run 70:BDB6
; @stop BDC6
; WHAT IT DOES: State 6 with frame 3 and OBJ_WORK_F 8.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
StandByFrame3_0F6C:
    lda #$08
    sta a:OBJ_WORK_F,x
    lda #$06
    sta a:OBJ_STATE,x
    lda #$03
    sta a:OBJ_FRAME,x
    rts

; @routine 0F6C:5C6 BrakeOrThrow0F6C
; @run 70:BDC6
; @stop BE22
; WHAT IT DOES: Pressed keys count OBJ_WORK_F down to a slide; else every 16th frame spends a heart on a kind $AF piece.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
BrakeOrThrow0F6C:
    lda a:BiosJoyTrigger
    and #$EF
    beq BrakeOrThrow0F6C_at0
    dec a:OBJ_WORK_F,x
    bne BrakeOrThrow0F6C_at0
    lda #$01
    sta a:OBJ_WORK_E
    lda #$0D
    sta a:OBJ_WORK_D
    jsr ClearAnimationThenStepListC585
    lda #$07
    sta a:OBJ_STATE,x
    lda #$80
    sta a:OBJ_VX_LO,x
    lda #$01
    sta a:OBJ_VX_HI,x
    lda a:OBJ_FACING_LEFT,x
    beq BrakeOrThrow0F6C_at1
    jmp VecNegateVelocityX
BrakeOrThrow0F6C_at0:
    lda #$40
    sta a:OBJ_WORK_E
    lda #$10
    sta a:OBJ_WORK_F
    tst #$0F,z:zWaveCounter
    bne BrakeOrThrow0F6C_at1
    lda z:zField94
    beq BrakeOrThrow0F6C_at1
    jsr VecFindFreeSlotFrom20
    bcc BrakeOrThrow0F6C_at1
    lda #$0E
    jsr VecSoundCommand
    lda #$AF
    jsr VecStartObjectAtPlace
    lda z:zField94
    sed
    sec
    sbc #$01
    cld
    sta z:zField94
BrakeOrThrow0F6C_at1:
    rts

; @routine 0F6C:665 FollowPlayer0F6C
; @run 70:BE65
; @stop BEF7
; WHAT IT DOES: Keeps 8 dots behind the player, turning at walls; stands with frame 3 once there, or walks off.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FollowPlayer0F6C:
    lda z:zPlayerHealth
    beq FollowPlayer0F6C_at0
    lda a:OBJ_Y_LO
    cmp #$9A
    bne FollowPlayer0F6C_at1
    lda a:OBJ_STATE
    bne FollowPlayer0F6C_at1
FollowPlayer0F6C_at0:
    lda #$01
    sta a:OBJ_WORK_E
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    jsr ToggleFacing
    jmp StepListThenStartPieceAndWalk+$14
FollowPlayer0F6C_at1:
    jsr StepListByNumberTableC585
    lda #$40
    sta a:OBJ_WORK_E
    lda #$10
    sta a:OBJ_WORK_F
    lda a:OBJ_FACING_LEFT
    bne FollowPlayer0F6C_at2
    lda a:OBJ_X_LO
    clc
    adc #$08
    cmp a:OBJ_X_LO,x
    beq FollowPlayer0F6C_at3
    bcc FollowPlayer0F6C_at4
FollowPlayer0F6C_at7:
    lda #$01
    sta a:OBJ_FACING_LEFT,x
    ldy #$00
    jsr ProbeTileSideBit1+9
    bcs FollowPlayer0F6C_at5
    inc a:OBJ_X_LO,x
    rts
FollowPlayer0F6C_at2:
    lda a:OBJ_X_LO
    clc
    adc #$F8
    cmp a:OBJ_X_LO,x
    beq FollowPlayer0F6C_at6
    bcs FollowPlayer0F6C_at7
FollowPlayer0F6C_at4:
    stz a:OBJ_FACING_LEFT,x
    ldy #$02
    jsr ProbeTileSideBit1+9
    bcs FollowPlayer0F6C_at5
    dec a:OBJ_X_LO,x
    rts
FollowPlayer0F6C_at5:
    lda a:OBJ_STATE
    bne FollowPlayer0F6C_at8
    lda a:OBJ_FACING_LEFT
    eor #$01
    and #$01
    sta a:OBJ_FACING_LEFT
FollowPlayer0F6C_at8:
    rts
FollowPlayer0F6C_at3:
    lda a:OBJ_STATE
    bne FollowPlayer0F6C_at8
    stz a:OBJ_FACING_LEFT,x
    jmp StandByFrame3_0F6C
FollowPlayer0F6C_at6:
    lda a:OBJ_STATE
    bne FollowPlayer0F6C_at8
    lda #$01
    sta a:OBJ_FACING_LEFT,x
    jmp StandByFrame3_0F6C

; @routine 0F6C:748 FallThenHop0F6C
; @run 70:BF48
; @stop BF70
; WHAT IT DOES: Falls; on landing takes the boss's values and goes on into FaceHopStateTen0F6C.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FallThenHop0F6C:
    jsr StepListByNumberTableC585
    jsr StepSideOffsetProbe0F6D
    bcc FallThenHop0F6C_at0
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VX_HI,x
FallThenHop0F6C_at0:
    jsr MoveFallLand0F6D
    bcc FaceHopStateTen0F6C+$26
    lda #$32
    sta a:OBJ_HITBOX_ON,x
    lda #$02
    sta a:OBJ_WORK_C,x
    lda a:OBJ_HEALTH+16
    sta a:OBJ_HEALTH,x
    lda #$0C
    sta a:OBJ_WORK_B,x

; @routine 0F6C:7CA LandThenChooseHop0F6C
; @run 70:BFCA
; @stop BFFD
; WHAT IT DOES: On landing, hops again, leaps away, or goes to state 12 by the distance and the count.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LandThenChooseHop0F6C:
    jsr StepListByNumberTableC585
    jsr StepSideOffsetProbe0F6D
    bcc LandThenChooseHop0F6C_at0
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VX_HI,x
LandThenChooseHop0F6C_at0:
    jsr MoveFallLand0F6D
    bcc LeapBack0F6C+$35
    jsr VecDistanceXToPlayer
    cmp #$58
    bcc FaceCallStateTwelve0F6C
    lda a:OBJ_VX_HI,x
    ora a:OBJ_VX_HI,x
    beq LeapBack0F6C
    inc a:OBJ_SUBSTATE,x
    lda a:OBJ_SUBSTATE,x
    cmp #$03
    bcc FaceHopStateTen0F6C+$0B
    jsr VecDistanceXToPlayer
    cmp #$68
    bcs LeapBack0F6C

; @routine 0F6C:816 LeapBack0F6C
; @run 71:C016
; @stop C04C
; WHAT IT DOES: Leaps from the player in state 11.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LeapBack0F6C:
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    lda #$D0
    sta a:OBJ_VX_LO,x
    lda #$FD
    sta a:OBJ_VX_HI,x
    lda a:OBJ_FACING_LEFT,x
    beq LeapBack0F6C_at0
    jsr VecNegateVelocityX
LeapBack0F6C_at0:
    lda #$80
    sta a:OBJ_VY_LO,x
    lda #$FA
    sta a:OBJ_VY_HI,x
    lda #$03
    sta a:OBJ_WORK_D,x
    jsr ClearAnimationThenStepListC585
    lda #$0B
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts

; @routine 0F6D:04C HopInTwo0F6D
; @run 71:C04C
; @stop C085
; WHAT IT DOES: Lands, plays list 15, then hops again or attacks by the distance.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HopInTwo0F6D:
    lda a:OBJ_SUBSTATE,x
    bne HopInTwo0F6D_at0
    jsr StepListByNumberTableC585
    jsr StepSideOffsetProbe0F6D
    bcc HopInTwo0F6D_at1
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VX_HI,x
HopInTwo0F6D_at1:
    jsr MoveFallLand0F6D
    bcc HopInTwo0F6D_at2
    lda #$0F
    sta a:OBJ_WORK_D,x
    jsr ClearAnimationThenStepListC585
    inc a:OBJ_SUBSTATE,x
HopInTwo0F6D_at2:
    rts
HopInTwo0F6D_at0:
    jsr StepListByNumberTableC585
    bne HopInTwo0F6D_at3
    jsr VecDistanceXToPlayer
    cmp #$50
    bcc HopInTwo0F6D_at4
    jmp FaceHopStateTen0F6C
HopInTwo0F6D_at4:
    jsr FaceCallStateTwelve0F6C
    bra AttackRounds0F6D+$0A
HopInTwo0F6D_at3:
    rts

; @routine 0F6D:085 AttackRounds0F6D
; @run 71:C085
; @stop C160
; WHAT IT DOES: A leaping attack: leap, land with a sound, slide to a stop, then hop or attack again.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
AttackRounds0F6DDrag = $C160 ; vx change by facing
AttackRounds0F6D:
    lda a:OBJ_SUBSTATE,x
    bne AttackRounds0F6D_at0
    jsr StepListByNumberTableC585
    bne AttackRounds0F6D_at1
AttackRounds0F6D_at11:
    lda #$D4
    jsr VecSoundCommand
    lda #$FC
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    lda #$40
    sta a:OBJ_VX_LO,x
    lda #$FD
    sta a:OBJ_VX_HI,x
    lda a:OBJ_FACING_LEFT,x
    beq AttackRounds0F6D_at2
    jsr VecNegateVelocityX
AttackRounds0F6D_at2:
    lda #$00
    sta a:OBJ_VY_LO,x
    lda #$FE
    sta a:OBJ_VY_HI,x
    lda #$02
    sta a:OBJ_WORK_D,x
    jsr ClearAnimationThenStepListC585
    inc a:OBJ_SUBSTATE,x
AttackRounds0F6D_at1:
    rts
AttackRounds0F6D_at0:
    dec a
    bne AttackRounds0F6D_at3
    lda a:OBJ_ANIM_TIMER,x
    cmp #$01
    bne AttackRounds0F6D_at4
    lda a:OBJ_ANIM_STEP,x
    cmp #$05
    bne AttackRounds0F6D_at4
    lda #$07
    jsr VecSoundCommand
AttackRounds0F6D_at4:
    jsr StepListByNumberTableC585
    jsr StepSideOffsetProbe0F6D
    bcc AttackRounds0F6D_at5
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VX_HI,x
AttackRounds0F6D_at5:
    jsr MoveFallLand0F6D
    bcc AttackRounds0F6D_at1
    lda #$08
    sta a:OBJ_WORK_D,x
    jsr ClearAnimationThenStepListC585
    lda #$80
    sta a:OBJ_VX_LO,x
    lda #$FE
    sta a:OBJ_VX_HI,x
    lda a:OBJ_FACING_LEFT,x
    beq AttackRounds0F6D_at6
    jsr VecNegateVelocityX
AttackRounds0F6D_at6:
    inc a:OBJ_SUBSTATE,x
    rts
AttackRounds0F6D_at3:
    jsr StepListByNumberTableC585
    beq AttackRounds0F6D_at7
    jsr VecApplyVelocityX
    jsr StepSideOffsetProbe0F6D
    bcc AttackRounds0F6D_at8
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VX_HI,x
AttackRounds0F6D_at8:
    lda a:OBJ_VX_LO,x
    ora a:OBJ_VX_HI,x
    beq AttackRounds0F6D_at9
    lda a:OBJ_VX_HI,x
    sta z:zTemp00
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:AttackRounds0F6DDrag,y
    clc
    adc a:OBJ_VX_LO,x
    sta a:OBJ_VX_LO,x
    lda a:AttackRounds0F6DDrag+1,y
    adc a:OBJ_VX_HI,x
    sta a:OBJ_VX_HI,x
    eor z:zTemp00
    and #$80
    beq AttackRounds0F6D_at9
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
AttackRounds0F6D_at9:
    rts
AttackRounds0F6D_at7:
    jsr VecDistanceXToPlayer
    cmp #$50
    bcc AttackRounds0F6D_at10
    jmp FaceHopStateTen0F6C
AttackRounds0F6D_at10:
    jsr FaceCallStateTwelve0F6C
    jmp AttackRounds0F6D_at11

; @routine 0F6D:316 StepSideOffsetProbe0F6D
; @run 71:C316
; @stop C324
; WHAT IT DOES: The side probe of the second offset pairs, by the direction of the X speed.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
StepSideOffsetProbe0F6D:
    lda a:OBJ_VX_HI,x
    asl a
    rol a
    and #$01
    asl a
    clc
    adc #$04
    tay
    bra ProbeTileSideBit1+9
