; playerwait.s -- the routines that wait on an animation's end, hand-ported to 65816 from the decompilation
; (src/rondo/object/*.c first, asm/rondo/object/*.s for the bytes).
;
; On the PC Engine the wait is RichterAnimationWait (01BB:659) or RichterObjectAnimationWait (01C0:240, an
; object's, X the slot): it steps the animation and, while it runs, pulls its caller's return address so the
; caller ends at once; once it has ended it returns and the caller's own work runs. Here each caller does that
; itself: it steps the animation (RichterAnimationRunning, Z set once the timer is $FF; for an object
; RichterObjectAnimationTick, Z set once it has ended or shows frame 0) and returns while it runs. The two wait
; routines have no other callers in stage 0, so they are not kept.
;
; While waiting, the original left A the high byte of its own return address: no caller of these routines reads
; it (RichterFrame goes on to RichterCheckTurnWindow and RichterCheckItemHearts, which take no registers; the
; object handlers' callers read nothing), so the native routines leave A as the step left it.
; Everything else is the original's step for step: the same game RAM written in the same order, X and Y kept
; where the original kept them, the same routines called (native.py's R_<routine>__<MPR3-6> names: the copy the
; original called) and the overlays' tables read at their run addresses (their homes in bank $40).

.p816
.smart -

.include "native.inc"
.include "ram.inc"

.export Native_RichterStandStep1, Native_RichterCrouchStep1, Native_RichterCrouchStep3
.export Native_RichterCrouchStep4, Native_RichterStateFall, Native_RichterAirStep1, Native_RichterAirStep2
.export Native_RichterStateLandCrouch, Native_RichterClimbStep1, Native_RichterHurtThrownLanded
.export Native_RichterDeathPieceFly, Native_RichterCompanionKind1, Native_RichterKind9Frame
.export Native_RichterKind6Hold, Native_RichterKind6Wait, Native_RichterKind6Fade, Native_RichterKind4Splash
.export Native_RichterKind18Fly

.segment "GAME"
.a8
.i8

; RichterStandStep1 (01B9:2FD): the standing attack. Falls if nothing is below; turns with a press while the attack
; is young (OBJ_ANIMATION_AT below 3); with the whip out (slot 3 kind 1), no item attack and up held before step 6,
; crouches (animation 6, state 2); else, once the animation ends, no attack and stands. (The original's look at
; OBJ_HURT_TIMER from step 6 goes to the wait either way.)
Native_RichterStandStep1:
    jsr R_RichterReadColumns__6A6B6D6E
    jsr R_RichterHasNoFooting__6A6B6D6E
    bcc :+
    jmp R_RichterFallAttacking__6A6B6D6E
:   jsr R_RichterLandOnFloor__6A6B6D6E
    lda a:OBJ_ANIMATION_AT
    cmp #$03
    bcs :+
    jsr R_RichterTurnOnPress__6A6B6D6E
:   lda a:PlayerAttackKind
    bne @wait
    lda a:OBJ_KIND+3
    cmp #$01
    bne @wait
    lda a:OBJ_ANIMATION_AT
    cmp #$06
    bcs @wait
    jsr R_RichterUpHeld__6A6B6D6E
    bcs @crouch
@wait:
    jsr R_RichterAnimationRunning__6A6B6D6E
    bne @out
    stz a:PlayerAttackKind
    jmp R_RichterStand__6A6B6D6E
@crouch:
    lda #$06
    sta a:OBJ_ANIMATION
    jsr R_RichterAnimationTick__6A6B6D6E
    lda #$02
    sta a:OBJ_STATE
@out:
    rts

; RichterCrouchStep1 (01B9:8C7): the crouching attack. Falls if nothing is below; turns while the attack is young;
; up let go before step 6 stands (state 0, animation 3); else, once the animation ends, no attack, frame $0E,
; step 0.
Native_RichterCrouchStep1:
    jsr R_RichterReadColumns__6A6B6D6E
    jsr R_RichterHasNoFooting__6A6B6D6E
    bcc :+
    jmp R_RichterFallAttacking__6A6B6D6E
:   jsr R_RichterLandOnFloor__6A6B6D6E
    lda a:OBJ_ANIMATION_AT
    cmp #$03
    bcs :+
    jsr R_RichterTurnOnPress__6A6B6D6E
:   lda a:OBJ_ANIMATION_AT
    cmp #$06
    bcs @wait
    jsr R_RichterUpHeld__6A6B6D6E
    bcc @stand
@wait:
    jsr R_RichterAnimationRunning__6A6B6D6E
    bne @out
    stz a:PlayerAttackKind
    lda #$0E
    sta a:OBJ_FRAME
    stz a:OBJ_SUBSTATE
@out:
    rts
@stand:
    lda #$00
    sta a:OBJ_STATE
    lda #$03
    sta a:OBJ_ANIMATION
    jmp R_RichterAnimationTick__6A6B6D6E

; RichterCrouchStep3 (01B9:907): the crouch's end. The pad's overrides off; falls if nothing is below; a jump, the
; item crash, an item or the whip; else, once the animation ends, step 0.
Native_RichterCrouchStep3:
    jsr R_RichterPadOverridesOff__6A6B6D6E
    jsr R_RichterReadColumns__6A6B6D6E
    jsr R_RichterHasNoFooting__6A6B6D6E
    bcc :+
    jmp R_RichterToFall__6A6B6D6E
:   jsr R_RichterLandOnFloor__6A6B6D6E
    jsr R_RichterJumpPressed__6A6B6D6E
    bcc :+
    jmp R_RichterToAir__6A6B6D6E
:   jsr R_RichterTryItemCrash__6A6B6D6E
    bcc :+
    jmp R_RichterToHurtAir__6A6B6D6E
:   jsr R_RichterUseItem__6A6B6D6E
    bcc :+
    jmp R_RichterCrouchAttack__6A6B6D6E
:   jsr R_RichterAnimationRunning__6A6B6D6E
    bne :+
    stz a:OBJ_SUBSTATE
:   rts

; RichterCrouchStep4 (01B9:937): rising from the crouch. Falls if nothing is below; a jump, the item crash, a
; standing attack; else, once the animation ends, stands.
Native_RichterCrouchStep4:
    jsr R_RichterReadColumns__6A6B6D6E
    jsr R_RichterHasNoFooting__6A6B6D6E
    bcc :+
    jmp R_RichterToFall__6A6B6D6E
:   jsr R_RichterLandOnFloor__6A6B6D6E
    jsr R_RichterJumpPressed__6A6B6D6E
    bcc :+
    jmp R_RichterToAir__6A6B6D6E
:   jsr R_RichterTryItemCrash__6A6B6D6E
    bcc :+
    jmp R_RichterToHurtAir__6A6B6D6E
:   jsr R_RichterUseItem__6A6B6D6E
    bcc :+
    jmp R_RichterAttack__6A6B6D6E
:   jsr R_RichterAnimationRunning__6A6B6D6E
    bne :+
    jmp R_RichterStand__6A6B6D6E
:   rts

; RichterStateFall (01BA:163): state 4, falling. Lands on a floor whose column answers 0; once OBJ_FALL_DRIFT_DELAY
; runs out, the drift's X speed by facing (RichterFallDriftSpeeds); the debris; lands on marked floor or ground;
; gravity $48 a frame, the fraction cleared from $0700; at step 0 an item may start an attack in the air; at
; step 1 (attacking), once the animation ends, frame $12, step 0, no attack. X and Y pass to the calls (the sound
; driver's).
Native_RichterStateFall:
    jsr R_RichterReadColumns__6A6B6D6E
    jsr R_RichterFloorCheck__6A6B6D6E
    bcc :+
    jsr R_RichterSolidUnderColumn__6A6B6D6E
    bne :+
    jmp R_RichterLandOnColumn__6A6B6D6E
:   lda a:OBJ_FALL_DRIFT_DELAY
    beq @debris
    dec a:OBJ_FALL_DRIFT_DELAY
    bne @debris
    lda a:OBJ_FACING_LEFT
    asl a
    tay
    lda a:RichterFallDriftSpeeds,y
    sta a:OBJ_VX_LO
    lda a:RichterFallDriftSpeeds+1,y
    sta a:OBJ_VX_HI
@debris:
    jsr R_RichterDebrisOnMarkedColumns__6A6B6D6E
    jsr R_RichterOnMarkedFloor__6A6B6D6E
    bcc :+
    jmp R_RichterLandOnMarked__6A6B6D6E
:   jsr R_RichterOnMarkedUnderFeet__6A6B6D6E
    bcc :+
    jmp R_RichterLandOnMarkedFeet__6A6B6D6E
:   lda a:OBJ_VY_LO
    clc
    adc #$48
    sta a:OBJ_VY_LO
    lda a:OBJ_VY_HI
    adc #$00
    sta a:OBJ_VY_HI
    bmi :+
    cmp #$07
    bcc :+
    stz a:OBJ_VY_LO
:   lda a:OBJ_SUBSTATE
    bne @attacking
    jsr R_RichterNoteItemPress__6A6B6D6E
    jsr R_RichterUseItem__6A6B6D6E
    bcc @out
    jmp R_RichterAirAttack__6A6B6D6E
@attacking:
    jsr R_RichterAnimationRunning__6A6B6D6E
    bne @out
    lda #$12
    sta a:OBJ_FRAME
    stz a:OBJ_SUBSTATE
    stz a:PlayerAttackKind
@out:
    rts

; RichterAirStep1 (01BA:256): an attack in the air. The pad's turn if he has not turned (zFieldC6) and the attack
; is young; while falling, the landings and the debris; gravity; once the animation ends, no attack, frame $12,
; step 0.
Native_RichterAirStep1:
    lda z:zFieldC6
    bne :+
    lda a:OBJ_ANIMATION_AT
    cmp #$03
    bcs :+
    jsr R_RichterAirControl__6A6B6D6E
:   lda a:OBJ_VY_HI
    bmi @gravity
    jsr R_RichterReadColumns__6A6B6D6E
    jsr R_RichterFloorCheck__6A6B6D6E
    bcc :+
    jsr R_RichterSolidUnderColumn__6A6B6D6E
    bne :+
    jmp R_RichterLandOnColumn__6A6B6D6E
:   jsr R_RichterOnMarkedFloor__6A6B6D6E
    bcc :+
    jmp R_RichterLandOnMarked__6A6B6D6E
:   jsr R_RichterOnMarkedUnderFeet__6A6B6D6E
    bcc :+
    jmp R_RichterLandOnMarkedFeet__6A6B6D6E
:   jsr R_RichterDebrisOnMarkedColumns__6A6B6D6E
@gravity:
    jsr R_RichterFallGravity__6A6B6D6E
    jsr R_RichterAnimationRunning__6A6B6D6E
    bne :+
    stz a:PlayerAttackKind
    lda #$12
    sta a:OBJ_FRAME
    stz a:OBJ_SUBSTATE
:   rts

; RichterAirStep2 (01BA:29E): falls with gravity until the animation ends; then script $0C, the animation timer
; $40, no speed, step 3.
Native_RichterAirStep2:
    jsr R_RichterFallGravity__6A6B6D6E
    jsr R_RichterAnimationRunning__6A6B6D6E
    bne :+
    lda #$0C
    jsr R_RichterStartHitScript__6A6B6D6E
    lda #$40
    sta a:OBJ_HURT_TIMER
    jsr R_RichterStopMoving__6A6B6D6E
    inc a:OBJ_SUBSTATE
:   rts

; RichterStateLandCrouch (01BA:65E): state 10, the crouch a hard landing ends in. Falls (OBJ_WORK_D $FF, no drift)
; if the footing goes; else on the floor, stopped at a ledge, and once the animation ends stopped and crouched
; (state 2, step 0).
Native_RichterStateLandCrouch:
    jsr R_RichterReadColumns__6A6B6D6E
    jsr R_RichterHasNoFooting__6A6B6D6E
    bcs @fall
    jsr R_RichterLandOnFloor__6A6B6D6E
    jsr R_RichterLedgeCheck__6A6B6D6E
    bcc :+
    jsr R_RichterStopX__6A6B6D6E
:   jsr R_RichterAnimationRunning__6A6B6D6E
    bne :+
    jsr R_RichterStopX__6A6B6D6E
    lda #$02
    sta a:OBJ_STATE
    lda #$00
    sta a:OBJ_SUBSTATE
:   rts
@fall:
    jsr R_RichterToFall__6A6B6D6E
    lda #$FF
    sta a:OBJ_WORK_D
    rts

; RichterClimbStep1 (01BB:0C6): an item crash on the stairs. The pad's turn for the animation's first three steps;
; the crash frame's animation; at its end, as RichterEndItemCrash. (The original's compare with 6 goes on to the
; same place either way.)
Native_RichterClimbStep1:
    lda a:OBJ_ANIMATION_AT
    cmp #$03
    bcs :+
    jsr R_RichterTurnOnPad__6A6B6D6E
:   jsr R_RichterCrashFrame__6A6B6D6E
    sta a:OBJ_ANIMATION
    jsr R_RichterAnimationRunning__6A6B6D6E
    bne :+
    jmp R_RichterEndItemCrash__6A6B6D6E
:   rts

; RichterHurtThrownLanded (01BB:4C5): the throw's steps 8 and $0A. Slots 1 and 2 to kind 4 every eighth frame
; (zWaveCounter's low three bits 0); with a floor under him or a pixel below (Y moved down one to look), on it and,
; once the animation ends, crouched (RichterHurtToCrouch); with none, back a step.
Native_RichterHurtThrownLanded:
    lda z:zWaveCounter
    and #$07
    bne :+
    jsr R_RichterReplaceSlotsOneTwo__6A6B6D6E
:   jsr R_RichterReadColumns__6A6B6D6E
    jsr R_RichterFloorCheck__6A6B6D6E
    bcs @floor
    inc a:OBJ_Y_LO
    jsr R_RichterReadColumns__6A6B6D6E
    jsr R_RichterFloorCheck__6A6B6D6E
    bcc @back
@floor:
    jsr R_RichterLandOnFloor__6A6B6D6E
    jsr R_RichterAnimationRunning__6A6B6D6E
    bne :+
    jmp R_RichterHurtToCrouch__6A6B6D6E
:   rts
@back:
    dec a:OBJ_SUBSTATE
    rts

; ---- Richter's objects (X the slot; zRichterObject holds it)

; RichterDeathPieceFly (01BD:187): a death piece moves until its animation ends, then its next state.
Native_RichterDeathPieceFly:
    jsr R_RichterDeathPieceMove__6A6B6D6E
    jsr R_RichterObjectAnimationTick__6A6B6D6E
    bne :+
    jmp R_RichterObjectNextState__6A6B6D6E
:   rts

; RichterCompanionKind1 (01BD:241): slot 1 or 2 holding kind 1 or 2. State 0: when its timer runs out (or was 0),
; animation $11, sprite set 3, state 1, its place from the player's (the offsets by the slot less 1 and bit 1 of
; zFrameTick, kept in OBJ_WORK_E), and the timer $10 when the terrain $10 below him has bit 3. State 1: when the
; timer runs out, script 8 and emptied; else it rises by OBJ_WORK_D and, once the animation ends, emptied unless
; the player's OBJ_ANIM_TIMER is 8 or more, no invincibility and not sub-mode 3, when it goes back to state 0.
Native_RichterCompanionKind1:
    ldx z:zRichterObject
    lda a:OBJ_STATE,x
    bne @state1
    lda a:OBJ_ANIM_TIMER,x
    beq :+
    dec a:OBJ_ANIM_TIMER,x
    bne @out
:   lda #$11
    jsr R_RichterObjectSetAnimation__6A6B6D6E
    lda #$03
    sta a:OBJ_SPRITE_SET,x
    inc a:OBJ_STATE,x
    txa
    dec a
    sta z:zTemp00
    lda z:zFrameTick
    and #$02
    ora z:zTemp00
    sta a:OBJ_WORK_E,x
    tay
    lda a:OBJ_Y_LO
    clc
    adc a:RichterCompanionOffsetsY,y
    sta a:OBJ_Y_LO,x
    lda #$00                    ; (CLA: the carry kept)
    adc a:OBJ_Y_HI
    sta a:OBJ_Y_HI,x
    lda a:OBJ_X_LO
    clc
    adc a:RichterCompanionOffsetsX,y
    sta a:OBJ_X_LO,x
    lda a:OBJ_X_LO
    sta z:zTemp00
    stz z:zTemp01
    lda a:OBJ_Y_LO
    clc
    adc #$10
    sta z:zTemp02
    bcs @out
    stz z:zTemp03
    jsr E_126806_8006__6A6B6D6E ; StageVecTerrainTileRead
    and #$08
    beq @out
    lda #$10
    sta a:OBJ_ANIM_TIMER,x
@out:
    rts
@state1:
    lda a:OBJ_ANIM_TIMER,x
    beq @rise
    dec a:OBJ_ANIM_TIMER,x
    bne @rise
    phx
    lda #$08
    jsr R_RichterStartHitScript__6A6B6D6E
    plx
@clear:
    jmp R_VecClearObject__6A6B6D6E
@rise:
    ldy a:OBJ_WORK_E,x
    lda a:OBJ_WORK_D,x
    eor #$FF
    inc a
    clc
    adc a:RichterCompanionOffsetsY,y
    clc
    adc a:OBJ_Y_LO
    sta a:OBJ_Y_LO,x
    inc a:OBJ_WORK_D,x
    jsr R_RichterObjectAnimationTick__6A6B6D6E
    bne @out
    lda a:OBJ_ANIM_TIMER
    cmp #$08
    bcc @clear
    lda a:PlayerInvincibleTimer
    bne @clear
    lda z:zGameSubMode
    cmp #$03
    beq @clear
    stz a:OBJ_WORK_D,x
    stz a:OBJ_STATE,x
    rts

; RichterKind9Frame (01BE:03B): kind 3's trail. State 0: the player's facing, Y speed entry 3, animation $0C
; started; then moved with the scroll until its animation ends, and emptied.
Native_RichterKind9Frame:
    ldx z:zRichterObject
    lda a:OBJ_STATE,x
    bne :+
    jsr R_RichterObjectFromPlayer__6A6B6D6E
    lda #$03
    jsr R_SetVelocityYFromTable__6A6B6D6E
    lda #$0C
    jmp R_RichterObjectStartAnimation__6A6B6D6E
:   jsr R_RichterObjectScrollAndMove__6A6B6D6E
    jsr R_RichterObjectAnimationTick__6A6B6D6E
    bne :+
    jmp R_VecClearObject__6A6B6D6E
:   rts

; RichterKind6Hold (01BE:20D): kind 6, once its animation ends: its two timers by slot less 4
; (RichterKind6Timers), the next state.
Native_RichterKind6Hold:
    ldx z:zRichterObject
    jsr R_RichterObjectAnimationTick__6A6B6D6E
    bne :+
    txa
    sec
    sbc #$04
    asl a
    tay
    lda a:RichterKind6Timers,y
    sta a:OBJ_HURT_TIMER,x
    lda a:RichterKind6Timers+1,y
    sta a:OBJ_ANIM_TIMER,x
    jmp R_RichterObjectNextState__6A6B6D6E
:   rts

; RichterKind6Wait (01BE:23F): kind 6, the next state once its animation ends.
Native_RichterKind6Wait:
    ldx z:zRichterObject
    jsr R_RichterObjectAnimationTick__6A6B6D6E
    bne :+
    jmp R_RichterObjectNextState__6A6B6D6E
:   rts

; RichterKind6Fade (01BE:275): kind 6's last state. Up a pixel a frame until its animation ends; then zFadeCount 2,
; TimeSlowMode off, emptied.
Native_RichterKind6Fade:
    ldx z:zRichterObject
    dec a:OBJ_Y_LO,x
    jsr R_RichterObjectAnimationTick__6A6B6D6E
    bne :+
    lda #$02
    sta z:zFadeCount
    stz a:TimeSlowMode
    jmp R_VecClearObject__6A6B6D6E
:   rts

; RichterKind4Splash (01BE:492): kind 4 after a marked landing: hitbox and move until the animation ends, emptied.
Native_RichterKind4Splash:
    ldx z:zRichterObject
    jsr R_RichterObjectHitAndMove__6A6B6D6E
    jsr R_RichterObjectAnimationTick__6A6B6D6E
    bne :+
    jmp R_VecClearObject__6A6B6D6E
:   rts

; RichterKind18Fly (01BF:741): kind $12 flying to the screen's middle. Moved; stopped there ($7C-$83 across,
; $48-$57 down); once its animation ends, script 2 on slot 3, both halves (X and X+1) a crossed hitbox $38 by $18,
; on, OBJ_WORK_N $0E, $10 frames, the next state; then as RichterKind18Pair (the original runs on into it).
Native_RichterKind18Fly:
    ldx z:zRichterObject
    jsr R_RichterObjectApplyVelocity__6A6B6D6E
    lda a:OBJ_X_LO,x
    cmp #$7C
    bcc :+
    cmp #$84
    bcs :+
    lda a:OBJ_Y_LO,x
    cmp #$48
    bcc :+
    cmp #$58
    bcs :+
    jsr R_RichterObjectStop__6A6B6D6E
:   jsr R_RichterObjectAnimationTick__6A6B6D6E
    beq :+
    rts
:   phx
    ldx #$03
    lda #$02
    jsr R_VecStartSoleScriptSlot__6A6B6D6E
    plx
    lda #$38
    sta a:OBJ_HITBOX_HALF_W,x
    sta a:OBJ_HITBOX_HALF_H+1,x
    lda #$18
    sta a:OBJ_HITBOX_HALF_H,x
    sta a:OBJ_HITBOX_HALF_W+1,x
    lda #$01
    sta a:OBJ_HITBOX_ON,x
    sta a:OBJ_HITBOX_ON+1,x
    lda #$0E
    sta a:OBJ_WORK_N,x
    sta a:OBJ_WORK_N+1,x
    lda #$10
    sta a:OBJ_ANIM_TIMER,x
    inc a:OBJ_STATE,x
    jmp R_RichterKind18Pair__6A6B6D6E
