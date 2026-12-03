; The layers' tile-block columns and rows: asm/rondo/system/layer_columns.s converted for the SA-1 (the copy of the
; overlay at sector 0255/0256, which Stage 0 runs). Conventions: snes/game/CONVENTIONS.md; house style
; snes/game/object_loop.s.
;
; The scroll quantities are word arrays by the entry doubled (state.map), the entry X being kept: where a routine reads one's low
; byte, X is doubled on the stack for the load and Y, which these routines pass on, stays as it is.
; The screen map the original reads through a pointer to $3D00 is StageVramBuffer (state.inc: ram.inc's $3D00) by the
; place byte. The block tables the original reads through zTemp04 (and zTemp0C, in BitmapBitShifted) are set by
; SelectBlockTablesA (vram_update.s): the bank of that data is undecided (see snes/game/hw/layer_columns.txt).

.p816
.include "state.inc"
.include "xram.inc"

.export DrawBlockColumn, BlockIndexForPlace, RowDueUp, RowDueAt, DrawBlockRow

.segment "CODE"
.a8
.i8


; The place offsets of the overlay (6F:A780: the low bytes by the index 0 ahead and 1 behind, then the high bytes).
; @disc bytes LayerPlaceOffsetsLo 6F:A780 4
LayerPlaceOffsetsHi = LayerPlaceOffsetsLo+2

; @original DrawBlockColumn 6F:A7A5
; WHAT IT DOES: Draws a column of a layer's tile blocks for scroll entry X: as many blocks as ScrollColumnBlocks' low
; seven bits, from the place the entry has reached (its scroll X plus the overlay's offset of word Y, and its scroll Y,
; plus the offset when ScrollColumnBlocks' bit 7 is set), down the screen and on into the screen below.
; HOW: BlockIndexForPlace for the first block; then each block number from the second table (zTemp04) by Y goes to CopyTileBlockToVram (the video copy: a call); Y steps by 8 (a row of blocks) with the bit read again, and past $40 the next screen row's map byte selects the tables again. zTemp08 counts the blocks. No 16-bit quantity in memory: the place's two halves come from separate byte arrays (the scroll word's low byte and ScrollYHiScreen) and the overlay's offsets are separate low and high byte tables, so the sum stays a byte chain; the scroll's low byte is read once through the slot doubled in X (pushed and pulled).
; Entry: X the entry, Y the offset's index. Exit: A as the last block copy left it, Y the last block's index, X kept.
DrawBlockColumn:
    .a8
    .i8
    lda ScrollColumnBlocks,x
    and #$7F
    sta <zTemp08
    CALL ScrollXPlusOffset
    phx
    txa
    asl a
    tax
    lda ScrollY,x               ; the scroll's low byte alone (byte data)
    plx
    sta <zTemp06
    lda ScrollYHiScreen,x
    sta <zTemp07
    lda ScrollColumnBlocks,x
    bpl DrawBlockColumn_at0
    ldy #$01
    lda <zTemp06                ; the scroll's low byte again (read above)
    clc
    adc LayerPlaceOffsetsLo,y
    sta <zTemp06
    lda ScrollYHiScreen,x
    adc LayerPlaceOffsetsHi,y
    and #$0F
    sta <zTemp07
DrawBlockColumn_at0:
    jsr BlockIndexForPlace
DrawBlockColumn_at3:
    XLD_IZY <zTemp04
    phy
    CALL CopyTileBlockToVram
    ply
    dec <zTemp08
    bne DrawBlockColumn_at1
    rts
DrawBlockColumn_at1:
    tya
    clc
    adc #$08
    tay
    cmp #$40
    bcs DrawBlockColumn_at2
    CALL BitmapBitShifted
    bra DrawBlockColumn_at3
DrawBlockColumn_at2:
    lda <zTemp03
    sta <zTemp00
    lda <zTemp07
    inc a
    and #$0F
    sta <zTemp07
    CALL ScreenMapAt
    CALL SelectBlockTables          ; the JSR to $A80F: the stage's own block tables (vram_update.s)
    lda <zTemp02
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    CALL BitmapBitShifted
    jmp DrawBlockColumn_at3

; @original BlockIndexForPlace 6F:A83D
; WHAT IT DOES: For the place in zTemp02-03 (X: the low byte and the screen) and zTemp06-07 (Y: the low byte and the
; screen row): the VRAM address of the place's block in zTemp10-11, the screen map's byte for the place with the stage's
; block tables selected by it (zTemp0C, zTemp04), and the block's index within the screen in Y; then runs into
; BitmapBitShifted, whose bit is the block's bank.
; HOW: Shifts of the two places as words (zTemp02-03 X and zTemp06-07 Y, 16-bit, one word store of the VRAM address zTemp10-11); ScreenMapAt and SelectBlockTablesA; Y the X byte's top three bits or'd with the Y byte's bits 5 to 3; the run-on is a JUMP. The carry and A at the shifts are dead (reloaded by the byte code after); the exit flags are BitmapBitShifted's.
; Entry: X the scroll entry, Y as the caller holds it. Exit: as BitmapBitShifted. Clobbers zTemp00, 01, 04, 05, 0C to 0E,
; 10 and 11.
BlockIndexForPlace:
    .a8
    .i8
    rep #$20
    .a16
    lda <zTemp02
    lsr a
    lsr a
    lsr a
    and #$003C
    sta <zTemp10                ; the place's X: bits 8 to 3 of the word, the block column of the row
    lda <zTemp06
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$000F
    xba
    ora <zTemp10
    sta <zTemp10                ; zTemp11: the place's Y word shifted down 5, four bits (the VRAM address's high part)
    sep #$20
    .a8
    lda <zTemp03
    sta <zTemp00
    lda <zTemp07
    CALL ScreenMapAt
    CALL SelectBlockTables          ; the JSR to $A80F: the stage's own block tables
    lda <zTemp02
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zTemp00
    lda <zTemp06
    lsr a
    lsr a
    and #$38
    ora <zTemp00
    tay
    JUMP BitmapBitShifted

; @original RowDueUp 6F:A8B4
; WHAT IT DOES: For an entry moving up: when one less than its scroll Y and one less than its band's have bit 5
; different, it crossed a row, which is drawn.
; HOW: The two values less one in zTemp09 and A, EOR, AND #$20; the branch and BRA to DrawBlockRow. No 16-bit quantity: the scrolls' low bytes are read alone (the slot doubled in X, X pushed and pulled).
; Entry: X the entry, Y its index for DrawBlockRow. Exit: not crossed: A 0, N 0, Z 1, X, Y, C and V kept; else as
; DrawBlockRow.
RowDueUp:
    .a8
    .i8
    phx
    txa
    asl a
    tax
    lda ScrollBgy,x             ; the low bytes alone (byte data)
    dec a
    sta <zTemp09
    lda ScrollY,x
    dec a
    plx
    eor <zTemp09
    and #$20
    bne RowDueUp_at0
    rts
RowDueUp_at0:
    bra DrawBlockRow

; @original RowDueAt 6F:A8C7
; WHAT IT DOES: Draws the row an entry has crossed, if it has: moving up (Y zero) as RowDueUp; else when its scroll Y and
; its band's differ in bit 5.
; HOW: TYA; EOR of the two, AND #$20; the branch into DrawBlockRow. No 16-bit quantity: the scrolls' low bytes are read alone (the slot doubled in X, X pushed and pulled).
; Entry: X the entry, Y 0 moving up, 1 moving down. Exit: not crossed: A 0, N 0, Z 1, X, Y, C and V kept; else as
; DrawBlockRow.
RowDueAt:
    .a8
    .i8
    tya
    beq RowDueUp
    phx
    txa
    asl a
    tax
    lda ScrollY,x               ; the low bytes alone (byte data)
    eor ScrollBgy,x
    plx
    and #$20
    bne DrawBlockRow
    rts

; @original DrawBlockRow 6F:A8D5
; WHAT IT DOES: Draws a row of a layer's tile blocks for scroll entry X: as many blocks as entry 0's ScrollColumnBlocks'
; low seven bits, from the place the entry has reached (its scroll Y plus the overlay's offset of word Y, and its scroll
; X, plus the offset when that byte's bit 7 is set), across the screen and on into the next.
; HOW: The count in zTemp08; ScrollYPlusOffset; BlockIndexForPlace for the first block; each block from the table at zTemp04 by Y goes to CopyTileBlockToVram with the VRAM address zTemp10-11 kept on the stack across it as one word and moved four words on (within $40: one 16-bit add and mask; C and V of the add are the original's); Y steps by one, with BitmapBitShifted for the bank bit, and past each eighth the next screen's map byte selects the tables again. The place's halves come from separate byte arrays (the scroll's low byte and ScrollXHiScreen), so their sum stays a byte chain.
; Entry: X the entry, Y the offset's index. Exit: A zTemp10's new value, N 0, Z 1, Y the last block's index, X kept.
DrawBlockRow:
    .a8
    .i8
    lda ScrollColumnBlocks
    and #$7F
    sta <zTemp08
    CALL ScrollYPlusOffset
    phx
    txa
    asl a
    tax
    lda ScrollX,x               ; the scroll's low byte alone (byte data)
    plx
    sta <zTemp02
    lda ScrollXHiScreen,x
    sta <zTemp03
    lda ScrollColumnBlocks
    bpl DrawBlockRow_at0
    ldy #$01
    lda <zTemp02                ; the scroll's low byte again (read above)
    clc
    adc LayerPlaceOffsetsLo,y
    sta <zTemp02
    lda ScrollXHiScreen,x
    adc LayerPlaceOffsetsHi,y
    and #$0F
    sta <zTemp03
DrawBlockRow_at0:
    jsr BlockIndexForPlace
DrawBlockRow_at3:
    phy
    rep #$20
    .a16
    lda <zTemp10
    pha                         ; the VRAM address, one word
    sep #$20
    .a8
    XLD_IZY <zTemp04
    CALL CopyTileBlockToVram
    rep #$20
    .a16
    pla
    clc
    adc #$0004                  ; the low half moves on four, within $40 (no carry into the high half: it is under $40)
    and #$FF3F
    sta <zTemp10
    sep #$20
    .a8
    ply
    dec <zTemp08
    bne DrawBlockRow_at1
    rts
DrawBlockRow_at1:
    iny
    tya
    and #$07
    beq DrawBlockRow_at2
    CALL BitmapBitShifted
    bra DrawBlockRow_at3
DrawBlockRow_at2:
    lda <zTemp03
    inc a
    and #$0F
    sta <zTemp03
    sta <zTemp00
    lda <zTemp07
    CALL ScreenMapAt
    CALL SelectBlockTables          ; the JSR to $A80F: the stage's own block tables
    lda <zTemp06
    lsr a
    lsr a
    and #$38
    tay
    CALL BitmapBitShifted
    jmp DrawBlockRow_at3
