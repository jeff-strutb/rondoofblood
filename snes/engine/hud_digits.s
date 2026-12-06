; The digit routines of the HUD's area. Two kinds:
;  - the stage HUD's numbers (StageDrawDigit152D / 3CD, the bars' erase): the original draws into the sprite patterns of the HUD; here a digit is
;    a patch on the BG2 HUD's tiles (hud_frame.s, tools/snes/engine/hud_build.py). The boss bar is not on BG2 (hud_NOTES.txt, OPEN): its erase is empty.
;  - the menu layer's digit tiles (DrawSelectedFileDigit ...): cells of the scene's 128 x 32 map (menu_core.s): the original's place $0wxy is cell
;    row = place >> 7, column = place & 127; a digit tile is tile $10 + the digit, palette 1 (entry high byte $11).
; SA-1 code, CONVENTIONS entry/exit (D $3000, M = X = 1).

.p816
.include "state.inc"
.include "engine.inc"           ; MODE3
.include "build/snes/native/scenes/scenes_text.inc"   ; SC_HI_NORMAL: the text layer's SNES constants (tools/snes/native/scenes.py)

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
; MODE3 (MODE3_NOTES.txt section 5.5): the HUD is the original's sprites, so the digit goes into the HUD's sprite cells, natively: snes/native/sprites.s SprHudRow
; changes the two bytes of the place's cells that hold glyph byte Y. The place table StageDigitAddresses3CD (6B:8D09 of sector 134D) is the same six words as
; StageTileVramAddress (checked by tools/snes/native/sprites.py), so the build's SprHudDest for step X is this place's. The glyphs and the bit split are the original's.
; @disc load raw 134D 6B 4
; @disc bytes StageDigitGlyphs3CD 6B:8D15 72
; Entry: A the digit (0-13), X the place. Exit: Y 5; A, X changed; zTemp00-04 changed (the original's; zTemp04 one on after an odd place).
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
    ldy #$00
@b:                             ; glyph byte Y, split as the original's asl / rol pair does (zTemp02 = v << 2, zTemp03 = the two bits out)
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
    tyx                         ; the byte
    lda <zTemp04                ; the place: even, both parts into its word; odd, part A into its word's high byte, B into the next place's low byte
    CALL SprHudRow              ; (X, Y kept)
    iny
    cpy #$05
    bne @b
    lda <zTemp04
    lsr a
    bcc @out
    inc <zTemp04                ; the original's odd place moves zTemp04 on for its second loop
@out:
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
    ora #$10                    ; the digit's slot ($10 + the digit: the text block, scenes_text.inc)
    ldx #SC_HI_NORMAL
    CALL MenuPutWord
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
; WHAT IT DOES: Draws the number of the selected file as a digit tile at the screen place $00CE (row 3, column 14: the map is 64 cells wide).
; Entry: none. Exit: A the digit's tile low byte.
DrawSelectedFileDigit:
.a8
.i8
    lda #($00CE >> 6)
    ldx #($00CE & 63)
    CALL MenuCursor
    lda f:MenuSelectedSlot
DigitPut:
    clc
    adc #$10
    ldx #SC_HI_NORMAL
    CALL MenuPutWord
    rts

; @original DrawCursorRowDigit 00C4:0E2
; WHAT IT DOES: Draws the number of the cursor's row (MenuChosenItem) as a digit tile at the screen place $012B (row 4, column 43).
DrawCursorRowDigit:
.a8
.i8
    lda #($012B >> 6)
    ldx #($012B & 63)
    CALL MenuCursor
    lda f:MenuChosenItem
    bra DigitPut

; @original DrawChosenItemDigit 00C4:0F1
; WHAT IT DOES: Draws MenuChosenItem as a digit tile at the screen place $01C7 (row 7, column 7).
DrawChosenItemDigit:
.a8
.i8
    lda #($01C7 >> 6)
    ldx #($01C7 & 63)
    CALL MenuCursor
    lda f:MenuChosenItem
    bra DigitPut

; @original DrawSlotScore 00DE:14A
; WHAT IT DOES: Draws the selected slot's total score, six digits, at the screen place $01D4 (row 7, column 20): the three score bytes of the slot
; (SaveScoreTotal + the slot's offset), highest first, each as two digit tiles.
; Entry: none (zSaveSlot). Exit: Y the slot's offset.
DrawSlotScore:
.a8
.i8
    lda #($01D4 >> 6)
    ldx #($01D4 & 63)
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
