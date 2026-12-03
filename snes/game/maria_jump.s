; Maria jumping and falling: asm/rondo/object/maria_jump.s converted for the SA-1 (14 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export MariaGravityLight, MariaFeetOnMarkedFloor, MariaStateJump, MariaJumpLand
.export MariaLandOnMarkedFeet, MariaLandOnMarked, MariaLedgePose, MariaLedgeHoldAt
.export MariaLandOnMarkedBack, MariaLedgeFloorBelow, MariaStateLanded, MariaJumpGravity
.export MariaSecondJump, MariaStateFall

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc bytes MariaLedgeStates 6D:ABF3 4
; @disc bytes MariaLedgeFrames 6D:ABF7 4
; @disc bytes MariaLedgeAnimations 6D:ABFB 4
; @disc bytes MariaLedgeNudgeX 6D:ABFF 8
; @disc bytes MariaLedgeNudgeY 6D:AC07 8
; @disc bytes MariaLedgeNudgeXBehind 6D:AC0F 8
; @disc bytes MariaLedgeNudgeYBehind 6D:AC17 8
; @disc bytes MariaFallDriftSpeeds 6D:AD16 4


; @original MariaGravityLight 6D:A9F0
; WHAT IT DOES: Light gravity: her Y speed $0030 more, held to $07xx on the way down (the low byte cleared there).
; HOW: A 16-bit add; a high byte of 7 or more, not negative, clears the low.
; Entry: nothing. Exit: nothing its callers read.
MariaGravityLight:
    .a8
    .i8
    rep #$20
    .a16
    lda OBJ_VY
    clc
    adc #$0030
    sta OBJ_VY
    sep #$20
    .a8
    bmi MariaGravityLight_at0   ; N the word's sign, as the high byte's
    lda OBJ_VY+1
    cmp #$07
    bcc MariaGravityLight_at0
    stz OBJ_VY
MariaGravityLight_at0:
    rts

; @original MariaFeetOnMarkedFloor 6D:AA41
; WHAT IT DOES: Whether her feet land on a marked floor: below row $10, under her feet a mark of bit 5, or of bit 2
; with up held, and the feet's row in it (zTemp02) under 3: C set. A row of 3 or more starts her falling at $0300
; instead, C clear.
; HOW: MariaReadUnderFeet; the tests; the tails of MariaOnMarkedFloor (SEC or CLC, RTS). 16-bit runs (rep #$20 / sep #$20): OBJ_VY.
; Entry: nothing. Exit: C (the result) set when her feet are on a marked floor she lands on (through
; MariaOnMarkedFloor's SEC; its CLC otherwise); its callers branch on C and read nothing else.
MariaFeetOnMarkedFloor:
    .a8
    .i8
    lda OBJ_Y
    cmp #$10
    bcs @r58
    jmp MariaJumpClearRts
@r58:
    CALL MariaReadUnderFeet
    and #$24
    bne @r61
    jmp MariaJumpClearRts
@r61:
    and #$20
    bne MariaFeetOnMarkedFloor_at0
    TST_KEEP $10, <zPadHeld
    bne @r65
    jmp MariaJumpClearRts
@r65:
MariaFeetOnMarkedFloor_at0:
    lda <zTemp02
    cmp #$03
    bcc MariaFeetOnMarkedFloor_at1
    jmp MariaJumpSetRts
MariaFeetOnMarkedFloor_at1:
    rep #$20
    .a16
    lda #$0300
    sta OBJ_VY
    sep #$20
    .a8
    jmp MariaJumpClearRts

; @original MariaStateJump 6D:AA6A
; WHAT IT DOES: States 3, 11 and 12, the jump: a turn in the air until one is counted (zFieldC6); on the way down, the
; landings (floor, marked floor, marked floor under her feet) and the bit-3 burst; the jump's gravity; her animation;
; the item press noted; the attack button; in step 0, the jump pressed again is her second jump.
; HOW: MariaAirTurn; the Y speed's sign; MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn's Z, MariaOnMarkedFloor, 16-bit runs (rep #$20 / sep #$20): OBJ_VY.
; MariaFeetOnMarkedFloor, MariaCheckBit3Under; MariaJumpGravity, MariaAnimationTick, MariaNoteItemPress, MariaUseItem,
; MariaJumpPressed; each ending in its tail JMP.
; Entry: nothing. Exit: nothing its caller reads.
MariaStateJump:
    .a8
    .i8
    lda <zFieldC6
    bne MariaStateJump_at0
    CALL MariaAirTurn
MariaStateJump_at0:
    rep #$20
    .a16
    lda OBJ_VY
    sep #$20
    .a8
    bmi MariaStateJump_at1      ; N the speed's sign
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcc MariaStateJump_at2
    CALL MariaSolidUnderColumn
    bne MariaStateJump_at2
    jmp MariaJumpLand
MariaStateJump_at2:
    CALL MariaOnMarkedFloor
    bcc MariaStateJump_at3
    jmp MariaLandOnMarked
MariaStateJump_at3:
    jsr MariaFeetOnMarkedFloor
    bcc MariaStateJump_at4
    jmp MariaLandOnMarkedFeet
MariaStateJump_at4:
    CALL MariaCheckBit3Under
MariaStateJump_at1:
    jsr MariaJumpGravity
    CALL MariaAnimationTick
    CALL MariaNoteItemPress
    CALL MariaUseItem
    bcc MariaStateJump_at5
    JUMP MariaAttack
MariaStateJump_at5:
    lda OBJ_SUBSTATE
    bne MariaStateJump_at6
    CALL MariaJumpPressed
    bcc MariaStateJump_at6
    jmp MariaSecondJump
MariaStateJump_at6:
    rts

; @original MariaJumpLand 6D:AAB8
; WHAT IT DOES: Lands her on the floor her column found: lifted onto it; with a mark above her, the walls tried as in
; state $0D; then a soft landing stands her, a hard one (Y speed $06xx or more, or the mark still above) is state $0A
; with animation $10, slots 1 and 2 replaced as kind 5 and sound 2, and no speed.
; HOW: MariaLiftByColumn, MariaMarkedAbove's Z, PlayerWallLeft and PlayerWallRight; MariaStand by its tail JMP, or
; MariaPadForcesOff, MariaReplaceSlotsOneTwoKind5, SoundCommand, MariaSetAnimation and the tail JMP to MariaStopMoving.
; Entry: X the column (the floor check's; MariaLiftByColumn takes it). Exit: nothing its callers read.
MariaJumpLand:
    .a8
    .i8
    CALL MariaLiftByColumn
    CALL MariaMarkedAbove
    beq MariaJumpLand_soft
    lda #$0D
    sta OBJ_STATE
    CALL VecPlayerWallLeft
    CALL VecPlayerWallRight
    CALL MariaMarkedAbove
    bne MariaJumpLand_at0
MariaJumpLand_soft:
    lda OBJ_VY+1
    cmp #$06
    bcs MariaJumpLand_at0
    JUMP MariaStand
MariaJumpLand_at0:
    CALL MariaPadForcesOff
    CALL MariaReplaceSlotsOneTwoKind5
    lda #$02
    CALL VecSoundCommand
    lda #$0A
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    lda #$10
    CALL MariaSetAnimation
    JUMP MariaStopMoving

; @original MariaLandOnMarkedFeet 6D:AAF7
; WHAT IT DOES: Lands her on the marked floor under her feet: her Y moved by 8 less zTemp02 (the row the feet's read
; left), then onto a ledge's hold.
; HOW: The add and subtract, then a branch into MariaLandOnMarked's landing.
; Entry: nothing. Exit: nothing its callers read.
MariaLandOnMarkedFeet:
    .a8
    .i8
    lda OBJ_Y
    clc
    adc #$08
    sec
    sbc <zTemp02
    sta OBJ_Y
    bra MariaLandOnMarked_tail

; @original MariaLandOnMarked 6D:AB05
; WHAT IT DOES: Lands her on a marked floor: her Y up by column 0's row in its tile, then onto a ledge's hold.
; HOW: A subtract of RichterColumnRow; the landing on a mark (MariaLandOnMarked_tail on).
; Entry: nothing. Exit: nothing its callers read.
MariaLandOnMarked:
    .a8
    .i8
    lda OBJ_Y
    sec
    sbc RichterColumnRow
    sta OBJ_Y
MariaLandOnMarked_tail:
    lda OBJ_VY+1
    cmp #$07
    bne MariaLandOnMarked_at0
    CALL MariaReplaceSlotsOneTwoKind5
    lda #$02
    CALL VecSoundCommand
MariaLandOnMarked_at0:
    lda #$01
    sta PlayerMayLeaveTop
    CALL MariaStopMoving
    stz OBJ_X_FRAC
    stz OBJ_Y_FRAC
    lda OBJ_X
    clc
    adc #$08
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$0E
    CALL MariaReadBelow
    and #$04
    beq MariaLandOnMarkedBack
MariaLandOnMarked_ahead:
    ldx RichterColumnX
    lda MariaLedgeNudgeX,x
    clc
    adc OBJ_X
    sta OBJ_X
    lda MariaLedgeNudgeY,x
    clc
    adc OBJ_Y
    phx
    jsr MariaLedgeHoldAt
    jsr MariaLedgePose
    plx
    jsr MariaLedgeFloorBelow
    bne MariaLandOnMarked_at1
    lda OBJ_Y
    sec
    sbc MariaLedgeNudgeY,x
    sta OBJ_Y
MariaLandOnMarked_at1:
    rts

; @original MariaLedgePose 6D:AB6B
; WHAT IT DOES: Gives her the hold on a ledge for a pose: frame, state and OBJ_ANIMATION from her tables.
; HOW: MariaLedgeFrames, MariaLedgeStates, MariaLedgeAnimations by X.
; Entry: X the pose. Exit: nothing its callers read (each pulls X next).
MariaLedgePose:
    .a8
    .i8
    lda MariaLedgeFrames,x
    sta OBJ_FRAME
    lda MariaLedgeStates,x
    sta OBJ_STATE
    lda MariaLedgeAnimations,x
    sta OBJ_WORK_A
    rts

; @original MariaLedgeHoldAt 6D:AB7E
; WHAT IT DOES: Puts her Y at the ledge's, her animation stopped and step 0, and loads her facing.
; HOW: The stores, then LDX of OBJ_FACING_LEFT.
; Entry: A her new Y. Exit: X her facing (the result), which its callers pose her by.
MariaLedgeHoldAt:
    .a8
    .i8
    sta OBJ_Y
    lda #$FF
    sta OBJ_HURT_TIMER
    stz OBJ_SUBSTATE
    ldx OBJ_FACING_LEFT
    rts

; @original MariaLandOnMarkedBack 6D:AB8D
; WHAT IT DOES: The landing on a mark when nothing is 8 across from her: the hold of the ledge behind her where the
; point 8 back and $0E below reads bit 2; else of the ledge ahead where 8 back and $1E below does; else the one
; behind.
; HOW: Two reads by MariaReadBelow; the hold behind (poses 2 and 3, MariaLedgeNudgeXBehind and MariaLedgeNudgeYBehind),
; or a branch into MariaLandOnMarked's hold ahead.
; Entry: nothing. Exit: nothing its callers read.
MariaLandOnMarkedBack:
    .a8
    .i8
    lda OBJ_X
    clc
    adc #$F8
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$0E
    CALL MariaReadBelow
    and #$04
    bne MariaLandOnMarkedBack_at0
    lda OBJ_X
    clc
    adc #$F8
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$1E
    CALL MariaReadBelow
    and #$04
    bne MariaLandOnMarked_ahead
MariaLandOnMarkedBack_at0:
    ldx RichterColumnX
    lda MariaLedgeNudgeXBehind,x
    clc
    adc OBJ_X
    sta OBJ_X
    lda MariaLedgeNudgeYBehind,x
    clc
    adc OBJ_Y
    phx
    jsr MariaLedgeHoldAt
    inx
    inx
    jsr MariaLedgePose
    plx
    jsr MariaLedgeFloorBelow
    bne MariaLandOnMarkedBack_at1
    lda OBJ_Y
    sec
    sbc MariaLedgeNudgeYBehind,x
    sta OBJ_Y
MariaLandOnMarkedBack_at1:
    rts

; @original MariaLedgeFloorBelow 6D:ABE2
; WHAT IT DOES: Reads the terrain at her X, $16 rows below her, for bit 2.
; HOW: zTemp00 her X; MariaReadBelow with her Y plus $16 and its carry; AND #4.
; Entry: nothing. Exit: A the read's bit 2 (the result), Z from it; its callers branch on Z.
MariaLedgeFloorBelow:
    .a8
    .i8
    lda OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$16
    CALL MariaReadBelow
    and #$04
    rts

; @original MariaStateLanded 6D:AC1F
; WHAT IT DOES: State $0A, after a hard landing: the columns under her; no footing, she falls; a landing; while her
; animation runs, nothing more; when it has stopped, she crouches (state 2, step 0, frame $1B).
; HOW: MariaReadColumns, MariaHasNoFooting and the JMP to MariaToFall, MariaLandOnFloor, MariaAnimationWait.
; Entry: nothing. Exit: nothing its caller reads.
MariaStateLanded:
    .a8
    .i8
    CALL MariaReadColumns
    CALL MariaHasNoFooting
    bcc MariaStateLanded_footing
    JUMP MariaToFall
MariaStateLanded_footing:
    CALL MariaLandOnFloor
    CALL MariaAnimationRunning
    beq @aw323
    rts
@aw323:  ; the original drops its return address and ends the caller
    lda #$1B
    sta OBJ_FRAME
    lda #$02
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    rts

; @original MariaJumpGravity 6D:AC40
; WHAT IT DOES: Her jump's gravity, except in the hover: animation $11 on the way down in its first four steps.
; HOW: OBJ_ANIMATION, the Y speed's sign and OBJ_ANIMATION_AT (the animation's step); the tail JMP to MariaFallGravity. 16-bit runs (rep #$20 / sep #$20): OBJ_VY.
; Entry: nothing. Exit: nothing its one caller reads (it goes on to MariaAnimationTick).
MariaJumpGravity:
    .a8
    .i8
    lda OBJ_WORK_A
    cmp #$11
    bne MariaJumpGravity_at0
    rep #$20
    .a16
    lda OBJ_VY
    sep #$20
    .a8
    bmi MariaJumpGravity_at0    ; N the speed's sign
    lda OBJ_ANIMATION_AT
    cmp #$04
    bcs MariaJumpGravity_at0
    rts
MariaJumpGravity_at0:
    JUMP MariaFallGravity

; @original MariaSecondJump 6D:AC57
; WHAT IT DOES: Her second jump in the air: slots 11 to 14 claimed (MariaClaimSlotsB), the turn count cleared, state 3
; step 4, Y speed $FD00 up, animation $0C; with right or left held she faces that way and takes the walking speed,
; else animation $14.
; HOW: MariaClaimSlotsB, MariaStopMoving, MariaSetAnimation; BBS5 and BBS7 of zPadHeld (two reads); the tail JMPs to 16-bit runs (rep #$20 / sep #$20): OBJ_VY.
; MariaSetAnimation and MariaSpeedWalk.
; Entry: nothing. Exit: nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
MariaSecondJump:
    .a8
    .i8
    CALL MariaClaimSlotsB
    stz <zFieldC6
    lda #$03
    sta OBJ_STATE
    lda #$04
    sta OBJ_SUBSTATE
    CALL MariaStopMoving
    rep #$20
    .a16
    lda #$FD00
    sta OBJ_VY
    sep #$20
    .a8
    lda #$0C
    CALL MariaSetAnimation
    CLY_KEEP
    BBS_KEEP 5, <zPadHeld, MariaSecondJump_to1
    iny
    BBS_KEEP 7, <zPadHeld, MariaSecondJump_to1
    lda #$14
    JUMP MariaSetAnimation
MariaSecondJump_to1:
    sty OBJ_FACING_LEFT
    JUMP MariaSpeedWalk

; @original MariaStateFall 6D:ACA0
; WHAT IT DOES: State 4, the fall: a floor her column stands on lands her; when the drift delay (OBJ_FALL_DRIFT_DELAY)
; runs out she takes the drift's speed; the marked-floor landings, the bit-3 burst; gravity $0048, held at $07xx; her
; animation; in step 0 the item press, the attack button and the second jump.
; HOW: MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn; DEC of the delay, MariaFallDriftSpeeds; MariaOnMarkedFloor,
; MariaFeetOnMarkedFloor, MariaCheckBit3Under; the 16-bit add; MariaAnimationTick, MariaNoteItemPress, MariaUseItem,
; MariaJumpPressed; each ending in its tail JMP.
; Entry: nothing. Exit: nothing its caller reads.
MariaStateFall:
    .a8
    .i8
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcc MariaStateFall_drift
    CALL MariaSolidUnderColumn
    bne MariaStateFall_drift
    jmp MariaJumpLand
MariaStateFall_drift:
    lda OBJ_WORK_D
    beq MariaStateFall_at0
    dec OBJ_WORK_D
    bne MariaStateFall_at0
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
    .a16
    lda MariaFallDriftSpeeds,y
    sta OBJ_VX
    sep #$20
    .a8
MariaStateFall_at0:
    CALL MariaOnMarkedFloor
    bcc MariaStateFall_at1
    jmp MariaLandOnMarked
MariaStateFall_at1:
    jsr MariaFeetOnMarkedFloor
    bcc MariaStateFall_at2
    jmp MariaLandOnMarkedFeet
MariaStateFall_at2:
    CALL MariaCheckBit3Under
    rep #$20
    .a16
    lda OBJ_VY
    clc
    adc #$0048
    sta OBJ_VY
    sep #$20
    .a8
    bmi MariaStateFall_at3      ; N the word's sign, as the high byte's
    lda OBJ_VY+1
    cmp #$07
    bcc MariaStateFall_at3
    stz OBJ_VY
MariaStateFall_at3:
    CALL MariaAnimationTick
    lda OBJ_SUBSTATE
    cmp #$00
    bne MariaStateFall_at4
    CALL MariaNoteItemPress
    CALL MariaUseItem
    bcc MariaStateFall_at5
    JUMP MariaAttack
MariaStateFall_at5:
    CALL MariaJumpPressed
    bcc MariaStateFall_at4
    jmp MariaSecondJump
MariaStateFall_at4:
    rts

; the two instructions the original branches to in another file (MariaOnMarkedFloor_at0 there)
MariaJumpClearRts:
    clc
    rts

; the two instructions the original branches to in another file (MariaOnMarkedFloor_at1 there)
MariaJumpSetRts:
    sec
    rts
