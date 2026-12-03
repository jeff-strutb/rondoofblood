; stage0607_ram_c: asm/rondo/object/stage0607_ram_c.s converted for the SA-1 (every routine of the original).
; Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head. Frame lists and tables the routines read are the
; overlay's own bytes, read from the disc at build time by the `; @disc` lines below (the lists are the pointers StepObjectFrames takes).

.p816
.include "state.inc"

.export FillSevenWithThreeThenClear0A9C, FillEightWithArgThenClear0BFF, TileGateBySaveByte0BFF

.segment "CODE"
.a8
.i8

; @disc load stage 7
; @disc bytes ListD44A_s7 71:D44A 8

; @original FillSevenWithThreeThenClear0A9C 70:BB1D
; WHAT IT DOES: Stores 3 into the seven bytes from $7E1A and clears the object (Stage 06's overlay). Its RAM
; operand ($7E1A + Y, or $7E70 + Y) has no name: no reached code reads those bytes, so it stays a raw operand and
; the routine counts for M1 only until code that reads them settles a name.
; HOW: A loop of seven stores by Y; a tail JMP to ClearObject.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FillSevenWithThreeThenClear0A9C:
.a8
.i8
    lda #$03
    ldy #$00
@at0:
    sta $7E1A,y
    iny
    cpy #$07
    bne @at0
    JUMP VecClearObject

; @original FillEightWithArgThenClear0BFF 71:D1C3
; WHAT IT DOES: Stores the object's OBJ_START_ARG into the eight bytes from $7E70, records its event and clears it
; (Stage 07's overlay). Its RAM operand ($7E1A + Y, or $7E70 + Y) has no name: no reached code reads those bytes,
; so it stays a raw operand and the routine counts for M1 only until code that reads them settles a name.
; HOW: A loop of eight stores by Y down to 0; RecordObjectEvent; a tail JMP to ClearObject.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FillEightWithArgThenClear0BFF:
.a8
.i8
    lda OBJ_START_ARG,x
    ldy #$07
@at0:
    sta $7E70,y
    dey
    bpl @at0
    CALL VecRecordObjectEvent
    JUMP VecClearObject

; @original TileGateBySaveByte0BFF 71:D3DA
; WHAT IT DOES: Waits on CheckTileAndPartner0BFF's carry by state: state 0 loads the record (sprite set 6, frame 1)
; and, once it reports C, sets frame and state 3; state 1, once it reports C, steps the state on; state 3 and on,
; once it reports C, does nothing more; each of these then clears SaveBuffer+$4C and draws tile script $0C. State 2
; plays the frame list at $D44A and steps the state on when it ends (Stage 07's overlay).
; HOW: A chain of DEC A tests of the state; CheckTileAndPartner0BFF's carry; DrawTileScript as a tail;
; StepObjectFrames.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
TileGateBySaveByte0BFF:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$01
    sta OBJ_FRAME,x
    CALL CheckTileAndPartner0BFF
    bcc @at1
    lda #$03
    sta OBJ_FRAME,x
    sta OBJ_STATE,x
    bra @at2
@at0:
    dec a
    bne @at3
    CALL CheckTileAndPartner0BFF
    bcc @at1
    inc OBJ_STATE,x
@at2:
    lda #$00                    ; the original's STZ (no long form): A and the flags are set again below
    sta f:SaveBuffer+76
    ldy #$00
    lda #$0C
    JUMP VecDrawTileScript
@at3:
    dec a
    bne @at4
    lda #>ListD44A_s7
    sta <zTemp11
    lda #<ListD44A_s7
    sta <zTemp10
    CALL VecStepObjectFrames
    bne @at1
    inc OBJ_STATE,x
@at1:
    rts
@at4:
    CALL CheckTileAndPartner0BFF
    bcc @at1
    bra @at2

