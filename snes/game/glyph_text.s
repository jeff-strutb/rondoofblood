; The glyph text drawing: asm/rondo/menu/glyph_text.s converted for the SA-1 (the copy of the kernel's start, at 6B:84AC). Conventions:
; snes/game/CONVENTIONS.md and snes/game/player_input.s's head. The string is reached through the pointer the caller left in zTemp00/01,
; so the three routines are `@db caller` and reach their own tables with `f:`. The video chip's writes (the tile place and the map
; entries) are the hardware halves named in snes/game/hw/glyph_text.txt; the choice of glyph, the buffers and the places are converted.
; The font fetch BiosExGetfnt takes A the code's high byte, Y its low byte and X the offset into StageMaskBuffer the dots go to.

.p816
.include "state.inc"
.include "build/snes/native/scenes/scenes_text.inc"   ; SC_Q_GLYPH

.export DrawGlyphText, DrawGlyphPair, WriteGlyphMapRows

.segment "CODE"
.a8
.i8

; @disc load scene
; @disc bytes GlyphE081 6B:85E0 32
; @disc bytes Glyph9CC9 6B:8600 32
; @disc bytes GlyphForFirst 6B:8620 32
; @disc bytes Glyph9C72 6B:8640 32


; @db caller
; @original DrawGlyphText 6B:84AC
; WHAT IT DOES: Draws a string of glyph pairs: the string's first four bytes are the map place (two
; bytes, zTemp08 and zTemp09) and the tile place (zTemp10 and zTemp11); then, until a zero byte, each pair
; of glyphs is drawn (DrawGlyphPair) and its map entries written (WriteGlyphMapRows).
; HOW: As the original; IncrementTempWord is another file's routine (CALL); the string is read in the caller's data bank.
; Entry: the string at zTemp00 and zTemp01. Exit: A 0, Z set, N clear; X, Y, C and V as the last pair's
; map rows left them, or as the pointer's last step left them when there was no pair.
DrawGlyphText:
.a8
.i8
    lda (<zTemp00)
    sta <zTemp08
    CALL IncrementTempWord
    lda (<zTemp00)
    sta <zTemp09
    CALL IncrementTempWord
    lda (<zTemp00)
    sta <zTemp10
    CALL IncrementTempWord
    lda (<zTemp00)
    sta <zTemp11
    CALL IncrementTempWord
@at1:
    lda (<zTemp00)
    beq @at0
    jsr DrawGlyphPair
    jsr WriteGlyphMapRows
    bra @at1
@at0:
    rts


; @db caller
; @original DrawGlyphPair 6B:84D5
; WHAT IT DOES: Draws the next two glyphs of the string as one tile pair: each glyph's 16 by 16 dots
; from the card's font (or from a table at $8620, $8600, $8640 or $85E0 for the codes $9C??, $9CC9, $9C72
; and $E081; a zero byte in place of the second glyph leaves it blank), the second shifted right four
; dots and merged over the first in the buffer at $3B40, then written to VRAM at the tile place in zTemp10
; and zTemp11 (which moves on by $60).
; HOW: The tile place is set by the hardware half GlyphTileAddress (before the place moves on by $60); the glyphs are fetched by BiosExGetfnt (X 0 and $20, the buffer's two halves); the original's branches to the label another overlay gives $8579 are to the second glyph's fetch; the original's fall-through into WriteGlyphRowsTwice is a JUMP.
; Entry: the string at zTemp00 and zTemp01. Exit: as WriteGlyphRowsTwice: A the last byte written, X
; that plus 16, Y 8, Z and C set, N clear. V as the last of the tile place's add and the card's font calls left it.
DrawGlyphPair:
.a8
.i8
    CALL GlyphTileAddress       ; the video write address from zTemp10/11, then the data port
    lda <zTemp10
    clc
    adc #$60
    sta <zTemp10
    bcc @at0
    inc <zTemp11
@at0:
    lda (<zTemp00)
    tax
    CALL IncrementTempWord
    lda (<zTemp00)
    tay
    CALL IncrementTempWord
    cpx #$9C
    bne @at1
    cpy #$66
    beq @at2
@at2:
    ldx #$1F
@at3:
    lda f:GlyphForFirst,x
    sta StageMaskBuffer,x
    dex
    bpl @at3
    bra @at4
@at1:
    txa
    ldx #$00
    CALL BiosExGetfnt
@at4:
    lda (<zTemp00)
    bne @at5
    ldx #$1F
@at6:
    stz StageMaskBuffer+$20,x
    dex
    bpl @at6
    bra @at7
@at5:
    tax
    CALL IncrementTempWord
    lda (<zTemp00)
    tay
    CALL IncrementTempWord
    cpx #$9C
    bne @at8
    cpy #$C9
    beq @at9
    cpy #$72
    beq @at10
@at8:
    cpx #$E0
    bne @fetch2
    cpy #$81
    bne @fetch2
    ldx #$1F
@at11:
    lda f:GlyphE081,x
    sta StageMaskBuffer+$20,x
    dex
    bpl @at11
    bra @at7
@at9:
    ldx #$1F
@at12:
    lda f:Glyph9CC9,x
    sta StageMaskBuffer+$20,x
    dex
    bpl @at12
    bra @at7
@at10:
    ldx #$1F
@at13:
    lda f:Glyph9C72,x
    sta StageMaskBuffer+$20,x
    dex
    bpl @at13
    bra @at7
@fetch2:                        ; $8579: the second glyph from the card's font
    txa
    ldx #$20
    CALL BiosExGetfnt
@at7:
    ldx #$1F
@at14:
    lsr StageMaskBuffer+$1F,x
    ror StageMaskBuffer+$20,x
    lsr StageMaskBuffer+$1F,x
    ror StageMaskBuffer+$20,x
    lsr StageMaskBuffer+$1F,x
    ror StageMaskBuffer+$20,x
    lsr StageMaskBuffer+$1F,x
    ror StageMaskBuffer+$20,x
    lda StageMaskBuffer,x
    ora StageMaskBuffer+$1F,x
    sta StageMaskBuffer,x
    dex
    dex
    bpl @at14
    ldx #$00
    CALL WriteGlyphRowsTwice
    ldx #$01
    CALL WriteGlyphRowsTwice
    ldx #$21
    CALL WriteGlyphRowsTwice
    ldx #$10
    CALL WriteGlyphRowsTwice
    ldx #$11
    CALL WriteGlyphRowsTwice
    ldx #$31
    JUMP WriteGlyphRowsTwice


; @db caller
; @original WriteGlyphMapRows 6B:8660
; WHAT IT DOES: Writes the map entries of a glyph pair: three tile numbers at the place in zTemp08 and
; zTemp09 (which then moves on by 3), and under it, at that place plus $40, three more. The tile numbers
; are the tile place in zTemp10 and zTemp11 shifted down four, less 6, 5 and 4 for the first row and
; less 3, 2 and 1 for the second.
; HOW: The tile number of the pair (the tile place shifted down four, ones in at the top) is made in 16 bits; the six map entries are written by the hardware half WriteGlyphMapRow (A the first tile number's low byte, X its high byte, Y the offset from the map place in zTemp08/09), called for each row of three; the map place moves on by 3 between the rows as the original's.
; Entry: nothing. Exit: A the last high byte, N and Z from it, C and V from its subtract.
WriteGlyphMapRows:
.a8
.i8
    rep #$20
.a16
    lda <zTemp10
    lsr a
    lsr a
    lsr a
    lsr a
    ora #(SC_Q_GLYPH << 10)     ; the slot (the tile place's SNES word >> 4) and the glyph pairs' SNES palette
    pha                         ; the tile number the six entries count from
    sec
    sbc #$0006
    sep #$20
.a8
    xba
    tax
    xba
    ldy #$00
    CALL WriteGlyphMapRow       ; three entries at the map place: base less 6, 5 and 4
    lda <zTemp09                ; the map column on by 3 (zTemp08 the row, zTemp09 the column: the strings' headers are SNES form)
    clc
    adc #$03
    sta <zTemp09
    rep #$20
.a16
    lda 1,s
    sec
    sbc #$0003
    sep #$20
.a8
    xba
    tax
    xba
    ldy #$01                    ; the row below, three columns back (the column has moved on by 3)
    CALL WriteGlyphMapRow       ; base less 3, 2 and 1
    rep #$20
.a16
    pla
    sep #$20
.a8
    rts
