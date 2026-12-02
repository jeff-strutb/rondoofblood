; Richter in the air and landing: asm/rondo/object/richter_fall.s converted for the SA-1 (the routines Stage 0
; runs, and the ones they run on into). Conventions: snes/game/player_input.s's head; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export RichterAirStep1, RichterAirTurnStill, RichterAirTurnSpeed, RichterAirTurnFacingLeft, RichterAirControl
.export RichterOnMarkedUnderFeet, RichterStateAir, RichterAirStep0, RichterLandOnColumn, RichterLand
.export RichterAirAttack, RichterLandHard, RichterLandAttacking, RichterStateLandCrouch
.export RichterDebrisOnMarkedColumns

.import RichterReadColumns, RichterFloorCheck, RichterSolidUnderColumn, RichterLiftByColumn, RichterReadUnderFeet
.import RichterHasNoFooting, RichterLandOnFloor, RichterLedgeCheck, RichterOnMarkedFloor, RichterFallGravity
.import RichterAnimationWait, RichterAnimationTick, RichterAnimationRunning, RichterSetAnimation
.import RichterNoteItemPress, RichterUseItem, RichterStepIndex, RichterPadOverridesOff, RichterStand
.import RichterStopMoving, RichterStopX, RichterAttackWithAnimation, RichterStartHitScript, RichterToFall
.import RichterReplaceSlotsOneTwo, RichterKnockSpeedX
.import VecSoundCommand, VecClearObject
.import RichterLandOnMarked, RichterLandOnMarkedFeet, RichterKnockBack, RichterAirStep2, RichterAirStep3
.import RichterStartDebrisBurst
.import RichterAirTurnSpeeds, RichterAirAttackAnimations, RichterLandAttackAnimations

.segment "CODE"
.a8
.i8

; @original RichterAirStep1 6D:AA56
; WHAT IT DOES: The whip's swing in the air: steered in the first three steps unless turned already; once
; falling, lands on a column's floor (not a slope), a marked floor or what is under his feet, and breaks a
; marked column; gravity; at the swing's end, frame $12 and step 0.
; HOW: RichterAirControl, the floor checks, RichterFallGravity, RichterAnimationWait.
; Entry: X and Y for the sound driver. Exit: as the path's last routine; ended, A $12, N and Z from it.
; @proof free-dropped A N Z: on a frame RichterAnimationWait ends, the original leaves in A the high byte of
; an address of its own code (the return address it dropped). Reached only through RichterStateFrame's table,
; whose one caller, RichterFrame, loads A at once after (RichterCheckTurnWindow starts with a load);
; RichterFrame's own proof compares its A.
RichterAirStep1:
    lda <zFieldC6
    bne @steered
    lda OBJ_ANIMATION_AT
    cmp #$03
    bcs @steered
    jsr RichterAirControl
@steered:
    lda OBJ_VY+1
    bmi @rising
    jsr RichterReadColumns
    jsr RichterFloorCheck
    bcc @no_floor
    jsr RichterSolidUnderColumn
    bne @no_floor
    jmp RichterLandOnColumn
@no_floor:
    jsr RichterOnMarkedFloor
    bcc @not_marked
    jmp RichterLandOnMarked
@not_marked:
    jsr RichterOnMarkedUnderFeet
    bcc @not_under
    jmp RichterLandOnMarkedFeet
@not_under:
    jsr RichterDebrisOnMarkedColumns
@rising:
    jsr RichterFallGravity
    jsr RichterAnimationWait
    stz PlayerAttackKind
    lda #$12
    sta OBJ_FRAME
    stz OBJ_SUBSTATE
    rts

; @original RichterAirTurnStill 6D:AB08
; WHAT IT DOES: Steering with no X speed: facing right, right held moves him; left held turns him left and
; moves him (runs on into RichterAirTurnSpeed); facing left, RichterAirTurnFacingLeft.
; HOW: Bits 5 and 7 of zPadHeld (the original's TST, A kept).
; Entry: nothing. Exit: as RichterAirTurnFacingLeft.
RichterAirTurnStill:
    lda OBJ_FACING_LEFT
    bne RichterAirTurnFacingLeft
    TST_KEEP $20, <zPadHeld
    bne RichterAirTurnSpeed
    TST_KEEP $80, <zPadHeld
    bne @turn
    rts
@turn:
    inc <zFieldC6
    lda #$01
    sta OBJ_FACING_LEFT

; @original RichterAirTurnSpeed 6D:AB1F
; WHAT IT DOES: The X speed of a turn in the air the way he faces; none while attacking (step 1).
; HOW: RichterAirTurnSpeeds by facing into OBJ_VX as one word; its high byte into A (XBA).
; Entry: nothing. Exit: attacking, A 1, N, Z and C from comparing the step with 1; else A the speed's high
; byte, N and Z from it, Y twice the facing, C the facing's bit 7.
RichterAirTurnSpeed:
    lda OBJ_SUBSTATE
    cmp #$01
    beq @done
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
.a16
    lda RichterAirTurnSpeeds,y
    sta OBJ_VX
    sep #$20
.a8
    xba
@done:
    rts

; @original RichterAirTurnFacingLeft 6D:AB38
; WHAT IT DOES: Steering with no X speed facing left: left held moves him; right held turns him right and
; moves him.
; HOW: Bits 7 and 5 of zPadHeld (the original's TST, A kept).
; Entry: nothing. Exit: neither held, Z set, N and V bits 7 and 6 of zPadHeld; else as RichterAirTurnSpeed.
RichterAirTurnFacingLeft:
    TST_KEEP $80, <zPadHeld
    bne RichterAirTurnSpeed
    TST_KEEP $20, <zPadHeld
    bne @turn
    rts
@turn:
    inc <zFieldC6
    stz OBJ_FACING_LEFT
    jmp RichterAirTurnSpeed

; @original RichterAirControl 6D:AB4B
; WHAT IT DOES: Steering in the air: with no X speed, RichterAirTurnStill; moving, the way opposite his
; facing turns him to face the way he moves (once a jump), and with jump held his speed is the turn's.
; HOW: OBJ_VX as one quantity (zero test of both bytes, sign of the high); bits 7, 5 and 0 of zPadHeld (the
; original's TST, A kept).
; Entry: nothing. Exit: as the path it took; N, Z and V from the last TST where it ends on one.
RichterAirControl:
    lda OBJ_VX+1
    ora OBJ_VX
    beq RichterAirTurnStill
    lda OBJ_VX+1
    bmi @moving_left
    lda OBJ_FACING_LEFT
    beq @check_left
    rts
@check_left:
    TST_KEEP $80, <zPadHeld
    bne @turn_left
    rts
@turn_left:
    lda #$01
    sta OBJ_FACING_LEFT
    bra @turned
@moving_left:
    lda OBJ_FACING_LEFT
    bne @check_right
    rts
@check_right:
    TST_KEEP $20, <zPadHeld
    bne @turn_right
    rts
@turn_right:
    stz OBJ_FACING_LEFT
@turned:
    inc <zFieldC6
    TST_KEEP $01, <zPadHeld
    bne @speed
    rts
@speed:
    jmp RichterAirTurnSpeed

; @original RichterOnMarkedUnderFeet 6D:ABA4
; WHAT IT DOES: Whether what is under his feet is marked, as RichterOnMarkedFloor for column 0's terrain.
; HOW: RichterReadUnderFeet; the original branches into RichterOnMarkedFloor's two ends, which are its own two
; ends here (SEC or CLC, then RTS).
; Entry: nothing. Exit: C set if marked; A, N, Z and V as RichterOnMarkedFloor leaves them, from the read.
RichterOnMarkedUnderFeet:
    lda OBJ_Y
    cmp #$10
    bcc @no
    jsr RichterReadUnderFeet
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

; @original RichterStateAir 6D:ABBD
; WHAT IT DOES: States 3, 11 and 12, in the air: the step's handler. HOW: RichterAirSteps by the step.
; Entry: Y for the sound driver. Exit: as the handler leaves them.
; @proof free-dropped A N Z: on a frame RichterAnimationWait ends, the original leaves in A the high byte of
; an address of its own code (the return address it dropped). Reached only through RichterStateFrame's table,
; whose one caller, RichterFrame, loads A at once after (RichterCheckTurnWindow starts with a load);
; RichterFrame's own proof compares its A.
RichterStateAir:
    jsr RichterStepIndex
    jmp (RichterAirSteps,x)

; The air steps' handlers, as the disc's table at $ABC3 holds them (gamedata.py checks its words).
RichterAirSteps:
    .addr RichterAirStep0, RichterAirStep1, RichterAirStep2, RichterAirStep3

; @original RichterAirStep0 6D:ABE6
; WHAT IT DOES: Jumping or falling: early in a straight jump (or one forward the way he faces), a new jump
; press back-flips; steered unless turned already; once falling, the landings; gravity; the animation; an
; item press noted, and an attack in the air.
; HOW: PlayerJumpKind, OBJ_VX's high byte, the floor checks, RichterFallGravity, RichterAnimationTick,
; RichterNoteItemPress, RichterUseItem.
; Entry: X the step's offset (0); X and Y for the sound driver. Exit: as the path's last routine.
RichterAirStep0:
    lda PlayerJumpKind
    bne @steer
    lda OBJ_VX+1
    beq @early
    lsr a
    ror a
    eor OBJ_FACING_LEFT
    and #$01
    beq @steer
@early:
    lda OBJ_ANIMATION_AT
    cmp #$02
    bcs @steer
    dec a
    beq @flip_check
    lda OBJ_HURT_TIMER,x
    cmp #$08
    bcs @steer
@flip_check:
    lda <zPadPressed
    and #$01
    beq @steer
    jmp RichterKnockBack
@steer:
    lda <zFieldC6
    bne @steered
    jsr RichterAirControl
@steered:
    lda OBJ_VY+1
    bmi @rising
    jsr RichterReadColumns
    jsr RichterFloorCheck
    bcc @no_floor
    jsr RichterSolidUnderColumn
    bne @no_floor
    jmp RichterLandOnColumn
@no_floor:
    jsr RichterOnMarkedFloor
    bcc @not_marked
    jmp RichterLandOnMarked
@not_marked:
    jsr RichterOnMarkedUnderFeet
    bcc @not_under
    jmp RichterLandOnMarkedFeet
@not_under:
    jsr RichterDebrisOnMarkedColumns
@rising:
    jsr RichterFallGravity
    jsr RichterAnimationTick
    jsr RichterNoteItemPress
    jsr RichterUseItem
    bcs RichterAirAttack
    rts

; @original RichterLandOnColumn 6D:AC51
; WHAT IT DOES: Lands on a column's floor: lifted onto it, the whip's strike forgotten (runs on into
; RichterLand).
; HOW: RichterLiftByColumn.
; Entry: X the column; Y for the sound driver. Exit: as RichterLand.
RichterLandOnColumn:
    jsr RichterLiftByColumn
    stz PlayerWhipStruck

; @original RichterLand 6D:AC57
; WHAT IT DOES: Lands: falling at full speed (7) lands hard; attacking, the landing attack; a forward jump
; stands; a back-flip lands hard; else stands.
; HOW: OBJ_VY's high byte, OBJ_SUBSTATE, PlayerJumpKind's sign and value.
; Entry: X and Y for the sound driver. Exit: as the routine it goes to.
RichterLand:
    lda OBJ_VY+1
    cmp #$07
    beq RichterLandHard
    lda OBJ_SUBSTATE
    cmp #$01
    bne @not_attacking
    jmp RichterLandAttacking
@not_attacking:
    lda PlayerJumpKind
    bpl @not_forward
    jmp RichterStand
@not_forward:
    bne RichterLandHard
    jmp RichterStand

; @original RichterAirAttack 6D:AC75
; WHAT IT DOES: An attack in the air: the air attack's animation by PlayerAttackKind.
; HOW: RichterAirAttackAnimations, RichterAttackWithAnimation.
; Entry: nothing. Exit: as RichterAttackWithAnimation.
RichterAirAttack:
    jsr RichterPadOverridesOff
    ldx PlayerAttackKind
    lda RichterAirAttackAnimations,x
    jmp RichterAttackWithAnimation

; @original RichterLandHard 6D:AC85
; WHAT IT DOES: A hard landing: the items in slots 1 and 2 replaced; attacking, the landing attack; else
; sound 2, the landing crouch (state $0A, animation 7) and, after a back-flip with no push, the knock-back's
; X speed; landing from the swing in the air, the crouching swing goes on (state 2, pad forced to down for
; $10 frames).
; HOW: RichterReplaceSlotsOneTwo, VecSoundCommand, RichterSetAnimation, RichterAnimationRunning; bit 0 of
; zPlayerPush (the original's TST: A kept for RichterStopMoving's exit).
; Entry: X and Y for the sound driver. Exit: as the last routine it calls; the crouch, A $40, N and Z from it.
RichterLandHard:
    jsr RichterPadOverridesOff
    jsr RichterReplaceSlotsOneTwo
    lda PlayerAttackKind
    bne RichterLandAttacking
    lda #$02
    jsr VecSoundCommand
    lda OBJ_SUBSTATE
    cmp #$01
    beq @from_swing
@crouch:
    lda #$0A
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    lda #$07
    jsr RichterSetAnimation
    lda PlayerJumpKind
    stz PlayerJumpKind
    and #$01
    bne @flipped
    jmp RichterStopMoving
@flipped:
    TST_KEEP $01, <zPlayerPush
    beq @knock
    jmp RichterStopMoving
@knock:
    stz OBJ_VY
    stz OBJ_VY+1
    lda OBJ_FACING_LEFT
    jmp RichterKnockSpeedX
@from_swing:
    lda #$06
    sta OBJ_ANIMATION
    jsr RichterAnimationRunning
    beq @crouch
    lda #$02
    sta OBJ_STATE
    jsr RichterStopMoving
    lda #$10
    sta OBJ_WORK_E
    lda #$40
    sta OBJ_WORK_F
    rts

; @original RichterLandAttacking 6D:ACE9
; WHAT IT DOES: Lands attacking: state 0 with the landing attack's animation; at its end, stands; meanwhile
; stopped.
; HOW: RichterLandAttackAnimations by PlayerAttackKind, RichterAnimationRunning.
; Entry: nothing. Exit: as RichterAnimationRunning, X the attack kind; ended, as RichterStand.
RichterLandAttacking:
    jsr RichterPadOverridesOff
    stz PlayerJumpKind
    lda #$00
    sta OBJ_STATE
    ldx PlayerAttackKind
    lda RichterLandAttackAnimations,x
    sta OBJ_ANIMATION
    jsr RichterAnimationRunning
    bne @running
    jmp RichterStand
@running:
    jmp RichterStopMoving

; @original RichterStateLandCrouch 6D:AE5E
; WHAT IT DOES: State $0A, the landing crouch: falls with no footing (OBJ_WORK_D $FF); on the floor, stopped
; at a ledge; at the animation's end, crouched (state 2, step 0).
; HOW: RichterHasNoFooting, RichterLedgeCheck, RichterAnimationWait.
; Entry: nothing. Exit: fell, A $FF, N set, Z clear, the rest as RichterToFall. Waiting, as
; RichterAnimationWait. Crouched, A 0, Z set.
; @proof free-dropped A N Z: on a frame RichterAnimationWait ends, the original leaves in A the high byte of
; an address of its own code (the return address it dropped). Reached only through RichterStateFrame's table,
; whose one caller, RichterFrame, loads A at once after (RichterCheckTurnWindow starts with a load);
; RichterFrame's own proof compares its A.
RichterStateLandCrouch:
    jsr RichterReadColumns
    jsr RichterHasNoFooting
    bcs @fall
    jsr RichterLandOnFloor
    jsr RichterLedgeCheck
    bcc @no_ledge
    jsr RichterStopX
@no_ledge:
    jsr RichterAnimationWait
    jsr RichterStopX
    lda #$02
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    rts
@fall:
    jsr RichterToFall
    lda #$FF
    sta OBJ_WORK_D
    rts

; @original RichterDebrisOnMarkedColumns 6D:AE8B
; WHAT IT DOES: A breakable column under him (bit 3 in the first three columns): sound $23, the whip pieces
; in slots 1 and 2 (kind 1) cleared with script 8 each, and a burst of debris 16 below his feet.
; HOW: RichterColumnHit, VecSoundCommand, VecClearObject, RichterStartHitScript, RichterStartDebrisBurst
; with OBJ_Y moved for it and put back.
; Entry: X and Y for the sound driver. Exit: no bit 3: A 0, N clear, Z set; X, Y, C and V kept.
RichterDebrisOnMarkedColumns:
    lda RichterColumnHit
    ora RichterColumnHit+1
    ora RichterColumnHit+2
    and #$08
    bne @burst
    rts
@burst:
    lda #$23
    jsr VecSoundCommand
    ldx #$02
@slot:
    lda OBJ_KIND,x
    dec a
    bne @next
    jsr VecClearObject
    lda #$08
    jsr RichterStartHitScript
@next:
    dex
    bne @slot
    lda OBJ_Y
    pha
    clc
    adc #$10
    sta OBJ_Y
    lda OBJ_Y+1
    pha
    adc #$00
    sta OBJ_Y+1
    CLA_KEEP
    jsr RichterStartDebrisBurst
    pla
    sta OBJ_Y+1
    pla
    sta OBJ_Y
    rts
