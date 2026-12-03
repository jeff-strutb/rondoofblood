; Richter on a climb: asm/rondo/object/richter_climb.s converted for the SA-1 (states 5 to 8, the steps of the climb).
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head; snes/game/huc.inc.
;
; Calls to the routines of other files are CALL / JUMP. The original's RichterAnimationWait (which drops its caller's
; return address when the animation has not ended) is written inline: RichterAnimationRunning, then this routine's own
; RTS where the original dropped the address.

.p816
.include "state.inc"
.include "huc.inc"

.export RichterClimbAttack, RichterStateClimbLow, RichterClimbStepSpeed, RichterClimbPad, RichterClimbBack
.export RichterClimbOn, RichterClimbLowStep0, RichterClimbStep1, RichterClimbReach, RichterClimbPullUp
.export RichterClimbStandTimer, RichterStateClimbHigh, RichterClimbHighStep0

.segment "CODE"
.a8
.i8

; @disc bytes RichterClimbPadOn 6D:B017 4
; @disc bytes RichterClimbPadOnAcross 6D:B01B 4
; @disc bytes RichterClimbPadOnUpDown 6D:B01F 4
; @disc bytes RichterClimbPadBack 6D:B023 4
; @disc bytes RichterClimbPadBackAcross 6D:B027 4
; @disc bytes RichterClimbPadBackUpDown 6D:B02B 4
; @disc bytes RichterClimbBackAnimations 6D:B02F 4
; @disc bytes RichterClimbBackFrames 6D:B033 4
; @disc bytes RichterClimbBackFacings 6D:B037 4
; @disc bytes RichterClimbBackStates 6D:B03B 4
; @disc bytes RichterClimbAnimations 6D:B03F 4
; @disc bytes RichterClimbStepSpeeds 6D:AF8F 8
; @disc bytes RichterClimbLowOffsets 6D:B09E 2
; @disc bytes RichterClimbReachFacings 6D:B1A0 2
; @disc bytes RichterClimbPullSteps 6D:B1A2 2
; @disc bytes RichterClimbPullPads 6D:B1A4 2
; @disc code RichterClimbLowSteps 6D:AF5A 6
; @disc code RichterClimbHighSteps 6D:B1BC 6

; @original RichterClimbAttack 6D:AF17
; WHAT IT DOES: Starts an attack on the climb: the pad held across, other than the way it goes, turns
; him back first; then no whip strike yet, the forced press cleared, stopped, and the attack with the
; crash frame's animation.
; HOW: zPadHeld against RichterClimbPadOnAcross by the state less 5; RichterClimbBack; RichterStopMoving;
; RichterCrashFrame; a jump to RichterAttackWithAnimation.
; Entry: nothing. Exit: as RichterAttackWithAnimation.
RichterClimbAttack:
    .a8
    .i8
    lda OBJ_STATE
    sec
    sbc #$05
    tay
    lda <zPadHeld
    and #$A0
    beq @no_turn
    cmp RichterClimbPadOnAcross,y
    beq @no_turn
    jsr RichterClimbBack
@no_turn:
    stz PlayerWhipStruck
    stz PadForcedPressB
    CALL RichterStopMoving
    CALL RichterCrashFrame
    JUMP RichterAttackWithAnimation

; @original RichterStateClimbLow 6D:AF54
; WHAT IT DOES: States 5 and 6, climbing up: runs the step's handler.
; HOW: The six words of RichterClimbLowSteps by RichterStepIndex.
; Entry: nothing. Exit: as the handler leaves them.
RichterStateClimbLow:
    .a8
    .i8
    CALL RichterStepIndex
    jmp (RichterClimbLowSteps,x)

; @original RichterClimbStepSpeed 6D:AF66
; WHAT IT DOES: Stops him, then, each time the animation moves on a step while it runs, gives the
; climb's step: two pixels across and two up or down by the state.
; HOW: RichterStopMoving; OBJ_ANIMATION_AT kept in zRichterObject around RichterAnimationRunning; the eight
; bytes of RichterClimbStepSpeeds by twice the state less 5, X high and Y high speeds.
; Entry: nothing. Exit: as RichterAnimationRunning, or A the Y speed, N and Z from it, Y the offset,
; C bit 7 of the state less 5, V from the subtract. X kept.
RichterClimbStepSpeed:
    .a8
    .i8
    CALL RichterStopMoving
    lda OBJ_ANIMATION_AT
    sta <zRichterObject
    CALL RichterAnimationRunning
    beq @done
    lda OBJ_ANIMATION_AT
    cmp <zRichterObject
    beq @done
    lda OBJ_STATE
    sec
    sbc #$05
    asl a
    tay
    lda RichterClimbStepSpeeds,y
    sta OBJ_VX+1
    lda RichterClimbStepSpeeds+1,y
    sta OBJ_VY+1
@done:
    rts

; @original RichterClimbPad 6D:AF97
; WHAT IT DOES: The pad on the climb: held the way it goes (both directions, the one across, or with
; the forced press clear the one up or down) goes on; held the way back likewise turns him back;
; else nothing.
; HOW: zPadHeld's directions against the tables RichterClimbPadOn, ...OnAcross, ...OnUpDown and
; RichterClimbPadBack, ...BackAcross, ...BackUpDown by the state less 5, PadForcedPressB tested between (the
; original's TST, which keeps A and C); RichterClimbOn, RichterClimbBack.
; Entry: nothing. Exit: as the routine it goes to; else A the directions held, N, Z and C from the
; last compare, or the TST's Z, N and V; Y the state less 5.
RichterClimbPad:
    .a8
    .i8
    lda OBJ_STATE
    sec
    sbc #$05
    tay
    lda <zPadHeld
    and #$F0
    cmp RichterClimbPadOn,y
    beq @on
    cmp RichterClimbPadOnAcross,y
    beq @on
    TST_KEEP $FF, PadForcedPressB
    bne @check_back
    cmp RichterClimbPadOnUpDown,y
    beq @on
@check_back:
    lda <zPadHeld
    and #$F0
    cmp RichterClimbPadBack,y
    beq @back
    cmp RichterClimbPadBackAcross,y
    beq @back
    TST_KEEP $FF, PadForcedPressB
    beq @back_updown
    rts
@back_updown:
    cmp RichterClimbPadBackUpDown,y
    beq @back
    rts
@on:
    jmp RichterClimbOn
@back:
    jmp RichterClimbBack
RichterClimbPad_at2:
    inc <zFieldC4
    rts

; @original RichterClimbBack 6D:AFD5
; WHAT IT DOES: Turns him back along the climb once zFieldC4 has counted 7 frames (counting it up
; till then): the way back's animation, frame, facing and state, the animation stopped, step 0, the
; fractions cleared.
; HOW: The four-byte tables RichterClimbBackAnimations, ...Frames, ...Facings, ...States by Y; below 7 the
; INC and RTS of RichterClimbPad (its label _at2).
; Entry: Y the state less 5. Exit: counting, N and Z from the count, C clear, A its old value. Turned,
; A the new state, N and Z from it, C set. X, Y and V kept.
RichterClimbBack:
    .a8
    .i8
    lda <zFieldC4
    cmp #$07
    bcc RichterClimbPad_at2
    stz <zFieldC4
    lda RichterClimbBackAnimations,y
    sta OBJ_ANIMATION
    lda #$FF
    sta OBJ_HURT_TIMER
    lda RichterClimbBackFrames,y
    sta OBJ_FRAME
    lda RichterClimbBackFacings,y
    sta OBJ_FACING_LEFT
    lda RichterClimbBackStates,y
    sta OBJ_STATE
    stz OBJ_SUBSTATE
    stz OBJ_X_FRAC
    stz OBJ_Y_FRAC
    rts

; @original RichterClimbOn 6D:B004
; WHAT IT DOES: Goes on along the climb, unless a button is held: the climb's animation for the state,
; by the other of the two (OBJ_ANIMATION plus 1, its bit 0).
; HOW: The original's TST of zPadHeld is BIT with 3 in A (A is loaded afterwards); RichterClimbAnimations by Y; a
; tail jump to RichterSetAnimation.
; Entry: Y the state less 5. Exit: a button held, Z clear, N and V bits 7 and 6 of zPadHeld; else as
; RichterSetAnimation.
RichterClimbOn:
    .a8
    .i8
    lda #$03
    bit <zPadHeld
    beq @go
    rts
@go:
    lda OBJ_ANIMATION
    inc a
    and #$01
    clc
    adc RichterClimbAnimations,y
    JUMP RichterSetAnimation

; @original RichterClimbLowStep0 6D:B043
; WHAT IT DOES: States 5 and 6, step 0: the step's speed, the latch; a jump or a climb off it as
; RichterUpWhipLeft; when the animation ends, the climb's pad override for the way, frame $32, and a
; look below by the way: on the mark, an item crash, the item's use (an attack), or the pad; off it,
; step 4 with frame 7 for 4 frames.
; HOW: RichterClimbStepSpeed, RichterLatchButtons, RichterJumpOrClimb; PadOverrides by the state less
; 5; RichterReadAtOffset by the two bytes of RichterClimbLowOffsets; RichterTryItemCrash and RichterLedgeHurtA,
; RichterUseItemOrUpPress and RichterClimbAttack, RichterClimbPad.
; Entry: nothing. Exit: as the routine it goes to; still animating, A the timer, N, Z and C from
; comparing it with $FF; stepping, A 4, N and Z from it.
RichterClimbLowStep0:
    .a8
    .i8
    jsr RichterClimbStepSpeed
    CALL RichterLatchButtons
    CALL RichterJumpOrClimb
    bcc @not_jump
    JUMP RichterUpWhipLeft
@not_jump:
    lda OBJ_HURT_TIMER
    cmp #$FF
    beq @ended
    rts
@ended:
    lda OBJ_STATE
    sec
    sbc #$05
    tax
    lda #$01
    sta PadOverrides,x
    lda #$32
    sta OBJ_FRAME
    lda OBJ_STATE
    sec
    sbc #$05
    tax
    ldy RichterClimbLowOffsets,x
    CALL RichterReadAtOffset
    and #$04
    beq @off_mark
    CALL RichterTryItemCrash
    bcc @no_crash
    JUMP RichterLedgeHurtA
@no_crash:
    CALL RichterUseItemOrUpPress
    bcc @no_use
    jmp RichterClimbAttack
@no_use:
    jmp RichterClimbPad
@off_mark:
    lda #$04
    sta OBJ_SUBSTATE
    lda #$07
    sta OBJ_FRAME
    lda #$04
    sta OBJ_HURT_TIMER
    rts

; @original RichterClimbStep1 6D:B0C6
; WHAT IT DOES: The climb's step 1, an item crash on it: the pad's turn for the animation's first three
; steps; the crash frame's animation; at its end, as RichterEndItemCrash.
; HOW: OBJ_ANIMATION_AT against 3; RichterTurnOnPad; RichterCrashFrame into OBJ_ANIMATION;
; RichterAnimationWait (written inline, see the head); a jump to RichterEndItemCrash.
; Entry: nothing. Exit: waiting, as RichterAnimationRunning; else as RichterEndItemCrash.
RichterClimbStep1:
    .a8
    .i8
    lda OBJ_ANIMATION_AT
    cmp #$03
    bcs @past_turn
    CALL RichterTurnOnPad
@past_turn:
    lda OBJ_ANIMATION_AT
    cmp #$06
    bcs @crash
    bra @crash
@crash:
    CALL RichterCrashFrame
    sta OBJ_ANIMATION
    CALL RichterAnimationRunning
    beq @ended
    rts
@ended:
    JUMP RichterEndItemCrash

; @original RichterClimbReach 6D:B0E5
; WHAT IT DOES: The climb's step 2: a jump takes him into the air; while PlayerClimbReach is not zero,
; moves him a pixel a frame toward it, counting it to zero; then, in states 5 and 6, frame 6 for 6
; frames, step 3, the facing by the way; in 7 and 8, step 0 with animation 8 and the facing.
; HOW: RichterJumpPressed, a jump to RichterToAir; RichterAnimationTick; the facings of RichterClimbReachFacings; RichterStopX; A pushed around RichterSetAnimation. 16-bit: the sideways speed ($0100 or $FF00) is one word store, with A reloaded as the speed's high byte (XBA) for the exit.
; Entry: nothing. Exit: as RichterToAir; reaching, N and Z from the count, A the speed's high byte;
; else A the facing, N and Z from it, Y the way, the rest as RichterStopX keeps them.
RichterClimbReach:
    .a8
    .i8
    CALL RichterJumpPressed
    bcc @no_jump
    JUMP RichterToAir
@no_jump:
    lda PlayerClimbReach
    beq @arrived
    bmi @reach_left
    CALL RichterAnimationTick
    rep #$20
    .a16
    lda #$0100
    sta OBJ_VX                  ; the sideways speed, one word
    sep #$20
    .a8
    xba                         ; A the speed's high byte, as the original's last load
    dec PlayerClimbReach
    rts
@reach_left:
    CALL RichterAnimationTick
    rep #$20
    .a16
    lda #$FF00
    sta OBJ_VX                  ; the sideways speed, one word
    sep #$20
    .a8
    xba                         ; A the speed's high byte, as the original's last load
    inc PlayerClimbReach
    rts
@arrived:
    lda OBJ_STATE
    cmp #$07
    bcs @high
    lda #$06
    sta OBJ_FRAME
    lda #$06
    sta OBJ_HURT_TIMER
    inc OBJ_SUBSTATE
    lda OBJ_STATE
    sec
    sbc #$05
@facing:
    tay
    lda RichterClimbReachFacings,y
    sta OBJ_FACING_LEFT
    stz OBJ_X_FRAC
    stz OBJ_Y_FRAC
    JUMP RichterStopX
@high:
    stz OBJ_SUBSTATE
    pha
    lda #$08
    CALL RichterSetAnimation
    pla
    sec
    sbc #$07
    tay
    bra @facing

; @original RichterClimbPullUp 6D:B151
; WHAT IT DOES: The climb's step 3: a jump takes him into the air; when the timer runs out, a step
; across by the way and, with the pad held up that way, the pull's animation (4) at step 0; else as
; RichterEndItemCrash.
; HOW: RichterJumpPressed, RichterToAir; OBJ_HURT_TIMER; RichterClimbPullSteps and RichterClimbPullPads by the
; state less 5; RichterSetAnimation; a branch to RichterEndItemCrash.
; Entry: nothing. Exit: as RichterToAir; counting, N and Z from the count; pulled up, as
; RichterSetAnimation; else as RichterEndItemCrash.
RichterClimbPullUp:
    .a8
    .i8
    CALL RichterJumpPressed
    bcc @no_jump
    JUMP RichterToAir
@no_jump:
    dec OBJ_HURT_TIMER
    beq @timer_out
    rts
@timer_out:
    lda OBJ_STATE
    sec
    sbc #$05
    tay
    lda OBJ_X
    clc
    adc RichterClimbPullSteps,y
    sta OBJ_X
    lda <zPadHeld
    and RichterClimbPullPads,y
    bne @pull
    JUMP RichterEndItemCrash
@pull:
    lda #$04
    CALL RichterSetAnimation
    stz OBJ_SUBSTATE
    rts

; @original RichterClimbStandTimer 6D:B1B3
; WHAT IT DOES: The climb's steps 5 (and 3 of states 7 and 8): as RichterStandStep2Timer.
; HOW: One jump.
; Entry, exit: as RichterStandStep2Timer.
RichterClimbStandTimer:
    .a8
    .i8
    JUMP RichterStandStep2Timer

; @original RichterStateClimbHigh 6D:B1B6
; WHAT IT DOES: States 7 and 8, climbing down: runs the step's handler.
; HOW: The six words of RichterClimbHighSteps by RichterStepIndex.
; Entry: nothing. Exit: as the handler leaves them.
RichterStateClimbHigh:
    .a8
    .i8
    CALL RichterStepIndex
    jmp (RichterClimbHighSteps,x)

; @original RichterClimbHighStep0 6D:B1C8
; WHAT IT DOES: States 7 and 8, step 0: as RichterClimbLowStep0, with RichterUpWhipRight, frame $33,
; the overrides from the third; an item crash as RichterLedgeHurtB; then a look below by the way: on
; the mark the pad, off it the walk's speed and step 4 with frame 5 for 2 frames.
; HOW: As RichterClimbLowStep0; RichterReadAtOffset at twice the state less 7, plus 4; RichterSpeedWalk.
; Entry: nothing. Exit: as RichterClimbLowStep0; stepping, A 2, N and Z from it.
RichterClimbHighStep0:
    .a8
    .i8
    jsr RichterClimbStepSpeed
    CALL RichterLatchButtons
    CALL RichterJumpOrClimb
    bcc @not_jump
    JUMP RichterUpWhipRight
@not_jump:
    lda OBJ_HURT_TIMER
    cmp #$FF
    beq @ended
    rts
@ended:
    lda #$33
    sta OBJ_FRAME
    lda OBJ_STATE
    sec
    sbc #$07
    tay
    lda #$01
    sta PadOverrides+2,y
    CALL RichterTryItemCrash
    bcc @no_crash
    JUMP RichterLedgeHurtB
@no_crash:
    CALL RichterUseItemOrUpPress
    bcc @no_use
    jmp RichterClimbAttack
@no_use:
    lda OBJ_STATE
    sec
    sbc #$07
    asl a
    clc
    adc #$04
    tay
    CALL RichterReadAtOffset
    and #$04
    beq @off_mark
    jmp RichterClimbPad
@off_mark:
    CALL RichterSpeedWalk
    lda #$04
    sta OBJ_SUBSTATE
    lda #$05
    sta OBJ_FRAME
    lda #$02
    sta OBJ_HURT_TIMER
    rts
