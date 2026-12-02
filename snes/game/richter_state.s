; Richter's frame and his standing, walking, crouching and jumping states: asm/rondo/object/richter_state.s
; converted for the SA-1 (the routines Stage 0 runs, and the neighbours they run on into). Conventions:
; snes/game/player_input.s's head; snes/game/huc.inc for the HuC6280's own instructions where their exact
; result is used. A state handler is reached by a jump through a table; a step that waits on an animation
; (RichterAnimationWait) ends its whole state's frame, back in RichterFrame, as the original's does.

.p816
.include "state.inc"
.include "huc.inc"

.export RichterVecFrame, RichterVecApplyMove, RichterVecC3A7, RichterVecCE1D, RichterVecWall, RichterVecFloor
.export RichterApplyMoveAndPushGoTo, RichterApplyMoveAndPush, RichterFrame, RichterHitWhilePushed
.export RichterAnimationSound, RichterStateFrame, RichterHitReact, RichterStartHitScript, RichterTurnOnPress
.export RichterStandStep1, RichterClearWhip, RichterStepIndex, RichterStateStand, RichterStandStep0
.export RichterStartWalk, RichterSpeedWalk, RichterSpeedJump, RichterSpeedBackstep, RichterCrouch
.export RichterStopMoving, RichterStopX, RichterAttack, RichterAttackWithAnimation, RichterPadOverridesOff
.export RichterToAir, RichterJumpSpeed, RichterLiftThree, RichterStateWalk, RichterStand, RichterStateCrouch
.export RichterCrouchStep0, RichterCrouchAttack, RichterCrouchStep1, RichterCrouchStep3, RichterCrouchStep4
.export RichterOnMarkedFloor, RichterFallGravity, RichterInvincibleTick, RichterClearOthersKeepWhip

.import RichterReadPad, RichterClearPadOverrides, RichterCheckTurnWindow, RichterCheckItemHearts
.import RichterSetAnimation, RichterAnimationTick, RichterAnimationWait, RichterFaceByPad, RichterTryItemCrash
.import RichterUseItem, RichterReadColumns, RichterHasNoFooting, RichterLandOnFloor, RichterUpHeld
.import RichterJumpPressed, RichterLedgeCheck, RichterFloorCheck, RichterLiftByColumn, RichterWall, RichterFloor
.import RichterObjects, RichterStateAir, RichterStateHurt, RichterStateLandCrouch
.import VecClearObject, VecSoundCommand, VecStartListChannelKind2, VecStartScriptSlotKind1
.import RichterDyingStep, RichterDie, RichterOutOfHealth, RichterSpikeBelow, RichterFallAttacking
.import RichterToFall, RichterToHurtAir, RichterClimbStart, RichterStandStep2, RichterStateFall
.import RichterStateClimbLow, RichterStateClimbHigh
.import AnimationSounds, AnimationHitboxIndex, AnimationHitbox, HitInvulnerableFrames, WalkSpeeds
.import BackstepSpeeds, JumpSpeeds, RichterAttackAnimations, RichterInvincibleScripts, RichterInvincibleMarks

.segment "CODE"
.a8
.i8

; @original RichterVecFrame 6D:A000
; WHAT IT DOES: The player program's vector to his frame. HOW: A jump. Entry, exit: as RichterFrame.
RichterVecFrame:
    jmp RichterFrame

; @original RichterVecApplyMove 6D:A006
; WHAT IT DOES: The player program's vector to reading his probe columns. HOW: A jump.
; Entry, exit: as RichterReadColumns.
RichterVecApplyMove:
    jmp RichterReadColumns

; @original RichterVecC3A7 6D:A009
; WHAT IT DOES: The player program's vector to his objects' frame. HOW: A jump. Entry, exit: as RichterObjects.
RichterVecC3A7:
    jmp RichterObjects

; @original RichterVecCE1D 6D:A015
; WHAT IT DOES: The player program's vector to clearing the object slots but the whip's. HOW: A jump.
; Entry, exit: as RichterClearOthersKeepWhip.
RichterVecCE1D:
    jmp RichterClearOthersKeepWhip

; @original RichterVecWall 6D:A021
; WHAT IT DOES: The player program's vector to the wall check. HOW: A jump. Entry, exit: as RichterWall.
RichterVecWall:
    jmp RichterWall

; @original RichterVecFloor 6D:A024
; WHAT IT DOES: The player program's vector to putting him on the floor. HOW: A jump. Entry, exit: as RichterFloor.
RichterVecFloor:
    jmp RichterFloor

; @original RichterApplyMoveAndPushGoTo 6D:A027
; WHAT IT DOES: The player program's vector to RichterApplyMoveAndPush. HOW: A jump.
; Entry, exit: as RichterApplyMoveAndPush.
RichterApplyMoveAndPushGoTo:
    jmp RichterApplyMoveAndPush

; @original RichterApplyMoveAndPush 6D:A02A
; WHAT IT DOES: After the stage moved him: reads his columns, and with no floor among the first three but a
; push with bit 0, lifts him by the push's row (zFieldCA) and clears it.
; HOW: RichterReadColumns, RichterColumnHit's bits 0 and 7, RichterLiftByColumn on column 0.
; Entry: nothing. Exit: Y as RichterReadColumns left it. A column hit, A its bits, N and Z from them; no push,
; A 0, Z set, N and V the push's bits 7 and 6; lifted, as RichterLiftByColumn.
RichterApplyMoveAndPush:
    jsr RichterReadColumns
    ldx #$00
@next:
    lda RichterColumnHit,x
    and #$81
    bne @done
    inx
    cpx #$03
    bne @next
    TST_KEEP $01, <zPlayerPush
    beq @done
    lda <zFieldCA
    sta RichterColumnRow
    ldx #$00
    jsr RichterLiftByColumn
    stz <zFieldCA
@done:
    rts

; @original RichterFrame 6D:A04B
; WHAT IT DOES: His frame: the pad (forced while OBJ_WORK_E runs, from OBJ_WORK_F), the forced presses
; added, then the state in play run; the turn window and the item's hearts checked; a new frame's sound
; started; the frame's hitbox set.
; HOW: RichterReadPad; RichterStateFrame through his state's handler; AnimationHitboxIndex and AnimationHitbox
; by OBJ_FRAME into slot 0's hitbox.
; Entry: nothing. Exit: A the last hitbox byte, N and Z from it, X the hitbox offset, C bit 6 of the index
; doubled, V as the frame left it, Y as the frame left it.
RichterFrame:
    lda OBJ_WORK_E
    beq @own_pad
    lda <zPadHeld
    sta <zPadPrevious
    lda OBJ_WORK_F
    sta <zPadHeld
    sta <zPadPressed
    dec OBJ_WORK_E
    bne @forced
@own_pad:
    stz PlayerStartPose
    jsr RichterReadPad
@forced:
    lda PadForcedPress
    ora <zPadPressed
    ora PadForcedPressB
    sta <zPadPressed
    lda OBJ_FRAME
    pha
    jsr RichterClearPadOverrides
    jsr RichterHitWhilePushed
    jsr RichterStateFrame
    jsr RichterCheckTurnWindow
    jsr RichterCheckItemHearts
    pla
    eor OBJ_FRAME
    beq @same
    jsr RichterAnimationSound
@same:
    ldx OBJ_FRAME
    lda AnimationHitboxIndex,x
    asl a
    asl a
    tax
    lda AnimationHitbox,x
    sta OBJ_HITBOX_DX
    lda AnimationHitbox+1,x
    sta OBJ_HITBOX_DY
    lda AnimationHitbox+2,x
    sta OBJ_HITBOX_HALF_W
    lda AnimationHitbox+3,x
    sta OBJ_HITBOX_HALF_H
    rts

; @original RichterHitWhilePushed 6D:A0AE
; WHAT IT DOES: A push with bit 0 onto spikes hurts him: hit 6, damage $10, state 0; not in camera mode $18,
; not while his hit timer runs or he may leave the top.
; HOW: CameraMode, zPlayerPush (the original's TST: A kept), OBJ_ANIM_TIMER, RichterSpikeBelow.
; Entry: nothing. Exit: camera mode $18, A $18, Z and C set. Not pushed, A the camera mode, Z set, N and V the
; push's bits 7 and 6, C from comparing the mode with $18. Held, A OBJ_ANIM_TIMER or PlayerMayLeaveTop, N and Z
; from it. No spike, as RichterSpikeBelow; a spike, A $10 with N and Z from it.
RichterHitWhilePushed:
    lda CameraMode
    cmp #$18
    beq @done
    TST_KEEP $01, <zPlayerPush
    beq @done
    lda OBJ_ANIM_TIMER
    ora PlayerMayLeaveTop
    bne @done
    jsr RichterSpikeBelow
    beq @done
    lda #$06
    sta OBJ_HIT_TAKEN
    lda #$10
    sta OBJ_HEALTH
    stz OBJ_STATE
@done:
    rts

; @original RichterAnimationSound 6D:A16F
; WHAT IT DOES: Starts the sound list of the frame on show.
; HOW: AnimationSounds by OBJ_FRAME on list channel 7.
; Entry: nothing. Exit: A 2, N 0, Z 0, X 7, Y the animation. C and V kept.
RichterAnimationSound:
    ldy OBJ_FRAME
    lda AnimationSounds,y
    ldx #$07
    jmp VecStartListChannelKind2

; @original RichterStateFrame 6D:A1BE
; WHAT IT DOES: The life and state of the frame: dying or fallen off the map go their own ways; the
; invincibility counted; a hit taken (bits 0-2 of OBJ_HIT_TAKEN 5 shrugged off while he may leave the top)
; costs zPlayerHealth OBJ_HEALTH and starts the hit's reaction, or script 1 while held; a hold is shaken
; off by eight presses; off the map's top the directions are dropped; then his state's handler.
; HOW: PlayerStateHandlers by OBJ_STATE; RichterStartHitScript for the scripts.
; Entry: nothing. Exit: as the path and the handler leave them.
; @proof free-dropped A N Z: on a frame RichterAnimationWait ends, the original leaves in A the high byte of
; an address of its own code (the return address it dropped). Reached only through RichterStateFrame's table,
; whose one caller, RichterFrame, loads A at once after (RichterCheckTurnWindow starts with a load);
; RichterFrame's own proof compares its A.
RichterStateFrame:
    lda PlayerDying
    beq @not_dying
    jmp RichterDyingStep
@not_dying:
    lda OBJ_Y+1
    bmi @alive
    dec a
    bne @not_below
    jmp RichterDie
@not_below:
    lda OBJ_Y
    cmp #$FF
    bcc @alive
    jmp RichterDie
@alive:
    jsr RichterInvincibleTick
    lda OBJ_ANIM_TIMER
    beq @hit
    stz OBJ_HIT_TAKEN
    dec OBJ_ANIM_TIMER
    bne @held
    lda PlayerHeld
    ora PlayerSlowTimer
    ora PlayerSlowTimer+1
    bne @hit
    lda #$09
    jsr RichterStartHitScript
@hit:
    lda OBJ_HIT_TAKEN
    beq @held
    lda OBJ_HIT_TAKEN
    and #$07
    cmp #$05
    bne @hurt
    lda PlayerMayLeaveTop
    bne @hurt
    stz OBJ_HIT_TAKEN
    jmp @held
@hurt:
    lda <zPlayerHealth
    sec
    sbc OBJ_HEALTH
    sta <zPlayerHealth
    bcs @some_left
    jmp RichterOutOfHealth
@some_left:
    bne @react
    jmp RichterOutOfHealth
@react:
    lda #$30
    sta OBJ_ANIM_TIMER
    lda PlayerHeld
    beq @reaction
    lda #$01
    jsr RichterStartHitScript
    stz OBJ_HIT_TAKEN
    bra @held
@reaction:
    jsr RichterHitReact
@held:
    lda PlayerHeld
    beq @state
    lda OBJ_STATE
    cmp #$09
    beq @state
    lda PlayerHeldCount
    bne @counting
    lda #$00
    jsr RichterStartHitScript
    inc PlayerHeldCount
@counting:
    lda <zPadPressed
    beq @still_held
    inc PlayerHeldCount
    lda PlayerHeldCount
    cmp #$08
    beq @shaken
@still_held:
    rts
@shaken:
    stz PlayerHeld
    lda #$09
    jsr RichterStartHitScript
@state:
    lda OBJ_Y+1
    cmp #$FF
    bne @handler
    lda <zPadHeld
    and #$F0
    sta <zPadHeld
    lda <zPadPressed
    and #$F0
    sta <zPadPressed
@handler:
    lda OBJ_STATE
    asl a
    tax
    jmp (PlayerStateHandlers,x)

; His states' handlers by OBJ_STATE, as the disc's table at $A27E holds them (tools/snes/logic/gamedata.py
; checks its words).
PlayerStateHandlers:
    .addr RichterStateStand, RichterStateWalk, RichterStateCrouch, RichterStateAir, RichterStateFall
    .addr RichterStateClimbLow, RichterStateClimbLow, RichterStateClimbHigh, RichterStateClimbHigh
    .addr RichterStateHurt, RichterStateLandCrouch, RichterStateAir, RichterStateAir

; @original RichterHitReact 6D:A2B2
; WHAT IT DOES: A hit's reaction: frames not hit-tested by the hit, the state and step he was in kept, state
; 9 at its start, and script 8. Runs on into RichterStartHitScript.
; HOW: HitInvulnerableFrames by the hit's low bits; OBJ_WORK_G and OBJ_WORK_H keep the state and step.
; Entry: nothing. Exit: A and Y 8, X 7, N and Z from 8. C and V kept.
RichterHitReact:
    jsr RichterPadOverridesOff
    lda OBJ_HIT_TAKEN
    and #$07
    tax
    lda HitInvulnerableFrames,x
    sta OBJ_ANIM_TIMER
    lda OBJ_STATE
    sta OBJ_WORK_G
    lda OBJ_SUBSTATE
    sta OBJ_WORK_H
    lda #$09
    sta OBJ_STATE
    stz OBJ_SUBSTATE
    lda #$08

; @original RichterStartHitScript 6D:A2D7
; WHAT IT DOES: Starts a script of his hits in script slot 7.
; HOW: VecStartScriptSlotKind1 with slot 7.
; Entry: A script. Exit: A and Y the script, X 7, N and Z from the script. C and V kept.
RichterStartHitScript:
    ldx #$07
    jmp VecStartScriptSlotKind1

; @original RichterTurnOnPress 6D:A2E4
; WHAT IT DOES: Turns him round on a new press of the way he does not face.
; HOW: Bit 7 (left) or 5 (right) of zPadPressed, the original's TST with A kept.
; Entry: nothing. Exit: N and V bits 7 and 6 of the presses, Z set if it did not turn; A the facing, or 1
; and N and Z from it when it turned left. X, Y and C kept.
RichterTurnOnPress:
    lda OBJ_FACING_LEFT
    bne @left
    TST_KEEP $80, <zPadPressed
    beq @done
    lda #$01
    sta OBJ_FACING_LEFT
    rts
@left:
    TST_KEEP $20, <zPadPressed
    beq @done
    stz OBJ_FACING_LEFT
@done:
    rts

; @original RichterStandStep1 6D:A2FD
; WHAT IT DOES: The whip's swing while standing: falls with no footing; turns on a press in the first three
; steps; with the whip out and down held before step 6, goes to the crouching whip; at the swing's end,
; stands.
; HOW: RichterHasNoFooting, RichterTurnOnPress, RichterUpHeld (bit 6, down), RichterAnimationWait.
; Entry: nothing. Exit: falling, as RichterFallAttacking. Crouched, A 2, N and Z clear, as the animation's
; tick otherwise. Waiting, as RichterAnimationWait. Stood, as RichterStand.
; @proof free-dropped A N Z: on a frame RichterAnimationWait ends, the original leaves in A the high byte of
; an address of its own code (the return address it dropped). Reached only through RichterStateFrame's table,
; whose one caller, RichterFrame, loads A at once after (RichterCheckTurnWindow starts with a load);
; RichterFrame's own proof compares its A.
RichterStandStep1:
    jsr RichterReadColumns
    jsr RichterHasNoFooting
    bcc @footing
    jmp RichterFallAttacking
@footing:
    jsr RichterLandOnFloor
    lda OBJ_ANIMATION_AT
    cmp #$03
    bcs @no_turn
    jsr RichterTurnOnPress
@no_turn:
    lda PlayerAttackKind
    bne @wait
    lda OBJ_KIND+3
    cmp #$01
    bne @wait
    lda OBJ_ANIMATION_AT
    cmp #$06
    bcs @late
    jsr RichterUpHeld
    bcs @crouch
@wait:
    jsr RichterAnimationWait
    stz PlayerAttackKind
    jmp RichterStand
@crouch:
    lda #$06
    sta OBJ_ANIMATION
    jsr RichterAnimationTick
    lda #$02
    sta OBJ_STATE
    rts
@late:
    lda OBJ_HURT_TIMER
    cmp #$04
    bcs @wait
    bra @wait

; @original RichterClearWhip 6D:A34C
; WHAT IT DOES: Clears the whip's slot, 3. HOW: VecClearObject.
; Entry: nothing. Exit: X 3, N and Z from it. A, Y, C and V kept.
RichterClearWhip:
    ldx #$03
    jmp VecClearObject

; @original RichterStepIndex 6D:A3D0
; WHAT IT DOES: Twice the step in play, for a table of the step's handlers. HOW: OBJ_SUBSTATE doubled.
; Entry: nothing. Exit: A and X the offset, N and Z from it, C the step's bit 7. Y, V kept.
RichterStepIndex:
    lda OBJ_SUBSTATE
    asl a
    tax
    rts

; @original RichterStateStand 6D:A3D6
; WHAT IT DOES: State 0, standing: the step's handler. HOW: PlayerStandHandlers by the step.
; Entry: nothing. Exit: as the handler leaves them.
; @proof free-dropped A N Z: on a frame RichterAnimationWait ends, the original leaves in A the high byte of
; an address of its own code (the return address it dropped). Reached only through RichterStateFrame's table,
; whose one caller, RichterFrame, loads A at once after (RichterCheckTurnWindow starts with a load);
; RichterFrame's own proof compares its A.
RichterStateStand:
    jsr RichterStepIndex
    jmp (PlayerStandHandlers,x)

; The standing steps' handlers, as the disc's table at $A3DB holds them (gamedata.py checks its words).
PlayerStandHandlers:
    .addr RichterStandStep0, RichterStandStep1, RichterStandStep2

; @original RichterStandStep0 6D:A3E1
; WHAT IT DOES: Standing still: falls with no footing; jumps; the item crash; an attack; a ledge; crouches
; with down; up or a start pose shows frame $47, else the standing animation; then walks with left or right.
; HOW: The checks in that order; bits 4, 5 and 7 of zPadHeld (the last two the original's TST, A kept).
; Entry: nothing. Exit: as the transition taken, with what the checks before it left. Still, N and V the pad's
; bits 7 and 6, Z set, Y 1, A as the frame's step left it.
RichterStandStep0:
    jsr RichterReadColumns
    jsr RichterHasNoFooting
    bcc @footing
    jmp RichterToFall
@footing:
    jsr RichterJumpPressed
    bcc @no_jump
    jmp RichterToAir
@no_jump:
    jsr RichterLandOnFloor
    jsr RichterTryItemCrash
    bcc @no_crash
    jmp RichterToHurtAir
@no_crash:
    jsr RichterUseItem
    bcc @no_attack
    jmp RichterAttack
@no_attack:
    jsr RichterLedgeCheck
    bcc @no_ledge
    jmp RichterClimbStart
@no_ledge:
    jsr RichterUpHeld
    bcc @no_down
    jmp RichterCrouch
@no_down:
    lda #$10                    ; the original's TST #$10: A is loaded on either way
    bit <zPadHeld
    beq @no_up
    lda #$47
    sta OBJ_FRAME
    bra @walk
@no_up:
    lda PlayerStartPose
    beq @animate
    lda #$47
    sta OBJ_FRAME
    bra @walk
@animate:
    jsr RichterAnimationTick
@walk:
    ldy #$00
    TST_KEEP $20, <zPadHeld
    bne @start_walk
    iny
    TST_KEEP $80, <zPadHeld
    bne @start_walk
    rts
@start_walk:
    jmp RichterStartWalk

; @original RichterStartWalk 6D:A442
; WHAT IT DOES: Starts walking the way Y says (unless the attack button is held); with jump held, nothing
; more; else state 1, step 0, and the walking animation (backstepping, $32, with the attack held).
; HOW: Bits 1 and 0 of zPadHeld (the original's TST, A kept where it is returned).
; Entry: Y the facing. Exit: as RichterSetAnimation; with jump held, A, X, Y and C kept, N and V the pad's bits 7
; and 6, Z clear.
RichterStartWalk:
    jsr RichterPadOverridesOff
    TST_KEEP $02, <zPadHeld
    bne @keep_facing
    sty OBJ_FACING_LEFT
@keep_facing:
    TST_KEEP $01, <zPadHeld
    beq @walk
    rts
@walk:
    lda #$01
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    lda #$02
    bit <zPadHeld
    bne @back
    lda #$00
    jmp RichterSetAnimation
@back:
    lda #$32
    jmp RichterSetAnimation

; @original RichterSpeedWalk 6D:A46C
; WHAT IT DOES: His walking speed the way he faces. HOW: WalkSpeeds by facing, one word into OBJ_VX.
; Entry: nothing. Exit: A the speed's high byte, N and Z from it, Y twice the facing, C the facing's bit 7. X
; and V kept.
RichterSpeedWalk:
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
.a16
    lda WalkSpeeds,y
    sta OBJ_VX
    sep #$20
.a8
    xba
    rts

; @original RichterSpeedJump 6D:A47E
; WHAT IT DOES: His jump's X speed the way he faces. HOW: JumpSpeeds by facing into OBJ_VX.
; Entry: nothing. Exit: as RichterSpeedWalk.
RichterSpeedJump:
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
.a16
    lda JumpSpeeds,y
    sta OBJ_VX
    sep #$20
.a8
    xba
    rts

; @original RichterSpeedBackstep 6D:A494
; WHAT IT DOES: His backstep speed by his facing. HOW: BackstepSpeeds by facing into OBJ_VX.
; Entry: nothing. Exit: as RichterSpeedWalk.
RichterSpeedBackstep:
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
.a16
    lda BackstepSpeeds,y
    sta OBJ_VX
    sep #$20
.a8
    xba
    rts

; @original RichterCrouch 6D:A4AE
; WHAT IT DOES: Crouches: state 2, step 3, animation $0C, and he stops (runs on into RichterStopMoving).
; HOW: RichterSetAnimation.
; Entry: nothing. Exit: as RichterSetAnimation. X and V kept.
RichterCrouch:
    jsr RichterPadOverridesOff
    lda #$02
    sta OBJ_STATE
    lda #$03
    sta OBJ_SUBSTATE
    lda #$0C
    jsr RichterSetAnimation

; @original RichterStopMoving 6D:A4C0
; WHAT IT DOES: Stops him: both speeds 0 (runs on into RichterStopX). HOW: OBJ_VY, one word.
; Entry: nothing. Exit: all registers and flags kept.
RichterStopMoving:
    php
    rep #$20
    stz OBJ_VY
    plp

; @original RichterStopX 6D:A4C6
; WHAT IT DOES: Stops his X speed. HOW: OBJ_VX, one word.
; Entry: nothing. Exit: all registers and flags kept.
RichterStopX:
    php
    rep #$20
    stz OBJ_VX
    plp
    rts

; @original RichterAttack 6D:A4CD
; WHAT IT DOES: An attack standing: faces the pad, state 0, stops, and the attack's animation by
; PlayerAttackKind (runs on into RichterAttackWithAnimation).
; HOW: RichterAttackAnimations by the attack.
; Entry: nothing. Exit: as RichterAttackWithAnimation.
RichterAttack:
    jsr RichterPadOverridesOff
    stz PlayerWhipStruck
    jsr RichterFaceByPad
    lda #$00
    sta OBJ_STATE
    jsr RichterStopMoving
    ldx PlayerAttackKind
    lda RichterAttackAnimations,x

; @original RichterAttackWithAnimation 6D:A4E4
; WHAT IT DOES: Starts an attack with an animation, step 1: the whip (attack 0) clears slot 3, puts the whip
; object there and sounds command 3; an item's attack puts the item in the first of slots 5, 8 and 11 that
; is empty (11 at last), its kind the item.
; HOW: RichterSetAnimation, RichterClearWhip, VecClearObject, VecSoundCommand; the original's TST #$FF of a
; slot's kind keeps A (the item).
; Entry: A the animation. Exit: Y and C as RichterSetAnimation. The whip, as VecSoundCommand with command 3. An
; item, A the item, X the slot, as VecClearObject left the rest.
RichterAttackWithAnimation:
    jsr RichterSetAnimation
    lda #$01
    sta OBJ_SUBSTATE
    lda PlayerAttackKind
    bne @item
    jsr RichterClearWhip
    lda #$01
    sta OBJ_KIND+3
    lda #$03
    jmp VecSoundCommand
@item:
    lda <zField93
    TST_KEEP $FF, OBJ_KIND+5
    bne @not5
    ldx #$05
@place:
    jsr VecClearObject
    sta OBJ_KIND,x
    rts
@not5:
    TST_KEEP $FF, OBJ_KIND+8
    bne @not8
    ldx #$08
    bra @place
@not8:
    ldx #$0B
    bra @place

; @original RichterPadOverridesOff 6D:A542
; WHAT IT DOES: Drops the forced presses. HOW: PadForcedPress, PadForcedPressB and zFieldD3 cleared.
; Entry: nothing. Exit: all registers and flags kept.
RichterPadOverridesOff:
    stz PadForcedPress
    stz PadForcedPressB
    stz <zFieldD3
    rts

; @original RichterToAir 6D:A6C5
; WHAT IT DOES: Jumps: state 3, step 0, the jump's speeds; straight up (animation $0A) unless left or right is
; held, then forward (animation 2 and the jump's X speed) that way; turning round on it jumps straight up.
; HOW: RichterJumpSpeed; bits 5 and 7 of zPadHeld (A and N, Z free there); RichterSpeedJump.
; Entry: nothing. Exit: V as RichterLiftThree; X kept. Forward, A $80, N set, Z clear, C set, Y as
; RichterSpeedJump; else as RichterSetAnimation.
RichterToAir:
    stz PlayerMayLeaveTop
    stz PadForcedPressB
    stz <zFieldC6
    lda #$03
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    jsr RichterJumpSpeed
    ldy #$00
    lda <zPadHeld
    and #$20
    bne @forward
    iny
    lda <zPadHeld
    bmi @forward
    lda #$0A
    jmp RichterSetAnimation
@forward:
    lda OBJ_FACING_LEFT
    pha
    sty OBJ_FACING_LEFT
    lda #$02
    jsr RichterSetAnimation
    jsr RichterSpeedJump
    pla
    cmp OBJ_FACING_LEFT
    bne @turned
    sta OBJ_FACING_LEFT
    lda #$80
    sta PlayerJumpKind
    rts
@turned:
    sta OBJ_FACING_LEFT
    lda #$0A
    jmp RichterSetAnimation

; @original RichterJumpSpeed 6D:A70C
; WHAT IT DOES: The jump's start: kind 0, stopped, Y speed -$4B0 (one word), and lifted three (runs on into
; RichterLiftThree).
; HOW: OBJ_VY one word.
; Entry: nothing. Exit: as RichterLiftThree.
RichterJumpSpeed:
    stz PlayerJumpKind
    jsr RichterStopMoving
    rep #$20
.a16
    lda #$FB50
    sta OBJ_VY
    sep #$20
.a8

; @original RichterLiftThree 6D:A71C
; WHAT IT DOES: Lifts him three pixels; above the map's top, Y 0.
; HOW: OBJ_Y less 3 as one word; the high byte is A after (XBA), as the original's last subtract leaves it.
; Entry: nothing. Exit: A the position's high byte; N, Z, C from comparing it with $FF; V from the subtract. X
; and Y kept.
RichterLiftThree:
    rep #$20
.a16
    lda OBJ_Y
    sec
    sbc #$0003
    sta OBJ_Y
    sep #$20
.a8
    xba
    cmp #$FF
    beq @top
    rts
@top:
    stz OBJ_Y
    stz OBJ_Y+1
    rts

; @original RichterStateWalk 6D:A739
; WHAT IT DOES: State 1, walking: with no floor, one pixel lower is tried before falling; jumps; the item
; crash; an attack; a ledge; crouches; else the walk goes on while the way he faces is held (backstepping,
; $32, with the attack held and the other way), or he stands.
; HOW: The checks in that order; bits 5 and 7 of zPadHeld (A and N, Z free where tested); RichterSpeedWalk
; and RichterSpeedBackstep.
; Entry: nothing. Exit: as the transition taken, with what the checks before it left.
RichterStateWalk:
    jsr RichterReadColumns
    jsr RichterFloorCheck
    bcs @floor
    inc OBJ_Y
    jsr RichterReadColumns
    jsr RichterFloorCheck
    bcs @floor
    jmp RichterToFall
@floor:
    jsr RichterJumpPressed
    bcc @no_jump
    jmp RichterToAir
@no_jump:
    jsr RichterLandOnFloor
    jsr RichterTryItemCrash
    bcc @no_crash
    jmp RichterToHurtAir
@no_crash:
    jsr RichterUseItem
    bcc @no_attack
    jmp RichterAttack
@no_attack:
    jsr RichterLedgeCheck
    bcc @no_ledge
    jmp RichterClimbStart
@no_ledge:
    jsr RichterUpHeld
    bcc @no_down
    jmp RichterCrouch
@no_down:
    jsr RichterAnimationTick
    lda OBJ_FACING_LEFT
    bne @faces_left
    lda <zPadHeld
    and #$20
    beq @not_on
    bra @on
@faces_left:
    lda <zPadHeld
    bpl @not_on
@on:
    lda #$00
    sta OBJ_ANIMATION
    jmp RichterSpeedWalk
@not_on:
    lda #$02
    bit <zPadHeld
    beq RichterStand
    lda OBJ_FACING_LEFT
    beq @back_left
    lda <zPadHeld
    and #$20
    beq RichterStand
    bra @back
@back_left:
    lda <zPadHeld
    bpl RichterStand
@back:
    lda #$32
    sta OBJ_ANIMATION
    jmp RichterSpeedBackstep

; @original RichterStand 6D:A7AC
; WHAT IT DOES: Stands: state 0, step 0, the standing animation, stopped.
; HOW: RichterSetAnimation, RichterStopMoving.
; Entry: nothing. Exit: as RichterSetAnimation. X and V kept.
RichterStand:
    stz PlayerMayLeaveTop
    stz PlayerAttackKind
    lda #$00
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    lda #$01
    jsr RichterSetAnimation
    jmp RichterStopMoving

; @original RichterStateCrouch 6D:A85E
; WHAT IT DOES: State 2, crouching: the step's handler. HOW: RichterCrouchHandlers by the step.
; Entry: nothing. Exit: as the handler leaves them; step 2, as RichterStepIndex.
; @proof free-dropped A N Z: on a frame RichterAnimationWait ends, the original leaves in A the high byte of
; an address of its own code (the return address it dropped). Reached only through RichterStateFrame's table,
; whose one caller, RichterFrame, loads A at once after (RichterCheckTurnWindow starts with a load);
; RichterFrame's own proof compares its A.
RichterStateCrouch:
    jsr RichterStepIndex
    jmp (RichterCrouchHandlers,x)

; The crouching steps' handlers, as the disc's table at $A864 holds them (gamedata.py checks its words): step
; 2 is RichterCrouchStep0's RTS.
RichterCrouchHandlers:
    .addr RichterCrouchStep0, RichterCrouchStep1, CrouchStep0Done, RichterCrouchStep3, RichterCrouchStep4

; @original RichterCrouchStep0 6D:A86E
; WHAT IT DOES: Crouched: falls with no footing; jumps; the item crash; an attack crouching; while down is
; held, faces a new press of left or right (not both); let go, rises (animation $0D, step 4).
; HOW: The checks in that order.
; Entry: nothing. Exit: as the transition taken, with what the checks before it left. Rising, as
; RichterSetAnimation, A 4.
RichterCrouchStep0:
    jsr RichterReadColumns
    jsr RichterHasNoFooting
    bcc @footing
    jmp RichterToFall
@footing:
    jsr RichterLandOnFloor
    jsr RichterJumpPressed
    bcc @no_jump
    jmp RichterToAir
@no_jump:
    jsr RichterTryItemCrash
    bcc @no_crash
    jmp RichterToHurtAir
@no_crash:
    jsr RichterUseItem
    bcs RichterCrouchAttack
    jsr RichterUpHeld
    bcc CrouchStep0Rise
    lda <zPadPressed
    and #$A0
    beq CrouchStep0Done
    cmp #$A0
    beq CrouchStep0Done
    stz OBJ_FACING_LEFT
    cmp #$20
    beq CrouchStep0Done
    inc OBJ_FACING_LEFT
CrouchStep0Done:
    rts
CrouchStep0Rise:
    lda #$0D
    jsr RichterSetAnimation
    lda #$04
    sta OBJ_SUBSTATE
    rts

; @original RichterCrouchAttack 6D:A8B6
; WHAT IT DOES: An attack crouching: faces the pad, stops, animation 6.
; HOW: RichterAttackWithAnimation.
; Entry: nothing. Exit: as RichterAttack.
RichterCrouchAttack:
    jsr RichterPadOverridesOff
    stz PlayerWhipStruck
    jsr RichterFaceByPad
    jsr RichterStopMoving
    lda #$06
    jmp RichterAttackWithAnimation

; @original RichterCrouchStep1 6D:A8C7
; WHAT IT DOES: The whip's swing crouching: falls with no footing; turns on a press in the first three
; steps; down let go before step 6 stands up into the standing swing; at the swing's end, crouched (frame
; $0E, step 0).
; HOW: RichterTurnOnPress, RichterUpHeld, RichterAnimationWait.
; Entry: nothing. Exit: falling, as RichterFallAttacking. Stood, as RichterAnimationTick, state 0 and animation
; 3. Waiting, as RichterAnimationWait. Ended, A $0E, step 0.
; @proof free-dropped A N Z: on a frame RichterAnimationWait ends, the original leaves in A the high byte of
; an address of its own code (the return address it dropped). Reached only through RichterStateFrame's table,
; whose one caller, RichterFrame, loads A at once after (RichterCheckTurnWindow starts with a load);
; RichterFrame's own proof compares its A.
RichterCrouchStep1:
    jsr RichterReadColumns
    jsr RichterHasNoFooting
    bcc @footing
    jmp RichterFallAttacking
@footing:
    jsr RichterLandOnFloor
    lda OBJ_ANIMATION_AT
    cmp #$03
    bcs @no_turn
    jsr RichterTurnOnPress
@no_turn:
    lda OBJ_ANIMATION_AT
    cmp #$06
    bcs @wait
    jsr RichterUpHeld
    bcc @stand
@wait:
    jsr RichterAnimationWait
    stz PlayerAttackKind
    lda #$0E
    sta OBJ_FRAME
    stz OBJ_SUBSTATE
    rts
@stand:
    lda #$00
    sta OBJ_STATE
    lda #$03
    sta OBJ_ANIMATION
    jmp RichterAnimationTick

; @original RichterCrouchStep3 6D:A907
; WHAT IT DOES: Going down into the crouch: falls with no footing; jumps; the item crash; an attack
; crouching; at the animation's end, crouched (step 0).
; HOW: The checks in that order, RichterAnimationWait.
; Entry: nothing. Exit: as the transition taken; waiting, as RichterAnimationWait; crouched, step 0.
; @proof free-dropped A N Z: on a frame RichterAnimationWait ends, the original leaves in A the high byte of
; an address of its own code (the return address it dropped). Reached only through RichterStateFrame's table,
; whose one caller, RichterFrame, loads A at once after (RichterCheckTurnWindow starts with a load);
; RichterFrame's own proof compares its A.
RichterCrouchStep3:
    jsr RichterPadOverridesOff
    jsr RichterReadColumns
    jsr RichterHasNoFooting
    bcc @footing
    jmp RichterToFall
@footing:
    jsr RichterLandOnFloor
    jsr RichterJumpPressed
    bcc @no_jump
    jmp RichterToAir
@no_jump:
    jsr RichterTryItemCrash
    bcc @no_crash
    jmp RichterToHurtAir
@no_crash:
    jsr RichterUseItem
    bcc @wait
    jmp RichterCrouchAttack
@wait:
    jsr RichterAnimationWait
    stz OBJ_SUBSTATE
    rts

; @original RichterCrouchStep4 6D:A937
; WHAT IT DOES: Rising from the crouch: falls with no footing; jumps; the item crash; an attack standing; at
; the animation's end, stands.
; HOW: The checks in that order, RichterAnimationWait, RichterStand.
; Entry: nothing. Exit: as the transition taken; waiting, as RichterAnimationWait; stood, as RichterStand.
; @proof free-dropped A N Z: on a frame RichterAnimationWait ends, the original leaves in A the high byte of
; an address of its own code (the return address it dropped). Reached only through RichterStateFrame's table,
; whose one caller, RichterFrame, loads A at once after (RichterCheckTurnWindow starts with a load);
; RichterFrame's own proof compares its A.
RichterCrouchStep4:
    jsr RichterReadColumns
    jsr RichterHasNoFooting
    bcc @footing
    jmp RichterToFall
@footing:
    jsr RichterLandOnFloor
    jsr RichterJumpPressed
    bcc @no_jump
    jmp RichterToAir
@no_jump:
    jsr RichterTryItemCrash
    bcc @no_crash
    jmp RichterToHurtAir
@no_crash:
    jsr RichterUseItem
    bcc @wait
    jmp RichterAttack
@wait:
    jsr RichterAnimationWait
    jmp RichterStand

; @original RichterOnMarkedFloor 6D:AB89
; WHAT IT DOES: Whether he stands on a marked floor: column 0's terrain with bit 5, or bit 2 with down held;
; not near the map's top.
; HOW: RichterColumnHit; bit 4 of zPadHeld (the original's TST, A kept).
; Entry: nothing. Exit: C set if marked. Too high, A his Y, N and Z from comparing it with $10. No bit, A 0, Z
; set. Bit 5, A $20, Z clear. Bit 2, A 0, Z clear if down is held, N and V the pad's bits 7 and 6. X, Y kept;
; V kept but for the pad's test.
RichterOnMarkedFloor:
    lda OBJ_Y
    cmp #$10
    bcc @no
    lda RichterColumnHit
    and #$24
    beq @no
    and #$20
    bne @yes
    TST_KEEP $10, <zPadHeld
    beq @no
@yes:
    sec
    rts
@no:
    clc
    rts

; @original RichterFallGravity 6D:ABCB
; WHAT IT DOES: Gravity: $38 more Y speed a frame, falling no faster than 7 a frame (the fraction dropped).
; HOW: OBJ_VY plus $38 as one word; its high byte into A (XBA) as the original's last add leaves it.
; Entry: nothing. Exit: A the speed's high byte, V from its add; rising, N, Z and C from the add; falling, N,
; Z and C from comparing it with 7. X and Y kept.
RichterFallGravity:
    rep #$20
.a16
    lda OBJ_VY
    clc
    adc #$0038
    sta OBJ_VY
    sep #$20
.a8
    xba
    bmi @done
    cmp #$07
    bcc @done
    stz OBJ_VY
@done:
    rts

; @original RichterInvincibleTick 6D:B73D
; WHAT IT DOES: The invincibility's countdown, every fourth wave tick: no slow timer meanwhile; sounds $31 at
; $80 and $32 at $10; a script at each of six marks; at the end, the hit timer and OBJ_WORK_N 1.
; HOW: PlayerInvincibleTimer, zWaveCounter, RichterInvincibleMarks and RichterInvincibleScripts.
; Entry: nothing. Exit: off, A 0, Z set. Not this frame, A the frame's bits, N and Z from them. Otherwise as
; the countdown's path leaves them (the original's Exit).
RichterInvincibleTick:
    lda PlayerInvincibleTimer
    bne @on
    rts
@on:
    stz PlayerSlowTimer
    stz PlayerSlowTimer+1
    lda #$02
    sta OBJ_WORK_N
    lda <zWaveCounter
    and #$03
    beq @tick
    rts
@tick:
    lda #$80
    sta OBJ_ANIM_TIMER
    lda PlayerInvincibleTimer
    cmp #$80
    bne @not80
    lda #$31
    jsr VecSoundCommand
@not80:
    cmp #$10
    bne @not10
    lda #$32
    jsr VecSoundCommand
@not10:
    dec PlayerInvincibleTimer
    beq @ended
    ldy #$00
@mark:
    lda PlayerInvincibleTimer
    cmp RichterInvincibleMarks,y
    beq @script
    iny
    cpy #$06
    bne @mark
    rts
@script:
    lda RichterInvincibleScripts,y
    jmp RichterStartHitScript
@ended:
    lda #$01
    sta OBJ_ANIM_TIMER
    sta OBJ_WORK_N
    rts

; @original RichterClearOthersKeepWhip 6E:CE1D
; WHAT IT DOES: Empties object slots 1 to 15 but the whip's (slot 3 while its kind is 1); the time slowing and
; the forced presses off.
; HOW: VecClearObject by slot.
; Entry: nothing. Exit: A the whip's OBJ_KIND; X $10; Z and C set, N clear. Y and V kept.
RichterClearOthersKeepWhip:
    ldx #$01
@next:
    cpx #$03
    bne @clear
    lda OBJ_KIND,x
    cmp #$01
    bne @clear
    inx
@clear:
    jsr VecClearObject
    inx
    cpx #$10
    bne @next
    stz TimeSlowMode
    stz PadForcedPress
    stz PadForcedPressB
    rts
