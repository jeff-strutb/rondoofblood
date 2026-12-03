; Converted from asm/rondo/object/debris_burst.s for the SA-1 (every routine of the file). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head. Word fields of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollX...) are one word for the
; original's low and high byte arrays: reached 16-bit by the slot doubled (this file touches none).

.p816
.include "state.inc"

.export StartDebrisBurst, RichterStartDebrisBurst

.segment "CODE"
.a8
.i8

; @original StartDebrisBurst 70:A90B
; WHAT IT DOES: Starts up to six kind $9A objects at this object's place, each in the first free slot from $30, each
; given the timer in A and its own number 0 to 5 in OBJ_WORK_E; stops at the first search that finds no slot.
; HOW: Y is pushed and pulled back; zHitSlot keeps the count across the calls; FindFreeSlotFrom30, StartObjectAtPlace.
; Entry: A the timer, X object, Y pushed and pulled back. Exit: Y as it came, N and Z from it; C 1 when all six were
; started, 0 when a search found no slot; A the last byte loaded.
StartDebrisBurst:
.a8
.i8
    sta <zTemp00
    phy
    ldy #$00
@at1:
    sty <zHitSlot
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda <zTemp00
    sta OBJ_WORK_D,y
    lda #$9A
    CALL VecStartObjectAtPlace
    lda <zHitSlot
    sta OBJ_WORK_E,y
    ldy <zHitSlot
    iny
    cpy #$06
    bcc @at1
@at0:
    ply
    rts

; @original RichterStartDebrisBurst 6D:AED0
; WHAT IT DOES: StartDebrisBurst in Richter's overlay, the same bytes at his address.
; HOW: StartDebrisBurst's body, with this copy's returns.
; Entry, exit: as StartDebrisBurst.
RichterStartDebrisBurst:
.a8
.i8
    sta <zTemp00
    phy
    ldy #$00
@at1:
    sty <zHitSlot
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda <zTemp00
    sta OBJ_WORK_D,y
    lda #$9A
    CALL VecStartObjectAtPlace
    lda <zHitSlot
    sta OBJ_WORK_E,y
    ldy <zHitSlot
    iny
    cpy #$06
    bcc @at1
@at0:
    ply
    rts

