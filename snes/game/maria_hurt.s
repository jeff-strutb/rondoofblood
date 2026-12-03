; Maria hurt: asm/rondo/object/maria_hurt.s converted for the SA-1 (29 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are two bytes a slot: slot 0's are at NAME, NAME+1 (a 16-bit access reads
; both, a byte access one), the others by the slot doubled in Y.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export MariaStateHurt, MariaHurtSide, MariaHurtStart, MariaHurtFromItem4
.export MariaHurtFromSequence, MariaHurtFromStand, MariaHurtKnockUp, MariaHurtDown
.export MariaHurtFromCrouch, MariaHurtInAir, MariaHurtClimbKindFive, MariaHurtWhileClimbing
.export MariaHitSoundAndEffects, MariaHitEffects, MariaHurtKindThree, MariaHurtKindFour
.export MariaHurtThrown, MariaHurtThrownLanded, MariaHurtKnocked, MariaHurtLandOnMarked
.export MariaHurtLandOnMarkedFeet, MariaHurtHeldLanding, MariaHurtHeldLandingFeet, MariaKnockSpeedX
.export MariaHurtSlideStart, MariaHurtSlide, MariaHurtResume, MariaHurtHoldFrame
.export MariaHurtDownStep

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc code MariaHurtSteps 6D:B28E 12
; @disc code MariaHurtByState 6D:B33C 18
; @disc bytes MariaHurtThrowKinds 6D:B4B3 18
; @disc bytes MariaThrowSpeedsX 6D:B4C4 4
; @disc bytes MariaThrownLandSpeedsX 6D:B56A 4
; @disc bytes MariaKnockSpeeds 6D:B653 4

; @original MariaStateHurt 6D:B288
; WHAT IT DOES: State 9, the hit's reaction: the step's handler from MariaHurtSteps.
; HOW: MariaStepIndex, then the JMP (table,X).
; Entry: nothing. Exit: nothing its caller reads.
MariaStateHurt:
.a8
.i8
    CALL MariaStepIndex
    jmp (MariaHurtSteps,x)

; @original MariaHurtSide 6D:B2A6
; WHAT IT DOES: Says which way the hit knocks her (OBJ_KNOCK_RIGHT): a spike (kind 6, made kind 2) the way she faces;
; kind 4 to the right; else away from the object that hit her (OBJ_HIT_BY_SLOT) by its X; and OBJ_KNOCK_FORWARD 1 when
; that is the way she faces.
; HOW: The kind in bits 0 to 2 of OBJ_HIT_TAKEN; the hitter's X high byte's sign, or its X low against hers. The other object's X halves are tested one at a time (byte data), the slot doubled in Y.
; Entry: nothing. Exit: nothing its callers read (each loads A or calls next).
MariaHurtSide:
.a8
.i8
    lda OBJ_FACING_LEFT
    sta OBJ_WORK_L
    lda OBJ_HIT_TAKEN
    and #$07
    cmp #$06
    bne MariaHurtSide_at0
    lda #$02
    sta OBJ_HIT_TAKEN
    bra MariaHurtSide_at1
MariaHurtSide_at0:
    stz OBJ_WORK_L
    lda OBJ_HIT_TAKEN
    and #$07
    cmp #$04
    bne MariaHurtSide_at2
    inc OBJ_WORK_L
    bra MariaHurtSide_at1
MariaHurtSide_at2:
    ldx OBJ_WORK_O
    txa
    asl a
    tay
    lda OBJ_X+1,y
    beq MariaHurtSide_to1
    bpl MariaHurtSide_at1
    inc OBJ_WORK_L
    bra MariaHurtSide_at1
MariaHurtSide_to1:
    lda OBJ_X,y
    cmp OBJ_X
    bcs MariaHurtSide_at1
    inc OBJ_WORK_L
MariaHurtSide_at1:
    lda OBJ_WORK_L
    eor OBJ_FACING_LEFT
    and #$01
    sta OBJ_KNOCK_FORWARD
    rts

; @original MariaHurtStart 6D:B2F3
; WHAT IT DOES: The hit's step 0: stands her on a floor at her Y or a pixel below if there is one; clears the pad's
; forced presses, the attack's outcome, the hold and the slowing; says which way she is knocked; kinds 3 and 4 throw
; her; else she stops and the hit's start by the state she was in runs (MariaHurtByState).
; HOW: MariaReadColumns and MariaFloorCheck (INC of her Y between), MariaLandOnFloor; MariaPadForcesOff; MariaHurtSide;
; the JMPs to MariaHurtKindThree and MariaHurtKindFour; MariaStopMoving; OBJ_STATE_BEFORE_HIT doubled, the JMP
; (table,X). PlayerSlowTimer is cleared as one 16-bit store.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtStart:
.a8
.i8
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcs MariaHurtStart_at0
    inc OBJ_Y
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcc MariaHurtStart_at1
MariaHurtStart_at0:
    CALL MariaLandOnFloor
MariaHurtStart_at1:
    CALL MariaPadForcesOff
    stz PlayerAttackKind
    stz PlayerHeld
    stz PlayerHeldCount
    rep #$20
    .a16
    stz PlayerSlowTimer
    sep #$20
    .a8
    jsr MariaHurtSide
    lda OBJ_HIT_TAKEN
    and #$07
    cmp #$03
    bne MariaHurtStart_at2
    jmp MariaHurtKindThree
MariaHurtStart_at2:
    cmp #$04
    bne MariaHurtStart_at3
    jmp MariaHurtKindFour
MariaHurtStart_at3:
    CALL MariaStopMoving
    lda OBJ_WORK_G
    asl a
    tax
    jmp (MariaHurtByState,x)

; @original MariaHurtFromItem4 6D:B360
; WHAT IT DOES: A hit in item 4's state ($10): item 4 ended (MariaClearSlot5AsKind9), then knocked up.
; HOW: MariaClearSlot5AsKind9, then a branch to MariaHurtKnockUp.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtFromItem4:
.a8
.i8
    CALL MariaClearSlot5AsKind9
    bra MariaHurtKnockUp

; @original MariaHurtFromSequence 6D:B365
; WHAT IT DOES: A hit in her pad sequence's move (state $11): its object in slot 15 emptied, then knocked up.
; HOW: ClearObject, then a branch to MariaHurtKnockUp.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtFromSequence:
.a8
.i8
    ldx #$0F
    CALL VecClearObject
    bra MariaHurtKnockUp

; @original MariaHurtFromStand 6D:B36C
; WHAT IT DOES: A hit while standing or walking: knocked up at step 1 or unless the hit's low bits are 1; then down.
; HOW: OBJ_STEP_BEFORE_HIT and bits 0 and 1 of OBJ_HIT_TAKEN; on into MariaHurtKnockUp or the JMP to MariaHurtDown.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtFromStand:
.a8
.i8
    lda OBJ_FALL_LO
    cmp #$01
    beq MariaHurtKnockUp
    lda OBJ_HIT_TAKEN
    and #$03
    cmp #$01
    beq MariaHurtDown

; @original MariaHurtKnockUp 6D:B37C
; WHAT IT DOES: Knocks her up: step 2, animation $22 (plus OBJ_KNOCK_FORWARD), Y speed $FC00, then the hit's sound and
; effects.
; HOW: MariaSetAnimation, the stores, the JMP to MariaHitSoundAndEffects. OBJ_VY = $FC00 is one 16-bit store.
; Entry: nothing. Exit: nothing its callers read (each loads A next, or ends her state's frame).
MariaHurtKnockUp:
.a8
.i8
    lda #$02
    sta OBJ_SUBSTATE
    lda #$22
    clc
    adc OBJ_KNOCK_FORWARD
    CALL MariaSetAnimation
    rep #$20
    .a16
    lda #$FC00
    sta OBJ_VY
    sep #$20
    .a8
    jmp MariaHitSoundAndEffects

; @original MariaHurtDown 6D:B397
; WHAT IT DOES: Puts her down: step 6 with animation $1A, then the hit's sound and effects.
; HOW: MariaSetAnimation, the JMP to MariaHitSoundAndEffects.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtDown:
.a8
.i8
    lda #$06
    sta OBJ_SUBSTATE
    lda #$1A
    CALL MariaSetAnimation
    jmp MariaHitSoundAndEffects

; @original MariaHurtFromCrouch 6D:B3A4
; WHAT IT DOES: A hit while crouched: knocked up unless at step 0; otherwise a slide, step $0B when the hit's low bits
; are 1 else step 1, frame $16 for 8 frames; then the hit's sound and effects.
; HOW: OBJ_STEP_BEFORE_HIT and bits 0 and 1 of OBJ_HIT_TAKEN; the JMPs to MariaHurtKnockUp and MariaHitSoundAndEffects.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtFromCrouch:
.a8
.i8
    lda OBJ_FALL_LO
    bne MariaHurtKnockUp
    lda OBJ_HIT_TAKEN
    and #$03
    cmp #$01
    bne MariaHurtFromCrouch_to1
    lda #$0B
    bra MariaHurtFromCrouch_at0
MariaHurtFromCrouch_to1:
    lda #$01
MariaHurtFromCrouch_at0:
    sta OBJ_SUBSTATE
    lda #$16
    sta OBJ_FRAME
    lda #$08
    sta OBJ_FALL_HI
    jmp MariaHitSoundAndEffects

; @original MariaHurtInAir 6D:B3C8
; WHAT IT DOES: A hit in the air, on the ledge ahead or in the hit's own state: knocked up, at Y speed $FE00.
; HOW: MariaHurtKnockUp, then the speed. OBJ_VY = $FE00 is one 16-bit store.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtInAir:
.a8
.i8
    jsr MariaHurtKnockUp
    rep #$20
    .a16
    lda #$FE00
    sta OBJ_VY
    sep #$20
    .a8
    rts

; @original MariaHurtClimbKindFive 6D:B3D6
; WHAT IT DOES: A hit of kind 5 on the ledge behind her: knocked up, at Y speed $FB00.
; HOW: MariaHurtKnockUp, then the speed. OBJ_VY = $FB00 is one 16-bit store.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtClimbKindFive:
.a8
.i8
    jsr MariaHurtKnockUp
    rep #$20
    .a16
    lda #$FB00
    sta OBJ_VY
    sep #$20
    .a8
    rts

; @original MariaHurtWhileClimbing 6D:B3E4
; WHAT IT DOES: A hit on the ledge behind her (states 7 and 8): kind 5 as MariaHurtClimbKindFive; else frame $2C for
; $20 frames, step 3, then the hit's sound and effects.
; HOW: The kind; the stores; a branch into MariaHitSoundAndEffects.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtWhileClimbing:
.a8
.i8
    lda OBJ_HIT_TAKEN
    and #$07
    cmp #$05
    beq MariaHurtClimbKindFive
    lda #$20
    sta OBJ_FALL_HI
    lda #$2C
    sta OBJ_FRAME
    lda #$03
    sta OBJ_SUBSTATE
    bra MariaHitSoundAndEffects

; @original MariaHitSoundAndEffects 6D:B3FE
; WHAT IT DOES: Sound $66 for a hit with neither bit 5 nor bit 6 of OBJ_HIT_TAKEN, then the hit's effects.
; HOW: TST, SoundCommand, and on into MariaHitEffects.
; Entry: nothing (the X and Y SoundCommand pushes and pulls back are not game state). Exit: nothing its callers
; read.
MariaHitSoundAndEffects:
.a8
.i8
    TST_KEEP $60, OBJ_HIT_TAKEN
    bne MariaHitEffects
    lda #$66
    CALL VecSoundCommand

; @original MariaHitEffects 6D:B409
; WHAT IT DOES: What a hit does besides hurting, by bits 4 to 6 of OBJ_HIT_TAKEN, the first set of them: bit 4 empties
; slots 1 and 2 and makes them kind 1 (slot 1's timer $0A), script $0A; bit 5 the hold (sound $12, PlayerHeld counted
; up), script 1; bit 6 the slowing (sound $24, PlayerSlowTimer $01FF), script $1C. The hit is cleared.
; HOW: TST of OBJ_HIT_TAKEN; ClearObject, SoundCommand; the tail JMP to MariaStartHitScript. PlayerSlowTimer = $01FF is one 16-bit store.
; Entry: nothing. Exit: nothing its callers read.
MariaHitEffects:
.a8
.i8
    TST_KEEP $10, OBJ_HIT_TAKEN
    bne MariaHitEffects_at0
    TST_KEEP $20, OBJ_HIT_TAKEN
    bne MariaHitEffects_at1
    TST_KEEP $40, OBJ_HIT_TAKEN
    bne MariaHitEffects_at2
    stz OBJ_HIT_TAKEN
    rts
MariaHitEffects_at0:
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
MariaHitEffects_at3:
    stz OBJ_HIT_TAKEN
    JUMP MariaStartHitScript
MariaHitEffects_at1:
    lda #$12
    CALL VecSoundCommand
    inc PlayerHeld
    lda #$01
    bra MariaHitEffects_at3
MariaHitEffects_at2:
    lda #$24
    CALL VecSoundCommand
    rep #$20
    .a16
    lda #$01FF
    sta PlayerSlowTimer
    sep #$20
    .a8
    lda #$1C
    bra MariaHitEffects_at3

; @original MariaHurtKindThree 6D:B45C
; WHAT IT DOES: A hit of kind 3 throws her: stopped; in the air up at $FE50, else (item 4's state ended first)
; lifted three pixels and up at $FC50; across by MariaThrowSpeedsX; animation $1B (plus OBJ_KNOCK_FORWARD), step 7,
; she may not leave the top; sound $67, the hit's effects.
; HOW: MariaStopMoving, MariaHurtThrowKinds by the state she was hit in, MariaClearSlot5AsKind9, MariaLiftThree;
; MariaSetAnimation, SoundCommand, the JMP to MariaHitEffects. OBJ_VY ($FE50 or $FC50) and OBJ_VX (the table's speed) are 16-bit stores/copies.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtKindThree:
.a8
.i8
    CALL MariaStopMoving
    ldx OBJ_WORK_G
    lda MariaHurtThrowKinds,x
    beq MariaHurtKindThree_at0
    cmp #$02
    bne MariaHurtKindThree_at1
    CALL MariaClearSlot5AsKind9
    bra MariaHurtKindThree_at0
MariaHurtKindThree_at1:
    rep #$20
    .a16
    lda #$FE50
    sta OBJ_VY
    sep #$20
    .a8
    bra MariaHurtKindThree_at2
MariaHurtKindThree_at0:
    CALL MariaLiftThree
    rep #$20
    .a16
    lda #$FC50
    sta OBJ_VY
    sep #$20
    .a8
MariaHurtKindThree_at2:
    lda OBJ_WORK_L
    asl a
    tay
    rep #$20
    .a16
    lda MariaThrowSpeedsX,y
    sta OBJ_VX
    sep #$20
    .a8
    lda #$1B
    clc
    adc OBJ_KNOCK_FORWARD
    CALL MariaSetAnimation
    lda #$07
    sta OBJ_SUBSTATE
    stz PlayerMayLeaveTop
    lda #$67
    CALL VecSoundCommand
    jmp MariaHitEffects

; @original MariaHurtKindFour 6D:B4C8
; WHAT IT DOES: A hit of kind 4 throws her to the right: stopped (item 4's state ended first), up at $F900, lifted
; three pixels, right at $0480; animation $1B (plus OBJ_KNOCK_FORWARD), step 9, she may not leave the top; sound $67,
; the hit's effects.
; HOW: As MariaHurtKindThree. OBJ_VY = $F900 and OBJ_VX = $0480 are 16-bit stores.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtKindFour:
.a8
.i8
    lda #$01
    sta OBJ_WORK_L
    CALL MariaStopMoving
    ldx OBJ_WORK_G
    lda MariaHurtThrowKinds,x
    cmp #$02
    bne MariaHurtKindFour_at0
    CALL MariaClearSlot5AsKind9
MariaHurtKindFour_at0:
    rep #$20
    .a16
    lda #$F900
    sta OBJ_VY
    sep #$20
    .a8
    CALL MariaLiftThree
    rep #$20
    .a16
    lda #$0480
    sta OBJ_VX
    sep #$20
    .a8
    lda #$1B
    clc
    adc OBJ_KNOCK_FORWARD
    CALL MariaSetAnimation
    lda #$09
    sta OBJ_SUBSTATE
    stz PlayerMayLeaveTop
    lda #$67
    CALL VecSoundCommand
    jmp MariaHitEffects

; @original MariaHurtThrown 6D:B50D
; WHAT IT DOES: The throw's steps 7 and 9: on the map's first screen and falling, lands on a floor her column stands on
; (her Y up by its row, no Y speed, slots 1 and 2 as kind 5; animation $1D with sound 2 when her animation has
; stopped, else $24; the next step and the landing's X speed); else the bit-3 burst; light gravity and her animation.
; HOW: MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn; MariaReplaceSlotsOneTwoKind5, SoundCommand,
; MariaSetAnimation, MariaThrownLandSpeedsX; MariaCheckBit3Under, MariaGravityLight and the tail JMP to
; MariaAnimationTick. OBJ_VY is cleared as one 16-bit store, OBJ_VX gets the table's speed as one 16-bit copy; OBJ_Y's low byte alone is subtracted (byte data).
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtThrown:
.a8
.i8
    CALL MariaReadColumns
    lda OBJ_Y+1
    bne MariaHurtThrown_at0
    lda OBJ_VY+1
    bmi MariaHurtThrown_at0
    CALL MariaFloorCheck
    bcc MariaHurtThrown_at1
    CALL MariaSolidUnderColumn
    bne MariaHurtThrown_at1
    lda OBJ_Y
    sec
    sbc RichterColumnRow,x
    sta OBJ_Y
    rep #$20
    .a16
    stz OBJ_VY
    sep #$20
    .a8
    CALL MariaReplaceSlotsOneTwoKind5
    lda OBJ_HURT_TIMER
    cmp #$FF
    bne MariaHurtThrown_at2
    lda #$02
    CALL VecSoundCommand
    lda #$1D
    bra MariaHurtThrown_at3
MariaHurtThrown_at1:
    CALL MariaCheckBit3Under
MariaHurtThrown_at0:
    CALL MariaGravityLight
    JUMP MariaAnimationTick
MariaHurtThrown_at2:
    lda #$24
MariaHurtThrown_at3:
    CALL MariaSetAnimation
    inc OBJ_SUBSTATE
    lda OBJ_WORK_L
    asl a
    tay
    rep #$20
    .a16
    lda MariaThrownLandSpeedsX,y
    sta OBJ_VX
    sep #$20
    .a8
    rts

; @original MariaHurtThrownLanded 6D:B56E
; WHAT IT DOES: The throw's steps 8 and $0A: slots 1 and 2 as kind 5 every eighth frame; with a floor under her or a
; pixel below, while her animation runs nothing more, and when it has stopped the hit ends in a crouch; with none, back
; to the step before.
; HOW: TST of zWaveCounter, MariaReplaceSlotsOneTwoKind5; MariaReadColumns and MariaFloorCheck (INC of her Y between);
; MariaAnimationWait, which ends the step while it runs, then the JMP to the crouch's end ($B63B); DEC of the step.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtThrownLanded:
.a8
.i8
    TST_KEEP $07, <zWaveCounter
    bne MariaHurtThrownLanded_to1
    CALL MariaReplaceSlotsOneTwoKind5
MariaHurtThrownLanded_to1:
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcs MariaHurtThrownLanded_at0
    inc OBJ_Y
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcc MariaHurtThrownLanded_at1
MariaHurtThrownLanded_at0:
    CALL MariaAnimationRunning
    beq @aw464
    rts
@aw464:  ; the original drops its return address and ends the caller
    jmp MariaHurtSlide_crouch
MariaHurtThrownLanded_at1:
    dec OBJ_SUBSTATE
    rts

; @original MariaHurtKnocked 6D:B593
; WHAT IT DOES: The knock's steps 2, 4 and 5: her animation, the knock speed; rising, light gravity; falling, lands on
; a floor her column stands on (held: Y speed $0200, the landing, slots 1 and 2 as kind 5 and sound $4A; else full fall
; speed and MariaJumpLand), or on a marked floor; else the bit-3 burst and light gravity.
; HOW: MariaAnimationTick, a BSR to MariaKnockSpeedX; MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn,
; PlayerHeld; MariaJumpLand, MariaReplaceSlotsOneTwoKind5, SoundCommand; MariaOnMarkedFloor, MariaFeetOnMarkedFloor and
; their hurt landings; MariaCheckBit3Under; the tail JMP to MariaGravityLight.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtKnocked:
.a8
.i8
    CALL MariaAnimationTick
    jsr MariaKnockSpeedX
    lda OBJ_VY+1
    bmi MariaHurtKnocked_at0
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcc MariaHurtKnocked_at1
    CALL MariaSolidUnderColumn
    bne MariaHurtKnocked_at1
    lda PlayerHeld
    bne MariaHurtKnocked_to1
    lda #$07
    sta OBJ_VY+1
    JUMP MariaJumpLand
MariaHurtKnocked_at1:
    CALL MariaOnMarkedFloor
    bcc MariaHurtKnocked_at2
    jmp MariaHurtLandOnMarked
MariaHurtKnocked_at2:
    CALL MariaFeetOnMarkedFloor
    bcc MariaHurtKnocked_at3
    jmp MariaHurtLandOnMarkedFeet
MariaHurtKnocked_at3:
    CALL MariaCheckBit3Under
MariaHurtKnocked_at0:
    JUMP MariaGravityLight
MariaHurtKnocked_to1:
    lda #$02
    sta OBJ_VY+1
    CALL MariaJumpLand
MariaHurtKnocked_to2:
    CALL MariaReplaceSlotsOneTwoKind5
    lda #$4A
    JUMP VecSoundCommand

; @original MariaHurtLandOnMarked 6D:B5DD
; WHAT IT DOES: The knock lands on a marked floor: held, MariaHurtHeldLanding; else full fall speed and as
; MariaLandOnMarked.
; HOW: PlayerHeld; the JMP to MariaLandOnMarked.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtLandOnMarked:
.a8
.i8
    lda PlayerHeld
    bne MariaHurtHeldLanding
    lda #$07
    sta OBJ_VY+1
    JUMP MariaLandOnMarked

; @original MariaHurtLandOnMarkedFeet 6D:B5EA
; WHAT IT DOES: As MariaHurtLandOnMarked for marked ground under her feet: held, MariaHurtHeldLandingFeet; else full
; fall speed and as MariaLandOnMarkedFeet.
; HOW: PlayerHeld; the JMP to MariaLandOnMarkedFeet.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtLandOnMarkedFeet:
.a8
.i8
    lda PlayerHeld
    bne MariaHurtHeldLandingFeet
    lda #$07
    sta OBJ_VY+1
    JUMP MariaLandOnMarkedFeet

; @original MariaHurtHeldLanding 6D:B5F7
; WHAT IT DOES: The held landing on a marked floor. Where Richter's matching routine (in RichterHurtLandOnMarkedFeet)
; calls his landing's sound, hers calls its own address: her Y speed's high byte 2, then a JSR to itself, without end.
; HOW: LDA #2, STA OBJ_VY_HI, JSR $B5F7: each round makes the same store and pushes another return address ($B5FF);
; the stack wraps in its page. The BRA after it is never reached.
; The original JSRs to itself without end, filling the stack; the C loops in its place.
; Entry: nothing. Exit: none: the JSR to itself never returns (an original-game loop; each pass pushes another
; return).
MariaHurtHeldLanding:
.a8
.i8
    lda #$02
    sta OBJ_VY+1
    jsr MariaHurtHeldLanding
    bra MariaHurtKnocked_to2

; @original MariaHurtHeldLandingFeet 6D:B601
; WHAT IT DOES: The same for a marked floor under her feet: her Y speed's high byte 2, then the JSR to
; MariaHurtHeldLanding, which never returns.
; HOW: LDA #2, STA OBJ_VY_HI, JSR $B5F7.
; Entry: nothing. Exit: none: its JSR to MariaHurtHeldLanding never returns.
MariaHurtHeldLandingFeet:
.a8
.i8
    lda #$02
    sta OBJ_VY+1
    jsr MariaHurtHeldLanding
    bra MariaHurtKnocked_to2

; @original MariaKnockSpeedX 6D:B60B
; WHAT IT DOES: Gives her the knock's X speed for the side the hit throws her to ($FF00 left, $0100 right).
; HOW: MariaKnockSpeeds by OBJ_KNOCK_RIGHT doubled. OBJ_VX gets the table's speed as one 16-bit copy.
; Entry: nothing. Exit: nothing its callers read (each loads A next).
MariaKnockSpeedX:
.a8
.i8
    lda OBJ_WORK_L
    asl a
    tay
    rep #$20
    .a16
    lda MariaKnockSpeeds,y
    sta OBJ_VX
    sep #$20
    .a8
    rts

; @original MariaHurtSlideStart 6D:B61D
; WHAT IT DOES: The slide's first step: the knock speed, then as MariaHurtSlide.
; HOW: A BSR to MariaKnockSpeedX, on into MariaHurtSlide.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtSlideStart:
.a8
.i8
    jsr MariaKnockSpeedX

; @original MariaHurtSlide 6D:B61F
; WHAT IT DOES: The slide's step (1 and $0B): falls if no floor is under her or a pixel below; else stands on it, and
; when its frames run out the hit ends in a crouch.
; HOW: MariaFloorCheck (MariaReadColumns before the second), MariaToFall by its JMP, MariaLandOnFloor; DEC of
; OBJ_HIT_FRAMES.
; Entry: nothing. Exit: nothing its callers read.
MariaHurtSlide:
.a8
.i8
    CALL MariaFloorCheck
    bcs MariaHurtSlide_to1
    inc OBJ_Y
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcs MariaHurtSlide_to1
    JUMP MariaToFall
MariaHurtSlide_to1:
    CALL MariaLandOnFloor
    dec OBJ_FALL_HI
    beq MariaHurtSlide_at0
    rts
MariaHurtSlide_at0:
MariaHurtSlide_crouch:
    lda #$1B
    sta OBJ_FRAME
    lda #$FF
    sta OBJ_HURT_TIMER
    CALL MariaStopMoving
    lda #$02
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    rts

; @original MariaHurtResume 6D:B657
; WHAT IT DOES: The hit's step 3: when its frames run out she is back in the state and step she was hit in, and at
; step 1 or 5 back in her ledge's hold.
; HOW: DEC of OBJ_HIT_FRAMES; OBJ_STATE_BEFORE_HIT and OBJ_STEP_BEFORE_HIT; the JMP to MariaClimbHold.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtResume:
.a8
.i8
    dec OBJ_FALL_HI
    bne MariaHurtResume_at0
    lda OBJ_WORK_G
    sta OBJ_STATE
    lda OBJ_FALL_LO
    sta OBJ_SUBSTATE
    cmp #$01
    beq MariaHurtResume_at1
    cmp #$05
    beq MariaHurtResume_at1
MariaHurtResume_at0:
    rts
MariaHurtResume_at1:
    JUMP MariaClimbHold

; @original MariaHurtHoldFrame 6D:B674
; WHAT IT DOES: Runs the animation's time but keeps the frame she shows; stands her when it ends.
; HOW: Her frame on the stack around MariaAnimationTick; OBJ_HURT_TIMER $FF ends it; the tail JMP to MariaStand.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtHoldFrame:
.a8
.i8
    lda OBJ_FRAME
    pha
    CALL MariaAnimationTick
    pla
    sta OBJ_FRAME
    lda OBJ_HURT_TIMER
    cmp #$FF
    beq MariaHurtHoldFrame_to1
    rts
MariaHurtHoldFrame_to1:
    JUMP MariaStand

; @original MariaHurtDownStep 6D:B68A
; WHAT IT DOES: The step she is down in (6): falls if no floor is under her or a pixel below; else stands on it; held,
; as MariaHurtHoldFrame; else when her animation has stopped she stands.
; HOW: MariaFloorCheck (MariaReadColumns before the second), MariaToFall by its JMP, MariaLandOnFloor, PlayerHeld, a
; branch to MariaHurtHoldFrame, MariaAnimationRunning, the JMP to MariaStand.
; Entry: nothing. Exit: nothing its caller reads.
MariaHurtDownStep:
.a8
.i8
    CALL MariaFloorCheck
    bcs MariaHurtDownStep_at0
    inc OBJ_Y
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcs MariaHurtDownStep_at0
    JUMP MariaToFall
MariaHurtDownStep_at0:
    CALL MariaLandOnFloor
    lda PlayerHeld
    bne MariaHurtHoldFrame
    CALL MariaAnimationRunning
    beq MariaHurtDownStep_to1
    rts
MariaHurtDownStep_to1:
    JUMP MariaStand
