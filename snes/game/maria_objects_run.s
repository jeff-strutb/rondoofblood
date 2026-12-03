; The run of Maria's objects: asm/rondo/object/maria_objects_run.s converted for the SA-1 (4 routines). Conventions: snes/game/player_input.s's head.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are one 16-bit word a slot: slot 0's are NAME, the others NAME by the slot doubled in Y.

.p816
.include "state.inc"

.export MariaObjectMarkFromPlayer, MariaObjectAddPlayerHitbox, MariaRunObjects, MariaRunObjectSlot

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc code MariaObjectHandlers 6E:C73B 25



; @original MariaObjectMarkFromPlayer 6E:C385
; WHAT IT DOES: Marks an object on (sprite attribute bit 4), then gives it her flip and facing. Nothing is known to
; reach it: the code map follows no path into $C385.
; HOW: A BSR to MariaObjectMarkOn, then on into MariaObjectFromPlayer.
; Entry: X the object. Exit: X kept.
MariaObjectMarkFromPlayer:
.a8
.i8
    CALL MariaObjectMarkOn
    JUMP MariaObjectFromPlayer  ; the original runs on into it

; @original MariaObjectAddPlayerHitbox 6E:C558
; WHAT IT DOES: Moves an object by her hitbox's offsets: her OBJ_HITBOX_DX added to its X and her OBJ_HITBOX_DY to its
; Y, each sign-extended to 16 bits. Nothing is known to reach it: the code map follows no path into $C558.
; HOW: zTemp00 the high byte ($FF for a negative offset), the 16-bit adds.
; Each offset (slot 0's hitbox DX, DY) is sign-extended to 16 bits and added to the object's OBJ_X or OBJ_Y word by one 16-bit add; flags and A at the exit are not read (X and Y kept); zTemp00, the original's scratch sign byte, is no longer written.
; Entry: X the object. Exit: X and Y kept.
MariaObjectAddPlayerHitbox:
.a8
.i8
    phy
    txa
    asl a
    tay
    lda OBJ_HITBOX_DX
    rep #$20
.a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    clc
    adc OBJ_X,y
    sta OBJ_X,y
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
    adc OBJ_Y,y
    sta OBJ_Y,y
    sep #$20
.a8
    ply
    rts

; @original MariaRunObjects 6E:C724
; WHAT IT DOES: A frame of her objects: her companions in slots 1 and 2, then the objects of slots 3 to 15.
; HOW: MariaRunCompanions; a BSR to MariaRunObjectSlot for each slot, X as the handler left it, one up, until $10.
; Entry: nothing. Exit: X $10. Its callers (the stage programs, through PlayerProgramObjects and
; PlayerProgramDeathObjects, and MariaDeathObjects) read nothing it leaves: every path from each of them writes A, Y
; and V before it reads them, and the run's X is reloaded.
MariaRunObjects:
.a8
.i8
    CALL MariaRunCompanions
    ldx #$03
MariaRunObjects_to1:
    jsr MariaRunObjectSlot
    inx
    cpx #$10
    bne MariaRunObjects_to1
    rts

; @original MariaRunObjectSlot 6E:C731
; WHAT IT DOES: Runs one object: zRichterObject its slot, then its kind's handler from MariaObjectHandlers (kind 0
; ends at once).
; HOW: OBJ_KIND doubled, the JMP (table,X).
; Entry: X the slot. Exit: X (the result) as the handler leaves it, which MariaRunObjects steps on.
MariaRunObjectSlot:
.a8
.i8
    stx <zRichterObject
    lda OBJ_KIND,x
    asl a
    tax
    jmp (MariaObjectHandlers,x)
