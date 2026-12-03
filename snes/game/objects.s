; The object system's routines the player's code calls: asm/rondo/object/lifecycle.s's clears and
; asm/rondo/object/motion.s's moves, converted for the SA-1, with the kernel's vectors to them
; (asm/rondo/system/vectors.s). Conventions: snes/game/player_input.s's head.
;
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached with the slot doubled; the routines take
; the slot in X as the original's do, and keep Y by pushing it while it holds the doubled slot.

.p816
.include "state.inc"

.export VecClearObject, ClearObject, ClearObjectExceptPlace, VecApplyVelocityX, VecApplyVelocityY
.export ApplyVelocityX, ApplyVelocityY

.segment "CODE"
.a8
.i8

; @original VecClearObject 69:4054
; WHAT IT DOES: The kernel's vector to ClearObject. HOW: A jump. Entry, exit: as ClearObject.
VecClearObject:
.a8
.i8
    jmp ClearObject

; @original VecApplyVelocityX 69:4060
; WHAT IT DOES: The kernel's vector to ApplyVelocityX. HOW: A jump. Entry, exit: as ApplyVelocityX.
VecApplyVelocityX:
.a8
.i8
    jmp ApplyVelocityX

; @original VecApplyVelocityY 69:4063
; WHAT IT DOES: The kernel's vector to ApplyVelocityY. HOW: A jump. Entry, exit: as ApplyVelocityY.
VecApplyVelocityY:
.a8
.i8
    jmp ApplyVelocityY

; @original ClearObject 69:59ED
; WHAT IT DOES: Empties an object slot: its kind, state, sprite set, frame and place, then everything else
; (runs on into ClearObjectExceptPlace). The five arrays at $2858-$29B8 are not cleared, as the original.
; HOW: STZ by slot; the place's words by the slot doubled in Y, Y kept.
; Entry: X object. Exit: A, X, Y and flags kept.
ClearObject:
.a8
.i8
    php
    stz OBJ_KIND,x
    stz OBJ_STATE,x
    stz OBJ_SPRITE_SET,x
    stz OBJ_FRAME,x
    stz OBJ_X_FRAC,x
    stz OBJ_Y_FRAC,x
    pha
    phy
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_X,y
    sta OBJ_Y,y
    sep #$20
.a8
    ply
    pla
    plp

; @original ClearObjectExceptPlace 69:5A0B
; WHAT IT DOES: Empties every field of an object slot but its kind, state, sprite set, frame and place.
; HOW: STZ by slot; the speeds' words by the slot doubled in Y, Y kept.
; Entry: X object. Exit: A, X, Y and flags kept.
ClearObjectExceptPlace:
.a8
.i8
    php
    stz OBJ_FACING_LEFT,x
    stz OBJ_SPRITE_ATTR,x
    stz OBJ_SUBSTATE,x
    stz OBJ_WORK_A,x
    stz OBJ_SCROLL_BAND,x
    stz OBJ_HURT_TIMER,x
    stz OBJ_SPRITE_FLIP,x
    stz OBJ_START_ARG,x
    stz OBJ_EVENT_ID,x
    stz OBJ_LOOP_FLAGS,x
    stz OBJ_PACE,x
    stz OBJ_HIT_STATUS,x
    stz OBJ_HIT_REACTION,x
    stz OBJ_HITBOX_ON,x
    stz OBJ_HEALTH,x
    stz OBJ_WORK_B,x
    stz OBJ_WORK_C,x
    stz OBJ_HIT_TAKEN,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_WORK_D,x
    stz OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    stz OBJ_WORK_G,x
    stz OBJ_WORK_H,x
    stz OBJ_WORK_I,x
    stz OBJ_WORK_J,x
    stz OBJ_WORK_K,x
    stz OBJ_WORK_L,x
    stz OBJ_WORK_M,x
    stz OBJ_WORK_N,x
    stz OBJ_WORK_O,x
    stz OBJ_WORK_P,x
    stz OBJ_HITBOX_DX,x
    stz OBJ_HITBOX_HALF_W,x
    stz OBJ_HITBOX_DY,x
    stz OBJ_HITBOX_HALF_H,x
    stz OBJ_INVULN_TIMER,x
    stz OBJ_SAVED_ATTR,x
    pha
    phy
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    sta OBJ_VY,y
    sep #$20
.a8
    ply
    pla
    plp
    rts

; @original ApplyVelocityY 69:55F6
; WHAT IT DOES: Moves an object by its Y speed: the speed's low byte into the fraction, its high byte
; (sign-extended through zTemp10) into the position, with the carries.
; HOW: OBJ_Y_FRAC by slot (8-bit add of the speed's low byte, its carry kept); the speed's high byte sign-extended to 16 bits is added
; with that carry to the OBJ_Y word by one 16-bit add (C, V, N as the original's last add; Z and A differ: XBA makes A the sum's
; high byte again, N and Z from it, C and V untouched); the slot doubled in Y, Y kept. zTemp10, the original's scratch sign byte,
; is no longer written.
; Entry: X object. Exit: A the position's high byte, N, Z, C and V from its add; X and Y kept.
ApplyVelocityY:
.a8
.i8
    phy
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    xba
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    pha
    sep #$20
.a8
    lda OBJ_VY,y
    clc
    adc OBJ_Y_FRAC,x
    sta OBJ_Y_FRAC,x
    rep #$20
.a16
    pla
    adc OBJ_Y,y
    sta OBJ_Y,y
    sep #$20
.a8
    ply
    xba
    rts

; @original ApplyVelocityX 69:561B
; WHAT IT DOES: Moves an object by its X speed, as ApplyVelocityY.
; HOW: As ApplyVelocityY with OBJ_X_FRAC, OBJ_VX and OBJ_X.
; Entry: X object. Exit: A the position's high byte, N, Z, C and V from its add; X and Y kept.
ApplyVelocityX:
.a8
.i8
    phy
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VX,y
    xba
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    pha
    sep #$20
.a8
    lda OBJ_VX,y
    clc
    adc OBJ_X_FRAC,x
    sta OBJ_X_FRAC,x
    rep #$20
.a16
    pla
    adc OBJ_X,y
    sta OBJ_X,y
    sep #$20
.a8
    ply
    xba
    rts
