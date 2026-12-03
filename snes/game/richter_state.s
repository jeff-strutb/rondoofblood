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
.export RichterVecStart, RichterVecC023, RichterVecC076, RichterVecAnimationSound, RichterVecSetAnimation
.export RichterVecAnimationTick, RichterVecApplyVelocity, RichterSpikeBelow, RichterStart, RichterClearWork
.export RichterClearKeepPlace, RichterStartNew, RichterStartHealth, RichterStartClear, RichterStartStand
.export RichterDyingStep, RichterDie, RichterDeathSound, RichterOutOfHealth, RichterOrphanClearWhipAir
.export RichterStandStep2, RichterStandStep2Timer, RichterToFall, RichterLedgeHurtA, RichterLedgeHurtB
.export RichterUpWhipLeft, RichterNudgeA, RichterNudgeB, RichterNudgeBJump, RichterUpWhipRight
.export RichterToHurtAir, RichterReactFillD, RichterReactFillB, RichterItemCrashFive, RichterReactE
.export RichterReact11, RichterReact10, RichterReact12, RichterReact13, RichterKnockBack, RichterClimbStart
.export RichterMoveStopped, RichterCrashFrame, RichterEndItemCrash, RichterLeapClearingOthers
.export MariaVecApplyMove, MariaApplyMoveAndPush, MariaVecWall, MariaVecFloor, MariaClearWork
.export MariaClearKeepPlace, MariaStartHitScript, MariaStepIndex, MariaPadForcesOff, MariaTurnOnPress
.export MariaAirTurn, MariaFallGravity, MariaOnMarkedFloor, MariaInvincibleTick

.import RichterReadPad, RichterClearPadOverrides, RichterCheckTurnWindow, RichterCheckItemHearts
.import RichterSetAnimation, RichterAnimationTick, RichterAnimationWait, RichterFaceByPad, RichterTryItemCrash
.import RichterUseItem, RichterReadColumns, RichterHasNoFooting, RichterLandOnFloor, RichterUpHeld
.import RichterJumpPressed, RichterLedgeCheck, RichterFloorCheck, RichterLiftByColumn, RichterWall, RichterFloor
.import RichterObjects, RichterStateAir, RichterStateHurt, RichterStateLandCrouch
.import VecClearObject, VecSoundCommand, VecStartListChannelKind2, VecStartScriptSlotKind1
.import RichterFallAttacking, RichterStateFall
.import RichterStateClimbLow, RichterStateClimbHigh
.import AnimationSounds, AnimationHitboxIndex, AnimationHitbox, HitInvulnerableFrames, WalkSpeeds
.import BackstepSpeeds, JumpSpeeds, RichterAttackAnimations, RichterInvincibleScripts, RichterInvincibleMarks

.segment "CODE"
.a8
.i8

; @original RichterVecFrame 6D:A000
; WHAT IT DOES: The player program's vector to his frame. HOW: A jump. Entry, exit: as RichterFrame.
RichterVecFrame:
.a8
.i8
    jmp RichterFrame

; @original RichterVecApplyMove 6D:A006
; WHAT IT DOES: The player program's vector to reading his probe columns. HOW: A jump.
; Entry, exit: as RichterReadColumns.
RichterVecApplyMove:
.a8
.i8
    JUMP RichterReadColumns

; @original RichterVecC3A7 6D:A009
; WHAT IT DOES: The player program's vector to his objects' frame. HOW: A jump. Entry, exit: as RichterObjects.
RichterVecC3A7:
.a8
.i8
    JUMP RichterObjects

; @original RichterVecCE1D 6D:A015
; WHAT IT DOES: The player program's vector to clearing the object slots but the whip's. HOW: A jump.
; Entry, exit: as RichterClearOthersKeepWhip.
RichterVecCE1D:
.a8
.i8
    jmp RichterClearOthersKeepWhip

; @original RichterVecWall 6D:A021
; WHAT IT DOES: The player program's vector to the wall check. HOW: A jump. Entry, exit: as RichterWall.
RichterVecWall:
.a8
.i8
    JUMP RichterWall

; @original RichterVecFloor 6D:A024
; WHAT IT DOES: The player program's vector to putting him on the floor. HOW: A jump. Entry, exit: as RichterFloor.
RichterVecFloor:
.a8
.i8
    JUMP RichterFloor

; @original RichterApplyMoveAndPushGoTo 6D:A027
; WHAT IT DOES: The player program's vector to RichterApplyMoveAndPush. HOW: A jump.
; Entry, exit: as RichterApplyMoveAndPush.
RichterApplyMoveAndPushGoTo:
.a8
.i8
    jmp RichterApplyMoveAndPush

; @original RichterApplyMoveAndPush 6D:A02A
; WHAT IT DOES: After the stage moved him: reads his columns, and with no floor among the first three but a
; push with bit 0, lifts him by the push's row (zFieldCA) and clears it.
; HOW: RichterReadColumns, RichterColumnHit's bits 0 and 7, RichterLiftByColumn on column 0.
; Entry: nothing. Exit: Y as RichterReadColumns left it. A column hit, A its bits, N and Z from them; no push,
; A 0, Z set, N and V the push's bits 7 and 6; lifted, as RichterLiftByColumn.
RichterApplyMoveAndPush:
.a8
.i8
    CALL RichterReadColumns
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
    CALL RichterLiftByColumn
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
.a8
.i8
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
    CALL RichterReadPad
@forced:
    lda PadForcedPress
    ora <zPadPressed
    ora PadForcedPressB
    sta <zPadPressed
    lda OBJ_FRAME
    pha
    CALL RichterClearPadOverrides
    jsr RichterHitWhilePushed
    jsr RichterStateFrame
    CALL RichterCheckTurnWindow
    CALL RichterCheckItemHearts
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
.a8
.i8
    lda CameraMode
    cmp #$18
    beq @done
    TST_KEEP $01, <zPlayerPush
    beq @done
    lda OBJ_ANIM_TIMER
    ora PlayerMayLeaveTop
    bne @done
    CALL RichterSpikeBelow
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
.a8
.i8
    ldy OBJ_FRAME
    lda AnimationSounds,y
    ldx #$07
    JUMP VecStartListChannelKind2

; @original RichterStateFrame 6D:A1BE
; WHAT IT DOES: The life and state of the frame: dying or fallen off the map go their own ways; the
; invincibility counted; a hit taken (bits 0-2 of OBJ_HIT_TAKEN 5 shrugged off while he may leave the top)
; costs zPlayerHealth OBJ_HEALTH and starts the hit's reaction, or script 1 while held; a hold is shaken
; off by eight presses; off the map's top the directions are dropped; then his state's handler.
; HOW: PlayerStateHandlers by OBJ_STATE; RichterStartHitScript for the scripts. PlayerHeld or PlayerSlowTimer (a word) is tested for zero as one 16-bit or (the next instructions load A); OBJ_Y's halves are tested one at a time (byte data).
; Entry: nothing. Exit: as the path and the handler leave them.
; @proof free-dropped A N Z: on a frame RichterAnimationWait ends, the original leaves in A the high byte of
; an address of its own code (the return address it dropped). Reached only through RichterStateFrame's table,
; whose one caller, RichterFrame, loads A at once after (RichterCheckTurnWindow starts with a load);
; RichterFrame's own proof compares its A.
RichterStateFrame:
.a8
.i8
    lda PlayerDying
    beq RichterStateFrame_not_dying
    JUMP RichterDyingStep
RichterStateFrame_not_dying:
    lda OBJ_Y+1
    bmi RichterStateFrame_alive
    dec a
    bne RichterStateFrame_not_below
    JUMP RichterDie
RichterStateFrame_not_below:
    lda OBJ_Y
    cmp #$FF
    bcc RichterStateFrame_alive
    JUMP RichterDie
RichterStateFrame_alive:
    jsr RichterInvincibleTick
    lda OBJ_ANIM_TIMER
    beq RichterStateFrame_hit
    stz OBJ_HIT_TAKEN
    dec OBJ_ANIM_TIMER
    bne RichterStateFrame_held
    lda PlayerHeld
    rep #$20
    .a16
    and #$00FF
    ora PlayerSlowTimer
    sep #$20
    .a8
    bne RichterStateFrame_hit
    lda #$09
    jsr RichterStartHitScript
RichterStateFrame_hit:
    lda OBJ_HIT_TAKEN
    beq RichterStateFrame_held
    lda OBJ_HIT_TAKEN
    and #$07
    cmp #$05
    bne RichterStateFrame_hurt
    lda PlayerMayLeaveTop
    bne RichterStateFrame_hurt
    stz OBJ_HIT_TAKEN
    jmp RichterStateFrame_held
RichterStateFrame_hurt:
    lda <zPlayerHealth
    sec
    sbc OBJ_HEALTH
    sta <zPlayerHealth
    bcs RichterStateFrame_some_left
    JUMP RichterOutOfHealth
RichterStateFrame_some_left:
    bne RichterStateFrame_at5
    JUMP RichterOutOfHealth
RichterStateFrame_at5:
    lda #$30
    sta OBJ_ANIM_TIMER
    lda PlayerHeld
    beq RichterStateFrame_reaction
    lda #$01
    jsr RichterStartHitScript
    stz OBJ_HIT_TAKEN
    bra RichterStateFrame_held
RichterStateFrame_reaction:
    jsr RichterHitReact
RichterStateFrame_held:
    lda PlayerHeld
    beq RichterStateFrame_state
    lda OBJ_STATE
    cmp #$09
    beq RichterStateFrame_state
    lda PlayerHeldCount
    bne RichterStateFrame_counting
    lda #$00
    jsr RichterStartHitScript
    inc PlayerHeldCount
RichterStateFrame_counting:
    lda <zPadPressed
    beq RichterStateFrame_still_held
    inc PlayerHeldCount
    lda PlayerHeldCount
    cmp #$08
    beq RichterStateFrame_shaken
RichterStateFrame_still_held:
    rts
RichterStateFrame_shaken:
    stz PlayerHeld
    lda #$09
    jsr RichterStartHitScript
RichterStateFrame_state:
    lda OBJ_Y+1
    cmp #$FF
    bne RichterStateFrame_handler
    lda <zPadHeld
    and #$F0
    sta <zPadHeld
    lda <zPadPressed
    and #$F0
    sta <zPadPressed
RichterStateFrame_handler:
    lda OBJ_STATE
    asl a
    tax
    jmp (PlayerStateHandlers,x)

; His states' handlers by OBJ_STATE, as the disc's table at $A27E holds them (tools/snes/logic/gamedata.py
; checks its words).
PlayerStateHandlers:
    .addr RichterStateStand, RichterStateWalk, RichterStateCrouch, NEAR_RichterStateAir, NEAR_RichterStateFall
    .addr NEAR_RichterStateClimbLow, NEAR_RichterStateClimbLow, NEAR_RichterStateClimbHigh, NEAR_RichterStateClimbHigh
    .addr NEAR_RichterStateHurt, NEAR_RichterStateLandCrouch, NEAR_RichterStateAir, NEAR_RichterStateAir

; @original RichterHitReact 6D:A2B2
; WHAT IT DOES: A hit's reaction: frames not hit-tested by the hit, the state and step he was in kept, state
; 9 at its start, and script 8. Runs on into RichterStartHitScript.
; HOW: HitInvulnerableFrames by the hit's low bits; OBJ_WORK_G and OBJ_WORK_H keep the state and step.
; Entry: nothing. Exit: A and Y 8, X 7, N and Z from 8. C and V kept.
RichterHitReact:
.a8
.i8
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
.a8
.i8
    ldx #$07
    JUMP VecStartScriptSlotKind1

; @original RichterTurnOnPress 6D:A2E4
; WHAT IT DOES: Turns him round on a new press of the way he does not face.
; HOW: Bit 7 (left) or 5 (right) of zPadPressed, the original's TST with A kept.
; Entry: nothing. Exit: N and V bits 7 and 6 of the presses, Z set if it did not turn; A the facing, or 1
; and N and Z from it when it turned left. X, Y and C kept.
RichterTurnOnPress:
.a8
.i8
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
.a8
.i8
    CALL RichterReadColumns
    CALL RichterHasNoFooting
    bcc @footing
    JUMP RichterFallAttacking
@footing:
    CALL RichterLandOnFloor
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
    CALL RichterUpHeld
    bcs @crouch
@wait:
    CALL RichterAnimationRunning       ; the original's RichterAnimationWait drops this routine's return address unless the animation ended
    beq :+
    rts
:
    stz PlayerAttackKind
    jmp RichterStand
@crouch:
    lda #$06
    sta OBJ_ANIMATION
    CALL RichterAnimationTick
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
.a8
.i8
    ldx #$03
    JUMP VecClearObject

; @original RichterStepIndex 6D:A3D0
; WHAT IT DOES: Twice the step in play, for a table of the step's handlers. HOW: OBJ_SUBSTATE doubled.
; Entry: nothing. Exit: A and X the offset, N and Z from it, C the step's bit 7. Y, V kept.
RichterStepIndex:
.a8
.i8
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
.a8
.i8
    jsr RichterStepIndex
    jmp (PlayerStandHandlers,x)

; The standing steps' handlers, as the disc's table at $A3DB holds them (gamedata.py checks its words).
PlayerStandHandlers:
    .addr RichterStandStep0, RichterStandStep1, NEAR_RichterStandStep2

; @original RichterStandStep0 6D:A3E1
; WHAT IT DOES: Standing still: falls with no footing; jumps; the item crash; an attack; a ledge; crouches
; with down; up or a start pose shows frame $47, else the standing animation; then walks with left or right.
; HOW: The checks in that order; bits 4, 5 and 7 of zPadHeld (the last two the original's TST, A kept).
; Entry: nothing. Exit: as the transition taken, with what the checks before it left. Still, N and V the pad's
; bits 7 and 6, Z set, Y 1, A as the frame's step left it.
RichterStandStep0:
.a8
.i8
    CALL RichterReadColumns
    CALL RichterHasNoFooting
    bcc @footing
    JUMP RichterToFall
@footing:
    CALL RichterJumpPressed
    bcc @no_jump
    jmp RichterToAir
@no_jump:
    CALL RichterLandOnFloor
    CALL RichterTryItemCrash
    bcc @no_crash
    JUMP RichterToHurtAir
@no_crash:
    CALL RichterUseItem
    bcc @no_attack
    jmp RichterAttack
@no_attack:
    CALL RichterLedgeCheck
    bcc @no_ledge
    JUMP RichterClimbStart
@no_ledge:
    CALL RichterUpHeld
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
    CALL RichterAnimationTick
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
.a8
.i8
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
    JUMP RichterSetAnimation
@back:
    lda #$32
    JUMP RichterSetAnimation

; @original RichterSpeedWalk 6D:A46C
; WHAT IT DOES: His walking speed the way he faces. HOW: WalkSpeeds by facing, one word into OBJ_VX.
; Entry: nothing. Exit: A the speed's high byte, N and Z from it, Y twice the facing, C the facing's bit 7. X
; and V kept.
RichterSpeedWalk:
.a8
.i8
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
.a8
.i8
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
.a8
.i8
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
.a8
.i8
    jsr RichterPadOverridesOff
    lda #$02
    sta OBJ_STATE
    lda #$03
    sta OBJ_SUBSTATE
    lda #$0C
    CALL RichterSetAnimation

; @original RichterStopMoving 6D:A4C0
; WHAT IT DOES: Stops him: both speeds 0 (runs on into RichterStopX). HOW: OBJ_VY, one word.
; Entry: nothing. Exit: all registers and flags kept.
RichterStopMoving:
.a8
.i8
    php
    rep #$20
    .a16
    stz OBJ_VY
    plp
    .a8

; @original RichterStopX 6D:A4C6
; WHAT IT DOES: Stops his X speed. HOW: OBJ_VX, one word.
; Entry: nothing. Exit: all registers and flags kept.
RichterStopX:
.a8
.i8
    php
    rep #$20
    .a16
    stz OBJ_VX
    plp
    .a8
    rts

; @original RichterAttack 6D:A4CD
; WHAT IT DOES: An attack standing: faces the pad, state 0, stops, and the attack's animation by
; PlayerAttackKind (runs on into RichterAttackWithAnimation).
; HOW: RichterAttackAnimations by the attack.
; Entry: nothing. Exit: as RichterAttackWithAnimation.
RichterAttack:
.a8
.i8
    jsr RichterPadOverridesOff
    stz PlayerWhipStruck
    CALL RichterFaceByPad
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
.a8
.i8
    CALL RichterSetAnimation
    lda #$01
    sta OBJ_SUBSTATE
    lda PlayerAttackKind
    bne @item
    jsr RichterClearWhip
    lda #$01
    sta OBJ_KIND+3
    lda #$03
    JUMP VecSoundCommand
@item:
    lda <zField93
    TST_KEEP $FF, OBJ_KIND+5
    bne @not5
    ldx #$05
@place:
    CALL VecClearObject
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
.a8
.i8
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
.a8
.i8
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
    JUMP RichterSetAnimation
@forward:
    lda OBJ_FACING_LEFT
    pha
    sty OBJ_FACING_LEFT
    lda #$02
    CALL RichterSetAnimation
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
    JUMP RichterSetAnimation

; @original RichterJumpSpeed 6D:A70C
; WHAT IT DOES: The jump's start: kind 0, stopped, Y speed -$4B0 (one word), and lifted three (runs on into
; RichterLiftThree).
; HOW: OBJ_VY one word.
; Entry: nothing. Exit: as RichterLiftThree.
RichterJumpSpeed:
.a8
.i8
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
; HOW: OBJ_Y less 3 as one word; the high byte is A after (XBA), as the original's last subtract leaves it. OBJ_Y is cleared as one 16-bit store.
; Entry: nothing. Exit: A the position's high byte; N, Z, C from comparing it with $FF; V from the subtract. X
; and Y kept.
RichterLiftThree:
.a8
.i8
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
    rep #$20
    .a16
    stz OBJ_Y
    sep #$20
    .a8
    rts

; @original RichterStateWalk 6D:A739
; WHAT IT DOES: State 1, walking: with no floor, one pixel lower is tried before falling; jumps; the item
; crash; an attack; a ledge; crouches; else the walk goes on while the way he faces is held (backstepping,
; $32, with the attack held and the other way), or he stands.
; HOW: The checks in that order; bits 5 and 7 of zPadHeld (A and N, Z free where tested); RichterSpeedWalk
; and RichterSpeedBackstep.
; Entry: nothing. Exit: as the transition taken, with what the checks before it left.
RichterStateWalk:
.a8
.i8
    CALL RichterReadColumns
    CALL RichterFloorCheck
    bcs @floor
    inc OBJ_Y
    CALL RichterReadColumns
    CALL RichterFloorCheck
    bcs @floor
    JUMP RichterToFall
@floor:
    CALL RichterJumpPressed
    bcc @no_jump
    jmp RichterToAir
@no_jump:
    CALL RichterLandOnFloor
    CALL RichterTryItemCrash
    bcc @no_crash
    JUMP RichterToHurtAir
@no_crash:
    CALL RichterUseItem
    bcc @no_attack
    jmp RichterAttack
@no_attack:
    CALL RichterLedgeCheck
    bcc @no_ledge
    JUMP RichterClimbStart
@no_ledge:
    CALL RichterUpHeld
    bcc @no_down
    jmp RichterCrouch
@no_down:
    CALL RichterAnimationTick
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
.a8
.i8
    stz PlayerMayLeaveTop
    stz PlayerAttackKind
    lda #$00
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    lda #$01
    CALL RichterSetAnimation
    jmp RichterStopMoving

; @original RichterStateCrouch 6D:A85E
; WHAT IT DOES: State 2, crouching: the step's handler. HOW: RichterCrouchHandlers by the step.
; Entry: nothing. Exit: as the handler leaves them; step 2, as RichterStepIndex.
; @proof free-dropped A N Z: on a frame RichterAnimationWait ends, the original leaves in A the high byte of
; an address of its own code (the return address it dropped). Reached only through RichterStateFrame's table,
; whose one caller, RichterFrame, loads A at once after (RichterCheckTurnWindow starts with a load);
; RichterFrame's own proof compares its A.
RichterStateCrouch:
.a8
.i8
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
.a8
.i8
    CALL RichterReadColumns
    CALL RichterHasNoFooting
    bcc @footing
    JUMP RichterToFall
@footing:
    CALL RichterLandOnFloor
    CALL RichterJumpPressed
    bcc @no_jump
    jmp RichterToAir
@no_jump:
    CALL RichterTryItemCrash
    bcc @no_crash
    JUMP RichterToHurtAir
@no_crash:
    CALL RichterUseItem
    bcs RichterCrouchAttack
    CALL RichterUpHeld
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
    CALL RichterSetAnimation
    lda #$04
    sta OBJ_SUBSTATE
    rts

; @original RichterCrouchAttack 6D:A8B6
; WHAT IT DOES: An attack crouching: faces the pad, stops, animation 6.
; HOW: RichterAttackWithAnimation.
; Entry: nothing. Exit: as RichterAttack.
RichterCrouchAttack:
.a8
.i8
    jsr RichterPadOverridesOff
    stz PlayerWhipStruck
    CALL RichterFaceByPad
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
.a8
.i8
    CALL RichterReadColumns
    CALL RichterHasNoFooting
    bcc @footing
    JUMP RichterFallAttacking
@footing:
    CALL RichterLandOnFloor
    lda OBJ_ANIMATION_AT
    cmp #$03
    bcs @no_turn
    jsr RichterTurnOnPress
@no_turn:
    lda OBJ_ANIMATION_AT
    cmp #$06
    bcs @wait
    CALL RichterUpHeld
    bcc @stand
@wait:
    CALL RichterAnimationRunning       ; the original's RichterAnimationWait drops this routine's return address unless the animation ended
    beq :+
    rts
:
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
    JUMP RichterAnimationTick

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
.a8
.i8
    jsr RichterPadOverridesOff
    CALL RichterReadColumns
    CALL RichterHasNoFooting
    bcc @footing
    JUMP RichterToFall
@footing:
    CALL RichterLandOnFloor
    CALL RichterJumpPressed
    bcc @no_jump
    jmp RichterToAir
@no_jump:
    CALL RichterTryItemCrash
    bcc @no_crash
    JUMP RichterToHurtAir
@no_crash:
    CALL RichterUseItem
    bcc @wait
    jmp RichterCrouchAttack
@wait:
    CALL RichterAnimationRunning       ; the original's RichterAnimationWait drops this routine's return address unless the animation ended
    beq :+
    rts
:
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
.a8
.i8
    CALL RichterReadColumns
    CALL RichterHasNoFooting
    bcc @footing
    JUMP RichterToFall
@footing:
    CALL RichterLandOnFloor
    CALL RichterJumpPressed
    bcc @no_jump
    jmp RichterToAir
@no_jump:
    CALL RichterTryItemCrash
    bcc @no_crash
    JUMP RichterToHurtAir
@no_crash:
    CALL RichterUseItem
    bcc @wait
    jmp RichterAttack
@wait:
    CALL RichterAnimationRunning       ; the original's RichterAnimationWait drops this routine's return address unless the animation ended
    beq :+
    rts
:
    jmp RichterStand

; @original RichterOnMarkedFloor 6D:AB89
; WHAT IT DOES: Whether he stands on a marked floor: column 0's terrain with bit 5, or bit 2 with down held;
; not near the map's top.
; HOW: RichterColumnHit; bit 4 of zPadHeld (the original's TST, A kept).
; Entry: nothing. Exit: C set if marked. Too high, A his Y, N and Z from comparing it with $10. No bit, A 0, Z
; set. Bit 5, A $20, Z clear. Bit 2, A 0, Z clear if down is held, N and V the pad's bits 7 and 6. X, Y kept;
; V kept but for the pad's test.
RichterOnMarkedFloor:
.a8
.i8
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
.a8
.i8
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
; HOW: PlayerInvincibleTimer, zWaveCounter, RichterInvincibleMarks and RichterInvincibleScripts. PlayerSlowTimer is cleared as one 16-bit store.
; Entry: nothing. Exit: off, A 0, Z set. Not this frame, A the frame's bits, N and Z from them. Otherwise as
; the countdown's path leaves them (the original's Exit).
RichterInvincibleTick:
.a8
.i8
    lda PlayerInvincibleTimer
    bne @on
    rts
@on:
    rep #$20
    .a16
    stz PlayerSlowTimer
    sep #$20
    .a8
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
    CALL VecSoundCommand
@not80:
    cmp #$10
    bne @not10
    lda #$32
    CALL VecSoundCommand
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
.a8
.i8
    ldx #$01
@next:
    cpx #$03
    bne @clear
    lda OBJ_KIND,x
    cmp #$01
    bne @clear
    inx
@clear:
    CALL VecClearObject
    inx
    cpx #$10
    bne @next
    stz TimeSlowMode
    stz PadForcedPress
    stz PadForcedPressB
    rts

; @disc load stage 0
; @disc code PlayerStartHandlers 6D:A116 4
; @disc bytes PlayerFootYByState 6D:A0FF 16
; @disc bytes LedgeNudge 6D:A5EE 4 at=LedgeNudgeB:2
; @disc code HitReactionHandlers 6D:A621 9
; @disc bytes KnockSpeeds 6D:A6C1 4
; @disc bytes RichterCrashFrames 6D:AF4C 8
; @disc bytes RichterCrashEndFrames 6D:B1A6 4 at=RichterCrashEndAnimations:2
; @disc bytes RichterLeapSpeeds 6E:C072 4
; @disc load stage 0 1
; @disc bytes MariaAirTurnSpeeds 6D:A9C1 8 at=MariaTurnSpeeds:4
; @disc bytes MariaInvincibleScripts 6D:BABB 12 at=MariaInvincibleMarks:6

; @original RichterVecStart 6D:A003
; WHAT IT DOES: Goes to RichterStart. HOW: One jump. Entry, exit: as RichterStart.
RichterVecStart:
.a8
.i8
    jmp RichterStart

; @original RichterVecC023 6D:A00C
; WHAT IT DOES: Goes to RichterLeapClearingOthers. HOW: One jump. Entry, exit: as RichterLeapClearingOthers.
RichterVecC023:
.a8
.i8
    jmp RichterLeapClearingOthers

; @original RichterVecC076 6D:A00F
; WHAT IT DOES: Goes to RichterDeathObjects (richter_objects.s). HOW: One jump. Entry, exit: as RichterDeathObjects.
RichterVecC076:
.a8
.i8
    JUMP RichterDeathObjects

; @original RichterVecAnimationSound 6D:A012
; WHAT IT DOES: Goes to RichterAnimationSound. HOW: One jump. Entry, exit: as RichterAnimationSound.
RichterVecAnimationSound:
.a8
.i8
    jmp RichterAnimationSound

; @original RichterVecSetAnimation 6D:A018
; WHAT IT DOES: Goes to RichterSetAnimation. HOW: One jump. Entry, exit: as RichterSetAnimation.
RichterVecSetAnimation:
.a8
.i8
    JUMP RichterSetAnimation

; @original RichterVecAnimationTick 6D:A01B
; WHAT IT DOES: Goes to RichterAnimationTick. HOW: One jump. Entry, exit: as RichterAnimationTick.
RichterVecAnimationTick:
.a8
.i8
    JUMP RichterAnimationTick

; @original RichterVecApplyVelocity 6D:A01E
; WHAT IT DOES: Goes to RichterObjectApplyVelocity (richter_objects.s). HOW: One jump.
; Entry, exit: as RichterObjectApplyVelocity.
RichterVecApplyVelocity:
.a8
.i8
    JUMP RichterObjectApplyVelocity

; @original RichterSpikeBelow 6D:A0D5
; WHAT IT DOES: Probes three points at the player's feet for a tile with bit 1 set.
; HOW: Each point's X from RichterColumnOffset pulled one pixel in, Y from the table by state (PlayerFootYByState);
; the terrain from RichterReadAbove.
; Entry: nothing. Exit: Y, C and V as the last read left them (Y the state when the row was off the map). Found, A 2,
; N and Z from it, X the point. Else A 0, X 3, Z and C set, N clear.
RichterSpikeBelow:
.a8
.i8
    ldx #$00
RichterSpikeBelow_at3:
    CALL RichterColumnOffset
    beq RichterSpikeBelow_at0
    bmi RichterSpikeBelow_at1
    dec a
    bra RichterSpikeBelow_at0
RichterSpikeBelow_at1:
    inc a
RichterSpikeBelow_at0:
    clc
    adc OBJ_X
    sta <zTemp00
    lda OBJ_Y
    ldy OBJ_STATE
    clc
    adc PlayerFootYByState,y
    CALL RichterReadAbove
    and #$02
    beq RichterSpikeBelow_at2
    rts
RichterSpikeBelow_at2:
    inx
    cpx #$03
    bne RichterSpikeBelow_at3
    rts

; @original RichterStart 6D:A10F
; WHAT IT DOES: Starts Richter as zField8A says.
; HOW: The table of four entries (PlayerStartHandlers): a new run, the health, the stand, the clear; each goes on into
; the next. zField8A is 0 to 3.
; Entry: nothing. Exit: as RichterAnimationSound, and C as RichterStand left it.
RichterStart:
.a8
.i8
    lda <zField8A
    asl a
    tax
    jmp (PlayerStartHandlers,x)

; @original RichterClearWork 6D:A11E
; WHAT IT DOES: Clears the player's work bytes and zero page.
; HOW: The original's two block fills from the kernel's zeros: the zero page's $19 bytes from zPadHeld (contiguous on the
; direct page, as they were), and the player's globals $3BC0-$3BFF, which are on the SNES the named bytes of that range
; (each name of state.inc that the original has there), cleared one by one.
; Entry: nothing. Exit: all registers and flags kept.
RichterClearWork:
.a8
.i8
    php
    phx
    CLEAR_ORIG_3BC0_64                  ; the player's globals $3BC0-$3BFF, by the original's addresses
    ldx #$18
@zero_page:
    stz zPadHeld,x
    dex
    bpl @zero_page
    plx
    plp
    rts

; @original RichterClearKeepPlace 6D:A12D
; WHAT IT DOES: Clears object 0, the player, keeping where it is and which way it faces.
; HOW: The three bytes on the stack around ClearObject.
; Entry: nothing. Exit: A the X position, N and Z from it, X 0. Y, C and V kept.
RichterClearKeepPlace:
.a8
.i8
    lda OBJ_X
    pha
    lda OBJ_Y
    pha
    lda OBJ_FACING_LEFT
    pha
    ldx #$00
    CALL VecClearObject
    pla
    sta OBJ_FACING_LEFT
    pla
    sta OBJ_Y
    pla
    sta OBJ_X
    rts

; @original RichterStartNew 6D:A14A
; WHAT IT DOES: Starts a new run: clears zField93 and sets zField94, then as RichterStartHealth.
; HOW: Runs on into it.
; Entry: nothing. Exit: as RichterAnimationSound, and C as RichterStand left it.
RichterStartNew:
.a8
.i8
    stz <zField93
    lda #$10
    sta <zField94

; @original RichterStartHealth 6D:A150
; WHAT IT DOES: Fills the health, then as RichterStartClear. HOW: Runs on into it.
; Entry: nothing. Exit: as RichterAnimationSound, and C as RichterStand left it.
RichterStartHealth:
.a8
.i8
    lda #$5C
    sta <zPlayerHealth

; @original RichterStartClear 6D:A154
; WHAT IT DOES: Clears the player's work and object, marks it live, gives a frame of the hit timer, then as
; RichterStartStand.
; HOW: Runs on into it.
; Entry: nothing. Exit: as RichterAnimationSound, and C as RichterStand left it.
RichterStartClear:
.a8
.i8
    jsr RichterClearWork
    jsr RichterClearKeepPlace
    lda #$01
    sta OBJ_HITBOX_ON
    sta OBJ_WORK_N
    lda #$01
    sta OBJ_ANIM_TIMER

; @original RichterStartStand 6D:A167
; WHAT IT DOES: Stands the player, and runs on into RichterAnimationSound.
; HOW: PlayerItemFirstUse set, RichterStand; then a jump to RichterAnimationSound, which is where the original's
; code goes on (another place in this file).
; Entry: nothing. Exit: as RichterAnimationSound, and C as RichterStand left it.
RichterStartStand:
.a8
.i8
    lda #$01
    sta PlayerItemFirstUse
    jsr RichterStand
    jmp RichterAnimationSound

; @original RichterDyingStep 6D:A17A
; WHAT IT DOES: The death's wait: holds the player still, and when the timer ends clears the objects from 1 up,
; stopping at one still live, and ends the mode.
; HOW: OBJ_KIND not zero is live. zSubStep 5 ends it.
; Entry: nothing. Exit: still dying, N and Z from the timer, A, X, Y, C and V kept. An object still out, A its
; OBJ_KIND and X its slot, N and Z from it, C clear past slot 1. Over, as RichterStartHitScript with script 9, and C
; set.
RichterDyingStep:
.a8
.i8
    jsr RichterStopX
    stz OBJ_FRAME
    dec PlayerDyingTimer
    bne RichterDyingStep_at0
    ldx #$01
RichterDyingStep_at1:
    lda OBJ_KIND,x
    bne RichterDyingStep_at0
    CALL VecClearObject
    inx
    cpx #$10
    bne RichterDyingStep_at1
    lda #$05
    sta <zSubStep
    stz PlayerDoorReady
    stz PlayerDying
    lda #$09
    jsr RichterStartHitScript
RichterDyingStep_at0:
    rts

; @original RichterDie 6D:A1A4
; WHAT IT DOES: Starts the player's death: no health, the timer, the state, the music out and the death's sound.
; HOW: Runs on into RichterDeathSound.
; Entry: nothing. Exit: as SoundCommand with $60.
RichterDie:
.a8
.i8
    stz <zPlayerHealth
    inc PlayerDying
    lda #$60
    sta PlayerDyingTimer
    jsr RichterStopX
    lda #$09
    sta OBJ_STATE

; @original RichterDeathSound 6D:A1B6
; WHAT IT DOES: Fades the music out and plays the death's sound.
; HOW: FadeAndStopSound, then SoundCommand $60.
; Entry: X, Y kept for the sound. Exit: as SoundCommand with $60.
RichterDeathSound:
.a8
.i8
    CALL VecFadeAndStopSound
    lda #$60
    JUMP VecSoundCommand

; @original RichterOutOfHealth 6D:A298
; WHAT IT DOES: The health has run out: with the one-more flag PlayerKeepsLastPoint at 1 the player keeps one point
; and takes the hit; otherwise the mode's step 4 ends the life.
; HOW: SoundCommand $64 on the way out; the hit goes on as RichterStateFrame's (RichterStateFrame_at5).
; Entry: nothing. Exit: as RichterStateFrame from the health on.
RichterOutOfHealth:
.a8
.i8
    stz <zPlayerHealth
    lda PlayerKeepsLastPoint
    cmp #$01
    bne RichterOutOfHealth_at0
    inc <zPlayerHealth
    jmp RichterStateFrame_at5
RichterOutOfHealth_at0:
    lda #$04
    sta <zSubStep
    stz PlayerDoorReady
    lda #$64
    JUMP VecSoundCommand

; @original RichterOrphanClearWhipAir 6D:A351
; WHAT IT DOES: Clears the whip and takes to the air. Nothing reached calls it.
; HOW: RichterClearWhip, RichterToAir.
; Entry: nothing. Exit: as RichterToAir.
RichterOrphanClearWhipAir:
.a8
.i8
    jsr RichterClearWhip
    jmp RichterToAir

; @original RichterStandStep2 6D:A358
; WHAT IT DOES: The standing state's item-crash step: turns with the pad, and while its timer runs reads the ground (in
; state 0) and falls if nothing is below, jumps on a press, or steps the animation and spawns object $0C in the first
; free slot from 5. When the timer has run out, stands, or ends the item crash outside state 0.
; HOW: OBJ_LOOP_FLAGS is the timer. Ending, falling and jumping count PlayerItemFirstUse up. A jump in the crash's
; states goes up the ledge by the first table below state 7, the second from it. The pad tests are the original's
; TST (A kept).
; Entry: nothing. Exit: as the transition taken, after what the steps before it left. Spawned, A $0C, Y the slot, N
; clear, Z clear. No free slot, A the last slot's OBJ_KIND, Y $10, Z and C set, N clear.
RichterStandStep2:
.a8
.i8
    lda OBJ_FACING_LEFT
    bne RichterStandStep2_at0
    TST_KEEP $80, <zPadHeld
    beq RichterStandStep2Timer
    lda #$01
    sta OBJ_FACING_LEFT
    bra RichterStandStep2Timer
RichterStandStep2_at0:
    TST_KEEP $20, <zPadHeld
RichterStandStep2_at1:
    beq RichterStandStep2Timer
    stz OBJ_FACING_LEFT

; @original RichterStandStep2Timer 6D:A371
; WHAT IT DOES: RichterStandStep2 from its timer on: while it runs, reads the ground (in state 0) and falls if nothing
; is below, jumps on a press, or steps the animation and spawns object $0C in the first free slot from 5; when it has
; run out, stands, or ends the item crash outside state 0. RichterStandStep2 runs on into it; the climb's steps jump
; to it.
; HOW: As RichterStandStep2.
; Entry: nothing. Exit: as RichterStandStep2, without its turn's tests.
RichterStandStep2Timer:
.a8
.i8
    lda OBJ_LOOP_FLAGS
    beq RichterStandStep2Timer_at0
    dec OBJ_LOOP_FLAGS
    lda OBJ_STATE
    cmp #$00
    bne RichterStandStep2Timer_at1
    CALL RichterReadColumns
    CALL RichterHasNoFooting
    bcs RichterStandStep2Timer_at2
RichterStandStep2Timer_at1:
    CALL RichterJumpPressed
    bcs RichterStandStep2Timer_at3
    CALL RichterAnimationTick
    ldy #$05
RichterStandStep2Timer_at5:
    lda OBJ_KIND,y
    beq RichterStandStep2Timer_at4
    iny
    cpy #$10
    bne RichterStandStep2Timer_at5
    rts
RichterStandStep2Timer_at4:
    lda #$0C
    sta OBJ_KIND,y
    rts
RichterStandStep2Timer_at0:
    inc PlayerItemFirstUse
    lda OBJ_STATE
    cmp #$00
    bne RichterStandStep2Timer_at6
    jmp RichterStand
RichterStandStep2Timer_at6:
    jmp RichterEndItemCrash
RichterStandStep2Timer_at2:
    inc PlayerItemFirstUse
    jmp RichterToFall
RichterStandStep2Timer_at3:
    inc PlayerItemFirstUse
    lda OBJ_STATE
    cmp #$00
    bne RichterStandStep2Timer_at7
    jmp RichterToAir
RichterStandStep2Timer_at7:
    cmp #$07
    bcs RichterStandStep2Timer_at8
    jmp RichterUpWhipLeft
RichterStandStep2Timer_at8:
    jmp RichterUpWhipRight

; @original RichterToFall 6D:A521
; WHAT IT DOES: Starts falling: state 4, animation $10, Y speed 3, no X speed.
; HOW: Runs on into RichterLedgeHurtA's RichterPadOverridesOff call (the original's next routine); the Y speed as the
; word $0300.
; Entry: nothing. Exit: A 4, N and Z from it; Y and C as RichterSetAnimation. X and V kept.
RichterToFall:
.a8
.i8
    lda #$04
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    lda #$10
    CALL RichterSetAnimation
    rep #$20
.a16
    lda #$0300
    sta OBJ_VY
    sep #$20
.a8
    lda #$04
    sta OBJ_WORK_D
    jsr RichterStopX

; @original RichterLedgeHurtA 6D:A54B
; WHAT IT DOES: A hurt jump off a ledge the first way, or item $05's crash.
; HOW: Nudges off the ledge and to RichterToHurtAir, or animation $2B. (The original's RichterToFall runs on into
; the RichterPadOverridesOff of this routine.)
; Entry: nothing. Exit: item 5, A $60, N and Z from it, Y and C as RichterSetAnimation. Otherwise as RichterToHurtAir
; after RichterNudgeA.
RichterLedgeHurtA:
.a8
.i8
    jsr RichterPadOverridesOff
    lda <zField93
    cmp #$05
    beq RichterLedgeHurtB_at0
    jsr RichterNudgeA
    jmp RichterToHurtAir

; @original RichterLedgeHurtB 6D:A55A
; WHAT IT DOES: A hurt jump off a ledge the second way, or item $05's crash.
; HOW: As RichterLedgeHurtA with the other nudge and animation $2C.
; Entry: nothing. Exit: item 5, A $60, N and Z from it, Y and C as RichterSetAnimation. Otherwise as RichterToHurtAir
; after RichterNudgeB.
RichterLedgeHurtB:
.a8
.i8
    jsr RichterPadOverridesOff
    lda <zField93
    cmp #$05
    beq RichterLedgeHurtB_at1
    jsr RichterNudgeB
    jmp RichterToHurtAir
RichterLedgeHurtB_at0:
    lda #$2B
RichterLedgeHurtB_at2:
    CALL RichterSetAnimation
    jsr RichterStopMoving
    lda #$05
    sta OBJ_SUBSTATE
    lda #$60
    sta OBJ_LOOP_FLAGS
    rts
RichterLedgeHurtB_at1:
    lda #$2C
    bra RichterLedgeHurtB_at2

; @original RichterUpWhipLeft 6D:A580
; WHAT IT DOES: Off a ledge by the first table of nudges: without up held, up into the air at $FAC0; with up held at a
; ladder, onto it, falling.
; HOW: The pad's overrides, PadForcedPressB and zFieldC6 cleared; bit 6 of zPadHeld; RichterLadderCheck; LedgeNudge
; by facing. The Y speed's two bytes are stored low then high, so A is $FA at the end. OBJ_VY = $FAC0 is one 16-bit store, A = $FA and its N Z reproduced by xba.
; Entry: nothing. Exit: the jump, as RichterNudgeBJump with the first nudge. No ladder, as RichterLadderCheck. A
; ladder, as RichterToFall.
RichterUpWhipLeft:
.a8
.i8
    CALL RichterClearPadOverrides
    stz PadForcedPressB
    stz <zFieldC6
    TST_KEEP $40, <zPadHeld
    beq RichterUpWhipLeft_at0
    CALL RichterLadderCheck
    bcs RichterUpWhipLeft_at1
    rts
RichterUpWhipLeft_at1:
    ldx OBJ_FACING_LEFT
    lda LedgeNudge,x
    bra RichterUpWhipRight_at0
RichterUpWhipLeft_at0:
    jsr RichterNudgeA
RichterUpWhipLeft_at2:
    jsr RichterToAir
    rep #$20
    .a16
    lda #$FAC0
    sta OBJ_VY
    sep #$20
    .a8
    xba
    rts

; @original RichterNudgeA 6D:A5AB
; WHAT IT DOES: Moves the player off a ledge by the first table, by facing, and clears PlayerMayLeaveTop.
; HOW: One add to the X position's low byte.
; Entry: nothing. Exit: A the position, N, Z, C, V from the add, X the facing. Y kept.
RichterNudgeA:
.a8
.i8
    ldx OBJ_FACING_LEFT
    lda LedgeNudge,x
RichterNudgeA_at0:
    clc
    adc OBJ_X
    sta OBJ_X
    stz PlayerMayLeaveTop
    rts

; @original RichterNudgeB 6D:A5BC
; WHAT IT DOES: As RichterNudgeA by the second table.
; HOW: Goes back into it.
; Entry: nothing. Exit: as RichterNudgeA.
RichterNudgeB:
.a8
.i8
    ldx OBJ_FACING_LEFT
    lda LedgeNudgeB,x
    bra RichterNudgeA_at0

; @original RichterNudgeBJump 6D:A5C4
; WHAT IT DOES: The second nudge, and the jump up off the ledge.
; HOW: RichterNudgeB, then as RichterUpWhipLeft's jump.
; Entry: nothing. Exit: A $FA, N set, Z clear; C, V and Y as RichterToAir after the nudge.
RichterNudgeBJump:
.a8
.i8
    jsr RichterNudgeB
    bra RichterUpWhipLeft_at2

; @original RichterUpWhipRight 6D:A5C8
; WHAT IT DOES: As RichterUpWhipLeft by the second table of nudges.
; HOW: The same tests; the jump is RichterNudgeBJump.
; Entry: nothing. Exit: as RichterUpWhipLeft.
RichterUpWhipRight:
.a8
.i8
    CALL RichterClearPadOverrides
    stz PadForcedPressB
    stz <zFieldC6
    TST_KEEP $40, <zPadHeld
    beq RichterNudgeBJump
    CALL RichterLadderCheck
    bcs RichterUpWhipRight_at1
    rts
RichterUpWhipRight_at1:
    ldx OBJ_FACING_LEFT
    lda LedgeNudgeB,x
RichterUpWhipRight_at0:
    clc
    adc OBJ_X
    sta OBJ_X
    stz PlayerMayLeaveTop
    jmp RichterToFall

; @original RichterToHurtAir 6D:A5F2
; WHAT IT DOES: Hurt jump: state 3, step 2, the jump's speeds, a long hit timer, animation $23, its sound, and a
; reaction by zField93. Item $05 goes to RichterItemCrashFive.
; HOW: Table by zField93, 0 to 8 (HitReactionHandlers). SoundCommand $65.
; Entry: nothing. Exit: item 5 first, as RichterItemCrashFive. Otherwise as the reaction, after A and X twice the
; item, N and Z from it, C its bit 7, Y as the animation and V as the sound left them.
RichterToHurtAir:
.a8
.i8
    jsr RichterPadOverridesOff
    lda <zField93
    cmp #$05
    beq RichterItemCrashFive
    lda #$03
    sta OBJ_STATE
    lda #$02
    sta OBJ_SUBSTATE
    jsr RichterJumpSpeed
    lda #$FF
    sta OBJ_ANIM_TIMER
    stz OBJ_HITBOX_ON
    lda #$23
    CALL RichterSetAnimation
    lda #$65
    CALL VecSoundCommand
    lda <zField93
    asl a
    tax
    jmp (HitReactionHandlers,x)

; @original RichterReactFillD 6D:A633
; WHAT IT DOES: Fills the slots from 5 with object $0D.
; HOW: A loop to $10.
; Entry: nothing. Exit: A $0D, Y $10, N, Z, C from comparing it.
RichterReactFillD:
.a8
.i8
    lda #$0D
RichterReactFillD_at1:
    ldy #$05
RichterReactFillD_at0:
    sta OBJ_KIND,y
    iny
    cpy #$10
    bne RichterReactFillD_at0
    rts

; @original RichterReactFillB 6D:A640
; WHAT IT DOES: Fills the slots from 5 with object $0B.
; HOW: Goes back into the loop.
; Entry: nothing. Exit: A $0B, Y $10, N, Z, C from comparing it.
RichterReactFillB:
.a8
.i8
    lda #$0B
    bra RichterReactFillD_at1

; @original RichterItemCrashFive 6D:A644
; WHAT IT DOES: Item $05's crash, from a hurt jump: no speed, animation $2A, its sound, state 0, step 2, its timer.
; HOW: The fields in turn.
; Entry: nothing. Exit: A $60, N and Z from it; C and V as SoundCommand left them.
RichterItemCrashFive:
.a8
.i8
    jsr RichterStopMoving
    lda #$2A
    CALL RichterSetAnimation
    lda #$65
    CALL VecSoundCommand
    lda #$00
    sta OBJ_STATE
    lda #$02
    sta OBJ_SUBSTATE
    lda #$60
    sta OBJ_LOOP_FLAGS
    rts

; @original RichterReactE 6D:A661
; WHAT IT DOES: Puts object $0E in slot 5. HOW: One store.
; Entry: nothing. Exit: A $0E, N and Z from it. X, Y, C, V kept.
RichterReactE:
.a8
.i8
    lda #$0E
RichterReactE_at0:
    sta OBJ_KIND+5
    rts

; @original RichterReact11 6D:A667
; WHAT IT DOES: Puts object $11 in slot 5, and sets the hit timer $60 with the player live. HOW: Three stores.
; Entry: nothing. Exit: A $60, N and Z from it. X, Y, C, V kept.
RichterReact11:
.a8
.i8
    lda #$11
    sta OBJ_KIND+5
    lda #$01
    sta OBJ_HITBOX_ON
    lda #$60
    sta OBJ_ANIM_TIMER
    rts

; @original RichterReact10 6D:A677
; WHAT IT DOES: Puts object $10 in slot 5. HOW: Goes back into RichterReactE's store.
; Entry: nothing. Exit: A $10, N and Z from it. X, Y, C, V kept.
RichterReact10:
.a8
.i8
    lda #$10
    bra RichterReactE_at0

; @original RichterReact12 6D:A67B
; WHAT IT DOES: Puts object $12 in slot 5. HOW: Goes back into RichterReactE's store.
; Entry: nothing. Exit: A $12, N and Z from it. X, Y, C, V kept.
RichterReact12:
.a8
.i8
    lda #$12
    bra RichterReactE_at0

; @original RichterReact13 6D:A67F
; WHAT IT DOES: Puts object $13 in slot 5. HOW: Goes back into RichterReactE's store.
; Entry: nothing. Exit: A $13, N and Z from it. X, Y, C, V kept.
RichterReact13:
.a8
.i8
    lda #$13
    bra RichterReactE_at0

; @original RichterKnockBack 6D:A683
; WHAT IT DOES: Knocked into the air: state 3, animation $31, the knock's speeds, marks PlayerJumpKind bit 0.
; HOW: The jump's speed replaced by the knock's. The knock's X speed is one 16-bit copy and OBJ_VY = $FDC0 one 16-bit store.
; Entry: nothing. Exit: A PlayerJumpKind, N and Z from it; Y twice the facing, C the facing's bit 7; V as
; RichterLiftThree. X kept.
RichterKnockBack:
.a8
.i8
    stz PlayerMayLeaveTop
    stz PadForcedPressB
    stz <zFieldC6
    jsr RichterJumpSpeed
    lda #$03
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    lda #$31
    CALL RichterSetAnimation
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
    .a16
    lda KnockSpeeds,y
    sta OBJ_VX
    lda #$FDC0
    sta OBJ_VY
    sep #$20
    .a8
    lda #$01
    ora PlayerJumpKind
    sta PlayerJumpKind
    rts

; @original RichterClimbStart 6D:A7C4
; WHAT IT DOES: Takes hold of the ledge RichterLedgeCheck found, to climb it: the low ledge (zTemp01 0) or the high
; one, each in one of two holds by whether the point past the ledge's edge reads bit 2: states 5 and 6 low, 7 and 8
; high. PlayerClimbReach is how far he has to go across to the edge. He stops, and the state's step is 2.
; HOW: The column's offset (RichterColumnOffset) and 8 more past it, read $0A below him for the low ledge, $1E for the
; high; the reach from the offset less zTemp00 for the low, less the column's RichterColumnX for the high. The
; stand's animation unless he was walking.
; Entry: X the column, zTemp00 the low ledge's X, zTemp01 low or high. Exit: A 2, N and Z clear, X the state; Y the
; column's index, or as RichterSetAnimation; C set unless he was standing, or as RichterSetAnimation; V from the
; reach's last add or subtract.
RichterClimbStart:
.a8
.i8
    jsr RichterPadOverridesOff
    stz <zFieldC4
    lda #$01
    sta PlayerMayLeaveTop
    lda <zTemp01
    bne RichterClimbStart_at0
    lda <zTemp00
    pha
    CALL RichterColumnOffset
    clc
    adc OBJ_X
    clc
    adc #$08
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$0A
    CALL RichterReadBelow
    and #$04
    beq RichterClimbStart_at1
    pla
    sta <zTemp00
    CALL RichterColumnOffset
    sec
    sbc <zTemp00
    sec
    sbc #$08
    ldx #$05
RichterClimbStart_at3:
    sta PlayerClimbReach
    lda OBJ_STATE
    cmp #$01
    beq RichterClimbStart_at2
    lda #$00
    CALL RichterSetAnimation
RichterClimbStart_at2:
    lda #$02
    sta OBJ_SUBSTATE
    stx OBJ_STATE
    jmp RichterStopMoving
RichterClimbStart_at1:
    pla
    sta <zTemp00
    CALL RichterColumnOffset
    sec
    sbc <zTemp00
    clc
    adc #$07
    clc
    adc #$08
    ldx #$06
    bra RichterClimbStart_at3
RichterClimbStart_at0:
    CALL RichterColumnOffset
    clc
    adc OBJ_X
    clc
    adc #$08
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$1E
    CALL RichterReadBelow
    and #$04
    beq RichterClimbStart_at4
    CALL RichterColumnOffset
    sec
    sbc RichterColumnX,x
    sec
    sbc #$01
    ldx #$07
    bra RichterClimbStart_at3
RichterClimbStart_at4:
    CALL RichterColumnOffset
    sec
    sbc RichterColumnX,x
    clc
    adc #$08
    ldx #$08
    bra RichterClimbStart_at3

; @original RichterMoveStopped 6D:AE2F
; WHAT IT DOES: Moves him along X, stops his animation and sets the state's step back to 0.
; HOW: A added to the X position's low byte; OBJ_HURT_TIMER $FF; OBJ_SUBSTATE 0.
; Entry: A the move. Exit: A $FF, X the facing, N and Z from it, C and V from the add. Y kept.
RichterMoveStopped:
.a8
.i8
    clc
    adc OBJ_X
    sta OBJ_X
    lda #$FF
    sta OBJ_HURT_TIMER
    stz OBJ_SUBSTATE
    ldx OBJ_FACING_LEFT
    rts

; @original RichterCrashFrame 6D:AF3A
; WHAT IT DOES: The frame an item crash shows: by which pair of crash states he is in, and by the attack's kind.
; HOW: RichterCrashFrames: states 5 and 6 at 0, 7 and 8 at 4, then PlayerAttackKind.
; Entry: nothing. Exit: A the frame, N and Z from it, X the entry, C and V from adding the kind. Y kept.
RichterCrashFrame:
.a8
.i8
    lda OBJ_STATE
    sec
    sbc #$05
    and #$FE
    asl a
    clc
    adc PlayerAttackKind
    tax
    lda RichterCrashFrames,x
    rts

; @original RichterEndItemCrash 6D:B180
; WHAT IT DOES: Ends an item crash: no attack, the crash's last frame held, the animation stopped, the step back to 0.
; HOW: States 5 to 8 are the crashes; two of them share each entry of RichterCrashEndFrames and
; RichterCrashEndAnimations.
; Entry: nothing. Exit: A $FF, N set, Z clear; Y the entry; C bit 0 of the state less 5, V from that subtract. X
; kept.
RichterEndItemCrash:
.a8
.i8
    stz PlayerAttackKind
    lda OBJ_STATE
    sec
    sbc #$05
    lsr a
    tay
    lda RichterCrashEndFrames,y
    sta OBJ_FRAME
    lda RichterCrashEndAnimations,y
    sta OBJ_ANIMATION
    lda #$FF
    sta OBJ_HURT_TIMER
    stz OBJ_SUBSTATE
    rts

; @original RichterLeapClearingOthers 6E:C023
; WHAT IT DOES: Clears every object but him, starts sound list $60 and script 1, and script $0B unless PlayerHeld is
; set or bit 5 of his OBJ_HIT_TAKEN is; then leaps up and back: Y speed $FE80, X speed by facing from
; RichterLeapSpeeds, animation $22, state 0, OBJ_KIND 1.
; HOW: ClearObject on 1 to 15, StartListChannelKind2 on channel 6, RichterStartHitScript. OBJ_VY = $FE80 is one 16-bit store; the leap's X speed is one 16-bit copy.
; Entry: nothing. Exit: A 1, N and Z from it; X 7; Y twice the facing, C the facing's bit 7; V bit 6 of OBJ_HIT_TAKEN
; if it was tested, else kept.
RichterLeapClearingOthers:
.a8
.i8
    ldx #$01
RichterLeapClearingOthers_at0:
    CALL VecClearObject
    inx
    cpx #$10
    bne RichterLeapClearingOthers_at0
    lda #$60
    ldx #$06
    CALL VecStartListChannelKind2
    lda #$01
    jsr RichterStartHitScript
    lda PlayerHeld
    bne RichterLeapClearingOthers_at1
    TST_KEEP $20, OBJ_HIT_TAKEN
    bne RichterLeapClearingOthers_at1
    lda #$0B
    jsr RichterStartHitScript
RichterLeapClearingOthers_at1:
    rep #$20
    .a16
    lda #$FE80
    sta OBJ_VY
    sep #$20
    .a8
    lda #$22
    CALL RichterSetAnimation
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
    .a16
    lda RichterLeapSpeeds,y
    sta OBJ_VX
    sep #$20
    .a8
    stz OBJ_STATE
    lda #$01
    sta OBJ_KIND
    rts

; @original MariaVecApplyMove 6D:A006
; WHAT IT DOES: Goes to MariaReadColumns, the step Maria's overlay makes after she has moved. HOW: One jump.
; Entry, exit: as MariaReadColumns.
MariaVecApplyMove:
.a8
.i8
    JUMP MariaReadColumns

; @original MariaApplyMoveAndPush 6D:A02A
; WHAT IT DOES: RichterApplyMoveAndPush in Maria's overlay (01DD), unless she may go above the map (PlayerMayLeaveTop
; not zero), when it does nothing: reads the five columns under her and, if none of the first three is solid or a
; floor, lets a push on the floor lift her by zFieldCA.
; HOW: A test of PlayerMayLeaveTop, then RichterApplyMoveAndPush's instructions calling MariaReadColumns and
; MariaLiftByColumn.
; Entry: nothing. Exit: may go above, A PlayerMayLeaveTop, N and Z from it; else as RichterApplyMoveAndPush.
MariaApplyMoveAndPush:
.a8
.i8
    lda PlayerMayLeaveTop
    bne MariaApplyMoveAndPush_at0
    CALL MariaReadColumns
    ldx #$00
MariaApplyMoveAndPush_at1:
    lda RichterColumnHit,x
    and #$81
    bne MariaApplyMoveAndPush_at0
    inx
    cpx #$03
    bne MariaApplyMoveAndPush_at1
    TST_KEEP $01, <zPlayerPush
    beq MariaApplyMoveAndPush_at0
    lda <zFieldCA
    sta RichterColumnRow
    ldx #$00
    CALL MariaLiftByColumn
    stz <zFieldCA
MariaApplyMoveAndPush_at0:
    rts

; @original MariaVecWall 6D:A021
; WHAT IT DOES: Goes to MariaWall, her overlay's wall probe. HOW: One jump. Entry, exit: as MariaWall.
MariaVecWall:
.a8
.i8
    JUMP MariaWall

; @original MariaVecFloor 6D:A024
; WHAT IT DOES: Goes to MariaFloor, her overlay's floor probe. HOW: One jump. Entry, exit: as MariaFloor.
MariaVecFloor:
.a8
.i8
    JUMP MariaFloor

; @original MariaClearWork 6D:A16B
; WHAT IT DOES: RichterClearWork in Maria's player overlay (01DD), the same instructions at her address.
; HOW: A jump to RichterClearWork's body (the same on the SNES: both clear the same state).
; Entry, exit: as RichterClearWork.
MariaClearWork:
.a8
.i8
    jmp RichterClearWork

; @original MariaClearKeepPlace 6D:A17A
; WHAT IT DOES: RichterClearKeepPlace in Maria's player overlay (01DD), the same bytes.
; HOW: A jump to RichterClearKeepPlace's body (its call of ClearObject is the kernel's vector in both overlays).
; Entry, exit: as RichterClearKeepPlace.
MariaClearKeepPlace:
.a8
.i8
    jmp RichterClearKeepPlace

; @original MariaStartHitScript 6D:A359
; WHAT IT DOES: RichterStartHitScript in Maria's player overlay (01DD), the same instructions at her address.
; HOW: RichterStartHitScript's body.
; Entry, exit: as RichterStartHitScript.
MariaStartHitScript:
.a8
.i8
    ldx #$07
    JUMP VecStartScriptSlotKind1

; @original MariaStepIndex 6D:A5DC
; WHAT IT DOES: RichterStepIndex in Maria's player overlay (01DD), the same instructions at her address.
; HOW: RichterStepIndex's body.
; Entry, exit: as RichterStepIndex.
MariaStepIndex:
.a8
.i8
    lda OBJ_SUBSTATE
    asl a
    tax
    rts

; @original MariaPadForcesOff 6D:A895
; WHAT IT DOES: Clears the two bytes that force presses onto her pad.
; HOW: STZ of PadForcedPress and PadForcedPressB.
; Entry: any. Exit: every register and flag kept.
MariaPadForcesOff:
.a8
.i8
    stz PadForcedPress
    stz PadForcedPressB
    rts

; @original MariaTurnOnPress 6D:A943
; WHAT IT DOES: A press of the way she faces sets her walking speed; a press of the other way turns her round first,
; counting the turn in zFieldC6.
; HOW: Bits 5 (right) and 7 (left) of zPadPressed by OBJ_FACING_LEFT; the speed from her table (MariaTurnSpeeds). The turn's speed is one 16-bit copy into OBJ_VX, A = its high byte and N Z from it reproduced by xba.
; Entry: nothing. Exit: no press, A the facing, Z set, N clear, V bit 6 of the pad; otherwise A the speed's high
; byte, N and Z from it, Y twice the facing, C clear, V bit 6 of the pad. X kept.
MariaTurnOnPress:
.a8
.i8
    lda OBJ_FACING_LEFT
    bne MariaTurnOnPress_at0
    TST_KEEP $20, <zPadPressed
    bne MariaTurnOnPress_at1
    TST_KEEP $80, <zPadPressed
    bne MariaTurnOnPress_at3
    rts
MariaTurnOnPress_at3:
    inc <zFieldC6
    lda #$01
    sta OBJ_FACING_LEFT
MariaTurnOnPress_at1:
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
    .a16
    lda MariaTurnSpeeds,y
    sta OBJ_VX
    sep #$20
    .a8
    xba
    rts
MariaTurnOnPress_at0:
    TST_KEEP $80, <zPadPressed
    bne MariaTurnOnPress_at1
    TST_KEEP $20, <zPadPressed
    bne MariaTurnOnPress_at2
    rts
MariaTurnOnPress_at2:
    inc <zFieldC6
    stz OBJ_FACING_LEFT
    jmp MariaTurnOnPress_at1

; @original MariaAirTurn 6D:A97F
; WHAT IT DOES: Her turn in the air: in animations $0A and $14 as MariaTurnOnPress; otherwise a press against the way
; she moves turns her and sets her air speed, counting the turn in zFieldC6.
; HOW: OBJ_WORK_A; the sign of OBJ_VX's high byte picks the press looked for; the speed from her table
; (MariaAirTurnSpeeds). OBJ_VX's sign is tested as the word (16-bit load; the next instructions load A); the air turn's speed is one 16-bit copy, A = its high byte reproduced by xba.
; Entry: nothing. Exit: as MariaTurnOnPress in those animations, C set; else no turn, A the facing or 0, N and Z from
; it or the press, C from comparing the animation with $14; a turn, A the speed's high byte, Y twice the facing, C
; clear; V bit 6 of the pad after a press was looked at. X kept.
MariaAirTurn:
.a8
.i8
    lda OBJ_WORK_A
    cmp #$0A
    beq MariaTurnOnPress
    cmp #$14
    beq MariaTurnOnPress
    rep #$20
    .a16
    lda OBJ_VX
    sep #$20
    .a8
    bmi MariaAirTurn_at0
    lda OBJ_FACING_LEFT
    bne MariaAirTurn_at1
    TST_KEEP $80, <zPadPressed
    beq MariaAirTurn_at1
    lda #$01
    sta OBJ_FACING_LEFT
    bra MariaAirTurn_at2
MariaAirTurn_at0:
    lda OBJ_FACING_LEFT
    beq MariaAirTurn_at1
    TST_KEEP $20, <zPadPressed
    beq MariaAirTurn_at1
    stz OBJ_FACING_LEFT
MariaAirTurn_at2:
    inc <zFieldC6
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
    .a16
    lda MariaAirTurnSpeeds,y
    sta OBJ_VX
    sep #$20
    .a8
    xba
MariaAirTurn_at1:
    rts

; @original MariaFallGravity 6D:AA0B
; WHAT IT DOES: RichterFallGravity in Maria's player overlay (01DD): $24 more Y speed a frame, not $38, held at $0700.
; HOW: RichterFallGravity's body with her pull, byte by byte as the original (the carry and V are the add's). OBJ_VY plus $24 is one 16-bit add (C V N identical; A = the high byte and Z reproduced by xba), as RichterFallGravity.
; Entry, exit: as RichterFallGravity.
MariaFallGravity:
.a8
.i8
    rep #$20
    .a16
    clc
    lda OBJ_VY
    adc #$0024
    sta OBJ_VY
    sep #$20
    .a8
    xba
    bmi MariaFallGravity_at0
    cmp #$07
    bcc MariaFallGravity_at0
    stz OBJ_VY
MariaFallGravity_at0:
    rts

; @original MariaOnMarkedFloor 6D:AA26
; WHAT IT DOES: RichterOnMarkedFloor in Maria's player overlay (01DD), the same bytes.
; HOW: RichterOnMarkedFloor's body.
; Entry, exit: as RichterOnMarkedFloor.
MariaOnMarkedFloor:
.a8
.i8
    lda OBJ_Y
    cmp #$10
    bcc MariaOnMarkedFloor_at0
    lda RichterColumnHit
    and #$24
    beq MariaOnMarkedFloor_at0
    and #$20
    bne MariaOnMarkedFloor_at1
    TST_KEEP $10, <zPadHeld
    beq MariaOnMarkedFloor_at0
MariaOnMarkedFloor_at1:
    sec
    rts
MariaOnMarkedFloor_at0:
    clc
    rts

; @original MariaInvincibleTick 6D:BA66
; WHAT IT DOES: RichterInvincibleTick in Maria's player overlay (01DD).
; HOW: The same instructions with her tables of marks and scripts (MariaInvincibleMarks, MariaInvincibleScripts)
; and her script start, MariaStartHitScript. PlayerSlowTimer is cleared as one 16-bit store.
; Entry, exit: as RichterInvincibleTick.
MariaInvincibleTick:
.a8
.i8
    lda PlayerInvincibleTimer
    bne MariaInvincibleTick_at0
    rts
MariaInvincibleTick_at0:
    rep #$20
    .a16
    stz PlayerSlowTimer
    sep #$20
    .a8
    lda #$02
    sta OBJ_WORK_N
    lda <zWaveCounter
    and #$03
    beq MariaInvincibleTick_at1
    rts
MariaInvincibleTick_at1:
    lda #$80
    sta OBJ_ANIM_TIMER
    lda PlayerInvincibleTimer
    cmp #$80
    bne MariaInvincibleTick_at2
    lda #$31
    CALL VecSoundCommand
MariaInvincibleTick_at2:
    cmp #$10
    bne MariaInvincibleTick_at3
    lda #$32
    CALL VecSoundCommand
MariaInvincibleTick_at3:
    dec PlayerInvincibleTimer
    beq MariaInvincibleTick_at4
    ldy #$00
MariaInvincibleTick_at6:
    lda PlayerInvincibleTimer
    cmp MariaInvincibleMarks,y
    beq MariaInvincibleTick_at5
    iny
    cpy #$06
    bne MariaInvincibleTick_at6
    rts
MariaInvincibleTick_at5:
    lda MariaInvincibleScripts,y
    jmp MariaStartHitScript
MariaInvincibleTick_at4:
    lda #$01
    sta OBJ_ANIM_TIMER
    sta OBJ_WORK_N
    rts
