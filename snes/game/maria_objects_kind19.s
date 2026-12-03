; Maria's kind 19: asm/rondo/object/maria_objects_kind19.s converted for the SA-1 (10 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are two bytes a slot: slot 0's are read as the original's _LO and _HI bytes
; (NAME, NAME+1), the others by the slot doubled (Y := 2 * X, made once where a routine needs it).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export MariaKind11, MariaKind18, MariaKind19, MariaKind19Start
.export MariaKind19Aim, MariaKind19Wait, MariaKind19Fall, MariaKind19WaitLast
.export MariaKind19End, MariaObjectAimAtPlace

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc code MariaKind19States 6E:DA83 6
; @disc bytes MariaKind19TargetsX 6E:DBB5 10
; @disc bytes MariaKind19TargetsY 6E:DBBF 10
; @disc bytes MariaKind19Animations 6E:DBC9 10
; @disc bytes MariaKind19Waits 6E:DBD3 10

; @original MariaKind11 6E:D9B3
; WHAT IT DOES: The handler of kind 11, a falling piece: in state 0 a hitbox $1C square, live, OBJ_WORK_N $0D,
; animation $15, sprite set 3, and its next state; after, it moves with its animation and is cleared when the
; animation has stopped.
; HOW: OBJ_STATE; MariaObjectSetAnimation, MariaObjectNextState; MariaObjectMove, MariaObjectAnimationRunning's Z,
; ClearObject by the tail JMP.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaKind11:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    bne MariaKind11_at0
    lda #$0E
    sta OBJ_HITBOX_HALF_H,x
    sta OBJ_HITBOX_HALF_W,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$0D
    sta OBJ_WORK_N,x
    lda #$15
    CALL MariaObjectSetAnimation
    lda #$03
    sta OBJ_SPRITE_SET,x
    JUMP MariaObjectNextState
MariaKind11_at0:
    CALL MariaObjectMove
    CALL MariaObjectAnimationRunning
    bne MariaKind11_at1
    JUMP VecClearObject
MariaKind11_at1:
    rts

; @original MariaKind18 6E:DA25
; WHAT IT DOES: The handler of kind 18. State 0: cleared when she is hit; at her frame $50 its next state, sprite set
; 1, frame $2A, and her place plus (9, -$0F) with her flip and facing. After: at her frame $50 the same place; at $51
; and $52 her place plus (7, -$14); at any other frame a kind 3 slot is claimed and it is cleared.
; HOW: Her OBJ_STATE and OBJ_FRAME; MariaObjectNextState, MariaObjectFromPlayer, MariaObjectAtPlayer with zTemp04 and
; zTemp06; MariaClaimKind3Slot, ClearObject by the tail JMP.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaKind18:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    bne MariaKind18_at0
    lda OBJ_STATE
    cmp #$09
    bne MariaKind18_at1
    JUMP VecClearObject
MariaKind18_at1:
    lda OBJ_FRAME
    cmp #$50
    beq MariaKind18_at2
    rts
MariaKind18_at2:
    CALL MariaObjectNextState
    lda #$01
    sta OBJ_SPRITE_SET,x
    lda #$2A
    sta OBJ_FRAME,x
MariaKind18_at3:
    CALL MariaObjectFromPlayer
    lda #$09
    sta <zTemp04
    lda #$F1
    sta <zTemp06
    CALL MariaObjectAtPlayer
    rts
MariaKind18_at0:
    lda OBJ_FRAME
    cmp #$50
    beq MariaKind18_at3
    cmp #$51
    beq MariaKind18_at4
    cmp #$52
    beq MariaKind18_at4
    CALL MariaClaimKind3Slot
    JUMP VecClearObject
MariaKind18_at4:
    lda #$07
    sta <zTemp04
    lda #$EC
    sta <zTemp06
    CALL MariaObjectAtPlayer
    JUMP MariaObjectFromPlayer

; @original MariaKind19 6E:DA7D
; WHAT IT DOES: The handler of kind 19: its state's routine from MariaKind19States (start, aim, wait, fall, wait for
; slot 14, end).
; HOW: MariaStateDoubled, then the JMP (table,X).
; Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
; reads nothing else.
MariaKind19:
.a8
.i8
    CALL MariaStateDoubled
    jmp (MariaKind19States,x)

; @original MariaKind19Start 6E:DA8F
; WHAT IT DOES: Kind 19's state 0: from slot 5, slots 6 to 14 become kind $13 too; each takes a hitbox $10 high and
; $0A wide, live, OBJ_WORK_N $0B, her flip and facing, her place plus (2, -2), faces right, and starts its animation
; by slot (MariaKind19Animations).
; HOW: The stores; MariaObjectFromPlayer, MariaObjectAtPlayer; the tail JMP to MariaObjectStartAnimation.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind19Start:
.a8
.i8
    ldx <zRichterObject
    cpx #$05
    bne MariaKind19Start_at0
    lda #$13
    CLY_KEEP
MariaKind19Start_at1:
    sta OBJ_KIND+6,y
    iny
    cpy #$09
    bne MariaKind19Start_at1
MariaKind19Start_at0:
    lda #$08
    sta OBJ_HITBOX_HALF_H,x
    lda #$05
    sta OBJ_HITBOX_HALF_W,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$0B
    sta OBJ_WORK_N,x
    CALL MariaObjectFromPlayer
    lda #$02
    sta <zTemp04
    lda #$FE
    sta <zTemp06
    CALL MariaObjectAtPlayer
    txa
    sec
    sbc #$05
    tay
    stz OBJ_FACING_LEFT,x
    lda MariaKind19Animations,y
    JUMP MariaObjectStartAnimation

; @original MariaKind19Aim 6E:DAD0
; WHAT IT DOES: Kind 19's state 1: its animation, its aim, its move; once above its place's Y, slot 14 sounds $5F,
; slows time and starts a fade; each takes its wait (MariaKind19Waits), stops, and its next state.
; HOW: MariaObjectAnimationTick, MariaObjectAimAtPlace, MariaObjectApplyVelocity; its Y against MariaKind19TargetsY;
; SoundCommand, TimeSlowMode, zFadeCount, zFadeActive; MariaObjectStop, the tail JMP to MariaObjectNextState. 16-bit: none; OBJ_Y's low byte is compared with the target's byte on its own (byte data), by the slot doubled in Y; the table is read by the slot less 5 (X) in place of Y.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind19Aim:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectAnimationTick
    jsr MariaObjectAimAtPlace
    CALL MariaObjectApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp MariaKind19TargetsY-5,x
    bcc MariaKind19Aim_at0
    rts
MariaKind19Aim_at0:
    cpx #$0E
    bne MariaKind19Aim_at1
    lda #$5F
    CALL VecSoundCommand
    lda #$01
    sta TimeSlowMode
    sta <zFadeCount
    sta <zFadeActive
MariaKind19Aim_at1:
    txa
    sec
    sbc #$05
    tay
    lda MariaKind19Waits,y
    sta OBJ_ANIM_TIMER,x
    CALL MariaObjectStop
    JUMP MariaObjectNextState

; @original MariaKind19Wait 6E:DB0C
; WHAT IT DOES: Kind 19's state 2: its wait counts down every other frame with its animation; when it runs out, the
; Y speed of entry $0F, a fall of $FFC8 a frame (OBJ_FALL_LO and _HI), and its next state.
; HOW: TST of zWaveCounter, DEC of OBJ_ANIM_TIMER; MariaObjectAnimationTick by the tail JMP; MariaSetVelocityYFromTable,
; MariaObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind19Wait:
.a8
.i8
    ldx <zRichterObject
    TST_KEEP $01, <zWaveCounter
    bne MariaKind19Wait_at0
    dec OBJ_ANIM_TIMER,x
    beq MariaKind19Wait_at1
MariaKind19Wait_at0:
    JUMP MariaObjectAnimationTick
MariaKind19Wait_at1:
    lda #$0F
    CALL MariaSetVelocityYFromTable
    lda #$C8
    sta OBJ_FALL_LO,x
    lda #$FF
    sta OBJ_FALL_HI,x
    JUMP MariaObjectNextState

; @original MariaKind19Fall 6E:DB2D
; WHAT IT DOES: Kind 19's state 3: moves and falls; after $20 frames its animation goes back three and is at step 2,
; and its next state.
; HOW: MariaObjectApplyVelocity, MariaObjectFallCapped; INC of OBJ_ANIM_TIMER; DECs of OBJ_ANIMATION, the tail JMP to
; MariaObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind19Fall:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectApplyVelocity
    CALL MariaObjectFallCapped
    inc OBJ_ANIM_TIMER,x
    lda OBJ_ANIM_TIMER,x
    cmp #$20
    bne MariaKind19Fall_at0
    dec OBJ_WORK_A,x
    dec OBJ_WORK_A,x
    dec OBJ_WORK_A,x
    lda #$02
    sta OBJ_ANIMATION_AT,x
    JUMP MariaObjectNextState
MariaKind19Fall_at0:
    rts

; @original MariaKind19WaitLast 6E:DB51
; WHAT IT DOES: Kind 19's state 4: waits until slot 14 is in state 4 too, then its next state.
; HOW: OBJ_STATE of slot 14; the tail JMP to MariaObjectNextState, or MariaKind19Fall's RTS.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind19WaitLast:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE+14
    cmp #$04
    bne MariaKind19Fall_at0
    JUMP MariaObjectNextState

; @original MariaKind19End 6E:DB5D
; WHAT IT DOES: Kind 19's state 5: when its animation has stopped, time back to normal, the fade's count 2, and it is
; cleared.
; HOW: MariaObjectAnimationRunning's Z; the stores; ClearObject by the tail JMP.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind19End:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectAnimationRunning
    beq MariaKind19End_at0
    rts
MariaKind19End_at0:
    stz TimeSlowMode
    lda #$02
    sta <zFadeCount
    JUMP VecClearObject

; @original MariaObjectAimAtPlace 6E:DB6F
; WHAT IT DOES: Turns a kind 19 object toward its place (MariaKind19TargetsX and Y by slot less 5) by up to 8 a frame
; (its angle in OBJ_FLY_ANGLE, kept a multiple of 8), and gives it speed $0100 along it.
; HOW: The place less its own X and Y into zTemp00-03; AngleFromDelta, TurnAngleToward with step 8, SetVelocityFromAngle
; by the tail JMP (the kernel's vectors at $404E, $406C and $4048). 16-bit: the two differences (place less OBJ_X, place less OBJ_Y) are 16-bit subtracts of the 8-bit place (made unsigned by and #$00FF) from the words, each stored to its zTemp pair as one word; the speed $0100 stored to zTemp00-01 as one word (A is saved and pulled back around it); C, V, N are the original's; Z and A differ and nothing reads them (AngleFromDelta loads A at once). Also 16-bit: MariaKind19TargetsX, OBJ_X, zTemp00, MariaKind19TargetsY, OBJ_Y, zTemp02 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; its one caller (MariaKind19Aim) goes on to MariaObjectApplyVelocity, which
; takes X only.
MariaObjectAimAtPlace:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda MariaKind19TargetsX-5,x
    and #$00FF
    sec
    sbc OBJ_X,y
    sta <zTemp00
    lda MariaKind19TargetsY-5,x
    and #$00FF
    sec
    sbc OBJ_Y,y
    sta <zTemp02
    sep #$20
.a8
    CALL VecAngleFromDelta
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_FLY_ANGLE,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$F8
    sta OBJ_FLY_ANGLE,x
    pha
    rep #$20
.a16
    lda #$0100
    sta <zTemp00
    sep #$20
.a8
    pla
    JUMP VecSetVelocityFromAngle
