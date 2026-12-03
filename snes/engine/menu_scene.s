; The story scenes' text and pattern halves (scene $58 and $5A overlays: snes/game/hw/scene_text_c.txt, scene_text_c_b.txt, scene_58.txt,
; scene_5a.txt, scene_copies.txt) and the helpers the generated scene packages use (tools/snes/engine/menu_scenes.py).
; The text lines' tile memory is a text-tile region of the scene package (MenuTileAt). SA-1 code, CONVENTIONS entry/exit.
; Variables: MenuVars + $E0 ... $FF.

.p816
.include "state.inc"
.include "menu_defs.inc"

.export Scene58LoadPatternsHw, Scene5ALoadPatternsHw
.export MenuBulkAdd, MenuSetVar

.segment "CODE"
.a8
.i8

SV      = $400000 + MenuVars + $E0

; The overlays' tables, read from the disc by the build: the tile-memory place of each of the six text line places, and the five pattern rows
; the pattern loaders copy.
.include "menu_scene_data_b.inc"

; Text routines of one overlay. P the overlay's prefix, ROWS its place table.
.macro SCENE_TEXT P, ROWS
.export .ident(.concat(P, "TextStartVramHw")), .ident(.concat(P, "TextGlyphVramAddress")), .ident(.concat(P, "TextDrawGlyph")), .ident(.concat(P, "TextPatternsCopyHw")), .ident(.concat(P, "TextGetFontHw"))

; Clears $400 words at the line place Y/2 of the table; X kept.
.ident(.concat(P, "TextStartVramHw")):
    phx
    lda ROWS,y
    pha
    lda ROWS+1,y
    tax
    pla
    CALL MenuTileAt
    lda #$04
    pha
:   lda #$00
    ldx #$00
    ldy #$00
    CALL MenuTileFill
    pla
    dec a
    pha
    bne :-
    pla
    plx
    rts

; The tile cursor at the glyph's place: the line's place plus the glyph's column (OBJ_WORK_G * $40) plus zBiosAl and zTemp08, left in
; zTemp02/03. X (the object) kept.
.ident(.concat(P, "TextGlyphVramAddress")):
    lda OBJ_WORK_G,x
    stz <zTemp00
    lsr a
    ror <zTemp00
    lsr a
    ror <zTemp00
    sta <zTemp01
    lda <zTemp00
    ora <zTemp08
    sta <zTemp00
    lda OBJ_START_ARG,x
    asl a
    tay
    lda ROWS,y
    clc
    adc <zBiosAl
    clc
    adc <zTemp00
    sta <zTemp02
    lda ROWS+1,y
    adc <zTemp01
    sta <zTemp03
    phx
    lda <zTemp02
    ldx <zTemp03
    CALL MenuTileAt
    plx
    rts

; ORs the buffer into the words at the tile cursor, X the end index ($20 or $1E) of the buffer's byte pairs; the object kept.
.ident(.concat(P, "TextOrRows")):
    phx
    pha
    ldx #$00
:   ldy StageMaskBuffer,x
    lda StageMaskBuffer+1,x
    CALL MenuTileOrLow
    inx
    inx
    txa
    cmp 1,s
    bne :-
    pla
    plx
    rts

; Draws the glyph in StageMaskBuffer: its four 8-line quarters ORed into the tiles at the glyph's place, the right half shifted a bit right.
.ident(.concat(P, "TextDrawGlyph")):
    stz <zTemp08
    stz <zBiosAl
    jsr .ident(.concat(P, "TextGlyphVramAddress"))
    lda #$20
    jsr .ident(.concat(P, "TextOrRows"))
    inc <zBiosAl
    lda #$10
    sta <zTemp08
    jsr .ident(.concat(P, "TextGlyphVramAddress"))
    lda #$1E
    jsr .ident(.concat(P, "TextOrRows"))
    stz <zBiosAl
    jsl .ident(.concat(P, "TextShiftGlyph__L"))
    jsr .ident(.concat(P, "TextGlyphVramAddress"))
    lda #$20
    jsr .ident(.concat(P, "TextOrRows"))
    inc <zBiosAl
    jsr .ident(.concat(P, "TextGlyphVramAddress"))
    lda #$1E
    jsr .ident(.concat(P, "TextOrRows"))
    rts

; Writes the 64 words of the glyph's pattern at the font pointer zTemp00/01 (the caller's bank) to the tile cursor; X kept, Y 0 on entry.
; @db caller
.ident(.concat(P, "TextPatternsCopyHw")):
    phx
:   lda (<zTemp00),y
    pha
    iny
    lda (<zTemp00),y
    tax
    pla
    CALL MenuTileWriteWord
    iny
    cpy #$80
    bne :-
    plx
    rts

; The BIOS font's glyph for the code in zBiosAh/zBiosAl into StageMaskBuffer; X and zTemp10-11 kept.
.ident(.concat(P, "TextGetFontHw")):
    phx
    lda <zBiosAh
    ldy <zBiosAl
    ldx #$00
    CALL BiosExGetfnt
    plx
    rts
.endmacro

SCENE_TEXT "Scene58", Scene58TextRows
SCENE_TEXT "Scene5A", Scene5ATextRows

; The long entries (`CALL Name` = jsl Name__L) of the names SCENE_TEXT exports: tools/snes/logic/gamegen.py makes them for plain `.export` lines only, so they are
; written here, the same as its THUNK (data bank set to this file's, JSR, bank put back).
.macro LONG_ENTRY Sym
.export .ident(.concat(.string(Sym), "__L"))
.ident(.concat(.string(Sym), "__L")):
    phb
    phk
    plb
    jsr Sym
    php
    xba
    pla
    plb
    pha
    xba
    plp
    rtl
.endmacro
LONG_ENTRY Scene58TextStartVramHw
LONG_ENTRY Scene58TextGlyphVramAddress
LONG_ENTRY Scene58TextDrawGlyph
LONG_ENTRY Scene58TextPatternsCopyHw
LONG_ENTRY Scene58TextGetFontHw
LONG_ENTRY Scene5ATextStartVramHw
LONG_ENTRY Scene5ATextGlyphVramAddress
LONG_ENTRY Scene5ATextDrawGlyph
LONG_ENTRY Scene5ATextPatternsCopyHw
LONG_ENTRY Scene5ATextGetFontHw

.macro LOAD_PATTERNS BLOB, LEN
    phx
    phy
    lda #$00
    ldx #$70
    CALL MenuTileAt
    rep #$20
.a16
    lda #$0000
    sta f:SV
    sep #$20
.a8
    lda #(LEN / 128)
    pha
@row:
    ldy #$40
:   rep #$30
.a16
.i16
    lda f:SV
    tax
    inx
    inx
    txa
    sta f:SV
    lda f:BLOB-2,x
    sep #$30
.a8
.i8
    xba
    tax
    xba
    CALL MenuTileWriteWord
    dey
    bne :-
    pla
    dec a
    pha
    bne @row
    pla
    ply
    plx
    rts
.endmacro

; WHAT IT DOES: Writes the five 128-byte pattern rows (640 bytes, 320 words) to the tile memory at place $7000. X and Y kept.
Scene58LoadPatternsHw:
.a8
.i8
    LOAD_PATTERNS Scene58PatternBlob, 640
Scene5ALoadPatternsHw:
.a8
.i8
    LOAD_PATTERNS Scene5APatternBlob, 640

; ---- helpers of the generated scene packages ----------------------------------------------------------------------------------------------
; WHAT IT DOES: Adds the record in EngVqArg to the bulk queue; when the queue refuses (full or over the budget) it hands what it holds to the
; S-CPU's main loop (BulkSubmit) and adds it again. The screen must be off. Exit: A, X, Y changed.
MenuBulkAdd:
@again:
    rep #$20
.a16
    lda #ENG_UNITS_OFF          ; the screen is off: the bulk queue is not the blank's (a refused record is a full queue, which BulkSubmit empties; the budget is refilled so it can never refuse for budget)
    sta f:EngBudget
    sep #$20
.a8
    ldx #VQ_BULK
    jsl VqAdd__L
    bcc @done
    jsl BulkSubmit__L
    bra @again
@done:
    rts

; WHAT IT DOES: Stores A in the subsystem variable at offset X of MenuVars (the generated packages set the scene's geometry with it).
MenuSetVar:
.a8
.i8
    sta f:$400000 + MenuVars,x
    rts
