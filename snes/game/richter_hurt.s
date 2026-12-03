; Richter hit: asm/rondo/object/richter_hurt.s converted for the SA-1 (the routines Stage 0 runs, and the
; ones they run on into). Conventions: snes/game/player_input.s's head; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export RichterReplaceSlotsOneTwo, RichterClearSlotKindFour, RichterStateHurt, RichterHurtStart
.export RichterHurtFromStand, RichterHurtKnockUp, RichterHurtInAir, RichterHitSoundAndEffects
.export RichterHitEffects, RichterHurtKnocked, RichterKnockSpeedXFromHit, RichterKnockSpeedX
.export RichterHurtDown, RichterHurtFromCrouch, RichterHurtClimbKindFive, RichterHurtWhileClimbing, RichterHurtKindThree
.export RichterHurtKindFour, RichterHurtThrown, RichterHurtThrownLanded, RichterHurtLandSound, RichterHurtLandOnMarked
.export RichterHurtLandOnMarkedFeet, RichterHurtSlideStart, RichterHurtSlide, RichterHurtToCrouch, RichterHurtResume
.export RichterHurtHoldFrame, RichterHurtDownStep

.import RichterReadColumns, RichterFloorCheck, RichterLandOnFloor, RichterSolidUnderColumn, RichterOnMarkedFloor
.import RichterOnMarkedUnderFeet, RichterDebrisOnMarkedColumns, RichterFallGravity, RichterLandOnColumn
.import RichterPadOverridesOff, RichterStopMoving, RichterStepIndex, RichterStartHitScript
.import VecClearObject, VecSoundCommand
.import RichterKnockSpeedsX

.segment "CODE"
.a8
.i8

; @original RichterReplaceSlotsOneTwo 6D:AEF3
; WHAT IT DOES: Replaces what is in slots 1 and 2 by kind 4 (cleared first), but a whip piece (kind 1 or 2)
; stays (runs on into RichterClearSlotKindFour for slot 2).
; HOW: OBJ_KIND by slot, RichterClearSlotKindFour.
; Entry: nothing. Exit: X 2. Slot 2 kept: A its kind, N, Z and C from comparing it with 1 or 2; else as
; RichterClearSlotKindFour.
RichterReplaceSlotsOneTwo:
.a8
.i8
    ldx #$01
    lda OBJ_KIND,x
    cmp #$01
    beq @slot2
    cmp #$02
    beq @slot2
    jsr RichterClearSlotKindFour
@slot2:
    inx
    lda OBJ_KIND,x
    cmp #$01
    beq ClearSlotKindFourDone
    cmp #$02
    beq ClearSlotKindFourDone

; @original RichterClearSlotKindFour 6D:AF0E
; WHAT IT DOES: Empties a slot and gives it kind 4.
; HOW: VecClearObject, OBJ_KIND.
; Entry: X object. Exit: A 4, N and Z from it. X, Y, C and V kept.
RichterClearSlotKindFour:
.a8
.i8
    CALL VecClearObject
    lda #$04
    sta OBJ_KIND,x
ClearSlotKindFourDone:
    rts

; @original RichterStateHurt 6D:B227
; WHAT IT DOES: State 9, hit: the step's handler. HOW: RichterHurtSteps by the step.
; Entry: Y for the sound driver. Exit: as the handler leaves them.
RichterStateHurt:
.a8
.i8
    CALL RichterStepIndex
    jmp (RichterHurtSteps,x)

; The hit's steps' handlers, as the disc's table at $B22D holds them (gamedata.py checks its words).
RichterHurtSteps:
    .addr RichterHurtStart, NEAR_RichterHurtSlideStart, RichterHurtKnocked

; @original RichterHurtStart 6D:B245
; WHAT IT DOES: A hit's first frame: onto the floor if there is one (or one pixel lower); the forced presses,
; the attack, the hold and the slow timer off; the side he is thrown to (OBJ_WORK_L): hit 6 his facing (and
; the hit made 2), else away from the hitter (OBJ_WORK_O's slot); hits 3 and 4 have their own; else stopped
; and the reaction by the state he was hit in.
; HOW: RichterFloorCheck, RichterLandOnFloor; PlayerSlowTimer cleared as one word; the hitter's X from OBJ_X (one
; word a slot, the slot doubled once; its high byte is tested alone and its low byte compared alone, as the original does,
; so those two accesses stay bytes; OBJ_Y's inc is the low byte only), X the slot again after; RichterHurtByState.
; Entry: X and Y for the sound driver. Exit: as the routine it goes to.
RichterHurtStart:
.a8
.i8
    CALL RichterReadColumns
    CALL RichterFloorCheck
    bcs @floor
    inc OBJ_Y
    CALL RichterReadColumns
    CALL RichterFloorCheck
    bcc @no_floor
@floor:
    CALL RichterLandOnFloor
@no_floor:
    CALL RichterPadOverridesOff
    stz PlayerAttackKind
    stz PlayerHeld
    stz PlayerHeldCount
    rep #$20
.a16
    stz PlayerSlowTimer
    sep #$20
.a8
    stz PlayerJumpKind
    lda OBJ_FACING_LEFT
    sta OBJ_WORK_L
    lda OBJ_HIT_TAKEN
    and #$07
    cmp #$06
    bne @by_hitter
    lda #$02
    sta OBJ_HIT_TAKEN
    bra @kind
@by_hitter:
    stz OBJ_WORK_L
    lda OBJ_WORK_O
    asl a
    tax                         ; the hitter's slot doubled, once
    lda OBJ_X+1,x               ; the hitter's X high byte (a byte test, as the original)
    beq @same_screen
    bpl @hitter_back
    inc OBJ_WORK_L
@hitter_back:
    ldx OBJ_WORK_O
    bra @kind
@same_screen:
    lda OBJ_X,x                 ; the hitter's X low byte
    ldx OBJ_WORK_O
    cmp OBJ_X
    bcs @kind
    inc OBJ_WORK_L
@kind:
    lda OBJ_HIT_TAKEN
    and #$07
    cmp #$03
    bne @not3
    JUMP RichterHurtKindThree
@not3:
    cmp #$04
    bne @not4
    JUMP RichterHurtKindFour
@not4:
    CALL RichterStopMoving
    lda OBJ_WORK_G
    asl a
    tax
    jmp (RichterHurtByState,x)

; The reactions by the state he was hit in, as the disc's table at $B2C1 holds them (gamedata.py checks its
; words).
RichterHurtByState:
    .addr RichterHurtFromStand, RichterHurtFromStand, NEAR_RichterHurtFromCrouch, RichterHurtInAir, RichterHurtInAir
    .addr NEAR_RichterHurtWhileClimbing, NEAR_RichterHurtWhileClimbing, NEAR_RichterHurtWhileClimbing, NEAR_RichterHurtWhileClimbing
    .addr RichterHurtInAir, NEAR_RichterHurtFromCrouch, RichterHurtInAir, RichterHurtInAir

; @original RichterHurtFromStand 6D:B2DB
; WHAT IT DOES: Hit standing: in the whip's swing, knocked up; a light hit (low bits 1) knocks him down;
; else knocked up (runs on into RichterHurtKnockUp).
; HOW: OBJ_WORK_H (the step he was in), OBJ_HIT_TAKEN's low bits.
; Entry: X and Y for the sound driver. Exit: as the routine it goes to, from the last compare.
RichterHurtFromStand:
.a8
.i8
    lda OBJ_WORK_H
    cmp #$01
    beq RichterHurtKnockUp
    lda OBJ_HIT_TAKEN
    and #$03
    cmp #$01
    bne RichterHurtKnockUp
    JUMP RichterHurtDown

; @original RichterHurtKnockUp 6D:B2EB
; WHAT IT DOES: Knocked up: Y speed -$400 (one word), step 2, frame $46, then the hit's sound and effects.
; HOW: RichterHitSoundAndEffects.
; Entry: X and Y for the sound driver. Exit: as RichterHitSoundAndEffects, A $46 where it keeps A.
RichterHurtKnockUp:
.a8
.i8
    rep #$20
.a16
    lda #$FC00
    sta OBJ_VY
    sep #$20
.a8
    lda #$02
    sta OBJ_SUBSTATE
    lda #$46
    sta OBJ_FRAME
    jmp RichterHitSoundAndEffects

; @original RichterHurtInAir 6D:B333
; WHAT IT DOES: Hit in the air: knocked up, at Y speed -$300.
; HOW: RichterHurtKnockUp, then OBJ_VY ($FD00, one word); XBA gives A the high byte and N, Z from it (the flags the original leaves).
; Entry: X and Y for the sound driver. Exit: A $FD, N set, Z clear; X, Y, C and V as RichterHurtKnockUp left
; them.
RichterHurtInAir:
.a8
.i8
    jsr RichterHurtKnockUp
    rep #$20
.a16
    lda #$FD00
    sta OBJ_VY
    sep #$20
.a8
    xba                         ; A the high byte $FD, N set, Z clear, as the original
    rts

; @original RichterHitSoundAndEffects 6D:B383
; WHAT IT DOES: A hit's sound ($62), unless the hit has bit 5 or 6, then its effects (runs on into
; RichterHitEffects).
; HOW: The original's TST #$60 (A kept), VecSoundCommand.
; Entry: X and Y for the sound driver. Exit: as RichterHitEffects, from what VecSoundCommand left when it
; sounded.
RichterHitSoundAndEffects:
.a8
.i8
    TST_KEEP $60, OBJ_HIT_TAKEN
    bne RichterHitEffects
    lda #$62
    CALL VecSoundCommand

; @original RichterHitEffects 6D:B38E
; WHAT IT DOES: A hit's effects by its bits: 4, the whip's pieces in slots 1 and 2 (kind 1) and script $0A;
; 5, held (sound $12, script 1); 6, slowed (sound $24, the slow timer $1FF, script $17); none, the hit
; forgotten.
; HOW: The original's TSTs (A kept), VecClearObject, VecSoundCommand, RichterStartHitScript.
; Entry: X and Y for the sound driver as VecSoundCommand takes them. Exit: no bit: OBJ_HIT_TAKEN 0, Z set, N and
; V bits 7 and 6 of the hit; else as RichterStartHitScript.
RichterHitEffects:
.a8
.i8
    TST_KEEP $10, OBJ_HIT_TAKEN
    bne @pieces
    TST_KEEP $20, OBJ_HIT_TAKEN
    bne @held
    TST_KEEP $40, OBJ_HIT_TAKEN
    bne @slowed
    stz OBJ_HIT_TAKEN
    rts
@pieces:
    ldx #$01
    CALL VecClearObject
    inx
    CALL VecClearObject
    lda #$01
    sta OBJ_KIND+1
    sta OBJ_KIND+2
    lda #$0A
    sta OBJ_ANIM_TIMER+1
    lda #$0A
@script:
    stz OBJ_HIT_TAKEN
    JUMP RichterStartHitScript
@held:
    lda #$12
    CALL VecSoundCommand
    inc PlayerHeld
    lda #$01
    bra @script
@slowed:
    lda #$24
    CALL VecSoundCommand
    rep #$20
.a16
    lda #$01FF
    sta PlayerSlowTimer
    sep #$20
.a8
    lda #$17
    bra @script

; @original RichterHurtKnocked 6D:B4ED
; WHAT IT DOES: Thrown by the hit: the throw's X speed; once falling, lands on a column's floor (held: Y speed
; 2 then the throw's speed again; else at full fall, 7), a marked floor or under his feet, a breakable
; column broken; gravity.
; HOW: RichterKnockSpeedXFromHit, the floor checks; the sign test reads OBJ_VY as a word; the Y speed's high byte alone is stored
; as the original stores it (a byte store, the low byte stays).
; Entry: X and Y for the sound driver. Exit: as the path's last routine.
RichterHurtKnocked:
.a8
.i8
    jsr RichterKnockSpeedXFromHit
    rep #$20
.a16
    lda OBJ_VY
    sep #$20
.a8
    bmi @rising                 ; the sign of OBJ_VY (N from the word's top bit; A and Z are dead here)
    CALL RichterReadColumns
    CALL RichterFloorCheck
    bcc @no_floor
    CALL RichterSolidUnderColumn
    bne @no_floor
    lda PlayerHeld
    bne @held
    lda #$07
    sta OBJ_VY+1
    JUMP RichterLandOnColumn
@no_floor:
    CALL RichterOnMarkedFloor
    bcc @not_marked
    JUMP RichterHurtLandOnMarked
@not_marked:
    CALL RichterOnMarkedUnderFeet
    bcc @not_under
    JUMP RichterHurtLandOnMarkedFeet
@not_under:
    CALL RichterDebrisOnMarkedColumns
@rising:
    JUMP RichterFallGravity
@held:
    lda #$02
    sta OBJ_VY+1
    CALL RichterLandOnColumn
    ; the original runs on here into RichterHurtLandSound, then RichterKnockSpeedXFromHit follows it

; @original RichterHurtLandSound 6D:B52C
; WHAT IT DOES: Slots 1 and 2 to kind 4, then sound $4A.
; HOW: RichterReplaceSlotsOneTwo, then a tail jump to SoundCommand (through its kernel vector).
; Entry: X and Y for the sound driver as SoundCommand takes them (X is 2 by then). Exit: as SoundCommand with $4A, from
; what RichterReplaceSlotsOneTwo left.
RichterHurtLandSound:
.a8
.i8
    jsr RichterReplaceSlotsOneTwo
    lda #$4A
    JUMP VecSoundCommand

; @original RichterKnockSpeedXFromHit 6D:B562
; WHAT IT DOES: The throw's X speed by the side the hit throws him (runs on into RichterKnockSpeedX).
; HOW: OBJ_WORK_L.
; Entry: nothing. Exit: as RichterKnockSpeedX.
RichterKnockSpeedXFromHit:
.a8
.i8
    lda OBJ_WORK_L

; @original RichterKnockSpeedX 6D:B565
; WHAT IT DOES: A throw's X speed by side.
; HOW: RichterKnockSpeedsX into OBJ_VX as one word; its high byte into A (XBA).
; Entry: A 0 or 1. Exit: A the speed's high byte, N and Z from it; Y twice the entry; C bit 7 of the entry. X and
; V kept.
RichterKnockSpeedX:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda RichterKnockSpeedsX,y
    sta OBJ_VX
    sep #$20
.a8
    xba
    rts

; ---- the routines the first conversion did not reach: the rest of the hit's reactions, the throws, the slide and the landings ----
; @disc bytes RichterHurtFromAirStates 6D:B428 13
; @disc bytes RichterThrowSpeedsX 6D:B435 4
; @disc bytes RichterThrownLandSpeedsX 6D:B4C1 4
; @disc bytes RichterHurtResumeFrames 6D:B5D5 2
; @disc bytes RichterClimbStepsHurtAsStanding 6D:B37D 6

; @original RichterHurtDown 6D:B302
; WHAT IT DOES: Puts him down: step 6 with animation $1E, then the hit's sound and effects.
; HOW: RichterSetAnimation; a tail jump to RichterHitSoundAndEffects.
; Entry: X and Y for the sound driver. Exit: as RichterHitSoundAndEffects, from what RichterSetAnimation left.
RichterHurtDown:
.a8
.i8
    lda #$06
    sta OBJ_SUBSTATE
    lda #$1E
    CALL RichterSetAnimation
    jmp RichterHitSoundAndEffects

; @original RichterHurtFromCrouch 6D:B30F
; WHAT IT DOES: A hit while crouched: knocked up unless at step 0; otherwise a slide, step $0B when the hit's low bits
; are 1, else step 1, with frame $72 for 8 frames; then the hit's sound and effects.
; HOW: A branch to RichterHurtKnockUp; OBJ_WORK_I; a tail jump to RichterHitSoundAndEffects.
; Entry: X and Y for the sound driver. Exit: as RichterHurtKnockUp, or as RichterHitSoundAndEffects with A 8 where it
; keeps A.
RichterHurtFromCrouch:
.a8
.i8
    lda OBJ_WORK_H
    beq @step_zero
    jmp RichterHurtKnockUp
@step_zero:
    lda OBJ_HIT_TAKEN
    and #$03
    cmp #$01
    bne @other
    lda #$0B
    bra @set
@other:
    lda #$01
@set:
    sta OBJ_SUBSTATE
    lda #$72
    sta OBJ_FRAME
    lda #$08
    sta OBJ_WORK_I
    jmp RichterHitSoundAndEffects

; @original RichterHurtClimbKindFive 6D:B341
; WHAT IT DOES: A hit of kind 5 while climbing: nudged off by the second table for states 5 and 7, the first for 6
; and 8; knocked up at Y speed $FB00.
; HOW: TST of bit 0 of OBJ_WORK_G (the state he was hit in; A is loaded next, so BIT with 1 in A); RichterNudgeB or
; RichterNudgeA; RichterHurtKnockUp; OBJ_VY ($FB00) one word, XBA gives A its high byte and N, Z from it.
; Entry: Y for the sound driver. Exit: A $FB, N set, Z clear; X, Y, C and V as RichterHurtKnockUp left them.
RichterHurtClimbKindFive:
.a8
.i8
    lda #$01
    bit OBJ_WORK_G
    bne @odd
    CALL RichterNudgeB
    bra @knock
@odd:
    CALL RichterNudgeA
@knock:
    jsr RichterHurtKnockUp
    rep #$20
.a16
    lda #$FB00
    sta OBJ_VY
    sep #$20
.a8
    xba                         ; A the high byte $FB, N set, Z clear, as the original
    rts

; @original RichterHurtWhileClimbing 6D:B35D
; WHAT IT DOES: A hit in states 5 to 8: kind 5 as RichterHurtClimbKindFive; at steps 2 to 4 of the state as a hit
; while standing; otherwise held for $20 frames at step 3, then the hit's sound and effects.
; HOW: RichterClimbStepsHurtAsStanding by OBJ_WORK_H (the step he was in); branches to RichterHurtClimbKindFive and
; RichterHitSoundAndEffects, a jump to RichterHurtFromStand.
; Entry: X and Y for the sound driver. Exit: as the routine it goes to; held, A 3 where RichterHitSoundAndEffects
; keeps A, Y the step.
RichterHurtWhileClimbing:
.a8
.i8
    lda OBJ_HIT_TAKEN
    and #$07
    cmp #$05
    bne @not_five
    jmp RichterHurtClimbKindFive
@not_five:
    ldy OBJ_WORK_H
    lda RichterClimbStepsHurtAsStanding,y
    beq @held
    jmp RichterHurtFromStand
@held:
    lda #$20
    sta OBJ_WORK_I
    lda #$03
    sta OBJ_SUBSTATE
    jmp RichterHitSoundAndEffects

; @original RichterHurtKindThree 6D:B3E1
; WHAT IT DOES: A hit of kind 3 throws him: up at $FE50 if he was in the air, else lifted three pixels and up at
; $FC50; across at $FD80 or $0280 by OBJ_WORK_L; step 7.
; HOW: RichterHurtFromAirStates by OBJ_WORK_G (the state he was hit in; 1 for states 3, 4, 11 and 12);
; OBJ_VY and OBJ_VX stored as words;
; RichterLiftThree; RichterThrowSpeedsX; RichterSetAnimation $1F, SoundCommand $63, a tail jump to RichterHitEffects.
; Entry: Y for the sound driver. Exit: as RichterHitEffects.
RichterHurtKindThree:
.a8
.i8
    ldx OBJ_WORK_G
    lda RichterHurtFromAirStates,x
    beq @grounded
    rep #$20
.a16
    lda #$FE50
    sta OBJ_VY
    sep #$20
.a8
    bra @across
@grounded:
    CALL RichterLiftThree
    rep #$20
.a16
    lda #$FC50
    sta OBJ_VY
    sep #$20
.a8
@across:
    lda OBJ_WORK_L
    asl a
    tay
    rep #$20
.a16
    lda RichterThrowSpeedsX,y
    sta OBJ_VX
    sep #$20
.a8
    lda #$07
RichterHurtKindThree_at2:
    sta OBJ_SUBSTATE
    lda #$1F
    CALL RichterSetAnimation
    stz PlayerMayLeaveTop
    lda #$63
    CALL VecSoundCommand
    jmp RichterHitEffects

; @original RichterHurtKindFour 6D:B439
; WHAT IT DOES: A hit of kind 4 throws him: up at $F980, lifted three pixels, right at $0380; step 9.
; HOW: OBJ_VY and OBJ_VX stored as words; RichterLiftThree, then RichterHurtKindThree's end (its label _at2, the original's $B413).
; Entry: Y for the sound driver. Exit: as RichterHitEffects.
RichterHurtKindFour:
.a8
.i8
    ldx OBJ_WORK_G
    rep #$20
.a16
    lda #$F980
    sta OBJ_VY
    sep #$20
.a8
    CALL RichterLiftThree
    rep #$20
.a16
    lda #$0380
    sta OBJ_VX
    sep #$20
.a8
    lda #$09
    bra RichterHurtKindThree_at2

; @original RichterHurtThrown 6D:B457
; WHAT IT DOES: The throw's steps 7 and 9: falls with gravity and the animation until he lands on a floor on the first
; screen row while falling, its column answering 0; then he stands on it, slots 1 and 2 go to kind 4, and the next
; step starts with animation $20 (and sound 2) if the animation had stopped, else $21; its X speed by OBJ_WORK_L, or
; right from step $0A.
; HOW: OBJ_VY read as a word for its sign and cleared as a word, OBJ_VX stored as one word with XBA giving the high byte's A, N, Z;
; OBJ_Y's high byte is tested alone and its low byte alone takes the row (as the original).
; RichterReadColumns, RichterFloorCheck, RichterSolidUnderColumn, RichterColumnRow; RichterDebrisOnMarkedColumns
; while in the air; RichterFallGravity, a tail jump to RichterAnimationTick; RichterThrownLandSpeedsX.
; Entry: X and Y for the sound driver. Exit: in the air, as RichterAnimationTick. Landed, A the speed's high byte, N and
; Z from it, Y twice the index, C bit 7 of the index; X 2; V as RichterSetAnimation left it.
RichterHurtThrown:
.a8
.i8
    CALL RichterReadColumns
    lda OBJ_Y+1
    bne @fall
    rep #$20
.a16
    lda OBJ_VY
    sep #$20
.a8
    bmi @fall                   ; the sign of OBJ_VY (A and Z are dead here)
    CALL RichterFloorCheck
    bcc @debris
    CALL RichterSolidUnderColumn
    bne @debris
    lda OBJ_Y
    sec
    sbc RichterColumnRow,x
    sta OBJ_Y
    rep #$20
.a16
    stz OBJ_VY
    sep #$20
.a8
    jsr RichterReplaceSlotsOneTwo
    lda OBJ_HURT_TIMER
    cmp #$FF
    bne @rolling
    lda #$02
    CALL VecSoundCommand
    lda #$20
    bra @animate
@debris:
    CALL RichterDebrisOnMarkedColumns
@fall:
    CALL RichterFallGravity
    JUMP RichterAnimationTick
@rolling:
    lda #$21
@animate:
    CALL RichterSetAnimation
    inc OBJ_SUBSTATE
    lda OBJ_SUBSTATE
    cmp #$0A
    beq @right
    bra @by_side
@right:
    lda #$01
    bra @speed
@by_side:
    lda OBJ_WORK_L
@speed:
    asl a
    tay
    rep #$20
.a16
    lda RichterThrownLandSpeedsX,y
    sta OBJ_VX
    sep #$20
.a8
    xba                         ; A the speed's high byte, N and Z from it, as the original
    rts

; @original RichterHurtThrownLanded 6D:B4C5
; WHAT IT DOES: The throw's steps 8 and $0A: slots 1 and 2 to kind 4 every eighth frame; while a floor is under him or
; a pixel below, stands on it and, once the animation ends, crouches; with no floor goes back a step.
; HOW: TST of zWaveCounter's low three bits (BIT with 7 in A; A and the flags are dead after the branch);
; RichterReplaceSlotsOneTwo; the floor checks twice; RichterLandOnFloor, RichterAnimationWait, a tail jump to
; RichterHurtToCrouch.
; Entry: nothing. Exit: back a step, N and Z from the step. Landed, as RichterAnimationWait, or as RichterHurtToCrouch.
RichterHurtThrownLanded:
.a8
.i8
    lda #$07
    bit <zWaveCounter
    bne @checks
    jsr RichterReplaceSlotsOneTwo
@checks:
    CALL RichterReadColumns
    CALL RichterFloorCheck
    bcs @floor
    inc OBJ_Y
    CALL RichterReadColumns
    CALL RichterFloorCheck
    bcc @none
@floor:
    CALL RichterLandOnFloor
    CALL RichterAnimationRunning       ; the original's RichterAnimationWait drops this routine's return address unless the animation ended
    beq :+
    rts
:
    jmp RichterHurtToCrouch
@none:
    dec OBJ_SUBSTATE
    rts

; @original RichterHurtLandOnMarked 6D:B534
; WHAT IT DOES: The knock lands on a marked floor: held, Y speed $0200 and the landing's sound twice; else full fall
; speed and as RichterLandOnMarked.
; HOW: PlayerHeld; a jump to RichterLandOnMarked; the held end is RichterHurtLandOnMarkedFeet's (its label _at0).
; Entry: X and Y for the sound driver. Exit: as RichterLandOnMarked, or as RichterHurtLandSound.
RichterHurtLandOnMarked:
.a8
.i8
    lda PlayerHeld
    beq @full
    jmp RichterHurtLandOnMarkedFeet_at0
@full:
    lda #$07
    sta OBJ_VY+1
    JUMP RichterLandOnMarked

; @original RichterHurtLandOnMarkedFeet 6D:B541
; WHAT IT DOES: As RichterHurtLandOnMarked for marked ground under his feet: held, Y speed $0200 and the landing's sound
; twice; else full fall speed and as RichterLandOnMarkedFeet.
; HOW: PlayerHeld; a jump to RichterLandOnMarkedFeet.
; Entry: X and Y for the sound driver. Exit: as RichterLandOnMarkedFeet, or as RichterHurtLandSound.
RichterHurtLandOnMarkedFeet:
.a8
.i8
    lda PlayerHeld
    beq @full
    jmp RichterHurtLandOnMarkedFeet_at1
@full:
    lda #$07
    sta OBJ_VY+1
    JUMP RichterLandOnMarkedFeet
RichterHurtLandOnMarkedFeet_at0:
    lda #$02
    sta OBJ_VY+1
    jsr RichterHurtLandSound
    jmp RichterHurtLandSound
RichterHurtLandOnMarkedFeet_at1:
    lda #$02
    sta OBJ_VY+1
    jsr RichterHurtLandSound
    jmp RichterHurtLandSound

; @original RichterHurtSlideStart 6D:B574
; WHAT IT DOES: The slide's first step: the knock speed, then as RichterHurtSlide.
; HOW: RichterKnockSpeedXFromHit, then runs on into RichterHurtSlide.
; Entry: nothing. Exit: as RichterHurtSlide.
RichterHurtSlideStart:
.a8
.i8
    jsr RichterKnockSpeedXFromHit

; @original RichterHurtSlide 6D:B576
; WHAT IT DOES: The slide's step: falls if no floor is under him or a pixel below; else stands on it and, when
; OBJ_WORK_I runs out, crouches.
; HOW: RichterFloorCheck, again after RichterReadColumns a pixel lower; a tail jump to RichterToFall;
; RichterLandOnFloor; a branch to RichterHurtToCrouch.
; Entry: nothing. Exit: as RichterToFall; counting, N and Z from the count; as RichterHurtToCrouch.
RichterHurtSlide:
.a8
.i8
    CALL RichterFloorCheck
    bcs @floor
    inc OBJ_Y
    CALL RichterReadColumns
    CALL RichterFloorCheck
    bcs @floor
    JUMP RichterToFall
@floor:
    CALL RichterLandOnFloor
    dec OBJ_WORK_I
    beq RichterHurtToCrouch
    rts

; @original RichterHurtToCrouch 6D:B592
; WHAT IT DOES: Ends a reaction in a crouch: the crouched frame, the animation stopped, no speed, state 2 at step 0.
; HOW: OBJ_FRAME $0E, OBJ_HURT_TIMER $FF, RichterStopMoving, OBJ_STATE and OBJ_SUBSTATE.
; Entry: nothing. Exit: A 0, N clear, Z set. X, Y, C and V kept.
RichterHurtToCrouch:
.a8
.i8
    lda #$0E
    sta OBJ_FRAME
    lda #$FF
    sta OBJ_HURT_TIMER
    CALL RichterStopMoving
    lda #$02
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    rts

; @original RichterHurtResume 6D:B5AE
; WHAT IT DOES: The reaction's step 3: shows the hurt frame for the state he was hit in, and when OBJ_WORK_I runs out
; gives back that state and its step; with step 1 given back it ends as RichterEndItemCrash.
; HOW: The frame from RichterHurtResumeFrames by (the state less 5) / 2; a tail jump to RichterEndItemCrash.
; Entry: nothing. Exit: X the frame's index; V from the subtract. Still counting: A the frame, N and Z from the count,
; C bit 0 of the state less 5. Given back: A the step, N, Z and C from comparing it with 1; step 1, then as
; RichterEndItemCrash. Y kept but there.
RichterHurtResume:
.a8
.i8
    lda OBJ_WORK_G
    sec
    sbc #$05
    lsr a
    tax
    lda RichterHurtResumeFrames,x
    sta OBJ_FRAME
    dec OBJ_WORK_I
    bne @done
    lda OBJ_WORK_G
    sta OBJ_STATE
    lda OBJ_WORK_H
    sta OBJ_SUBSTATE
    cmp #$01
    bne @done
    JUMP RichterEndItemCrash
@done:
    rts

; @original RichterHurtHoldFrame 6D:B5D7
; WHAT IT DOES: Runs the animation's time but keeps the frame he shows; stands him when it ends.
; HOW: OBJ_FRAME pushed around RichterAnimationTick; OBJ_HURT_TIMER against $FF; a tail jump to RichterStand.
; Entry: nothing. Exit: running, A the timer, N, Z and C from comparing it with $FF; ended, as RichterStand.
RichterHurtHoldFrame:
.a8
.i8
    lda OBJ_FRAME
    pha
    CALL RichterAnimationTick
    pla
    sta OBJ_FRAME
    lda OBJ_HURT_TIMER
    cmp #$FF
    beq @ended
    rts
@ended:
    JUMP RichterStand

; @original RichterHurtDownStep 6D:B5ED
; WHAT IT DOES: The step he is down in (6): falls if no floor is under him or a pixel below; else stands on it; with
; PlayerHeld set holds the frame as RichterHurtHoldFrame, else runs the animation and stands him when it ends.
; HOW: RichterFloorCheck twice, RichterToFall, RichterLandOnFloor; RichterAnimationRunning and a tail jump to
; RichterStand.
; Entry: nothing. Exit: as the routine it goes to; running, as RichterAnimationRunning.
RichterHurtDownStep:
.a8
.i8
    CALL RichterFloorCheck
    bcs @floor
    inc OBJ_Y
    CALL RichterReadColumns
    CALL RichterFloorCheck
    bcs @floor
    JUMP RichterToFall
@floor:
    CALL RichterLandOnFloor
    lda PlayerHeld
    bne RichterHurtHoldFrame
    CALL RichterAnimationRunning
    beq @ended
    rts
@ended:
    JUMP RichterStand
