; Starting objects and stepping their animations: asm/rondo/object/spawn.s converted for the SA-1 (the routines
; Stage 0 runs). Conventions: snes/game/player_input.s's head; macros: snes/game/slot.inc.
;
; A slot's place is words (OBJ_X, OBJ_Y: the original's high and low byte arrays as one word each, the slot
; doubled); the object records and the animation lists are the SNES's own copies of the overlay's (batch2_data.s,
; tools/snes/logic/gamedata_b2.py), so the pointers LoadObjectRecord and StepObjectFrames walk are SNES addresses.

.p816
.include "state.inc"
.include "slot.inc"

.export LoadObjectRecord, StartObjectAtPlace, CopyObjectPlace, CopyObjectPlaceBack, StepObjectFrames
.export FindFreeSlotFrom30, FindFreeSlotFrom20, FindFreeSlotFrom50
.import StageObjectRecords
.import VecClearObjectInY

.segment "CODE"
.a8
.i8

; @original LoadObjectRecord 6A:60E6
; WHAT IT DOES: Starts an object from the stage's record for its type: copies the record's twelve bytes into the
; object's fields and moves it on to its next state.
; HOW: The 16-bit words: the table's address (one load, stored to zMultiplierLo-Hi and zTemp10-11) and the record's address read
; through it by the doubled type (one 16-bit read, one store). A and the N and Z of the loads differ from the original; the next
; instruction loads the state field and sets them. StageObjectRecords (the original's OverlayObjectRecords) is the table of records by type less one. The
; fourth byte packs two fields, a nibble each. The port keeps zMultiplierLo-Hi (not on the direct page) as the
; original does but reads the table through zTemp10-11 (the direct page's pointer), which the record's address
; then replaces, as the original leaves it. Also 16-bit: StageObjectRecords, zMultiplierLo, zTemp10 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object, its type set. Exit: A the record's last byte, Y 11, C bit 3 of the fourth byte, N and Z from the
; state field's new value. X and V kept. Clobbers zTemp10-11, zMultiplierLo-Hi.
; @proof pointer zMultiplierLo ObjectRecordTable
; @proof pointer zTemp10 ObjectRecord_AA05
; @proof pointer zTemp10 ObjectRecord_AA11
; @proof pointer zTemp10 ObjectRecord_AA1D
; @proof pointer zTemp10 ObjectRecord_AA29
; @proof pointer zTemp10 ObjectRecord_ACF8
; @proof pointer zTemp10 ObjectRecord_AD04
; @proof pointer zTemp10 ObjectRecord_AD10
; @proof pointer zTemp10 ObjectRecord_AD1C
; @proof pointer zTemp10 ObjectRecord_AD28
; @proof pointer zTemp10 ObjectRecord_AD34
LoadObjectRecord:
.a8
.i8
    rep #$20
.a16
    lda StageObjectRecords
    sta zMultiplierLo
    sta <zTemp10
    sep #$20
.a8
    lda OBJ_KIND,x
    dec a
    asl a
    tay
    rep #$20
.a16
    lda (<zTemp10),y
    sta <zTemp10
    sep #$20
.a8
    ldy #$00
    lda (<zTemp10),y
    sta OBJ_WORK_C,x
    iny
    lda (<zTemp10),y
    sta OBJ_WORK_B,x
    iny
    lda (<zTemp10),y
    sta OBJ_HEALTH,x
    iny
    lda (<zTemp10),y
    and #$0F
    sta OBJ_HITBOX_ON,x
    lda (<zTemp10),y
    lsr a
    lsr a
    lsr a
    lsr a
    sta OBJ_WORK_A,x
    iny
    lda (<zTemp10),y
    sta OBJ_HITBOX_HALF_W,x
    iny
    lda (<zTemp10),y
    sta OBJ_HITBOX_HALF_H,x
    iny
    lda (<zTemp10),y
    sta OBJ_SPRITE_SET,x
    iny
    lda (<zTemp10),y
    sta OBJ_FRAME,x
    iny
    lda (<zTemp10),y
    sta OBJ_LOOP_FLAGS,x
    iny
    lda (<zTemp10),y
    sta OBJ_PACE,x
    iny
    lda (<zTemp10),y
    sta OBJ_HIT_STATUS,x
    iny
    lda (<zTemp10),y
    sta OBJ_HIT_REACTION,x
    stz OBJ_HITBOX_DX,x
    stz OBJ_HITBOX_DY,x
    inc OBJ_STATE,x
    rts

; @original StartObjectAtPlace 6A:615C
; WHAT IT DOES: Starts a new object of a type where another is.
; HOW: Stores the type, then runs into CopyObjectPlace.
; Entry: A type, X source, Y new object. Exit: as CopyObjectPlace.
StartObjectAtPlace:
.a8
.i8
    sta OBJ_KIND,y

; @original CopyObjectPlace 6A:615F
; WHAT IT DOES: Puts one object where another is.
; HOW: Copies the two position words (the original's high and low bytes, four fields) by the slots doubled, then
; the two fractions by slot, X and Y kept on the stack meanwhile; the flags are put back and N and Z set from the
; last byte. 16-bit: OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X source, Y destination. Exit: A the last byte, N and Z from it. X, Y, C and V kept.
CopyObjectPlace:
.a8
.i8
    php
    phx
    phy
    rep #$30
.a16
.i16
    txa
    asl a
    tax
    tya
    asl a
    tay
    lda OBJ_X,x
    sta OBJ_X,y
    lda OBJ_Y,x
    sta OBJ_Y,y
    sep #$30
.a8
.i8
    ply
    plx
    lda OBJ_X_FRAC,x
    sta OBJ_X_FRAC,y
    lda OBJ_Y_FRAC,x
    sta OBJ_Y_FRAC,y
    plp
    ora #$00                    ; N and Z from the last byte again (PLP took them); C and V are as they were
    rts

; @original CopyObjectPlaceBack 6A:6184
; WHAT IT DOES: CopyObjectPlace in the other direction, from Y to X.
; HOW: Swaps X and Y around the call.
; Entry: Y source, X destination. Exit: as CopyObjectPlace.
CopyObjectPlaceBack:
.a8
.i8
    SXY_KEEP
    jsr CopyObjectPlace
    SXY_KEEP
    rts

; @db caller
; @original StepObjectFrames 6A:618A
; WHAT IT DOES: Steps an object's animation list one frame. A list is pairs of frames to hold (0 ends it) and a
; graphic; the list starts over from nothing after its end. Says whether the graphic changed, and whether the
; list ended.
; HOW: Holds while the timer runs; at zero, reads the next pair by the object's position in the list (zTemp10-11,
; a list's address on the SNES), setting the timer one short for the frame just used.
; Entry: X object, zTemp10-11 the list. Exit: changed: A $FF, C 1, N 1, Z 0, Y the pair's second byte's index.
; Held: A $FF, C 0, N 1, Z 0, Y kept. Ended: A 0, C 0, N 0, Z 1, Y the pair's index. X and V kept.
; @proof pointer zTemp10 AnimList_B1FD
; @proof pointer zTemp10 AnimList_B208
; @proof pointer zTemp10 AnimList_B213
; @proof pointer zTemp10 AnimList_B21E
; @proof pointer zTemp10 AnimList_B254
; @proof pointer zTemp10 AnimList_B25D
; @proof pointer zTemp10 AnimList_B2FA
; @proof pointer zTemp10 AnimList_B2FF
; @proof pointer zTemp10 AnimList_B612
; @proof pointer zTemp10 AnimList_B6A4
; @proof pointer zTemp10 AnimList_B79A
; @proof pointer zTemp10 AnimList_B6DA
; @proof pointer zTemp10 AnimList_B995
; @proof pointer zTemp10 AnimList_BA0E
; @proof pointer zTemp10 AnimList_BA9A
; @proof pointer zTemp10 AnimList_BB69
; @proof pointer zTemp10 AnimList_BC98
; @proof pointer zTemp10 AnimList_BCCC
; @proof pointer zTemp10 AnimList_BDCB
; @proof pointer zTemp10 AnimList_BF16
; @proof pointer zTemp10 AnimList_BF8E
; @proof pointer zTemp10 AnimList_BE46
; @proof pointer zTemp10 AnimList_BE69
; @proof pointer zTemp10 AnimList_BE84
; @proof pointer zTemp10 AnimList_BE9D
; @proof pointer zTemp10 AnimList_BEA4
; @proof pointer zTemp10 AnimList_C0FC
StepObjectFrames:
.a8
.i8
    lda OBJ_ANIM_TIMER,x
    bne @held
    lda OBJ_ANIM_STEP,x
    asl a
    tay
    lda (<zTemp10),y
    bne @next
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    clc
    lda #$00
    rts
@next:
    sta OBJ_ANIM_TIMER,x
    iny
    lda (<zTemp10),y
    sta OBJ_FRAME,x
    inc OBJ_ANIM_STEP,x
    dec OBJ_ANIM_TIMER,x
    sec
    lda #$FF
    rts
@held:
    dec OBJ_ANIM_TIMER,x
    clc
    lda #$FF
    rts

; @original FindFreeSlotFrom30 6A:63C8
; WHAT IT DOES: Finds an empty object slot from $30 to $3F and empties it fully.
; HOW: The first with a zero type gets ClearObject (through the kernel's vector for Y).
; Entry: nothing. Exit: found, C 1, Y the slot, A 0, N 0, Z 1. None, C 0, Y $40, A the last type, N 0, Z 1.
; X and V kept.
FindFreeSlotFrom30:
.a8
.i8
    ldy #$30
FindFreeSlotScan:
    lda OBJ_KIND,y
    beq @found
    iny
    cpy #$40
    bcc FindFreeSlotScan
    clc
    rts
@found:
    CALL VecClearObjectInY
    sec
    rts

; @original FindFreeSlotFrom20 6A:63DB
; WHAT IT DOES: Finds an empty object slot from $20 to $3F and empties it fully.
; HOW: As FindFreeSlotFrom30, starting lower.
; Entry and exit: as FindFreeSlotFrom30.
FindFreeSlotFrom20:
.a8
.i8
    ldy #$20
    bra FindFreeSlotScan

; @original FindFreeSlotFrom50 6A:63DF
; WHAT IT DOES: Finds an empty object slot from $50 to $53 and empties it fully.
; HOW: As FindFreeSlotFrom30, in its own loop (the found case is its own copy of FindFreeSlotFrom30's).
; Entry: nothing. Exit: as FindFreeSlotFrom30, with Y $54 for none.
FindFreeSlotFrom50:
.a8
.i8
    ldy #$50
@scan:
    lda OBJ_KIND,y
    beq @found
    iny
    cpy #$54
    bcc @scan
    clc
    rts
@found:
    CALL VecClearObjectInY
    sec
    rts
