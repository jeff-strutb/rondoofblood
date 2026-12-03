; The enemy routines of asm/rondo/object/enemies_unsorted.s converted for the SA-1: object routines of the stage overlays whose enemy kinds the
; original lists together. Conventions: snes/game/player_input.s's head; macros: huc.inc, slot.inc.
;
; The tables and animation lists the routines read are the disc's own, as the overlay held them, declared by @disc lines (the lists
; the routines hand to StepObjectFrames in zTemp10-11 are local tables of this file: the callee reads them in the data bank it was called
; with). The words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit (rep #$20 runs, the slot doubled in an index register).

.p816
.include "state.inc"
.include "slot.inc"

.export EnterStateFourOnFlag, SetHitboxFromFrame, TurnAngleBack
.export AdvanceOnTimer, LaunchOnTimer, SetHitboxFromFrameFive
.export EnterStateFiveOnPlayerState9, StopAndPickPhase


.segment "CODE"
.a8
.i8

; @original EnterStateFourOnFlag 70:B868
; WHAT IT DOES: Switches an object that is not yet in state 4 into state 4, with its animation
; list restarted, once bit 7 of OBJ_HIT_STATUS is set.
; HOW: Reads the state and the flag once each; clears the two animation counters and stores 4.
; Entry: X object. Exit: A and flags as the last compare, AND or load left them. X and Y kept.
; D clear.
EnterStateFourOnFlag:
    .a8
    .i8
    lda OBJ_STATE,x
    cmp #$04
    beq @out
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @out
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
@out:
    rts

; @original SetHitboxFromFrame 70:B260
; WHAT IT DOES: Loads an object's hitbox (dx, dy, half width, half height: OBJ_HITBOX_DX, OBJ_HITBOX_DY, OBJ_HITBOX_HALF_W, OBJ_HITBOX_HALF_H)
; from a four-byte row of a table, picked by the object's animation frame through a second table
; of row numbers; no frame, or a row number 0, clears the last two.
; HOW: Reads the frame (OBJ_FRAME), the row number at $B292 + frame - 1, then the four bytes at
; $BA2E + 4 * (row - 1).
; Entry: X object. Exit: A the last byte loaded (0 when cleared), N and Z from it, Y the
; table offset, C the last shift's carry. X kept. D clear.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 24
; @disc bytes SetHitboxFromFrameTable 70:B292 80
; @disc bytes SetHitboxFromFrameHitboxDx 70:BA2E 84
SetHitboxFromFrame:
    .a8
    .i8
    lda OBJ_FRAME,x
    beq @none
    sec
    sbc #$01
    tay
    lda SetHitboxFromFrameTable,y
    beq @none
    dec a
    asl a
    asl a
    tay
    lda SetHitboxFromFrameHitboxDx,y
    sta OBJ_HITBOX_DX,x
    lda SetHitboxFromFrameHitboxDx+1,y
    sta OBJ_HITBOX_DY,x
    lda SetHitboxFromFrameHitboxDx+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda SetHitboxFromFrameHitboxDx+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts
@none:
    stz OBJ_HITBOX_HALF_W,x
    stz OBJ_HITBOX_HALF_H,x
    rts

; @original TurnAngleBack 70:B3B9
; WHAT IT DOES: Turns an object's 16-bit angle (OBJ_WORK_F high, OBJ_WORK_G low) back by $0080;
; once it passes below zero, sets bit 2 of the stage flag byte zField8E, shows frame 1,
; switches the hitbox on (2) and moves the object to its next state.
; HOW: A two-byte subtract, low byte first; the borrow decides.
; Entry: X object. Exit: plain: A the new high byte, N Z C V from that subtract; borrowed: A 2,
; N and Z from the new state, C 0, V from the subtract. X and Y kept. D clear.
TurnAngleBack:
    .a8
    .i8
    lda OBJ_WORK_G,x
    sec
    sbc #$80
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    sbc #$00
    sta OBJ_WORK_F,x
    bcs @out
    lda <zField8E
    ora #$04
    sta <zField8E
    lda #$01
    sta OBJ_FRAME,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@out:
    rts

; @original AdvanceOnTimer 70:B5ED
; WHAT IT DOES: Counts an object's life timer down; when it reaches zero, loads OBJ_WORK_E, the
; angle pair and OBJ_WORK_H from a four-byte row of a table picked by its next kind, and moves it
; to its next state.
; HOW: DEC of the timer in memory; on zero, the row at $B614 + 4 * next kind.
; Entry: X object. Exit: timer left: A kept, N and Z from the new timer. Moved on: A the last
; byte loaded, Y the row offset, N and Z from the new state, C bit 6 of the next kind. X kept.
; D clear.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes AdvanceOnTimerWorkE 70:B614 64
AdvanceOnTimer:
    .a8
    .i8
    dec OBJ_WORK_D,x
    bne @out
    lda OBJ_START_ARG,x
    asl a
    asl a
    tay
    lda AdvanceOnTimerWorkE,y
    sta OBJ_WORK_E,x
    lda AdvanceOnTimerWorkE+1,y
    sta OBJ_WORK_F,x
    lda AdvanceOnTimerWorkE+2,y
    sta OBJ_WORK_G,x
    lda AdvanceOnTimerWorkE+3,y
    sta OBJ_WORK_H,x
    inc OBJ_STATE,x
@out:
    rts

; @original LaunchOnTimer 70:B578
; WHAT IT DOES: Counts an object's life timer down; when it runs out the object shows frame
; next kind + $12, takes its two high speed bytes (X and Y) from a two-byte table row of its
; next kind, and moves to its next state.
; HOW: DEC of the timer in memory; on zero, the add, the row at $B59B + 2 * next kind. No 16-bit quantity: the speeds' high bytes are set alone (byte stores, the slot doubled in X, X pushed and pulled); A at exit and N, Z are the original's (the table read and the INC); C and V differ from the original (the doubling of the slot) and are dead: the object loop reads no flag.
; Entry: X object. Exit: timer left: A kept, N and Z from the new timer. Moved on: A the second
; table byte, Y the row offset, N and Z from the new state, C bit 7 of the next kind, V from
; the add of $12. X kept. D clear.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes LaunchOnTimerVxHi 70:B59B 32
LaunchOnTimer:
    .a8
    .i8
    dec OBJ_WORK_D,x
    bne @out
    lda OBJ_START_ARG,x
    clc
    adc #$12
    sta OBJ_FRAME,x
    lda OBJ_START_ARG,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    lda LaunchOnTimerVxHi,y
    sta OBJ_VX+1,x              ; the speeds' high bytes alone (byte data)
    lda LaunchOnTimerVxHi+1,y
    sta OBJ_VY+1,x
    plx
    inc OBJ_STATE,x
@out:
    rts

; @original SetHitboxFromFrameFive 70:AE0E
; WHAT IT DOES: Loads an object's hitbox (OBJ_HITBOX_DX, OBJ_HITBOX_DY, OBJ_HITBOX_HALF_W, OBJ_HITBOX_HALF_H) from the
; four-byte row at $BC13 picked by its frame less 5.
; HOW: Four loads from the row.
; Entry: X object. Exit: A the last byte, N and Z from it, Y the row offset, C the last shift's
; carry, V from the frame subtract. X kept. D clear.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 22
; @disc bytes SetHitboxFromFrameFiveHitboxDx 70:BC13 254
SetHitboxFromFrameFive:
    .a8
    .i8
    lda OBJ_FRAME,x
    sec
    sbc #$05
    asl a
    asl a
    tay
    lda SetHitboxFromFrameFiveHitboxDx,y
    sta OBJ_HITBOX_DX,x
    lda SetHitboxFromFrameFiveHitboxDx+1,y
    sta OBJ_HITBOX_DY,x
    lda SetHitboxFromFrameFiveHitboxDx+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda SetHitboxFromFrameFiveHitboxDx+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original EnterStateFiveOnPlayerState9 70:B240
; WHAT IT DOES: When the player (slot 0) is in state 9 and the object is in state 3, turns the
; object to face right, restarts its frame list, clears OBJ_SUBSTATE and moves it to state 5.
; HOW: Two compares, then the stores.
; Entry: X object. Exit: A and flags as the last compare or load left them. X and Y kept.
; D clear.
EnterStateFiveOnPlayerState9:
    .a8
    .i8
    lda OBJ_STATE
    cmp #$09
    bne @out
    lda OBJ_STATE,x
    cmp #$03
    bne @out
    stz OBJ_FACING_LEFT,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@out:
    rts

; @original StopAndPickPhase 70:B82C
; WHAT IT DOES: Stops an object (clears OBJ_WORK_I and its four speed bytes), then sets OBJ_SUBSTATE
; from a table of eight bytes at $B84B picked by the low three bits of a counter, OBJ_WORK_K,
; which it then advances.
; HOW: Five clears, a table read, an INC in memory. 16-bit: OBJ_VX and OBJ_VY cleared by word stores (the slot doubled in X, X pushed and pulled); A at exit and the flags are the original's (the table read and the INC).
; Entry: X object. Exit: A the table byte, Y its index, N and Z from the counter's new value.
; X kept. D clear.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes StopAndPickPhaseSubstate 70:B84B 8
StopAndPickPhase:
    .a8
    .i8
    stz OBJ_WORK_I,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VX,x
    stz OBJ_VY,x
    sep #$20
    .a8
    plx
    lda OBJ_WORK_K,x
    and #$07
    tay
    lda StopAndPickPhaseSubstate,y
    sta OBJ_SUBSTATE,x
    inc OBJ_WORK_K,x
    rts

