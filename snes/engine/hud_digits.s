; The digit routines of the HUD's area. Two kinds:
;  - the stage HUD's numbers (StageDrawDigit152D / 3CD, the bars' erase): the original draws into the sprite patterns of the HUD; here a digit is
;    a patch on the BG2 HUD's tiles (hud_frame.s, tools/snes/engine/hud_build.py). The boss bar is not on BG2 (hud_NOTES.txt, OPEN): its erase is empty.
;  - the menu layer's digit tiles (DrawSelectedFileDigit ...): cells of the scene's 128 x 32 map (menu_core.s): the original's place $0wxy is cell
;    row = place >> 7, column = place & 127; a digit tile is tile $10 + the digit, palette 1 (entry high byte $11).
; SA-1 code, CONVENTIONS entry/exit (D $3000, M = X = 1).

.p816
.include "state.inc"
.include "engine.inc"           ; MODE3

.export StageDrawDigit152D, StageDrawDigit3CD
.export WriteDigitTile, DrawSelectedFileDigit, DrawCursorRowDigit, DrawChosenItemDigit, DrawSlotScore

.segment "CODE"
.a8
.i8

; @original StageDrawDigit152D 152E:1E9 (and StageDrawDigit3CD 03CE:47A)
; WHAT IT DOES: Draws the digit A into the HUD's number place X (stock 0-1, score 1-6, score to add 3-6, hearts 8-9).
; HOW: HudSetDigit lays the digit's pixel patch over the BG2 tiles; the blank sends them.
; Entry: A the digit (0-15), X the place. Exit: A, X, Y changed.
.if MODE3
; MODE3 (MODE3_NOTES.txt section 5.5): the HUD is the original's sprites, so the digit goes where the original puts it: into the sprite pattern words of the
; place, read and written back through obj2's word writers (ObjVramReadWord / ObjVramWriteWord: the cell becomes dynamic and the sprite pass sends it).
; The glyphs and the places' addresses are the original's tables, from the live copy of the program (sector 134D; 03CD itself is never loaded).
; @disc load raw 134D 6B 4
; @disc bytes StageDigitAddresses3CD 6B:8D09 12
; @disc bytes StageDigitGlyphs3CD 6B:8D15 72
; Entry: A the digit (0-13), X the place. Exit: Y 5; A, X changed; zTemp00-04 changed (the original's).
StageDrawDigit152D:
StageDrawDigit3CD:
.a8
.i8
    stx <zTemp04
    sta <zTemp00
    asl a
    asl a
    clc
    adc <zTemp00
    sta <zTemp00                ; the glyph's first row: digit * 5
    jsr StageDigitAddress
    lda <zTemp04
    lsr a
    bcs @odd
    ldy #$00
@even:                          ; an even place: the glyph's row << 2 into bits 4-7 of the low byte, the two bits out into bits 0-1 of the high
    tya
    clc
    adc <zTemp00
    tax
    lda StageDigitGlyphs3CD,x
    stz <zTemp03
    asl a
    rol <zTemp03
    asl a
    rol <zTemp03
    sta <zTemp02
    CALL ObjVramReadWord        ; A the low byte, X the high
    and #$0F
    ora <zTemp02
    pha
    txa
    and #$FC
    ora <zTemp03
    tax
    pla
    CALL ObjVramWriteWord       ; the word back, the address on one (the original's two auto-incrementing pointers)
    iny
    cpy #$05
    bne @even
    rts
@odd:                           ; an odd place: the row << 2 into bits 4-7 of the high byte ...
    ldy #$00
@odd1:
    tya
    clc
    adc <zTemp00
    tax
    lda StageDigitGlyphs3CD,x
    asl a
    asl a
    sta <zTemp02
    CALL ObjVramReadWord
    pha
    txa
    and #$0F
    ora <zTemp02
    tax
    pla
    CALL ObjVramWriteWord
    iny
    cpy #$05
    bne @odd1
    inc <zTemp04                ; ... and the two bits out into bits 0-1 of the next pair's low byte
    jsr StageDigitAddress
    ldy #$00
@odd2:
    tya
    clc
    adc <zTemp00
    tax
    lda StageDigitGlyphs3CD,x
    stz <zTemp02
    asl a
    rol <zTemp02
    asl a
    rol <zTemp02
    CALL ObjVramReadWord
    and #$FC
    ora <zTemp02
    CALL ObjVramWriteWord
    iny
    cpy #$05
    bne @odd2
    rts

; @original StageDigitAddress3CD 03CE:4FA
; WHAT IT DOES: The sprite pattern word of the place zTemp04 (its even pair) from the original's table, as obj2's word address (zBiosCl-Ch).
; Entry: zTemp04 the place. Exit: zBiosCl-Ch set; A, X changed.
StageDigitAddress:
.a8
.i8
    lda <zTemp04
    and #$FE
    tax
    lda StageDigitAddresses3CD,x
    sta <zBiosCl
    lda StageDigitAddresses3CD+1,x
    sta <zBiosCh
    rts
.else
StageDrawDigit152D:
StageDrawDigit3CD:
    CALL HudSetDigit
    rts
.endif


; @original WriteDigitTile 00DE:17B
; WHAT IT DOES: Writes one digit tile at the map cursor (tile $10 or the digit, palette 1) and moves the cursor on.
; Entry: A the digit. Exit: A the tile's low byte.
WriteDigitTile:
.a8
.i8
    ora #$10
    ldx #$11
    CALL MenuPutCell
    rts

; Writes A as two digit tiles, the high nibble first; Y kept.
HexByteTiles:
.a8
.i8
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    jsr WriteDigitTile
    pla
    and #$0F
    jmp WriteDigitTile

; @original DrawSelectedFileDigit 00C4:0CC
; WHAT IT DOES: Draws the number of the selected file as a digit tile at the screen place $00CE (row 1, column 78).
; Entry: none. Exit: A the digit's tile low byte.
DrawSelectedFileDigit:
.a8
.i8
    lda #$01
    ldx #78
    CALL MenuCursor
    lda f:MenuSelectedSlot
DigitPut:
    clc
    adc #$10
    ldx #$11
    CALL MenuPutCell
    rts

; @original DrawCursorRowDigit 00C4:0E2
; WHAT IT DOES: Draws the number of the cursor's row (MenuChosenItem) as a digit tile at the screen place $012B (row 2, column 43).
DrawCursorRowDigit:
.a8
.i8
    lda #$02
    ldx #43
    CALL MenuCursor
    lda f:MenuChosenItem
    bra DigitPut

; @original DrawChosenItemDigit 00C4:0F1
; WHAT IT DOES: Draws MenuChosenItem as a digit tile at the screen place $01C7 (row 3, column 71).
DrawChosenItemDigit:
.a8
.i8
    lda #$03
    ldx #71
    CALL MenuCursor
    lda f:MenuChosenItem
    bra DigitPut

; @original DrawSlotScore 00DE:14A
; WHAT IT DOES: Draws the selected slot's total score, six digits, at the screen place $01D4 (row 3, column 84): the three score bytes of the slot
; (SaveScoreTotal + the slot's offset), highest first, each as two digit tiles.
; Entry: none (zSaveSlot). Exit: Y the slot's offset.
DrawSlotScore:
.a8
.i8
    lda #$03
    ldx #84
    CALL MenuCursor
    ldx <zSaveSlot
    lda SlotOffsets,x
    tay
    tyx
    lda f:SaveScoreTotal+2,x
    jsr HexByteTiles
    tyx
    lda f:SaveScoreTotal+1,x
    jsr HexByteTiles
    tyx
    lda f:SaveScoreTotal,x
    jmp HexByteTiles

; The slots' offsets in the backup file (SaveSlotOffsets, kernel $53D4: 0, $30, $60).
SlotOffsets:
    .byte $00, $30, $60
