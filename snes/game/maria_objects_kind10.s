; Maria's kind 10 and item 4's extra: asm/rondo/object/maria_objects_kind10.s converted for the SA-1 (10 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are two bytes a slot: slot 0's are read as the original's _LO and _HI bytes
; (NAME, NAME+1), the others by the slot doubled (macros WX, WXX, WY below).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export MariaItem4Extra, MariaItem4ExtraStart, MariaItem4ExtraFollow, MariaItem4ExtraHeld
.export MariaSequenceObject, MariaSequenceObjectStart, MariaSequenceObjectRise, MariaSequenceObjectClear
.export MariaSequenceObjectTurn, MariaSequenceObjectFall

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc code MariaItem4ExtraStates 6E:CDB6 3
; @disc code MariaSequenceObjectStates 6E:CE77 4

; op W,x with the slot in X doubled (the word arrays, two bytes a slot): Y, A, X and every flag as the one original
; instruction leaves them; the flags going in are the ones an ADC or SBC takes.
.macro WX op, W
    phy
    php
    xba
    txa
    asl a
    tay
    xba
    plp
    op W,y
    YKEEP
.endmacro


; @original MariaItem4Extra 6E:CDB0
; WHAT IT DOES: The handler of kind 12, item 4's second object: its state's routine from MariaItem4ExtraStates.
; HOW: MariaStateDoubled, then the JMP (table,X).
; Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
; reads nothing else.
MariaItem4Extra:
    .a8
    .i8
    CALL MariaStateDoubled
    jmp (MariaItem4ExtraStates,x)

; @original MariaItem4ExtraStart 6E:CDBC
; WHAT IT DOES: State 0 of kind 12: while she is in item 4's state on the screen, it waits for her step 1, then takes
; her X and starts falling ($0038 a frame) with animation 7. Out of that state, or with her below the screen, it is
; cleared.
; HOW: Her OBJ_STATE, OBJ_Y_HI and OBJ_SUBSTATE; the JMP to MariaObjectFallStart7, or to ClearObject.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaItem4ExtraStart:
    .a8
    .i8
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$10
    bne MariaItem4ExtraStart_at0
    lda OBJ_Y+1
    dec a
    beq MariaItem4ExtraStart_at0
    lda OBJ_SUBSTATE
    cmp #$01
    bne MariaItem4ExtraStart_at1
    lda OBJ_X
    WX sta, OBJ_X
    JUMP MariaObjectFallStart7
MariaItem4ExtraStart_at1:
    rts
MariaItem4ExtraStart_at0:
MariaItem4ExtraStart_clear:
    JUMP VecClearObject

; @original MariaItem4ExtraFollow 6E:CDDF
; WHAT IT DOES: State 1 of kind 12: from her (facing and flip), animates, moves, takes her X and falls; below the
; screen it is cleared. While she is in item 4's state and it is near her, it goes above her, keeps her X less its own
; in OBJ_HELD_X_OFFSET, and goes to its next state.
; HOW: MariaObjectFromPlayer, MariaObjectAnimationTick, MariaObjectMove, MariaObjectFallCapped, MariaObjectNearPlayer's
; carry, a BSR to MariaObjectAbovePlayer, the tail JMP to MariaObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaItem4ExtraFollow:
    .a8
    .i8
    ldx <zRichterObject
    CALL MariaObjectFromPlayer
    CALL MariaObjectAnimationTick
    CALL MariaObjectMove
    lda OBJ_X
    WX sta, OBJ_X
    CALL MariaObjectFallCapped
    WX lda, OBJ_Y+1
    cmp #$01
    beq MariaItem4ExtraStart_clear
    lda OBJ_STATE
    cmp #$10
    bne MariaItem4ExtraFollow_at0
    CALL MariaObjectNearPlayer
    bcc MariaItem4ExtraFollow_at0
    CALL MariaObjectAbovePlayer
    lda OBJ_X
    sec
    WX sbc, OBJ_X
    sta OBJ_HELD_X_OFFSET,x
    JUMP MariaObjectNextState
MariaItem4ExtraFollow_at0:
    rts

; @original MariaItem4ExtraHeld 6E:CE41
; WHAT IT DOES: State 2 of kind 12, held above her: from her; it animates unless her frame is $42; it stays above
; her at her X less OBJ_HELD_X_OFFSET; when she leaves item 4's state, or is below the screen, it is cleared.
; HOW: MariaObjectFromPlayer, MariaObjectAnimationTick, MariaObjectAbovePlayer; the tail JMPs to ClearObject.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaItem4ExtraHeld:
    .a8
    .i8
    ldx <zRichterObject
    CALL MariaObjectFromPlayer
    lda OBJ_FRAME
    cmp #$42
    beq MariaItem4ExtraHeld_at0
    CALL MariaObjectAnimationTick
MariaItem4ExtraHeld_at0:
    CALL MariaObjectAbovePlayer
    lda OBJ_X
    sec
    sbc OBJ_HELD_X_OFFSET,x
    WX sta, OBJ_X
    lda OBJ_STATE
    cmp #$10
    beq MariaItem4ExtraHeld_at1
    JUMP VecClearObject
MariaItem4ExtraHeld_at1:
    lda OBJ_Y+1
    dec a
    bne MariaItem4ExtraHeld_at2
    JUMP VecClearObject
MariaItem4ExtraHeld_at2:
    rts

; @original MariaSequenceObject 6E:CE71
; WHAT IT DOES: The handler of kind 10, the object of her pad sequence's move: its state's routine from
; MariaSequenceObjectStates (start, rise, turn, fall).
; HOW: MariaStateDoubled, then the JMP (table,X).
; Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
; reads nothing else.
MariaSequenceObject:
    .a8
    .i8
    CALL MariaStateDoubled
    jmp (MariaSequenceObjectStates,x)

; @original MariaSequenceObjectStart 6E:CE7F
; WHAT IT DOES: State 0 of kind 10: from her (facing and flip) at her place, X speed entry 3 the way it faces,
; OBJ_WORK_N $0D, a hitbox $1E by $0C at 15 across and 3 down, live; animation 0 and its next state; frame $11.
; HOW: MariaObjectFromPlayer, MariaObjectAtPlayerPlace, MariaSetVelocityXFromTable, MariaObjectFacingVelocity,
; MariaObjectStartAnimation.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaSequenceObjectStart:
    .a8
    .i8
    ldx <zRichterObject
    CALL MariaObjectFromPlayer
    CALL MariaObjectAtPlayerPlace
    lda #$03
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    lda #$0D
    sta OBJ_WORK_N,x
    lda #$06
    sta OBJ_HITBOX_HALF_H,x
    lda #$0F
    sta OBJ_HITBOX_HALF_W,x
    lda #$03
    sta OBJ_HITBOX_DY,x
    lda #$0F
    sta OBJ_HITBOX_DX,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    CLA_KEEP
    CALL MariaObjectStartAnimation
    lda #$11
    sta OBJ_FRAME,x
    rts

; @original MariaSequenceObjectRise 6E:CEB7
; WHAT IT DOES: State 1 of kind 10: while she is in the sequence's state it moves; at her frame $47 it stops along X
; and goes to its next state; either way its frame follows hers (MariaObjectFrameFromPlayer). Out of that state it is
; cleared.
; HOW: Her OBJ_STATE and OBJ_FRAME; MariaObjectMove, MariaObjectStopX, MariaObjectNextState, on into
; MariaObjectFrameFromPlayer; the branch to MariaSequenceObjectClear.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaSequenceObjectRise:
    .a8
    .i8
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$11
    bne MariaSequenceObjectClear
    CALL MariaObjectMove
    lda OBJ_FRAME
    cmp #$47
    beq @sk167
    JUMP MariaObjectFrameFromPlayer
@sk167:
    CALL MariaObjectStopX
    CALL MariaObjectNextState
    JUMP MariaObjectFrameFromPlayer  ; the original runs on into it

; @original MariaSequenceObjectClear 6E:CEE7
; WHAT IT DOES: Clears kind 10's object when she has left the sequence's state.
; HOW: The tail JMP to ClearObject through the kernel's vector.
; Entry: X the object. Exit: X kept.
MariaSequenceObjectClear:
    .a8
    .i8
    JUMP VecClearObject

; @original MariaSequenceObjectTurn 6E:CEEA
; WHAT IT DOES: State 2 of kind 10: while she is in the sequence's state it moves with its frame following hers; at
; her frame $46 it sets off: timer $20, X speed entry 5 the way it faces, Y speed entry 3, a fall of $0024 a frame, no
; hitbox, and its next state. Out of that state it is cleared.
; HOW: MariaObjectMove, a BSR to MariaObjectFrameFromPlayer; the velocity tables, MariaObjectFacingVelocity; the tail
; JMP to MariaObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaSequenceObjectTurn:
    .a8
    .i8
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$11
    bne MariaSequenceObjectClear
    CALL MariaObjectMove
    CALL MariaObjectFrameFromPlayer
    lda OBJ_FRAME
    cmp #$46
    beq MariaSequenceObjectTurn_at0
    rts
MariaSequenceObjectTurn_at0:
    lda #$20
    sta OBJ_HURT_TIMER,x
    lda #$05
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    lda #$03
    CALL MariaSetVelocityYFromTable
    lda #$24
    sta OBJ_FALL_LO,x
    lda #$00
    sta OBJ_FALL_HI,x
    stz OBJ_HITBOX_ON,x
    JUMP MariaObjectNextState

; @original MariaSequenceObjectFall 6E:CF22
; WHAT IT DOES: State 3 of kind 10: until its timer runs out it moves and falls, shows frame $12 and keeps its mark
; on; then it is cleared.
; HOW: DEC of OBJ_HURT_TIMER; MariaObjectMove, MariaObjectFallCapped, MariaObjectMarkOn; the tail JMP to ClearObject.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaSequenceObjectFall:
    .a8
    .i8
    ldx <zRichterObject
    dec OBJ_HURT_TIMER,x
    beq MariaSequenceObjectFall_at0
    CALL MariaObjectMove
    CALL MariaObjectFallCapped
    lda #$12
    sta OBJ_FRAME,x
    CALL MariaObjectMarkOn
    rts
MariaSequenceObjectFall_at0:
    JUMP VecClearObject
