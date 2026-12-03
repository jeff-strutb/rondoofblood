; Maria's kind 2: asm/rondo/object/maria_objects_kind2.s converted for the SA-1 (15 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are one 16-bit word a slot: slot 0's are NAME, the others NAME by the slot doubled.

.p816
.include "state.inc"
.include "huc.inc"

.export MariaKind2, MariaKind2Start, MariaKind2Walk, MariaKind2Turn
.export MariaKind2Edge, MariaKind2Land, MariaKind2State2, MariaKind2Clear
.export MariaKind2Walk2, MariaKind2Leap, MariaKind2Drop, MariaKind2Air
.export MariaKind2Step, MariaKind2State5, MariaKind2Special

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc code MariaKind2States 6E:C951 7
; @disc bytes MariaKind2WallAhead 6E:CA6D 2
; @disc bytes MariaKind2DropAhead 6E:CAD4 2
; @disc bytes MariaKind2FloorAhead 6E:CAD6 2
; @disc bytes MariaKind2StepAhead 6E:CBDD 2



; @original MariaKind2 6E:C94B
; WHAT IT DOES: The handler of kind 2: its state's routine from MariaKind2States (start, walk, the edge of the
; screen, in the air twice, the step, walk again).
; HOW: MariaStateDoubled, then the JMP (table,X).
; Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
; reads nothing else.
MariaKind2:
.a8
.i8
    CALL MariaStateDoubled
    jmp (MariaKind2States,x)

; @original MariaKind2Start 6E:C95F
; WHAT IT DOES: State 0 of kind 2: from her (facing and flip), 2 across and 2 up from her, a hitbox 12 wide and 5
; high, live; X speed entry 1 the way it faces; a fall of $0024 a frame (OBJ_FALL_LO and HI), OBJ_WORK_N $0C, three
; OBJ_WALL_TURNS; animation 0 and its next state; frame $0B.
; HOW: MariaObjectFromPlayer, MariaObjectAtPlayer, MariaSetVelocityXFromTable, MariaObjectFacingVelocity,
; MariaObjectStartAnimation.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaKind2Start:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectFromPlayer
    lda #$02
    sta <zTemp04
    lda #$FE
    sta <zTemp06
    CALL MariaObjectAtPlayer
    lda #$05
    sta OBJ_HITBOX_HALF_H,x
    lda #$0C
    sta OBJ_HITBOX_HALF_W,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$01
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    lda #$24
    sta OBJ_FALL_LO,x
    lda #$00
    sta OBJ_FALL_HI,x
    lda #$0C
    sta OBJ_WORK_N,x
    lda #$03
    sta OBJ_WALL_TURNS,x
    CLA_KEEP
    CALL MariaObjectStartAnimation
    lda #$0B
    sta OBJ_FRAME,x
    rts

; @original MariaKind2Walk 6E:C9A4
; WHAT IT DOES: States 1 and 6 of kind 2, walking: hit, it turns (MariaKind2Turn); it moves and falls, animates while
; it has an animation; below the screen it is cleared. On the way down, a mark of bit 5 under it leaps it
; (MariaKind2Leap) and solid ground lands it (MariaKind2Land); then a bit-5 mark at its feet leaps it, bit 3 a step
; ahead climbs it (MariaKind2Step); with nothing of bit 1 ahead it goes to the edge check (MariaKind2Edge); else a
; wall: its turns counted down, a turn (state 3) while some are left, else state 4.
; HOW: MariaObjectHitByChecked's carry; MariaObjectMove, MariaObjectFallCapped, MariaObjectAnimationTick; the probes
; below and at offsets (MariaObjectProbeBelowAny, MariaObjectProbeBelow, MariaObjectProbeAt, MariaObjectProbeAtBit1).
; OBJ_Y's high byte is compared with 1 and $FF (8-bit); OBJ_VY's sign is one 16-bit load (N as the original, kept by SEP for BMI; Z, A differ and the next load sets A).
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaKind2Walk:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectHitByChecked
    bcc @r102
    jmp MariaKind2Turn
@r102:
    CALL MariaObjectMove
    CALL MariaObjectFallCapped
    lda OBJ_WORK_A,x
    beq MariaKind2Walk_at0
    CALL MariaObjectAnimationTick
MariaKind2Walk_at0:
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$01
    bne MariaKind2Walk_at1
    jmp MariaKind2Clear
MariaKind2Walk_at1:
    cmp #$FF
    beq MariaKind2Walk_at2
    rep #$20
.a16
    lda OBJ_VY,y
    sep #$20
.a8
    bmi MariaKind2Walk_at2
    lda #$08
    CALL MariaObjectProbeBelowAny
    beq MariaKind2Walk_at2
    and #$20
    beq MariaKind2Walk_at3
    jmp MariaKind2Leap
MariaKind2Walk_at3:
    lda #$00
    CALL MariaObjectProbeBelow
    bne @r127
    jmp MariaKind2Land
@r127:
MariaKind2Walk_at2:
    lda #$00
    CALL MariaObjectProbeBelowAny
    and #$20
    beq MariaKind2Walk_at4
    jmp MariaKind2Leap
MariaKind2Walk_at4:
    lda #$00
    ldy #$08
    CALL MariaObjectProbeAt
    and #$08
    beq MariaKind2Walk_at5
    jmp MariaKind2Step
MariaKind2Walk_at5:
    ldy OBJ_FACING_LEFT,x
    lda MariaKind2WallAhead,y
    CLY_KEEP
    CALL MariaObjectProbeAtBit1
    beq MariaKind2Edge
    dec OBJ_WALL_TURNS,x
    bne MariaKind2Turn
MariaKind2Walk_at6:
    lda #$04
    bra MariaKind2Turn_at0

; @original MariaKind2Turn 6E:CA10
; WHAT IT DOES: Turns kind 2 from a wall or a hit: state 3 while it has turns left in OBJ_WALL_TURNS, else state 4; Y
; speed entry 3, X speed entry 2 the way it faces, frame $0C.
; HOW: The velocity tables, MariaObjectFacingVelocity.
; Entry: X the object. Exit: X kept.
MariaKind2Turn:
.a8
.i8
    lda OBJ_WALL_TURNS,x
    beq MariaKind2Walk_at6
    lda #$03
MariaKind2Turn_at0:
    sta OBJ_STATE,x
    lda #$03
    CALL MariaSetVelocityYFromTable
    lda #$02
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    lda #$0C
    sta OBJ_FRAME,x
    rts

; @original MariaKind2Edge 6E:CA2D
; WHAT IT DOES: Kind 2 with nothing ahead of it: once its Y speed's high byte is $FF (rising), a mark of bit 5 under
; it, 8 rows below or at its feet, leaps it.
; HOW: MariaObjectProbeBelowAny twice; the JMP to MariaKind2Leap.
; OBJ_VY's high byte alone is compared with $FF: 8-bit read by Y doubled.
; Entry: X the object. Exit: X kept.
MariaKind2Edge:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_VY+1,y
    cmp #$FF
    beq MariaKind2Edge_at0
    rts
MariaKind2Edge_at0:
    lda #$08
    CALL MariaObjectProbeBelowAny
    and #$20
    beq MariaKind2Edge_at1
    jmp MariaKind2Leap
MariaKind2Edge_at1:
    lda #$00
    CALL MariaObjectProbeBelowAny
    and #$20
    beq MariaKind2Edge_at2
    jmp MariaKind2Leap
MariaKind2Edge_at2:
    rts

; @original MariaKind2Land 6E:CA4E
; WHAT IT DOES: Lands kind 2 on the ground 8 rows below it: its Y up by the row the probe left in zTemp02, no Y speed
; or fraction, animation 4, state 2.
; HOW: MariaObjectProbeBelowAny, the subtract, MariaObjectStopY, MariaObjectStartAnimation.
; OBJ_Y's low byte alone is lowered by the row in zTemp02 (no borrow into the high byte, as the original): 8-bit by Y doubled.
; Entry: X the object. Exit: X kept; its callers read nothing else.
MariaKind2Land:
.a8
.i8
    lda #$08
    CALL MariaObjectProbeBelowAny
    txa
    asl a
    tay
    lda OBJ_Y,y
    sec
    sbc <zTemp02
    sta OBJ_Y,y
    CALL MariaObjectStopY
    stz OBJ_Y_FRAC,x
    lda #$04
    CALL MariaObjectStartAnimation
    lda #$02
    sta OBJ_STATE,x
    rts

; @original MariaKind2State2 6E:CA6F
; WHAT IT DOES: State 2 of kind 2: on a screen past the first (OBJ_X_HI not zero) with its X from $10 to $EF there,
; it is cleared; else it walks on (MariaKind2Walk2).
; HOW: OBJ_X_HI and OBJ_X_LO; on into MariaKind2Clear, or a branch to MariaKind2Walk2.
; OBJ_X is tested by its halves (high byte zero, low byte $10 to $EF): 8-bit reads by Y doubled.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaKind2State2:
.a8
.i8
    ldx <zRichterObject
    txa
    asl a
    tay
    lda OBJ_X+1,y
    beq MariaKind2Walk2
    lda OBJ_X,y
    cmp #$F0
    bcs MariaKind2Walk2
    cmp #$10
    bcc MariaKind2Walk2

; @original MariaKind2Clear 6E:CA81
; WHAT IT DOES: Clears kind 2's object.
; HOW: The tail JMP to ClearObject through the kernel's vector.
; Entry: X the object. Exit: X kept.
MariaKind2Clear:
.a8
.i8
    JUMP VecClearObject

; @original MariaKind2Walk2 6E:CA84
; @stop CAD4
; WHAT IT DOES: Kind 2 walking in state 2: hit, it turns; it animates and moves; 8 rows below it, bit 7 of the answer
; lifts it by the row in zTemp02. Otherwise with nothing solid ahead and below, or something of bit 1 ahead, it drops
; (MariaKind2Drop); under bit 4 straight below, Y speed entry $0E.
; HOW: MariaObjectHitByChecked, MariaObjectAnimationTick, MariaObjectMove; MariaObjectProbe, MariaObjectProbeAtSolid,
; MariaObjectProbeAtBit1; MariaKind2FloorAhead and MariaKind2DropAhead by the facing.
; OBJ_Y's low byte alone is lowered by the row in zTemp02 (no borrow into the high byte, as the original): 8-bit by Y doubled.
; Entry: X the object. Exit: X kept.
MariaKind2Walk2:
.a8
.i8
    CALL MariaObjectHitByChecked
    bcc @r250
    jmp MariaKind2Turn
@r250:
    CALL MariaObjectAnimationTick
    CALL MariaObjectMove
    lda #$08
    sta <zTemp06
    stz <zTemp07
    stz <zTemp04
    stz <zTemp05
    CALL MariaObjectProbe
    and #$80
    bne MariaKind2Walk2_at0
    ldy OBJ_FACING_LEFT,x
    lda MariaKind2FloorAhead,y
    ldy #$08
    CALL MariaObjectProbeAtSolid
    beq MariaKind2Drop
    ldy OBJ_FACING_LEFT,x
    lda MariaKind2DropAhead,y
    ldy #$02
    CALL MariaObjectProbeAtBit1
    bne MariaKind2Drop
    ldy #$08
    CLA_KEEP
    CALL MariaObjectProbeAtSolid
    and #$10
    beq MariaKind2Walk2_at1
    lda #$0E
    CALL MariaSetVelocityYFromTable
MariaKind2Walk2_at1:
    rts
MariaKind2Walk2_at0:
    txa
    asl a
    tay
    lda OBJ_Y,y
    sec
    sbc <zTemp02
    sta OBJ_Y,y
    rts

; @original MariaKind2Leap 6E:CAD8
; WHAT IT DOES: Kind 2 leaps: Y speed entry 3, X speed entry $0A the way it faces; animation 4 unless it is in state 6
; already; state 6.
; HOW: The velocity tables, MariaObjectFacingVelocity, MariaObjectStartAnimation.
; Entry: X the object. Exit: X kept.
MariaKind2Leap:
.a8
.i8
    lda #$03
    CALL MariaSetVelocityYFromTable
    lda #$0A
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    lda OBJ_STATE,x
    cmp #$06
    beq MariaKind2Leap_at0
    lda #$04
    CALL MariaObjectStartAnimation
MariaKind2Leap_at0:
    lda #$06
    sta OBJ_STATE,x
    rts

; @original MariaKind2Drop 6E:CAF7
; WHAT IT DOES: Kind 2 drops: Y speed entry 3, animation 5, state 1.
; HOW: MariaSetVelocityYFromTable, MariaObjectStartAnimation.
; Entry: X the object. Exit: X kept; its callers read nothing else.
MariaKind2Drop:
.a8
.i8
    lda #$03
    CALL MariaSetVelocityYFromTable
    lda #$05
    CALL MariaObjectStartAnimation
    lda #$01
    sta OBJ_STATE,x
    rts

; @original MariaKind2Air 6E:CB07
; WHAT IT DOES: States 3 and 4 of kind 2, in the air: it moves and falls; below the screen it is cleared. In state 3
; on the way down, a bit-5 mark under it leaps it and solid ground lands it (then walks, state 2, live); with nothing
; below, bit 3 at its feet climbs it; otherwise the edge check.
; HOW: MariaObjectMove, MariaObjectFallCapped; MariaObjectProbeBelowAny, MariaObjectProbeBelow, MariaObjectProbeAt;
; MariaKind2Land, the velocity table, MariaObjectFacingVelocity.
; OBJ_Y's high byte is compared with 1 and $FF (8-bit); OBJ_VY's sign is one 16-bit load (N as the original, kept by SEP for BMI; Z, A differ and the next load sets A).
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaKind2Air:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectMove
    CALL MariaObjectFallCapped
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$01
    bne MariaKind2Air_at0
    jmp MariaKind2Clear
MariaKind2Air_at0:
    cmp #$FF
    beq MariaKind2Air_at1
    lda OBJ_STATE,x
    cmp #$04
    beq MariaKind2Air_at1
    rep #$20
.a16
    lda OBJ_VY,y
    sep #$20
.a8
    bmi MariaKind2Air_at1
    lda #$08
    CALL MariaObjectProbeBelowAny
    beq MariaKind2Air_at2
    and #$20
    beq MariaKind2Air_at3
    jmp MariaKind2Leap
MariaKind2Air_at3:
    lda #$00
    CALL MariaObjectProbeBelow
    beq MariaKind2Air_at4
MariaKind2Air_at1:
    jmp MariaKind2Edge
MariaKind2Air_at4:
    jsr MariaKind2Land
    lda #$01
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    lda #$02
    sta OBJ_STATE,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    rts
MariaKind2Air_at2:
    lda #$00
    ldy #$08
    CALL MariaObjectProbeAt
    and #$08
    beq MariaKind2Air_at1

; @original MariaKind2Step 6E:CB62
; WHAT IT DOES: Kind 2 climbs a step: its Y up by the row in zTemp02 and down 6, no Y speed, X speed entry 6 the way
; it faces, state 5, animation $0A.
; HOW: The subtract and add, MariaObjectStopY, the velocity table, MariaObjectFacingVelocity, the tail JMP to
; MariaObjectSetAnimation.
; OBJ_Y's low byte alone is lowered by zTemp02 and raised by 6 (no carry or borrow into the high byte, as the original): 8-bit by Y doubled.
; Entry: X the object. Exit: X kept.
MariaKind2Step:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y,y
    sec
    sbc <zTemp02
    sta OBJ_Y,y
    lda #$06
    clc
    adc OBJ_Y,y
    sta OBJ_Y,y
    CALL MariaObjectStopY
    lda #$06
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    lda #$05
    sta OBJ_STATE,x
    lda #$0A
    JUMP MariaObjectSetAnimation

; @original MariaKind2State5 6E:CB89
; WHAT IT DOES: State 5 of kind 2, on the step: on a screen past the first with its X from $10 to $EF it is cleared; hit, it turns; it
; animates; in camera mode $17 its speed follows the scroll (MariaKind2Special); it moves; with something of bit 1
; ahead it goes up 6 rows and drops on with X speed entry 7 and Y speed entry 0.
; HOW: OBJ_X_HI and OBJ_X_LO, the tail JMP to ClearObject; MariaObjectHitByChecked, MariaObjectAnimationTick,
; MariaObjectMove, MariaObjectProbeAtBit1 with MariaKind2StepAhead by the facing; MariaKind2Drop and the velocity tables.
; OBJ_X is tested by its halves and OBJ_Y's low byte alone is moved up 6 (no carry into the high byte, as the original): 8-bit by Y doubled.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaKind2State5:
.a8
.i8
    ldx <zRichterObject
    txa
    asl a
    tay
    lda OBJ_X+1,y
    beq MariaKind2State5_at0
    lda OBJ_X,y
    cmp #$F0
    bcs MariaKind2State5_at0
    cmp #$10
    bcc MariaKind2State5_at0
    JUMP VecClearObject
MariaKind2State5_at0:
    CALL MariaObjectHitByChecked
    bcc MariaKind2State5_at1
    jmp MariaKind2Turn
MariaKind2State5_at1:
    CALL MariaObjectAnimationTick
    lda CameraMode
    cmp #$17
    bne MariaKind2State5_at2
    jsr MariaKind2Special
MariaKind2State5_at2:
    CALL MariaObjectMove
    ldy OBJ_FACING_LEFT,x
    lda MariaKind2StepAhead,y
    ldy #$02
    CALL MariaObjectProbeAtBit1
    beq MariaKind2State5_at3
    txa
    asl a
    tay
    lda #$FA
    clc
    adc OBJ_Y,y
    sta OBJ_Y,y
    jsr MariaKind2Drop
    lda #$07
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    lda #$00
    CALL MariaSetVelocityYFromTable
MariaKind2State5_at3:
    rts

; @original MariaKind2Special 6E:CBDF
; WHAT IT DOES: Kind 2 in camera mode $17: off screen 0 its Y speed is $0080 and it moves against the scroll
; (MariaObjectAgainstScroll); on the last screen ($0E) from X $58 on, Y speed $0480 and nothing more.
; HOW: ScrollXHiScreen (read twice); the stores; MariaObjectAgainstScroll.
; OBJ_VY = $0080 or $0480 is one 16-bit store; OBJ_X's low byte alone is compared with $58 (8-bit).
; Entry: X the object. Exit: X kept; its caller reads nothing else.
MariaKind2Special:
.a8
.i8
    lda ScrollXHiScreen
    beq MariaKind2Special_at0
    lda ScrollXHiScreen
    cmp #$0E
    beq MariaKind2Special_at1
MariaKind2Special_at2:
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0080
    sta OBJ_VY,y
    sep #$20
.a8
    CALL MariaObjectAgainstScroll
MariaKind2Special_at0:
    rts
MariaKind2Special_at1:
    txa
    asl a
    tay
    lda OBJ_X,y
    cmp #$58
    bcc MariaKind2Special_at2
    rep #$20
.a16
    lda #$0480
    sta OBJ_VY,y
    sep #$20
.a8
    rts
