; Richter hit: asm/rondo/object/richter_hurt.s converted for the SA-1 (the routines Stage 0 runs, and the
; ones they run on into). Conventions: snes/game/player_input.s's head; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export RichterReplaceSlotsOneTwo, RichterClearSlotKindFour, RichterStateHurt, RichterHurtStart
.export RichterHurtFromStand, RichterHurtKnockUp, RichterHurtInAir, RichterHitSoundAndEffects
.export RichterHitEffects, RichterHurtKnocked, RichterKnockSpeedXFromHit, RichterKnockSpeedX

.import RichterReadColumns, RichterFloorCheck, RichterLandOnFloor, RichterSolidUnderColumn, RichterOnMarkedFloor
.import RichterOnMarkedUnderFeet, RichterDebrisOnMarkedColumns, RichterFallGravity, RichterLandOnColumn
.import RichterPadOverridesOff, RichterStopMoving, RichterStepIndex, RichterStartHitScript
.import VecClearObject, VecSoundCommand
.import RichterHurtDown, RichterHurtFromCrouch, RichterHurtWhileClimbing, RichterHurtKindThree
.import RichterHurtKindFour, RichterHurtSlideStart, RichterHurtLandOnMarked, RichterHurtLandOnMarkedFeet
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
    jsr VecClearObject
    lda #$04
    sta OBJ_KIND,x
ClearSlotKindFourDone:
    rts

; @original RichterStateHurt 6D:B227
; WHAT IT DOES: State 9, hit: the step's handler. HOW: RichterHurtSteps by the step.
; Entry: Y for the sound driver. Exit: as the handler leaves them.
RichterStateHurt:
    jsr RichterStepIndex
    jmp (RichterHurtSteps,x)

; The hit's steps' handlers, as the disc's table at $B22D holds them (gamedata.py checks its words).
RichterHurtSteps:
    .addr RichterHurtStart, RichterHurtSlideStart, RichterHurtKnocked

; @original RichterHurtStart 6D:B245
; WHAT IT DOES: A hit's first frame: onto the floor if there is one (or one pixel lower); the forced presses,
; the attack, the hold and the slow timer off; the side he is thrown to (OBJ_WORK_L): hit 6 his facing (and
; the hit made 2), else away from the hitter (OBJ_WORK_O's slot); hits 3 and 4 have their own; else stopped
; and the reaction by the state he was hit in.
; HOW: RichterFloorCheck, RichterLandOnFloor; the hitter's X from OBJ_X (one word a slot: the slot doubled
; reaches it, and X is the slot again after, as the original leaves it); RichterHurtByState.
; Entry: X and Y for the sound driver. Exit: as the routine it goes to.
RichterHurtStart:
    jsr RichterReadColumns
    jsr RichterFloorCheck
    bcs @floor
    inc OBJ_Y
    jsr RichterReadColumns
    jsr RichterFloorCheck
    bcc @no_floor
@floor:
    jsr RichterLandOnFloor
@no_floor:
    jsr RichterPadOverridesOff
    stz PlayerAttackKind
    stz PlayerHeld
    stz PlayerHeldCount
    stz PlayerSlowTimer
    stz PlayerSlowTimer+1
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
    tax
    lda OBJ_X+1,x               ; the hitter's X high byte
    php
    ldx OBJ_WORK_O
    plp
    beq @same_screen
    bpl @kind
    inc OBJ_WORK_L
    bra @kind
@same_screen:
    lda OBJ_WORK_O
    asl a
    tax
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
    jmp RichterHurtKindThree
@not3:
    cmp #$04
    bne @not4
    jmp RichterHurtKindFour
@not4:
    jsr RichterStopMoving
    lda OBJ_WORK_G
    asl a
    tax
    jmp (RichterHurtByState,x)

; The reactions by the state he was hit in, as the disc's table at $B2C1 holds them (gamedata.py checks its
; words).
RichterHurtByState:
    .addr RichterHurtFromStand, RichterHurtFromStand, RichterHurtFromCrouch, RichterHurtInAir, RichterHurtInAir
    .addr RichterHurtWhileClimbing, RichterHurtWhileClimbing, RichterHurtWhileClimbing, RichterHurtWhileClimbing
    .addr RichterHurtInAir, RichterHurtFromCrouch, RichterHurtInAir, RichterHurtInAir

; @original RichterHurtFromStand 6D:B2DB
; WHAT IT DOES: Hit standing: in the whip's swing, knocked up; a light hit (low bits 1) knocks him down;
; else knocked up (runs on into RichterHurtKnockUp).
; HOW: OBJ_WORK_H (the step he was in), OBJ_HIT_TAKEN's low bits.
; Entry: X and Y for the sound driver. Exit: as the routine it goes to, from the last compare.
RichterHurtFromStand:
    lda OBJ_WORK_H
    cmp #$01
    beq RichterHurtKnockUp
    lda OBJ_HIT_TAKEN
    and #$03
    cmp #$01
    bne RichterHurtKnockUp
    jmp RichterHurtDown

; @original RichterHurtKnockUp 6D:B2EB
; WHAT IT DOES: Knocked up: Y speed -$400 (one word), step 2, frame $46, then the hit's sound and effects.
; HOW: RichterHitSoundAndEffects.
; Entry: X and Y for the sound driver. Exit: as RichterHitSoundAndEffects, A $46 where it keeps A.
RichterHurtKnockUp:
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
; HOW: RichterHurtKnockUp, then OBJ_VY's two bytes as the original stores them.
; Entry: X and Y for the sound driver. Exit: A $FD, N set, Z clear; X, Y, C and V as RichterHurtKnockUp left
; them.
RichterHurtInAir:
    jsr RichterHurtKnockUp
    stz OBJ_VY
    lda #$FD
    sta OBJ_VY+1
    rts

; @original RichterHitSoundAndEffects 6D:B383
; WHAT IT DOES: A hit's sound ($62), unless the hit has bit 5 or 6, then its effects (runs on into
; RichterHitEffects).
; HOW: The original's TST #$60 (A kept), VecSoundCommand.
; Entry: X and Y for the sound driver. Exit: as RichterHitEffects, from what VecSoundCommand left when it
; sounded.
RichterHitSoundAndEffects:
    TST_KEEP $60, OBJ_HIT_TAKEN
    bne RichterHitEffects
    lda #$62
    jsr VecSoundCommand

; @original RichterHitEffects 6D:B38E
; WHAT IT DOES: A hit's effects by its bits: 4, the whip's pieces in slots 1 and 2 (kind 1) and script $0A;
; 5, held (sound $12, script 1); 6, slowed (sound $24, the slow timer $1FF, script $17); none, the hit
; forgotten.
; HOW: The original's TSTs (A kept), VecClearObject, VecSoundCommand, RichterStartHitScript.
; Entry: X and Y for the sound driver as VecSoundCommand takes them. Exit: no bit: OBJ_HIT_TAKEN 0, Z set, N and
; V bits 7 and 6 of the hit; else as RichterStartHitScript.
RichterHitEffects:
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
    jsr VecClearObject
    inx
    jsr VecClearObject
    lda #$01
    sta OBJ_KIND+1
    sta OBJ_KIND+2
    lda #$0A
    sta OBJ_ANIM_TIMER+1
    lda #$0A
@script:
    stz OBJ_HIT_TAKEN
    jmp RichterStartHitScript
@held:
    lda #$12
    jsr VecSoundCommand
    inc PlayerHeld
    lda #$01
    bra @script
@slowed:
    lda #$24
    jsr VecSoundCommand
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
; HOW: RichterKnockSpeedXFromHit, the floor checks; the Y speed's high byte stored as the original stores it.
; Entry: X and Y for the sound driver. Exit: as the path's last routine.
RichterHurtKnocked:
    jsr RichterKnockSpeedXFromHit
    lda OBJ_VY+1
    bmi @rising
    jsr RichterReadColumns
    jsr RichterFloorCheck
    bcc @no_floor
    jsr RichterSolidUnderColumn
    bne @no_floor
    lda PlayerHeld
    bne @held
    lda #$07
    sta OBJ_VY+1
    jmp RichterLandOnColumn
@no_floor:
    jsr RichterOnMarkedFloor
    bcc @not_marked
    jmp RichterHurtLandOnMarked
@not_marked:
    jsr RichterOnMarkedUnderFeet
    bcc @not_under
    jmp RichterHurtLandOnMarkedFeet
@not_under:
    jsr RichterDebrisOnMarkedColumns
@rising:
    jmp RichterFallGravity
@held:
    lda #$02
    sta OBJ_VY+1
    jsr RichterLandOnColumn
    ; runs on into RichterKnockSpeedXFromHit

; @original RichterKnockSpeedXFromHit 6D:B562
; WHAT IT DOES: The throw's X speed by the side the hit throws him (runs on into RichterKnockSpeedX).
; HOW: OBJ_WORK_L.
; Entry: nothing. Exit: as RichterKnockSpeedX.
RichterKnockSpeedXFromHit:
    lda OBJ_WORK_L

; @original RichterKnockSpeedX 6D:B565
; WHAT IT DOES: A throw's X speed by side.
; HOW: RichterKnockSpeedsX into OBJ_VX as one word; its high byte into A (XBA).
; Entry: A 0 or 1. Exit: A the speed's high byte, N and Z from it; Y twice the entry; C bit 7 of the entry. X and
; V kept.
RichterKnockSpeedX:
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
