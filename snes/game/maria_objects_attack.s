; Maria's attack object and item 5: asm/rondo/object/maria_objects_attack.s converted for the SA-1 (12 routines). Conventions: snes/game/player_input.s's head.

.p816
.include "state.inc"

.export MariaAttackObject, MariaAttackStart, MariaAttackFly, MariaAttackFall
.export MariaAttackReturn, MariaItem5, MariaItem5Pair, MariaItem5Start
.export MariaItem5Fly, MariaObjectState2Work6, MariaItem5Fall, MariaItem5Return

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc code MariaAttackStates 6E:C773 4
; @disc bytes MariaAttackAngles 6E:C823 2
; @disc code MariaItem5States 6E:C8E5 4


; @original MariaAttackObject 6E:C76D
; WHAT IT DOES: The handler of kind 1, her attack's object: its state's step (MariaAttackStates: start, fly, fall,
; return).
; HOW: MariaStateDoubled, then the JMP (table,X).
; Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
; reads nothing else.
MariaAttackObject:
.a8
.i8
    CALL MariaStateDoubled
    jmp (MariaAttackStates,x)

; @original MariaAttackStart 6E:C77B
; WHAT IT DOES: Starts her attack's object: from her (facing and sprite flip), $0A across and $0D up from her ($0A
; across and 3 down when she crouches), an 8 by 8 hitbox $04 to the left, live; its X speed from entry 0 the way it
; faces, Y speed entry 1, falling by $FFF0 a frame, OBJ_WORK_N 5; then animation 0 and its next state.
; HOW: MariaObjectFromPlayer, MariaObjectAtPlayer, the velocity tables, MariaObjectFacingVelocity; on into
; MariaObjectStartAnimation.
; Entry: zRichterObject the slot. Exit: X the slot (the result); its callers read only X after it.
MariaAttackStart:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectFromPlayer
    lda #$0A
    sta <zTemp04
    lda #$F3
    sta <zTemp06
    CALL MariaObjectAtPlayer
    lda OBJ_STATE
    cmp #$02
    bne MariaAttackStart_at0
    lda #$0A
    sta <zTemp04
    lda #$03
    sta <zTemp06
    CALL MariaObjectAtPlayer
MariaAttackStart_at0:
    lda #$08
    sta OBJ_HITBOX_HALF_H,x
    lda #$08
    sta OBJ_HITBOX_HALF_W,x
    lda #$FC
    sta OBJ_HITBOX_DX,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$00
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    lda #$01
    CALL MariaSetVelocityYFromTable
    lda #$F0
    sta OBJ_FALL_LO,x
    lda #$FF
    sta OBJ_FALL_HI,x
    lda #$05
    sta OBJ_WORK_N,x
    lda #$00
    JUMP MariaObjectStartAnimation  ; the original runs on into it

; @original MariaAttackFly 6E:C7DA
; WHAT IT DOES: Her attack's object flying out: its animation runs, it moves and falls, and it slows; when its X
; speed changes sign it turns: Y speed entry 2, falling by $0006 a frame, animation 1 and its next state.
; HOW: MariaObjectAnimationTick, MariaObjectMove, MariaObjectFallCapped, MariaObjectAccelerate (Z clear on the sign's
; change); the tail JMP to MariaObjectStartAnimation.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaAttackFly:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectAnimationTick
    CALL MariaObjectMove
    CALL MariaObjectFallCapped
    CALL MariaObjectAccelerate
    beq MariaAttackFly_at0
    lda #$02
    CALL MariaSetVelocityYFromTable
    lda #$06
    sta OBJ_FALL_LO,x
    lda #$00
    sta OBJ_FALL_HI,x
    lda #$01
    JUMP MariaObjectStartAnimation
MariaAttackFly_at0:
    rts

; @original MariaAttackFall 6E:C7FF
; WHAT IT DOES: Her attack's object after its turn: cleared when it reaches her; otherwise it moves and falls, and
; when its animation ends it takes the angle back toward her by its facing (MariaAttackAngles, into OBJ_WORK_D),
; animation 2 and its next state.
; HOW: MariaObjectNearPlayer (C set when it is at her), MariaObjectApplyVelocity, MariaObjectFallCapped,
; MariaObjectAnimationRunning; the tail JMPs to ClearObject and MariaObjectStartAnimation.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaAttackFall:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectNearPlayer
    bcs MariaAttackFall_at0
    CALL MariaObjectApplyVelocity
    CALL MariaObjectFallCapped
    CALL MariaObjectAnimationRunning
    bne MariaAttackFall_at1
    ldy OBJ_FACING_LEFT,x
    lda MariaAttackAngles,y
    sta OBJ_WORK_D,x
    lda #$02
    JUMP MariaObjectStartAnimation
MariaAttackFall_at1:
    rts
MariaAttackFall_at0:
    JUMP VecClearObject

; @original MariaAttackReturn 6E:C825
; WHAT IT DOES: Her attack's object homing back: cleared when it reaches her; otherwise it moves, its animation
; runs, and it is pointed at speed $0300 at her hitbox's middle (her Y moved by her OBJ_HITBOX_DY, and $0D up unless
; she crouches, for the angle, then put back).
; HOW: MariaObjectNearPlayer, MariaObjectApplyVelocity, MariaObjectAnimationTick; her Y on the stack around
; AngleToPlayer and SetVelocityFromAngle (the kernel's vectors at $404B and $4048).
; Her OBJ_Y is saved as one word, moved by her hitbox's Y offset (sign-extended to 16 bits) and by $FFF3 with 16-bit adds, then restored by one 16-bit pull; the speed $0300 is one 16-bit store to zTemp00-01. The 16-bit adds' flags are not read (the next instructions load A); zTemp00, the original's scratch sign byte, is no longer written.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaAttackReturn:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectNearPlayer
    bcs MariaAttackFall_at0
    CALL MariaObjectApplyVelocity
    CALL MariaObjectAnimationTick
    rep #$20
.a16
    lda OBJ_Y
    pha
    sep #$20
.a8
    lda OBJ_HITBOX_DY
    rep #$20
.a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    clc
    adc OBJ_Y
    sta OBJ_Y
    sep #$20
.a8
    lda OBJ_STATE
    cmp #$02
    beq MariaAttackReturn_at1
    rep #$20
.a16
    clc
    lda OBJ_Y
    adc #$FFF3
    sta OBJ_Y
    sep #$20
.a8
MariaAttackReturn_at1:
    CALL VecAngleToPlayer
    pha
    rep #$20
.a16
    lda #$0300
    sta <zTemp00
    sep #$20
.a8
    pla
    CALL VecSetVelocityFromAngle
    rep #$20
.a16
    pla
    sta OBJ_Y
    sep #$20
.a8
    rts

; @original MariaItem5 6E:C8DF
; WHAT IT DOES: The handler of kind 5, item 5: its state's step (MariaItem5States: start, fly, fall, return).
; HOW: MariaStateDoubled, then the JMP (table,X).
; Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
; reads nothing else.
MariaItem5:
.a8
.i8
    CALL MariaStateDoubled
    jmp (MariaItem5States,x)

; @original MariaItem5Pair 6E:C8ED
; WHAT IT DOES: The first of item 5's pair (slot 5 or 8): puts the second in the next slot, then starts this one
; facing the other way from her.
; HOW: Entered by MariaItem5Start's branch, with her facing on the stack: OBJ_KIND 5 one slot up, her facing
; flipped, then the start's tail.
; Entry: X the slot; her facing on the stack (MariaItem5Start's PHA). Exit: X the slot (the result).
MariaItem5Pair:
.a8
.i8
    inx
    lda #$05
    sta OBJ_KIND,x
    dex
    bra MariaItem5Start_at0

; @original MariaItem5Start 6E:C8F6
; WHAT IT DOES: Starts item 5 as her attack's object starts, with X speed entry 4, Y speed entry 5, falling by $0044
; a frame and sprite attribute $85. From slot 5 or 8 it is the first of a pair (MariaItem5Pair).
; HOW: Her facing on the stack; MariaAttackStart; the velocity tables and MariaObjectFacingVelocity.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaItem5Start:
.a8
.i8
    lda OBJ_FACING_LEFT
    pha
    ldx <zRichterObject
    cpx #$05
    beq MariaItem5Pair
    cpx #$08
    beq MariaItem5Pair
    bra MariaItem5Start_at1
MariaItem5Start_at0:
    lda OBJ_FACING_LEFT
    eor #$01
    and #$01
    sta OBJ_FACING_LEFT
MariaItem5Start_at1:
    jsr MariaAttackStart
    lda #$04
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    lda #$05
    CALL MariaSetVelocityYFromTable
    lda #$44
    sta OBJ_FALL_LO,x
    lda #$00
    sta OBJ_FALL_HI,x
    lda #$85
    sta OBJ_SPRITE_ATTR,x
    pla
    sta OBJ_FACING_LEFT
    rts

; @original MariaItem5Fly 6E:C934
; WHAT IT DOES: Item 5 flying out: as her attack's object.
; HOW: The tail JMP to MariaAttackFly.
; Entry: zRichterObject the slot. Exit: as MariaAttackFly: X the slot (the result).
MariaItem5Fly:
.a8
.i8
    jmp MariaAttackFly

; @original MariaObjectState2Work6 6E:C937
; WHAT IT DOES: In state 2, sets an object's OBJ_WORK_A to 6. Nothing is known to reach it: it follows
; MariaItem5Fly's jump and no call, jump or table found goes to it.
; HOW: A compare of OBJ_STATE with 2.
; Entry: X the object. Exit: X kept.
MariaObjectState2Work6:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$02
    beq MariaObjectState2Work6_at0
    rts
MariaObjectState2Work6_at0:
    lda #$06
    sta OBJ_WORK_A,x
    rts

; @original MariaItem5Fall 6E:C945
; WHAT IT DOES: Item 5 after its turn: as her attack's object.
; HOW: The tail JMP to MariaAttackFall.
; Entry: zRichterObject the slot. Exit: as MariaAttackFall: X the slot (the result).
MariaItem5Fall:
.a8
.i8
    jmp MariaAttackFall

; @original MariaItem5Return 6E:C948
; WHAT IT DOES: Item 5 homing back: as her attack's object.
; HOW: The tail JMP to MariaAttackReturn.
; Entry: zRichterObject the slot. Exit: as MariaAttackReturn: X the slot (the result).
MariaItem5Return:
.a8
.i8
    jmp MariaAttackReturn
