; tally_banner: the banner's text glyphs (snes/engine/tally_NOTES.txt).
; Stage $05's banner (BannerSpelledOut093A: a character every eighth frame) and stage $09's message (ShowMessage0ECC) write the System Card's 12 dot Shift-JIS glyph of each
; character into a 16 x 16 SPRITE pattern cell of video words $0C00-$0FFF (sprite cells $30-$3F, the banner object's sprite set), thinned: the dots 3 pixels right and one row
; down in plane 0, the same shifted a pixel more and one more row down in plane 1 (the shadow), planes 2 and 3 clear. The font is the card's own, converted at build time
; (menu_font0.s / menu_font1.s: BiosExGetfnt, 3,461 glyphs from the card's image). The cell is written through obj2_dyn.s's ObjVramWriteCell (a dynamic sprite cell).
; SA-1 code, snes/game/CONVENTIONS.md section 3.

.p816
.include "state.inc"

.export WriteBannerGlyph093A, DrawGlyph0ECC, TallyClearBanner

TALLY_SCR = $43E800                    ; 128 bytes: the cell's 64 words as the sprite cell takes them (low byte, high byte)

.segment "CODE"
.a8
.i8

.include "tally_banner_data.inc"

; @original WriteBannerGlyph093A 093B:022 (DrawGlyph0ECC 0ECC:2C6 is the same code with the places at $DB53: the same 16 addresses)
; WHAT IT DOES: Reads the card's glyph for the Shift-JIS pair at (zTemp00), shifts its lines three pixels, and writes it at the sprite cell for OBJ_PIECE_NEXT (OBJ_WORK_D in
; stage $09: the same byte), its shadow plane one pixel on and a row down.
; HOW: BiosExGetfnt at StageMaskBuffer + 2 (the original's $3B42), the original's shifts in 16 bits into TALLY_SCR, ObjVramWriteCell for the 64 words.
; Entry: X the object, zTemp00-01 the pair (the caller's bank). Exit: X kept; zTemp00-01, zBiosCl-Ch as they were; Y, A changed. The caller reads nothing else.
; @db caller
WriteBannerGlyph093A:
DrawGlyph0ECC:
    phx
    ldy #$00
    lda (<zTemp00),y
    pha                                         ; the pair's high byte
    iny
    lda (<zTemp00),y
    tay                                         ; its low byte
    pla
    ldx #$02                                    ; the original's buffer: $3B42
    CALL BiosExGetfnt
    rep #$30
.a16
.i16
    stz StageMaskBuffer                         ; the first row blank
    ldx #$0000
@rows:
    lda StageMaskBuffer,x                       ; the row: its high byte (the left 8 dots) first in memory
    xba
    lsr a
    lsr a
    lsr a                                       ; three pixels right
    sta f:TALLY_SCR,x                           ; word r of plane 0: low byte = right dots, high byte = left dots
    inx
    inx
    cpx #$0020
    bne @rows
    lda #$0000
    sta f:TALLY_SCR+32                          ; plane 1's first row blank
    ldx #$0000
@shadow:
    lda f:TALLY_SCR,x
    lsr a                                       ; one more pixel right
    sta f:TALLY_SCR+34,x                        ; one row down
    inx
    inx
    cpx #$001E
    bne @shadow
    lda #$0000
    ldx #$0040
@clear:
    sta f:TALLY_SCR+62,x                        ; planes 2 and 3 (bytes 64-127)
    dex
    dex
    bne @clear
    sep #$30
.a8
.i8
    plx                                         ; the object
    lda <zTemp00                                ; keep the text pointer, the cell routine takes zTemp00-02
    pha
    lda <zTemp01
    pha
    lda <zBiosCl
    pha
    lda <zBiosCh
    pha
    lda OBJ_PIECE_NEXT,x
    and #$0F
    asl a
    phx
    tax
    lda f:TallyBannerPlaces,x
    sta <zBiosCl
    lda f:TallyBannerPlaces+1,x
    sta <zBiosCh
    plx
    lda #<.loword(TALLY_SCR)
    sta <zTemp00
    lda #>.loword(TALLY_SCR)
    sta <zTemp01
    lda #^TALLY_SCR
    sta <zTemp02
    phx
    CALL ObjVramWriteCell
    plx
    pla
    sta <zBiosCh
    pla
    sta <zBiosCl
    pla
    sta <zTemp01
    pla
    sta <zTemp00
    rts

; @original (the pattern half of ClearBannerArea093A 093B:001 / ClearBannerArea0ECC 0ECC:2A5: bg_map_core.s keeps their map half, $0C00-$0FFF of the map)
; WHAT IT DOES: Blanks the banner's sprite cells ($0C00-$0FFF: the 16 cells the glyphs go to) before the text is written.
; HOW: the original clears $1000 words from $0C00 in stage $05 (cells $30-$6F) and $400 in stage $09: the 16 banner cells are all a frame of either names.
; Entry: none. Exit: X, Y kept.
TallyClearBanner:
.a8
.i8
    phx
    phy
    lda <zBiosCl
    pha
    lda <zBiosCh
    pha
    lda #$00
    sta <zBiosCl
    lda #$0C
    sta <zBiosCh
    lda #$10
    CALL ObjVramClearCells
    pla
    sta <zBiosCh
    pla
    sta <zBiosCl
    ply
    plx
    rts
