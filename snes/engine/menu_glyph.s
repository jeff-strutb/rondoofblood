; The glyph drawing's hardware halves (snes/game/glyph_text.s, file_select.s: hw/glyph_text.txt, hw/file_select.txt), natively: the glyph tiles are written
; to the scene's text-tile regions (menu_core.s MenuTileAt ...) and the map entries to the scene's map (MenuCursor, MenuPutCell); the System Card's
; font call BiosExGetfnt reads the font that tools/snes/engine/menu_font.py puts in ROM (menu_font0.s, menu_font1.s). SA-1 code, CONVENTIONS
; entry/exit (D $3000, M = X = 1).

.p816
.include "menu_b_defs.inc"

.export BiosExGetfnt, GlyphTileAddress, WriteGlyphRows, WriteGlyphMapRow, ClearVramBlockWipe
.export SetGlyphVramPlace, OrBufferIntoVramLow, OverlayGlyphRows, OverlayGlyphRowsBoth
.export OverlayGlyphPass, OverlayGlyphPassBoth

.segment "CODE"
.a8
.i8

.include "menu_font_rows.inc"
.scope PceGlyph
.include "menu_t_glyphs.inc"                    ; (only GlyphNumbers is used from it: the glyph numbers of the objects' steps)
.endscope
GlyphNumbers = PceGlyph::GlyphNumbers
.include "build/snes/native/scenes/scenes_text.inc"

GLYPHS_IN_FILE0 = 1780

; @original BiosExGetfnt (the System Card's ex_getfnt, _DH = 1: the 12 by 12 dot font)
; WHAT IT DOES: Copies the dots of the Shift-JIS character (A its high byte, Y its low byte) into the 32 bytes at StageMaskBuffer + X: 16 rows of 2
; bytes, the 12 dots of a row on the left.
; HOW: The card's sjis_to_font_index ported as it is (its row table is FontRowStarts, menu_font_rows.inc); the glyph's 18 bytes are in menu_font0.s or
; menu_font1.s (build time), whose MenuFontCopyN expands them as the card's expand_12dot_glyph does. A code the font does not hold is refused as the card does.
; Entry: A high byte, Y low byte, X the buffer offset. Exit: copied: A 0, C set; refused: A 1, C set, nothing written. X, Y changed.
BiosExGetfnt:
.a8
.i8
    sta f:FB + mbT                  ; AH
    tya
    sta f:FB + mbT + 1              ; AL
    txa
    sta f:FB + mbT + 2              ; the destination
    lda f:FB + mbT
    sec
    sbc #$81
    cmp #$6F
    bcs @refuse
    cmp #$1F
    bcc @at1
    cmp #$3F
    bcc @refuse
    sbc #$40
@at1:
    asl a
    adc #$21
    sta f:FB + mbT
    lda f:FB + mbT + 1
    sec
    sbc #$40
    cmp #$BD
    bcs @refuse
    cmp #$3F
    beq @refuse
    bcs @at2
    inc a
@at2:
    cmp #$5F
    bcs @at3
    clc
    adc #$20
    bra @at4
@refuse:
    lda #$01
    sec
    rts
@at3:
    pha
    lda f:FB + mbT
    inc a
    sta f:FB + mbT
    pla
    sec
    sbc #$3E
@at4:
    sta f:FB + mbT + 1
    lda f:FB + mbT
    cmp #$23
    beq @at5
    cmp #$26
    beq @at6
    cmp #$27
    beq @at7
    cmp #$28
    bcc @at8
    cmp #$30
    bcc @refuse
    cmp #$50
    bcs @refuse
    sec
    sbc #$08
    bra @at8
@at5:
    lda f:FB + mbT + 1
    cmp #$61
    bcc @at9
    sbc #$06
@at9:
    cmp #$41
    bcc @at10
    sbc #$07
@at10:
    sec
    sbc #$0F
    bra @at11
@at6:
    lda f:FB + mbT + 1
    cmp #$41
    bcc @at11
    sbc #$08
    bra @at11
@at7:
    lda f:FB + mbT + 1
    cmp #$51
    bcc @at11
    sbc #$0F
@at11:
    sta f:FB + mbT + 1
    lda f:FB + mbT
@at8:
    sec
    sbc #$21
    asl a
    tay
    lda f:FB + mbT + 1
    sec
    sbc #$21
    clc
    adc FontRowStarts,y
    sta f:FB + mbT + 4              ; the glyph number, low byte
    lda FontRowStarts+1,y
    adc #$00
    sta f:FB + mbT + 5              ; its high byte
    rep #$20
.a16
    lda f:FB + mbT + 4
    cmp #GLYPHS_IN_FILE0
    bcs @file1
    sep #$20
.a8
    lda f:FB + mbT + 2
    tay
    lda f:FB + mbT + 5
    tax
    lda f:FB + mbT + 4
    CALL MenuFontCopy0
    rts
@file1:
.a16
    sec
    sbc #GLYPHS_IN_FILE0
    sta f:FB + mbT + 4
    sep #$20
.a8
    lda f:FB + mbT + 2
    tay
    lda f:FB + mbT + 5
    tax
    lda f:FB + mbT + 4
    CALL MenuFontCopy1
    rts

; ---- the map and tile writes ----

; WHAT IT DOES: Sets the tile cursor at the tile place in zTemp10/11 (where the next glyph pair's tiles are written). Entry: zTemp10/11. Exit: A, X, Y and the flags kept.
GlyphTileAddress:
.a8
.i8
    php
    pha
    phx
    phy
    lda zTemp10
    ldx zTemp11
    CALL MenuTileAt
    ply
    plx
    pla
    plp
    rts

; WHAT IT DOES: Writes eight rows of a glyph's tile at the tile cursor from the glyph buffer: each row's low byte the buffer's byte at X, the high byte $FF;
; X goes up by two a row. Entry: X the buffer offset. Exit: X plus 16, Y 8, A the last byte.
WriteGlyphRows:
.a8
.i8
    ldy #$08
@row:
    lda StageMaskBuffer,x
    phx
    ldx #$FF
    CALL MenuTileWriteWord
    plx
    inx
    inx
    dey
    bne @row
    rts

; WHAT IT DOES: Writes three consecutive map words at the map cell (row zTemp08, column zTemp09), or with Y not 0 at the row below and three columns back (the second row of a glyph pair
; after the column has moved on by 3): the SNES word in A (low) / X (high), one up each time.
; Entry: A, X the first word, Y 0 or 1. Exit: A, X, Y kept.
WriteGlyphMapRow:
.a8
.i8
    pha
    phx
    phy
    sta f:FB + mbT + 5
    txa
    sta f:FB + mbT + 6
    tya
    beq @first
    lda zTemp09
    sec
    sbc #$03
    tax
    lda zTemp08
    inc a
    bra @cursor
@first:
    ldx zTemp09
    lda zTemp08
@cursor:
    CALL MenuCursor
    lda #$03
    sta f:FB + mbT + 7
@entry:
    lda f:FB + mbT + 6
    tax
    lda f:FB + mbT + 5
    CALL MenuPutWord
    lda f:FB + mbT + 5
    inc a
    sta f:FB + mbT + 5
    bne @same
    lda f:FB + mbT + 6
    inc a
    sta f:FB + mbT + 6
@same:
    lda f:FB + mbT + 7
    dec a
    sta f:FB + mbT + 7
    bne @entry
    ply
    plx
    pla
    rts

; WHAT IT DOES: Blanks 1024 words of the scene's tile memory at the place in zTemp08/09 (the file select's text area). Entry: zTemp08/09. Exit: A, X, Y kept.
ClearVramBlockWipe:
.a8
.i8
    pha
    phx
    phy
    lda zTemp08
    ldx zTemp09
    CALL MenuTileAt
    bcs @spr
    lda #$00
    ldx #$00
    ldy #$00
    CALL MenuTileFill               ; 256 words each (Y 0), four times
    ldy #$00
    CALL MenuTileFill
    ldy #$00
    CALL MenuTileFill
    ldy #$00
    CALL MenuTileFill
    bra @done
@spr:
    lda #16                         ; no text-tile region holds the place: sprite pattern cells (the title's glyph rows): its 1024 words are 16 cells
    CALL MenuTileClearCells
@done:
    ply
    plx
    pla
    rts

; @original SetGlyphVramPlace 6F:A1A3
; WHAT IT DOES: Puts the tile cursor at a glyph's place: the object's base place (GlyphPlaces by its start argument) plus the column offset zBiosAl
; plus the glyph number times 64 (with zTemp08 ORed into the low part).
; HOW: As the original: the first add's carry is dropped. The place is a key of the scene's region table (menu_core MenuTileAt).
; Entry: A the glyph number, X the object, zBiosAl, zTemp08. Exit: A 2, X kept; zTemp00-03 clobbered (zTemp02/03 the place).
SetGlyphVramPlace:
.a8
.i8
    stz zTemp00
    lsr a
    ror zTemp00
    lsr a
    ror zTemp00
    sta zTemp01
    lda zTemp00
    ora zTemp08
    sta zTemp00
    lda OBJ_START_ARG,x
    asl a
    phx
    tax                         ; the object's place of the loaded screen (nGlyphPlaces: the build's, per screen)
    lda f:$400000 + nGlyphPlaces,x
    clc
    adc zBiosAl
    clc
    adc zTemp00
    sta zTemp02
    lda f:$400000 + nGlyphPlaces+1,x
    adc zTemp01
    sta zTemp03
    plx
    phx
    lda zTemp02
    ldx zTemp03
    CALL MenuTileAt
    plx
    lda #$02
    rts

; @original OrBufferIntoVramLow 6F:A133
; WHAT IT DOES: ORs the glyph buffer's even bytes into the low bytes of 16 words from the tile cursor on (the high bytes stay).
; Entry: the tile cursor set. Exit: X kept.
OrBufferIntoVramLow:
.a8
.i8
    phx
    lda #$00
    CALL MenuTileOrRun16            ; on a sprite pattern place: the sixteen words in one pass
    bcc @done
    ldx #$00
@word:
    lda StageMaskBuffer,x
    ldy #$00
    CALL MenuTileOrLow
    inx
    inx
    cpx #$20
    bne @word
@done:
    plx
    rts

; @original OverlayGlyphRows 6F:A104
; WHAT IT DOES: Draws a glyph over the tiles of an object's row: the glyph number from GlyphNumbers by the object's step (OBJ->work_g): the buffer's low
; bytes ORed in at that place, then the high bytes ORed into the next glyph number's place.
; Entry: X the object. Exit: X kept.
OverlayGlyphRows:
.a8
.i8
    ldy OBJ_WORK_G,x
    lda GlyphNumbers,y
    jsr SetGlyphVramPlace
    jsr OrBufferIntoVramLow
    ldy OBJ_WORK_G,x
    lda GlyphNumbers,y
    inc a
    jsr SetGlyphVramPlace
    phx
    lda #$01
    CALL MenuTileOrRun16
    bcc @fin
    ldx #$00
@word:
    ldy StageMaskBuffer+1,x
    lda #$00
    CALL MenuTileOrLow
    inx
    inx
    cpx #$20
    bne @word
@fin:
    plx
    rts

; @original OverlayGlyphRowsBoth 6F:A156
; WHAT IT DOES: As OverlayGlyphRows with both bytes of each word overlaid: the low bytes from the buffer's odd bytes, the high bytes from the even ones.
; Entry: X the object. Exit: X kept.
OverlayGlyphRowsBoth:
.a8
.i8
    ldy OBJ_WORK_G,x
    lda GlyphNumbers,y
    jsr SetGlyphVramPlace
    phx
    lda #$02
    CALL MenuTileOrRun16
    bcc @fin
    ldx #$00
@word:
    ldy StageMaskBuffer,x
    lda StageMaskBuffer+1,x
    CALL MenuTileOrLow
    inx
    inx
    cpx #$20
    bne @word
@fin:
    plx
    rts

; @original OverlayGlyphPass 6F:A0FA
; WHAT IT DOES: One pass of an object's glyph draw: OverlayGlyphRows at column offset 0, the glyph buffer shifted a bit right (ShiftGlyphBufferRight,
; which sets zTemp08 to $10), and OverlayGlyphRows again at offset 1. Entry: X the object. Exit: X kept.
OverlayGlyphPass:
.a8
.i8
    stz zBiosAl
    jsr OverlayGlyphRows
    inc zBiosAl
    CALL ShiftGlyphBufferRight
    jmp OverlayGlyphRows

; @original OverlayGlyphPassBoth 6F:A14C
; WHAT IT DOES: As OverlayGlyphPass with OverlayGlyphRowsBoth. Entry: X the object. Exit: X kept.
OverlayGlyphPassBoth:
.a8
.i8
    stz zBiosAl
    jsr OverlayGlyphRowsBoth
    inc zBiosAl
    CALL ShiftGlyphBufferRight
    jmp OverlayGlyphRowsBoth
