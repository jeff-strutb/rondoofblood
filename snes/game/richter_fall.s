; Richter in the air and landing: asm/rondo/object/richter_fall.s converted for the SA-1 (the routines Stage 0
; runs, and the ones they run on into). Conventions: snes/game/player_input.s's head; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export RichterAirStep1, RichterAirTurnStill, RichterAirTurnSpeed, RichterAirTurnFacingLeft, RichterAirControl
.export RichterOnMarkedUnderFeet, RichterStateAir, RichterAirStep0, RichterLandOnColumn, RichterLand
.export RichterAirAttack, RichterLandHard, RichterLandAttacking, RichterStateLandCrouch
.export RichterDebrisOnMarkedColumns
.export RichterStateFall, RichterFallAttacking, RichterDownOnFirstColumnFloor, RichterAirStep2, RichterAirStep3
.export RichterLandOnMarkedFeet, RichterLandOnMarked

.import RichterReadColumns, RichterFloorCheck, RichterSolidUnderColumn, RichterLiftByColumn, RichterReadUnderFeet
.import RichterHasNoFooting, RichterLandOnFloor, RichterLedgeCheck, RichterOnMarkedFloor, RichterFallGravity
.import RichterAnimationWait, RichterAnimationTick, RichterAnimationRunning, RichterSetAnimation
.import RichterNoteItemPress, RichterUseItem, RichterStepIndex, RichterPadOverridesOff, RichterStand
.import RichterStopMoving, RichterStopX, RichterAttackWithAnimation, RichterStartHitScript, RichterToFall
.import RichterReplaceSlotsOneTwo, RichterKnockSpeedX
.import VecSoundCommand, VecClearObject
.import RichterKnockBack
.import RichterStartDebrisBurst
.import RichterAirTurnSpeeds, RichterAirAttackAnimations, RichterLandAttackAnimations

.segment "CODE"
.a8
.i8

; @original RichterAirStep1 6D:AA56
; WHAT IT DOES: The whip's swing in the air: steered in the first three steps unless turned already; once
; falling, lands on a column's floor (not a slope), a marked floor or what is under his feet, and breaks a
; marked column; gravity; at the swing's end, frame $12 and step 0.
; HOW: RichterAirControl, the floor checks, RichterFallGravity, RichterAnimationWait. OBJ_VY's sign is tested as the word (16-bit load; the gravity and floor calls after it read neither A nor Z).
; Entry: X and Y for the sound driver. Exit: as the path's last routine; ended, A $12, N and Z from it.
; @proof free-dropped A N Z: on a frame RichterAnimationWait ends, the original leaves in A the high byte of
; an address of its own code (the return address it dropped). Reached only through RichterStateFrame's table,
; whose one caller, RichterFrame, loads A at once after (RichterCheckTurnWindow starts with a load);
; RichterFrame's own proof compares its A.
RichterAirStep1:
.a8
.i8
    lda <zFieldC6
    bne @steered
    lda OBJ_ANIMATION_AT
    cmp #$03
    bcs @steered
    jsr RichterAirControl
@steered:
    rep #$20
    .a16
    lda OBJ_VY
    sep #$20
    .a8
    bmi @rising
    CALL RichterReadColumns
    CALL RichterFloorCheck
    bcc @no_floor
    CALL RichterSolidUnderColumn
    bne @no_floor
    jmp RichterLandOnColumn
@no_floor:
    CALL RichterOnMarkedFloor
    bcc @not_marked
    JUMP RichterLandOnMarked
@not_marked:
    jsr RichterOnMarkedUnderFeet
    bcc @not_under
    JUMP RichterLandOnMarkedFeet
@not_under:
    jsr RichterDebrisOnMarkedColumns
@rising:
    CALL RichterFallGravity
    CALL RichterAnimationRunning       ; the original's RichterAnimationWait drops this routine's return address unless the animation ended
    beq :+
    rts
:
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
.a8
.i8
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
.a8
.i8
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
.a8
.i8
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
; original's TST, A kept). OBJ_VX is tested as the word (16-bit load: Z of both bytes, N the sign); the next instructions load A.
; Entry: nothing. Exit: as the path it took; N, Z and V from the last TST where it ends on one.
RichterAirControl:
.a8
.i8
    rep #$20
    .a16
    lda OBJ_VX
    sep #$20
    .a8
    beq RichterAirTurnStill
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
.a8
.i8
    lda OBJ_Y
    cmp #$10
    bcc @no
    CALL RichterReadUnderFeet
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
.a8
.i8
    CALL RichterStepIndex
    jmp (RichterAirSteps,x)

; The air steps' handlers, as the disc's table at $ABC3 holds them (gamedata.py checks its words).
RichterAirSteps:
    .addr RichterAirStep0, RichterAirStep1, NEAR_RichterAirStep2, NEAR_RichterAirStep3

; @original RichterAirStep0 6D:ABE6
; WHAT IT DOES: Jumping or falling: early in a straight jump (or one forward the way he faces), a new jump
; press back-flips; steered unless turned already; once falling, the landings; gravity; the animation; an
; item press noted, and an attack in the air.
; HOW: PlayerJumpKind, OBJ_VX's high byte, the floor checks, RichterFallGravity, RichterAnimationTick,
; RichterNoteItemPress, RichterUseItem. OBJ_VY's sign is tested as the word (16-bit load; the calls after it read neither A nor Z).
; Entry: X the step's offset (0); X and Y for the sound driver. Exit: as the path's last routine.
RichterAirStep0:
.a8
.i8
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
    JUMP RichterKnockBack
@steer:
    lda <zFieldC6
    bne @steered
    jsr RichterAirControl
@steered:
    rep #$20
    .a16
    lda OBJ_VY
    sep #$20
    .a8
    bmi @rising
    CALL RichterReadColumns
    CALL RichterFloorCheck
    bcc @no_floor
    CALL RichterSolidUnderColumn
    bne @no_floor
    jmp RichterLandOnColumn
@no_floor:
    CALL RichterOnMarkedFloor
    bcc @not_marked
    JUMP RichterLandOnMarked
@not_marked:
    jsr RichterOnMarkedUnderFeet
    bcc @not_under
    JUMP RichterLandOnMarkedFeet
@not_under:
    jsr RichterDebrisOnMarkedColumns
@rising:
    CALL RichterFallGravity
    CALL RichterAnimationTick
    CALL RichterNoteItemPress
    CALL RichterUseItem
    bcs RichterAirAttack
    rts

; @original RichterLandOnColumn 6D:AC51
; WHAT IT DOES: Lands on a column's floor: lifted onto it, the whip's strike forgotten (runs on into
; RichterLand).
; HOW: RichterLiftByColumn.
; Entry: X the column; Y for the sound driver. Exit: as RichterLand.
RichterLandOnColumn:
.a8
.i8
    CALL RichterLiftByColumn
    stz PlayerWhipStruck

; @original RichterLand 6D:AC57
; WHAT IT DOES: Lands: falling at full speed (7) lands hard; attacking, the landing attack; a forward jump
; stands; a back-flip lands hard; else stands.
; HOW: OBJ_VY's high byte, OBJ_SUBSTATE, PlayerJumpKind's sign and value.
; Entry: X and Y for the sound driver. Exit: as the routine it goes to.
RichterLand:
.a8
.i8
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
    JUMP RichterStand
@not_forward:
    bne RichterLandHard
    JUMP RichterStand

; @original RichterAirAttack 6D:AC75
; WHAT IT DOES: An attack in the air: the air attack's animation by PlayerAttackKind.
; HOW: RichterAirAttackAnimations, RichterAttackWithAnimation.
; Entry: nothing. Exit: as RichterAttackWithAnimation.
RichterAirAttack:
.a8
.i8
    CALL RichterPadOverridesOff
    ldx PlayerAttackKind
    lda RichterAirAttackAnimations,x
    JUMP RichterAttackWithAnimation

; @original RichterLandHard 6D:AC85
; WHAT IT DOES: A hard landing: the items in slots 1 and 2 replaced; attacking, the landing attack; else
; sound 2, the landing crouch (state $0A, animation 7) and, after a back-flip with no push, the knock-back's
; X speed; landing from the swing in the air, the crouching swing goes on (state 2, pad forced to down for
; $10 frames).
; HOW: RichterReplaceSlotsOneTwo, VecSoundCommand, RichterSetAnimation, RichterAnimationRunning; bit 0 of
; zPlayerPush (the original's TST: A kept for RichterStopMoving's exit). OBJ_VY is cleared as one 16-bit store.
; Entry: X and Y for the sound driver. Exit: as the last routine it calls; the crouch, A $40, N and Z from it.
RichterLandHard:
.a8
.i8
    CALL RichterPadOverridesOff
    CALL RichterReplaceSlotsOneTwo
    lda PlayerAttackKind
    bne RichterLandAttacking
    lda #$02
    CALL VecSoundCommand
    lda OBJ_SUBSTATE
    cmp #$01
    beq @from_swing
@crouch:
    lda #$0A
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    lda #$07
    CALL RichterSetAnimation
    lda PlayerJumpKind
    stz PlayerJumpKind
    and #$01
    bne @flipped
    JUMP RichterStopMoving
@flipped:
    TST_KEEP $01, <zPlayerPush
    beq @knock
    JUMP RichterStopMoving
@knock:
    rep #$20
    .a16
    stz OBJ_VY
    sep #$20
    .a8
    lda OBJ_FACING_LEFT
    JUMP RichterKnockSpeedX
@from_swing:
    lda #$06
    sta OBJ_ANIMATION
    CALL RichterAnimationRunning
    beq @crouch
    lda #$02
    sta OBJ_STATE
    CALL RichterStopMoving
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
.a8
.i8
    CALL RichterPadOverridesOff
    stz PlayerJumpKind
    lda #$00
    sta OBJ_STATE
    ldx PlayerAttackKind
    lda RichterLandAttackAnimations,x
    sta OBJ_ANIMATION
    CALL RichterAnimationRunning
    bne @running
    JUMP RichterStand
@running:
    JUMP RichterStopMoving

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
.a8
.i8
    CALL RichterReadColumns
    CALL RichterHasNoFooting
    bcs @fall
    CALL RichterLandOnFloor
    CALL RichterLedgeCheck
    bcc @no_ledge
    CALL RichterStopX
@no_ledge:
    CALL RichterAnimationRunning       ; the original's RichterAnimationWait drops this routine's return address unless the animation ended
    beq :+
    rts
:
    CALL RichterStopX
    lda #$02
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    rts
@fall:
    CALL RichterToFall
    lda #$FF
    sta OBJ_WORK_D
    rts

; @original RichterDebrisOnMarkedColumns 6D:AE8B
; WHAT IT DOES: A breakable column under him (bit 3 in the first three columns): sound $23, the whip pieces
; in slots 1 and 2 (kind 1) cleared with script 8 each, and a burst of debris 16 below his feet.
; HOW: RichterColumnHit, VecSoundCommand, VecClearObject, RichterStartHitScript, RichterStartDebrisBurst
; with OBJ_Y moved for it and put back. OBJ_Y is saved, raised by $10 and put back as one 16-bit word.
; Entry: X and Y for the sound driver. Exit: no bit 3: A 0, N clear, Z set; X, Y, C and V kept.
RichterDebrisOnMarkedColumns:
.a8
.i8
    lda RichterColumnHit
    ora RichterColumnHit+1
    ora RichterColumnHit+2
    and #$08
    bne @burst
    rts
@burst:
    lda #$23
    CALL VecSoundCommand
    ldx #$02
@slot:
    lda OBJ_KIND,x
    dec a
    bne @next
    CALL VecClearObject
    lda #$08
    CALL RichterStartHitScript
@next:
    dex
    bne @slot
    rep #$20
    .a16
    lda OBJ_Y
    pha
    clc
    adc #$0010
    sta OBJ_Y
    sep #$20
    .a8
    CLA_KEEP
    CALL RichterStartDebrisBurst
    rep #$20
    .a16
    pla
    sta OBJ_Y
    sep #$20
    .a8
    rts

; ---- the routines the first conversion did not reach: the fall, the swing's fall, the air's steps 2 and 3, the landings on a marked floor ----
; @disc bytes RichterFallDriftSpeeds 6D:AA0D 4
; @disc bytes RichterAirStep3Frames 6D:AAFD 2
; @disc bytes RichterAirStep3Animations 6D:AAFF 9
; @disc bytes RichterClimbLandAttackAnimations 6D:AD0C 8
; @disc bytes RichterClimbLandStates 6D:AE42 4
; @disc bytes RichterClimbLandFrames 6D:AE46 4
; @disc bytes RichterClimbLandAnimations 6D:AE4A 4
; @disc bytes RichterClimbLandStepsRight 6D:AE4E 8
; @disc bytes RichterClimbLandStepsLeft 6D:AE56 8

; @original RichterStateFall 6D:A963
; WHAT IT DOES: State 4, falling: lands on a floor whose column answers 0; once OBJ_WORK_D (the drift delay) runs
; out drifts by facing; debris on marked columns; lands on a marked floor or marked ground; gravity at $48 a frame
; to $0700; at step 0 the item may be used (an attack in the air), at step 1 (attacking) the attack runs to its
; end, frame $12, step 0.
; HOW: The landing check; RichterFallDriftSpeeds; RichterDebrisOnMarkedColumns; RichterOnMarkedFloor and
; RichterOnMarkedUnderFeet; RichterNoteItemPress, RichterUseItem, RichterAirAttack; RichterAnimationWait. The drift speed is one 16-bit copy into OBJ_VX; gravity is one 16-bit add of $0048 to OBJ_VY (C V N identical; A = the high byte and Z reproduced by xba for the sign and the compare with 7).
; Entry: X and Y for the sound driver. Exit: as the path's last routine; attack ended, A 0, Z set.
; @proof free-dropped A N Z: on a frame RichterAnimationWait ends, the original leaves in A the high byte of
; an address of its own code (the return address it dropped).
RichterStateFall:
.a8
.i8
    CALL RichterReadColumns
    CALL RichterFloorCheck
    bcc @aloft
    CALL RichterSolidUnderColumn
    bne @aloft
    jmp RichterLandOnColumn
@aloft:
    lda OBJ_WORK_D
    beq @debris
    dec OBJ_WORK_D
    bne @debris
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
    .a16
    lda RichterFallDriftSpeeds,y
    sta OBJ_VX
    sep #$20
    .a8
@debris:
    jsr RichterDebrisOnMarkedColumns
    CALL RichterOnMarkedFloor
    bcc @not_marked
    jmp RichterLandOnMarked
@not_marked:
    jsr RichterOnMarkedUnderFeet
    bcc @gravity
    jmp RichterLandOnMarkedFeet
@gravity:
    rep #$20
    .a16
    clc
    lda OBJ_VY
    adc #$0048
    sta OBJ_VY
    sep #$20
    .a8
    xba
    bmi @step
    cmp #$07
    bcc @step
    stz OBJ_VY
@step:
    lda OBJ_SUBSTATE
    cmp #$00
    bne @attacking
    CALL RichterNoteItemPress
    CALL RichterUseItem
    bcc @done
    jmp RichterAirAttack
@done:
    rts
@attacking:
    CALL RichterAnimationRunning       ; the original's RichterAnimationWait drops this routine's return address unless the animation ended
    beq :+
    rts
:
    lda #$12
    sta OBJ_FRAME
    stz OBJ_SUBSTATE
    stz PlayerAttackKind
    rts

; @original RichterFallAttacking 6D:A9DD
; WHAT IT DOES: The floor goes from under an attack: the attack's animation in the air, then, while that runs, a
; fall at step 1 with Y speed $0300 and the drift after 4 frames; once it has ended, an ordinary fall.
; HOW: RichterPadOverridesOff; RichterAirAttackAnimations by PlayerAttackKind into OBJ_ANIMATION;
; RichterAnimationRunning; tail jumps to RichterToFall and RichterStopX. OBJ_VY = $0300 is one 16-bit store.
; Entry: nothing. Exit: falling attacking, A 4, N and Z from it, X the attack kind; Y and C as
; RichterAnimationRunning. Ended, as RichterToFall.
RichterFallAttacking:
.a8
.i8
    CALL RichterPadOverridesOff
    ldx PlayerAttackKind
    lda RichterAirAttackAnimations,x
    sta OBJ_ANIMATION
    CALL RichterAnimationRunning
    bne @falling
    JUMP RichterToFall
@falling:
    lda #$04
    sta OBJ_STATE
    lda #$01
    sta OBJ_SUBSTATE
    rep #$20
    .a16
    lda #$0300
    sta OBJ_VY
    sep #$20
    .a8
    lda #$04
    sta OBJ_WORK_D
    JUMP RichterStopX

; @original RichterDownOnFirstColumnFloor 6D:AA11
; WHAT IT DOES: Says whether, with down held and not rising, the columns read have a floor at the first column that
; answers 0. Nothing is known to reach it.
; HOW: TST of zPadHeld (TST_KEEP); RichterReadColumns, RichterFloorCheck, RichterSolidUnderColumn; the column in X. OBJ_VY's sign is tested as the word, A = its high byte and N Z from it reproduced by xba.
; Entry: nothing. Exit: C the answer; A, X, Y, N, Z and V as the last test left them.
RichterDownOnFirstColumnFloor:
.a8
.i8
    TST_KEEP $10, <zPadHeld
    beq @no
    rep #$20
    .a16
    lda OBJ_VY
    sep #$20
    .a8
    xba
    bmi @no
    CALL RichterReadColumns
    CALL RichterFloorCheck
    bcc @no
    CALL RichterSolidUnderColumn
    bne @no
    txa
    bne @no
    sec
    rts
@no:
    clc
    rts

; @original RichterAirStep2 6D:AA9E
; WHAT IT DOES: The air's step 2: falls with gravity until the animation ends; then script $0C, the animation
; timer $40, no speed, and step 3.
; HOW: RichterFallGravity, RichterAnimationWait, RichterStartHitScript, RichterStopMoving.
; Entry: nothing. Exit: waiting, as RichterAnimationWait; else N and Z from the step, A and Y $0C, X 7, C and V as
; the script left them.
; @proof free-dropped A N Z: as RichterAirStep1 (the dropped return address).
RichterAirStep2:
.a8
.i8
    CALL RichterFallGravity
    CALL RichterAnimationRunning       ; the original's RichterAnimationWait drops this routine's return address unless the animation ended
    beq :+
    rts
:
    lda #$0C
    CALL RichterStartHitScript
    lda #$40
    sta OBJ_HURT_TIMER
    CALL RichterStopMoving
    inc OBJ_SUBSTATE
    rts

; @original RichterAirStep3 6D:AAB5
; WHAT IT DOES: The air's step 3: shows one of two frames by bit 1 of the animation timer and counts it down; at
; its end script 9, OBJ_ANIM_TIMER 1 ($28 unless slot 5 holds kind $11), the item's first use set, the item's
; animation, step 0 (1 when slot 5 holds kind $0D), and the hitbox on.
; HOW: RichterAirStep3Frames; RichterStartHitScript, RichterSetAnimation by RichterAirStep3Animations.
; Entry: nothing. Exit: counting, A the frame, N and Z from the count, Y the frame's index, C bit 0 of the timer.
; Ended, A slot 5's kind, N, Z and C from comparing it with $0D, or N and Z from the step; X and Y as
; RichterSetAnimation left them.
RichterAirStep3:
.a8
.i8
    lda OBJ_HURT_TIMER
    lsr a
    and #$01
    tay
    lda RichterAirStep3Frames,y
    sta OBJ_FRAME
    dec OBJ_HURT_TIMER
    bne @done
    lda #$09
    CALL RichterStartHitScript
    lda #$01
    sta OBJ_ANIM_TIMER
    lda OBJ_KIND+5
    cmp #$11
    beq @item
    lda #$28
    sta OBJ_ANIM_TIMER
@item:
    lda #$01
    sta PlayerItemFirstUse
    ldy <zField93
    lda RichterAirStep3Animations,y
    CALL RichterSetAnimation
    stz OBJ_SUBSTATE
    lda #$01
    sta OBJ_HITBOX_ON
    lda OBJ_KIND+5
    cmp #$0D
    bne @done
    inc OBJ_SUBSTATE
@done:
    rts

; @original RichterLandOnMarkedFeet 6D:AD14
; WHAT IT DOES: Lands on the mark under his feet: his Y set 8 below where the read met it, then as
; RichterLandOnMarked from its sound on.
; HOW: zTemp02, the read's row; a branch into RichterLandOnMarked at its label _at0.
; Entry: X and Y for the sound driver. Exit: as RichterLandOnMarked.
RichterLandOnMarkedFeet:
.a8
.i8
    lda OBJ_Y
    clc
    adc #$08
    sec
    sbc <zTemp02
    sta OBJ_Y
    bra RichterLandOnMarked_at0

; @original RichterLandOnMarked 6D:AD22
; WHAT IT DOES: Lands on a marked floor: stands on it (the first column's row), sounds the landing when knocked back
; or at full fall speed (and forces the pad for 6 frames), lets him go above the map, stops him; then a mark below
; him a step to either side puts him on the climb that way, at its tile's edge, going on with the attack if he was
; attacking; otherwise an ordinary landing.
; HOW: RichterColumnRow; RichterReplaceSlotsOneTwo and SoundCommand 2; RichterReadBelow at his X plus and less 8,
; and $0E and $1E below; RichterMoveStopped by RichterClimbLandStepsRight or Left; the RichterClimbLand tables; jumps
; to RichterLand.
; Entry: X and Y for the sound driver. Exit: as RichterLand, or the climb's last store, or as RichterAnimationTick
; when attacking.
RichterLandOnMarked:
.a8
.i8
    lda OBJ_Y
    sec
    sbc RichterColumnRow
    sta OBJ_Y
RichterLandOnMarked_at0:
    lda PlayerJumpKind
    and #$01
    bne @sound
    lda OBJ_VY+1
    cmp #$07
    bne @stop
@sound:
    CALL RichterReplaceSlotsOneTwo
    lda #$02
    CALL VecSoundCommand
    lda #$06
    sta OBJ_WORK_E
    stz OBJ_WORK_F
@stop:
    stz PlayerJumpKind
    lda #$01
    sta PlayerMayLeaveTop
    stz PlayerJumpKind
    stz PlayerClimbLandFacing
    CALL RichterStopMoving
    stz OBJ_X_FRAC
    stz OBJ_Y_FRAC
    lda OBJ_X
    clc
    adc #$08
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$0E
    CALL RichterReadBelow
    and #$04
    beq @left_side
@right_mark:
    lda PlayerClimbLandFacing
    beq @right_climb
    jmp RichterLand
@right_climb:
    lda OBJ_SUBSTATE
    cmp #$01
    beq @right_attacking
    ldx RichterColumnX
    lda RichterClimbLandStepsRight,x
    CALL RichterMoveStopped
@climb_state:
    lda RichterClimbLandFrames,x
    sta OBJ_FRAME
    lda RichterClimbLandStates,x
    sta OBJ_STATE
    lda RichterClimbLandAnimations,x
    sta OBJ_ANIMATION
    rts
@left_side:
    lda OBJ_X
    clc
    adc #$F8
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$0E
    CALL RichterReadBelow
    and #$04
    bne @left_mark
    lda OBJ_FACING_LEFT
    sta PlayerClimbLandFacing
    lda OBJ_X
    clc
    adc #$F8
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$1E
    CALL RichterReadBelow
    and #$04
    bne @right_mark
    lda OBJ_FACING_LEFT
    eor #$01
    beq @left_mark
    jmp RichterLand
@left_mark:
    lda OBJ_SUBSTATE
    cmp #$01
    beq @left_attacking
    ldx RichterColumnX
    lda RichterClimbLandStepsLeft,x
    CALL RichterMoveStopped
    inx
    inx
    bra @climb_state
@right_attacking:
    ldx RichterColumnX
    lda RichterClimbLandStepsRight,x
    clc
    adc OBJ_X
    sta OBJ_X
    ldx OBJ_FACING_LEFT
@attack_state:
    lda RichterClimbLandStates,x
    sta OBJ_STATE
    sec
    sbc #$05
    lsr a
    sta <zTemp00
    lda PlayerAttackKind
    asl a
    clc
    adc <zTemp00
    tax
    lda RichterClimbLandAttackAnimations,x
    sta OBJ_ANIMATION
    JUMP RichterAnimationTick
@left_attacking:
    ldx RichterColumnX
    lda RichterClimbLandStepsLeft,x
    clc
    adc OBJ_X
    sta OBJ_X
    ldx OBJ_FACING_LEFT
    inx
    inx
    bra @attack_state
