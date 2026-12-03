; enemies_l8_st23: asm/rondo/object/enemies_l8_st23.s converted for the SA-1, every routine of the original. Conventions: snes/game/CONVENTIONS.md;
; the tables the routines read are the disc's, named by the @disc lines at the end and read when the program is built.
; The object table's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached by the slot doubled: the WD_ macros below (SlotDoubled).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export CountDownThenRestartMusicAndScript, ThrownPieceThenScatterAndLeave

.segment "CODE"
.a8
.i8

; This file's routines use no object word as a 16-bit quantity: the original stores only the high byte of OBJ_VX / OBJ_VY (the low
; byte is left as it is), reads and stores only the low byte of OBJ_Y (compared with an 8-bit constant, no carry into the high
; byte). Those are byte accesses of the word's halves, so they stay 8-bit: the half is reached by the slot doubled, taken from
; SlotDoubled (which leaves A and C alone), in Y; Y is put back, and A, X, Y and the flags are as the original's instruction
; leaves them.
.macro WD_LDA field                     ; lda field,x of the doubled slot: A, N, Z; C and V kept
    phy
    ldy SlotDoubled,x
    lda field,y
    ply
    ora #$00
.endmacro
.macro WD_STA field                     ; sta: every flag kept
    php
    phy
    ldy SlotDoubled,x
    sta field,y
    ply
    plp
.endmacro
.macro WD_STZ field                     ; stz: A and every flag kept
    php
    phy
    pha
    ldy SlotDoubled,x
    lda #$00
    sta field,y
    pla
    ply
    plp
.endmacro

; @original CountDownThenRestartMusicAndScript 70:B488
; WHAT IT DOES: Counts OBJ_WORK_E down; at zero clears OBJ_WORK_D, sets OBJ_WORK_P 1, OBJ_WORK_G and OBJ_WORK_F $E0
; and OBJ_WORK_E $40, goes to the next state, clears bits 3 and 4 of zField8E, plays the track again (CdPlayAgain),
; sets bit 2 of zField8E and bit 1 of OBJ_HITBOX_ON, plays sound $D1 and starts script 1 in the only free script slot
; 3.
; HOW: A memory decrement, stores, RMWs of zField8E, CdPlayAgain, SoundCommand, StartSoleScriptSlot between a PHX and
; a PLX.
; Entry: X object, Y kept for the track and the sound. Exit: as the last instruction that ran.
CountDownThenRestartMusicAndScript:
    .a8
    .i8
    dec OBJ_WORK_E,x
    bne @at0
    stz OBJ_WORK_D,x
    lda #$01
    sta OBJ_WORK_P,x
    lda #$E0
    sta OBJ_WORK_G,x
    sta OBJ_WORK_F,x
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
    RMB_KEEP 3, <zField8E
    RMB_KEEP 4, <zField8E
    CALL VecCdPlayAgain
    lda <zField8E
    ora #$04
    sta <zField8E
    lda #$02
    ora OBJ_HITBOX_ON,x
    sta OBJ_HITBOX_ON,x
    lda #$D1
    CALL VecSoundCommand
    phx
    lda #$01
    ldx #$03
    CALL VecStartSoleScriptSlot
    plx
@at0:
    rts

; @original ThrownPieceThenScatterAndLeave 70:B776
; WHAT IT DOES: In state 0 loads the record, sets the speed X $0800 and Y -$0800 (moved once each) and OBJ_WORK_D 3.
; In state 1 it falls (ApplyVelocityY, ApplyGravity) and steps the list by OBJ_WORK_D until it reaches Y $D0; there it
; stops, shrinks its hit box to 8 by 8, starts four objects of type $AC numbered 0 to 3 in free slots of $30 to $3F,
; plays sound $26, goes to the next state and restarts the animation. In later states, every fourth frame, it starts
; an object of type $9B in the first empty slot of $50 to $54 with a random speed, steps the list and clears itself
; when the list ends.
; HOW: LoadObjectRecord, ApplyVelocityX and Y, ApplyGravity, FindFreeSlotFrom30, StartObjectAtPlace, SoundCommand,
; NextRandom, StepListByNumberTable, ClearObject. The 65816 form: the object's word fields by the slot doubled (WD_
; macros, byte accesses).
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
ThrownPieceThenScatterAndLeave:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$08
    WD_STA OBJ_VX+1
    CALL VecApplyVelocityX
    lda #$F8
    WD_STA OBJ_VY+1
    CALL VecApplyVelocityY
    WD_STZ OBJ_VY+1
    lda #$03
    sta OBJ_WORK_D,x
    rts
@at0:
    dec a
    bne @at1
    CALL VecApplyVelocityY
    CALL VecApplyGravity
    WD_LDA OBJ_Y
    cmp #$D0
    bcs @at2
    JUMP StepListByNumberTable
@at2:
    lda #$D0
    WD_STA OBJ_Y
    lda #$08
    sta OBJ_HITBOX_HALF_W,x
    sta OBJ_HITBOX_HALF_H,x
    lda #$00
    sta <zTemp00
@at3:
    CALL VecFindFreeSlotFrom30
    bcc @LB7D3
    lda #$AC
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_START_ARG,y
    inc a
    cmp #$04
    beq @LB7D3
    sta <zTemp00
    bra @at3
@LB7D3:
    lda #$26
    CALL VecSoundCommand
    inc OBJ_STATE,x
    inc OBJ_WORK_D,x
    CALL ClearAnimationThenStepListByNumber
    rts
@at1:
    TST_KEEP $03, <zWaveCounter
    bne @at4
    ldy #$50
@LB7E9:
    lda OBJ_KIND,y
    bne @at5
    CALL VecClearObjectInY
    lda #$9B
    CALL VecStartObjectAtPlace
    SXY_KEEP
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$07
    WD_STA OBJ_VX+1
    CALL VecApplyVelocityX
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$0F
    WD_STA OBJ_VY+1
    CALL VecApplyVelocityY
    SXY_KEEP
    bra @at4
@at5:
    iny
    cpy #$55
    bne @LB7E9
@at4:
    CALL StepListByNumberTable
    bne @at6
    JUMP VecClearObject
@at6:
    rts

; ---- The disc's tables this file reads (made by tools/snes/logic/gamegen.py at build time from these lines) ----

; Twice the slot, for the word fields of the object table (the WD_ macros).
SlotDoubled:
    .byte $00,$02,$04,$06,$08,$0A,$0C,$0E,$10,$12,$14,$16,$18,$1A,$1C,$1E
    .byte $20,$22,$24,$26,$28,$2A,$2C,$2E,$30,$32,$34,$36,$38,$3A,$3C,$3E
    .byte $40,$42,$44,$46,$48,$4A,$4C,$4E,$50,$52,$54,$56,$58,$5A,$5C,$5E
    .byte $60,$62,$64,$66,$68,$6A,$6C,$6E,$70,$72,$74,$76,$78,$7A,$7C,$7E
    .byte $80,$82,$84,$86,$88,$8A,$8C,$8E,$90,$92,$94,$96,$98,$9A,$9C,$9E
    .byte $A0,$A2,$A4,$A6,$A8,$AA,$AC,$AE
