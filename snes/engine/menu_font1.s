; The System Card's 12 dot font, glyphs 1780 up, and the routine that expands one into the glyph buffer: BiosExGetfnt's data half
; (tools/snes/engine/menu_font.py writes the data, snes/engine/menu_glyph.s picks the file). SA-1 code, CONVENTIONS entry/exit.

.p816
.include "menu_defs.inc"
.include "state.inc"

.export MenuFontCopy1

.segment "CODE"
.a8
.i8

MENU_FONT_TMP = $400000 + MenuVars + $F0   ; 4 bytes (mvFree: $F0-$FF are this file's)

; WHAT IT DOES: Expands glyph number (A low, X high) of this file into the 32 bytes at StageMaskBuffer + Y: the card's expand_12dot_glyph
; (12 rows of 2 bytes from 6 groups of 3 bytes, then 8 zero bytes).
; Entry: A glyph number in the file, low byte; X its high byte (0-6); Y the destination offset (8-bit). Exit: A 0, C set; X, Y changed.
MenuFontCopy1:
.a8
.i8
    sta f:MENU_FONT_TMP
    txa
    sta f:MENU_FONT_TMP+1
    rep #$30
.a16
.i16
    lda f:MENU_FONT_TMP
    and #$07FF
    sta f:MENU_FONT_TMP
    asl a
    asl a
    asl a
    asl a                       ; * 16
    clc
    adc f:MENU_FONT_TMP
    adc f:MENU_FONT_TMP         ; + 2 * the number: * 18
    tax
    sep #$20
.a8
    lda #$06
    sta f:MENU_FONT_TMP+2
@group:
    lda MenuFontData1,x
    sta StageMaskBuffer,y
    lda MenuFontData1+1,x
    and #$F0
    sta StageMaskBuffer+1,y
    lda MenuFontData1+1,x
    asl a
    asl a
    asl a
    asl a
    sta f:MENU_FONT_TMP+3
    lda MenuFontData1+2,x
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    ora f:MENU_FONT_TMP+3
    sta StageMaskBuffer+2,y
    pla
    asl a
    asl a
    asl a
    asl a
    sta StageMaskBuffer+3,y
    inx
    inx
    inx
    iny
    iny
    iny
    iny
    lda f:MENU_FONT_TMP+2
    dec a
    sta f:MENU_FONT_TMP+2
    bne @group
    lda #$00
    ldx #$0008
@zero:
    sta StageMaskBuffer,y
    iny
    dex
    bne @zero
    sep #$30
.a8
.i8
    lda #$00
    sec
    rts

.include "menu_font1_data.inc"
