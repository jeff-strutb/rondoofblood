; Maria's ladder and ledge states: asm/rondo/object/maria_climb.s converted for the SA-1. The tables are the disc's, read at build time.
; Where the original branches into the middle of a short routine of another file (MariaJumpPressed+3 and +5, MariaUseItem+8: a CLC or
; SEC and an RTS) the two instructions are written here; MariaUseItem+28 (the item throw) is a jump to MariaUseItem_p1C.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.

.p816
.include "state.inc"
.include "huc.inc"

.export MariaStateClimbLow, MariaClimbMove, MariaClimbPad, MariaClimbLowFrame
.export MariaClimbAttack, MariaClimbWait, MariaClimbAcross, MariaClimbTurn
.export MariaClimbUp, MariaStateClimbHigh, MariaClimbHighFrame, MariaClimbLetGo
.export MariaReadAtOffset, MariaJumpOrClimb, MariaNotePressesB, MariaOrForcedPressB
.export MariaItemOrAttack

.segment "CODE"
.a8
.i8

; @original MariaStateClimbLow 6D:AD1A
; WHAT IT DOES: States 5 and 6, the hold on the ledge ahead: the step's handler from MariaClimbLowSteps (hold, wait,
; across, turn, up, the item crash).
; HOW: MariaStepIndex, then the JMP (table,X).
; Entry: nothing. Exit: nothing its caller reads.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; MariaClimbLowSteps: six words by OBJ_SUBSTATE: states 5 and 6 (MariaStateClimbLow)
; @disc load scene 1
; @disc rets MariaClimbLowSteps 6D:AD20 6 pick=A4E7:MariaCrashFrame,AE08:MariaClimbLowFrame,AE71:MariaClimbWait,AE77:MariaClimbAcross,AEE2:MariaClimbTurn,AF31:MariaClimbUp
MariaStateClimbLow:
.a8
.i8
    CALL MariaStepIndex
    rep #$20
.a16
    lda MariaClimbLowSteps,x
    pha
    sep #$20
.a8
    rts

; @original MariaClimbMove 6D:AD2C
; WHAT IT DOES: On a ledge: stopped, unless her animation has just gone to a new step, when she moves by her state's
; speeds ($0200 or $FE00 across and down).
; HOW: MariaStopMoving; OBJ_ANIMATION_AT kept in zClimbStepBefore around MariaAnimationRunning; MariaClimbMoveSpeeds by
; state less 5 doubled.
; OBJ_VX and OBJ_VY (slot 0) are each set to a table byte as the high byte, low byte 0, by one 16-bit load, mask and store (XBA swaps the first byte up); A, N, Z, C differ and her caller reads nothing of them.
; Entry: nothing. Exit: nothing its callers read (each goes on to MariaNotePressesB, which loads A first).
; MariaClimbMoveSpeeds: her X and Y speed high bytes on a ledge's step, by state less 5 doubled (MariaClimbMove)
; @disc load scene 1
; @disc bytes MariaClimbMoveSpeeds 6D:AD5B 8
MariaClimbMove:
.a8
.i8
    CALL MariaStopMoving
    lda OBJ_ANIMATION_AT
    sta <zClimbStepBefore
    CALL MariaAnimationRunning
    beq @to1
    lda OBJ_ANIMATION_AT
    cmp <zClimbStepBefore
    beq @to1
    lda OBJ_STATE
    sec
    sbc #$05
    asl a
    tay
    rep #$20
.a16
    lda MariaClimbMoveSpeeds,y
    xba
    and #$FF00
    sta OBJ_VX
    lda MariaClimbMoveSpeeds,y
    and #$FF00
    sta OBJ_VY
    sep #$20
.a8
@to1:
    rts

; @original MariaClimbPad 6D:AD63
; WHAT IT DOES: The pad on a ledge's hold: a climbing direction (MariaClimbPadsA, B, and C when the pad's second
; forced press is clear) with neither button held starts her animation again; a turning direction
; (MariaClimbTurnPadsA, B, and C when the forced press is clear) held for eight frames (zFieldC4) changes her hold:
; animation, frame, facing and state from the tables, her animation stopped, step 0, no X or Y fraction.
; HOW: zPadHeld's directions compared with the tables by state less 5; INC of zFieldC4; MariaSetAnimation with
; OBJ_ANIMATION by the tail JMP.
; Entry: nothing. Exit: nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
; MariaClimbPadsA: the first pad she holds to climb, by state less 5 (MariaClimbPad)
; @disc load scene 1
; @disc bytes MariaClimbPadsA 6D:ADDC 4
; MariaClimbPadsB: the second (MariaClimbPad)
; @disc load scene 1
; @disc bytes MariaClimbPadsB 6D:ADE0 4
; MariaClimbPadsC: the third, without the pad's second forced press (MariaClimbPad)
; @disc load scene 1
; @disc bytes MariaClimbPadsC 6D:ADE4 4
; MariaClimbTurnPadsA: the first pad she holds to change her hold, by state less 5 (MariaClimbPad)
; @disc load scene 1
; @disc bytes MariaClimbTurnPadsA 6D:ADE8 4
; MariaClimbTurnPadsB: the second (MariaClimbPad)
; @disc load scene 1
; @disc bytes MariaClimbTurnPadsB 6D:ADEC 4
; MariaClimbTurnPadsC: the third, with the pad's second forced press (MariaClimbPad)
; @disc load scene 1
; @disc bytes MariaClimbTurnPadsC 6D:ADF0 4
; MariaClimbTurnAnimations: her OBJ_ANIMATION in the new hold (MariaClimbPad)
; @disc load scene 1
; @disc bytes MariaClimbTurnAnimations 6D:ADF4 4
; MariaClimbTurnFrames: her frame in the new hold (MariaClimbPad)
; @disc load scene 1
; @disc bytes MariaClimbTurnFrames 6D:ADF8 4
; MariaClimbTurnFacings: her facing in the new hold (MariaClimbPad)
; @disc load scene 1
; @disc bytes MariaClimbTurnFacings 6D:ADFC 4
; MariaClimbTurnStates: her state in the new hold (MariaClimbPad)
; @disc load scene 1
; @disc bytes MariaClimbTurnStates 6D:AE00 8
MariaClimbPad:
.a8
.i8
    lda OBJ_STATE
    sec
    sbc #$05
    tay
    lda <zPadHeld
    and #$F0
    cmp MariaClimbPadsA,y
    beq @at0
    cmp MariaClimbPadsB,y
    beq @at0
    TST_KEEP $FF, PadForcedPressB
    bne @at1
    cmp MariaClimbPadsC,y
    beq @at0
@at1:
    lda <zPadHeld
    and #$F0
    cmp MariaClimbTurnPadsA,y
    beq @at2
    cmp MariaClimbTurnPadsB,y
    beq @at2
    TST_KEEP $FF, PadForcedPressB
    beq @at3
    rts
@at3:
    cmp MariaClimbTurnPadsC,y
    beq @at2
    rts
@to1:
    inc <zFieldC4
    rts
@at2:
    lda <zFieldC4
    cmp #$07
    bcc @to1
    stz <zFieldC4
    lda MariaClimbTurnAnimations,y
    sta OBJ_WORK_A
    lda #$FF
    sta OBJ_HURT_TIMER
    lda MariaClimbTurnFrames,y
    sta OBJ_FRAME
    lda MariaClimbTurnFacings,y
    sta OBJ_FACING_LEFT
    lda MariaClimbTurnStates,y
    sta OBJ_STATE
    stz OBJ_SUBSTATE
    stz OBJ_X_FRAC
    stz OBJ_Y_FRAC
    rts
@at0:
    TST_KEEP $03, <zPadHeld
    beq @at4
    rts
@at4:
    lda OBJ_WORK_A
    JUMP MariaSetAnimation

; @original MariaClimbLowFrame 6D:AE08
; WHAT IT DOES: Step 0 of the hold on the ledge ahead (states 5 and 6): the move, the presses, letting go on the jump;
; once her animation has stopped: the pad override of the hold set, frame 5, and a look ahead (MariaClimbLowLooks):
; with nothing there, she goes up (step 4, animation 0, the walking speed, OBJ_ANIMATION $15); else the item crash,
; the attack, or the pad.
; HOW: MariaClimbMove, MariaNotePressesB, MariaJumpOrClimb and MariaClimbLetGo; MariaReadAtOffset; MariaTryItemCrash,
; MariaItemOrAttack, MariaClimbPad by their tail JMPs; MariaSetAnimationZero, MariaSpeedWalk.
; Entry: nothing. Exit: nothing its caller reads.
; MariaClimbLowLooks: the MariaReadAtOffset offset of states 5 and 6's look ahead (MariaClimbLowFrame)
; @disc load scene 1
; @disc bytes MariaClimbLowLooks 6D:AE64 2
MariaClimbLowFrame:
.a8
.i8
    jsr MariaClimbMove
    jsr MariaNotePressesB
    jsr MariaJumpOrClimb
    bcc @at0
    jmp MariaClimbLetGo
@at0:
    lda OBJ_HURT_TIMER
    cmp #$FF
    beq @at1
    rts
@at1:
    lda OBJ_STATE
    sec
    sbc #$05
    tax
    lda #$01
    sta PadOverrides,x
    lda #$05
    sta OBJ_FRAME
    lda OBJ_STATE
    sec
    sbc #$05
    tax
    ldy MariaClimbLowLooks,x
    jsr MariaReadAtOffset
    and #$04
    beq @at2
    CALL MariaTryItemCrash
    bcc @at3
    JUMP MariaCrashInAir
@at3:
    jsr MariaItemOrAttack
    bcc @to1
    jmp MariaClimbAttack
@to1:
    jmp MariaClimbPad
@at2:
    lda #$04
    sta OBJ_SUBSTATE
    CALL MariaSetAnimationZero
    CALL MariaSpeedWalk
    lda #$15
    sta OBJ_WORK_A
    rts

; @original MariaClimbAttack 6D:AE66
; WHAT IT DOES: Her attack from a ledge: what the attack button said (MariaAttack); if her attack's object started,
; animation $20 and step 1 in the state she is in.
; HOW: MariaAttack's Z; the JMP into MariaStandAttack past its state's store.
; Entry: nothing. Exit: nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
MariaClimbAttack:
.a8
.i8
    CALL MariaAttack
    beq @at0
    rts
@at0:
    lda #$20
    JUMP MariaStandAttack_animate

; @original MariaClimbWait 6D:AE71
; WHAT IT DOES: A step of the hold that waits on her animation; when it has stopped, she is back in her ledge's hold.
; HOW: MariaAnimationWait, which ends the step while the animation runs; the tail JMP to MariaClimbHold.
; Entry: nothing. Exit: nothing its caller reads.
MariaClimbWait:
.a8
.i8
    CALL MariaAnimationRunning       ; the original's MariaAnimationWait drops this routine's return address unless the animation ended
    beq :+
    rts
:
    JUMP MariaClimbHold

; @original MariaClimbAcross 6D:AE77
; WHAT IT DOES: Step 2 of a hold, going across to the ledge's edge: the jump lets go into a jump; while PlayerClimbReach
; is not zero she moves a pixel a frame toward the edge ($0100 or $FF00) with her animation; at the edge, on the
; ledge ahead frame 6 for 6 frames and the next step, on the ledge behind animation $13 and step 0; she faces up the
; ledge and stops.
; HOW: MariaJumpOrClimb and the JMP to MariaJump; DEC or INC of the reach; MariaAnimationTick; MariaClimbFacings by
; state less 5 or 7; the tail JMP to MariaStopX.
; OBJ_VX (slot 0) = $0100 or $FF00 is one 16-bit store; A, N, Z differ and her caller reads nothing of them.
; Entry: nothing. Exit: nothing its caller reads.
; MariaClimbFacings: her facing as she goes up from a ledge, by state less 5 or 7 (MariaClimbAcross)
; @disc load scene 1
; @disc bytes MariaClimbFacings 6D:AF27 4
MariaClimbAcross:
.a8
.i8
    jsr MariaJumpOrClimb
    bcc @at0
    JUMP MariaJump
@at0:
    lda PlayerClimbReach
    beq @at1
    bmi @at2
    CALL MariaAnimationTick
    rep #$20
.a16
    lda #$0100
    sta OBJ_VX
    sep #$20
.a8
    dec PlayerClimbReach
    rts
@at2:
    CALL MariaAnimationTick
    rep #$20
.a16
    lda #$FF00
    sta OBJ_VX
    sep #$20
.a8
    inc PlayerClimbReach
    rts
@at1:
    lda OBJ_STATE
    cmp #$07
    bcs @to1
    lda #$06
    sta OBJ_FRAME
    lda #$06
    sta OBJ_HURT_TIMER
    inc OBJ_SUBSTATE
    lda OBJ_STATE
    sec
    sbc #$05
@at3:
    tay
    lda MariaClimbFacings,y
    sta OBJ_FACING_LEFT
    stz OBJ_X_FRAC
    stz OBJ_Y_FRAC
    JUMP MariaStopX
@to1:
    stz OBJ_SUBSTATE
    pha
    lda #$13
    CALL MariaSetAnimation
    pla
    sec
    sbc #$07
    tay
    bra @at3

; @original MariaClimbTurn 6D:AEE2
; WHAT IT DOES: Step 3 of the hold on the ledge ahead: the jump lets go; when the timer runs out, with the hold's pad
; (MariaClimbTurnPads) held she turns (animation $12, step 0), else she is back in the hold.
; HOW: MariaJumpOrClimb and the JMP to MariaJump; DEC of OBJ_HURT_TIMER; the AND with zPadHeld; MariaSetAnimation or a
; branch to MariaClimbHold.
; Entry: nothing. Exit: nothing its caller reads.
; MariaClimbTurnPads: the pad that turns her hold, by state less 5 (MariaClimbTurn)
; @disc load scene 1
; @disc bytes MariaClimbTurnPads 6D:AF2B 6
MariaClimbTurn:
.a8
.i8
    jsr MariaJumpOrClimb
    bcc @at0
    JUMP MariaJump
@at0:
    dec OBJ_HURT_TIMER
    beq @at1
    rts
@at1:
    lda OBJ_STATE
    sec
    sbc #$05
    tay
    lda <zPadHeld
    and MariaClimbTurnPads,y
    bne :+
    JUMP MariaClimbHold
:
    lda #$12
    CALL MariaSetAnimation
    stz OBJ_SUBSTATE
    rts

; @original MariaClimbUp 6D:AF31
; WHAT IT DOES: Step 4, going up onto the ledge: when her animation has stopped, she stands.
; HOW: MariaAnimationRunning's Z; the tail JMP to MariaStand.
; Entry: nothing. Exit: nothing its caller reads.
MariaClimbUp:
.a8
.i8
    CALL MariaAnimationRunning
    beq @at0
    rts
@at0:
    JUMP MariaStand

; @original MariaStateClimbHigh 6D:AF3A
; WHAT IT DOES: States 7 and 8, the hold on the ledge behind her: the step's handler from MariaClimbHighSteps (hold,
; wait, across, wait, wait, the item crash).
; HOW: MariaStepIndex, then the JMP (table,X).
; Entry: nothing. Exit: nothing its caller reads.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; MariaClimbHighSteps: six words by OBJ_SUBSTATE: states 7 and 8 (MariaStateClimbHigh)
; @disc load scene 1
; @disc rets MariaClimbHighSteps 6D:AF40 6 pick=A4E7:MariaCrashFrame,AE71:MariaClimbWait,AE77:MariaClimbAcross,AF4C:MariaClimbHighFrame
MariaStateClimbHigh:
.a8
.i8
    CALL MariaStepIndex
    rep #$20
.a16
    lda MariaClimbHighSteps,x
    pha
    sep #$20
.a8
    rts

; @original MariaClimbHighFrame 6D:AF4C
; WHAT IT DOES: Step 0 of the hold on the ledge behind her (states 7 and 8): the move, the presses, letting go on the
; jump; once her animation has stopped: frame 5, the hold's pad override set; the item crash, the attack; then a look
; (by state less 7, doubled, plus 4): with bit 2 there, the pad; else she stands.
; HOW: as MariaClimbLowFrame, with PadOverrides from its third byte and the tail JMPs to MariaClimbPad and MariaStand.
; Entry: nothing. Exit: nothing its caller reads.
MariaClimbHighFrame:
.a8
.i8
    jsr MariaClimbMove
    jsr MariaNotePressesB
    jsr MariaJumpOrClimb
    bcc @to1
    jmp MariaClimbLetGo
@to1:
    lda OBJ_HURT_TIMER
    cmp #$FF
    beq @at0
    rts
@at0:
    lda #$05
    sta OBJ_FRAME
    lda OBJ_STATE
    sec
    sbc #$07
    tay
    lda #$01
    sta PadOverrides+2,y
    CALL MariaTryItemCrash
    bcc @at1
    JUMP MariaCrashInAir
@at1:
    jsr MariaItemOrAttack
    bcc @at2
    jmp MariaClimbAttack
@at2:
    lda OBJ_STATE
    sec
    sbc #$07
    asl a
    clc
    adc #$04
    tay
    jsr MariaReadAtOffset
    and #$04
    beq @at3
    jmp MariaClimbPad
@at3:
    JUMP MariaStand

; @original MariaClimbLetGo 6D:AF9B
; WHAT IT DOES: Lets go of the ledge on the jump: the pad's overrides and second forced press cleared, the turn count
; cleared; with down held, she drops if there is a ladder below her (and stays with none); else she jumps.
; HOW: MariaClearPadOverrides; TST of zPadHeld; MariaLadderCheck's carry; the tail JMPs to MariaToFall and MariaJump.
; Entry: nothing. Exit: nothing its callers read.
MariaClimbLetGo:
.a8
.i8
    CALL MariaClearPadOverrides
    stz PadForcedPressB
    stz <zFieldC6
    TST_KEEP $40, <zPadHeld
    beq @at0
    CALL MariaLadderCheck
    bcs @at1
    rts
@at1:
    stz PlayerMayLeaveTop
    JUMP MariaToFall
@at0:
    stz PlayerMayLeaveTop
    JUMP MariaJump

; @original MariaReadAtOffset 6D:BAC7
; WHAT IT DOES: RichterReadAtOffset in Maria's overlay: reads the terrain at a point offset from her own X and Y low
; bytes by a pair from MariaProbeOffsets.
; HOW: X low plus the table's byte at Y into zTemp00; Y low plus the next becomes the row, its carry the Y high's; the
; tail JMP to MariaReadOnScreen.
; Entry: Y the offset into MariaProbeOffsets. Exit: A the answer (the result); its callers test its bit 2 and read
; nothing else.
; MariaProbeOffsets: the X and Y offsets of MariaReadAtOffset's point from her own: pairs by the offset
; @disc load scene 1
; @disc bytes MariaProbeOffsets 6D:BADA 44
MariaReadAtOffset:
.a8
.i8
    lda OBJ_X
    clc
    adc MariaProbeOffsets,y
    sta <zTemp00
    lda OBJ_Y
    clc
    adc MariaProbeOffsets+1,y
    JUMP MariaReadOnScreen

; @original MariaJumpOrClimb 6D:BB7A
; WHAT IT DOES: RichterJumpOrClimb in Maria's overlay: with the jump pressed, the pad's second forced press is
; cleared and, with down held, the answer is whether there is a ladder below her (MariaLadderCheck); else the jump.
; HOW: A BSR to MariaJumpPressed; its CLC and SEC tails; the tail JMP to MariaLadderCheck.
; Entry: nothing. Exit: C (the result): set when the jump is pressed and down is not held, or down is held and
; MariaLadderCheck found a ladder; its callers branch on C and read nothing else.
MariaJumpOrClimb:
.a8
.i8
    CALL MariaJumpPressed
    bcc @stub1
    stz PadForcedPressB
    TST_KEEP $40, <zPadHeld
    beq @stub2
    JUMP MariaLadderCheck
@stub1:
    clc
    rts
@stub2:
    sec
    rts

; @original MariaNotePressesB 6D:BC14
; WHAT IT DOES: Keeps this frame's presses of buttons II and I in the pad's second forced press.
; HOW: Bit 1 of zPadPressed by a BSR to MariaOrForcedPressB, ORed in once more, then bit 0, on into it.
; Entry: nothing. Exit: nothing its callers read (each goes on to MariaJumpOrClimb, which reads none of it).
MariaNotePressesB:
.a8
.i8
    lda <zPadPressed
    and #$02
    jsr MariaOrForcedPressB
    ora PadForcedPressB
    sta PadForcedPressB
    lda <zPadPressed
    and #$01

; @original MariaOrForcedPressB 6D:BC24
; WHAT IT DOES: ORs A into the pad's second forced press.
; HOW: ORA, STA.
; Entry: A the bits. Exit: A the new PadForcedPressB (the result), which MariaNotePressesB ORs in again.
MariaOrForcedPressB:
.a8
.i8
    ora PadForcedPressB
    sta PadForcedPressB
    rts

; @original MariaItemOrAttack 6D:BC2B
; WHAT IT DOES: On a ledge: the attack button (MariaUseItem); if it did nothing, with button II held and up pressed,
; her item thrown as MariaUseItem throws it with down held.
; HOW: A BSR to MariaUseItem; BBR1 of zPadHeld, TST of zPadPressed; branches into MariaUseItem's CLC and its throw.
; Entry: nothing. Exit: C (the result) set when an item was used, from the press or a throw; its callers branch on C
; and read nothing else.
MariaItemOrAttack:
.a8
.i8
    CALL MariaUseItem
    bcc @to1
    rts
@to1:
    BBR_KEEP 1, <zPadHeld, @stub1
    TST_KEEP $10, <zPadPressed
    beq @stub2
    JUMP MariaUseItem_p1C
@stub1:
    clc
    rts
@stub2:
    clc
    rts

