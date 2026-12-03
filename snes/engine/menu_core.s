; The scene picture layer's core (menu_defs.inc says what the layer is): the map cursor and cell writes, the text-tile regions, and MenuFrame,
; which sends what changed through the kernel's queues. SA-1 code, CONVENTIONS entry/exit (D $3000, M = X = 1). Every access to the
; engine's and the subsystem's BW-RAM is long (`f:`); an index into it is a 16-bit X inside a `rep #$10` block.

.p816
.include "menu_defs.inc"
.include "state.inc"
SCENE_MAP_BASE = $4000             ; VRAM word of BG1's map (the scene profile: scenepic_defs.inc SCENE_MAP_WORD)

.export MenuCursor, MenuPutWord, MenuGetCell, MenuSetLow, MenuSetHigh, MenuFillCells
.export MenuTileAt, MenuTileWriteWord, MenuTileReadWord, MenuTileOrLow, MenuTileFill, MenuTileClearCells, MenuTileOrRun16
.export MenuMarkAllDirty, MenuFrame, MenuClearMap

.segment "CODE"
.a8
.i8

MENU_STUB MenuCursor
MENU_STUB MenuPutWord
MENU_STUB MenuGetCell
MENU_STUB MenuSetLow
MENU_STUB MenuSetHigh
MENU_STUB MenuFillCells
MENU_STUB MenuTileAt
MENU_STUB MenuTileWriteWord
MENU_STUB MenuTileReadWord
MENU_STUB MenuTileOrLow
MENU_STUB MenuTileFill
MENU_STUB MenuTileClearCells
MENU_STUB MenuTileOrRun16
MENU_STUB MenuMarkAllDirty
MENU_STUB MenuFrame
MENU_STUB MenuClearMap

; WHAT IT DOES (native front end world): Writes the SNES map word A (low byte) / X (high byte) = slot | palette << 10 at the cursor and moves the cursor on. The caller computes the
; word from the build's SNES constants (scenes_text.inc); nothing is looked up or converted. Exit: A, X, Y kept.
MenuPutWord_:
.a8
.i8
    sta mvT
    stx mvT+1
    phy
    rep #$10
.i16
    jsr CellX
    rep #$20
.a16
    lda mvT
    sta f:MenuMap,x
    sep #$20
.a8
    jsr MarkDirtyN
    jsr NextCellN
    sep #$10
.i8
    ply
    lda mvT
    ldx mvT+1
    rts

; WHAT IT DOES: Writes the same entry Y times (0 = 256) from the cursor. Entry: A low, X high, Y count. Exit: A, X kept, Y 0.
MenuFillCells_:
.a8
.i8
    pha
    phx
@loop:
    jsr MenuPutWord_
    dey
    bne @loop
    plx
    pla
    rts

; ---- text-tile regions ----------------------------------------------------------------------------------------------------------------------
; WHAT IT DOES: Puts the tile cursor on word address A (low) / X (high) of the original's tile memory, if a region of the scene holds it.
; Exit: C clear found (the cursor set), C set not found (writes through it are dropped). Y kept.
MenuTileAt_:
.a8
.i8
    phy
    sta mvT
    stx mvT+1
    stz mvSprOn
    jmp TileAtN                 ; (TileAtN pulls Y)

; WHAT IT DOES: Writes a word at the tile cursor and moves it on. Entry: A low byte, X high byte. Exit: A, X, Y kept; nothing if no region.
MenuTileWriteWord_:
.a8
.i8
    sta mvT
    stx mvT+1
    phy
    rep #$10
.i16
    ldx mvTile
    cpx #$FFFF
    beq @skip
    lda mvT
    sta MenuSlotRam,x
    lda mvT+1
    sta MenuSlotRam+1,x
    jsr SlotDirty
    inx
    inx
    stx mvTile
    bra @out
@skip:
    sep #$10
.i8
    lda mvSprOn
    beq @out8
    lda mvT
    ldx mvT+1
    jsr SprWriteWord
    bra @out8
@out:
    sep #$10
.i8
@out8:
    ply
    lda mvT
    ldx mvT+1
    rts

; WHAT IT DOES: Reads the word at the tile cursor and moves it on. Exit: A low, X high (0 when no region), Y kept.
MenuTileReadWord_:
.a8
.i8
    phy
    rep #$10
.i16
    ldx mvTile
    cpx #$FFFF
    beq @none
    lda MenuSlotRam,x
    sta mvT
    lda MenuSlotRam+1,x
    sta mvT+1
    inx
    inx
    stx mvTile
    bra @out
@none:
    sep #$10
.i8
    stz mvT
    stz mvT+1
    lda mvSprOn
    beq @out8
    jsr SprReadWord
    bra @out8
@out:
    sep #$10
.i8
@out8:
    ply
    lda mvT
    ldx mvT+1
    rts

; WHAT IT DOES: ORs A into the low byte and Y into the high byte of the word at the tile cursor, and moves it on (the glyph overlays).
MenuTileOrLow_:
.a8
.i8
    sta mvT
    sty mvT+1
    phx
    phy
    rep #$10
.i16
    ldx mvTile
    cpx #$FFFF
    beq @skip
    lda MenuSlotRam,x
    ora mvT
    sta MenuSlotRam,x
    lda MenuSlotRam+1,x
    ora mvT+1
    sta MenuSlotRam+1,x
    jsr SlotDirty
    inx
    inx
    stx mvTile
    bra @out
@skip:
    sep #$10
.i8
    lda mvSprOn
    beq @out8
    lda mvT
    ldx mvT+1
    jsr SprOrWord
    bra @out8
@out:
    sep #$10
.i8
@out8:
    ply
    plx
    lda mvT
    rts

; WHAT IT DOES: Writes the word A (low) / X (high) Y times (0 = 256) from the tile cursor. Exit: A, X kept, Y 0.
MenuTileFill_:
.a8
.i8
    pha
    phx
@w:
    jsr MenuTileWriteWord_
    dey
    bne @w
    plx
    pla
    rts

; ---- sprite pattern places: the cursor on a cell a sprite frame names (obj2_dyn.s' writers; no PC Engine VRAM exists, the cells are SNES cells in BW-RAM) ----
; The writers take the original's word address in zBiosCl-Ch and step it on one; the game's own zBiosCl-Ch is kept around each call. M = X = 8.
SprWriteWord:
.a8
.i8
    jsr SprEnter
    CALL ObjVramWriteWord
    jmp SprLeave
SprOrWord:
.a8
.i8
    jsr SprEnter
    CALL ObjVramOrWord
    jmp SprLeave
SprReadWord:
.a8
.i8
    jsr SprEnter
    CALL ObjVramReadWord        ; the address is not stepped by the read: step it here
    sta mvT
    stx mvT+1
    rep #$20
.a16
    inc <zBiosCl
    sep #$20
.a8
    jmp SprLeave

; zBiosCl := the place (the game's value pushed). Entry: A, X the writer's arguments (kept). Exit: A, X kept.
SprEnter:
.a8
.i8
    rep #$20
.a16
    pha
    lda <zBiosCl
    sta mvT+2                   ; (the two scratch bytes)
    lda mvSprAt
    sta <zBiosCl
    pla
    sep #$20
.a8
    rts

; mvSprAt := the stepped address, the game's zBiosCl-Ch back. A, X kept.
SprLeave:
.a8
.i8
    rep #$20
.a16
    pha
    lda <zBiosCl
    sta mvSprAt
    lda mvT+2
    sta <zBiosCl
    pla
    sep #$20
.a8
    rts

; WHAT IT DOES: When the tile cursor is on a sprite pattern place, ORs 16 words of the glyph buffer into the sprite cells there in one pass and moves the cursor 16 words on (the glyph
; overlays' loops, which call MenuTileOrLow 16 times); otherwise does nothing, so the caller runs its loop.
; Entry: A the mode (0 the buffer's even bytes into the low bytes; 1 its odd bytes into the high bytes; 2 odd into low and even into high). Exit: C clear: done; C set: not a sprite place.
; X, Y kept.
MenuTileOrRun16_:
.a8
.i8
    ldx mvSprOn
    bne @go
    sec
    rts
@go:
    pha
    jsr SprEnter
    pla
    CALL ObjVramOrRun16
    rep #$20
.a16
    lda <zBiosCl
    clc
    adc #16
    sta <zBiosCl
    sep #$20
.a8
    jsr SprLeave
    clc
    rts

; WHAT IT DOES: Blanks A cells (1-255) of sprite pattern memory from the tile cursor, when it is on a sprite pattern place; nothing otherwise. Entry: A the cells. Exit: A, X, Y kept.
MenuTileClearCells_:
.a8
.i8
    pha
    ldx mvSprOn
    beq @out
    jsr SprEnter
    CALL ObjVramClearCells
    jsr SprLeave
@out:
    pla
    rts

; ---- the blank's share --------------------------------------------------------------------------------------------------------------------
; WHAT IT DOES: Sends the changed words of the text regions and the changed cells of the map through queue 0 (FlushSlotsN, FlushMapN: straight from the shadow, nothing converted); a
; refused run waits for the next frame. Entry: none. Exit: A, X, Y changed. Called once a frame by the SA-1's frame (NEEDS in menu_NOTES.txt).
MenuFrame_:
.a8
.i8
    lda mvOn
    bne @go
    rts
@go:
    jsr FlushSlotsN
    jmp FlushMapN

CallVqAdd:
.a8
.i8
    jsl VqAdd__L
    rts

; ---- the map cursor, cell writes and sends (menu_defs.inc: the shadow is the SNES map image) -----------------------------------------------------------------------------------------------------
; The shadow MenuMap is the SNES map image (64 x 64 words, four 32 x 32 screens): cell (row, col) at word ((row >> 5) << 11) | ((col >> 5) << 10) | ((row & 31) << 5) | (col & 31). The
; game's text writes arrive as the original's entries (tile number low byte, high byte tile bits 8-11 / palette bits 4-7: the game's own values); each is made an SNES map word
; here by the build's constants (scenes_text.inc: slot = the game's code, palette bits); MenuPutWord writes the word it is given. Nothing is looked up or converted at run time.

; WHAT IT DOES: Puts the cursor on cell (row A, column X & 63): the title's column 96 / 97 are the fold's columns 32 / 33. A, X, Y kept.
MenuCursor_:
CursorN:
.a8
.i8
    pha
    and #$3F
    sta mvNRow
    txa
    and #$3F
    sta mvNCol
    pla
    rts

; The byte offset in MenuMap of the cursor's cell, in X. Entry: M8, X 16-bit. Exit: M8, X 16-bit the offset; A changed.
CellX:
.a8
.i16
    rep #$20
.a16
    lda mvNRow
    and #$00FF
    tax
    and #$001F
    asl a
    asl a
    asl a
    asl a
    asl a
    sta mvU
    txa
    and #$0020
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    ora mvU
    sta mvU
    lda mvNCol
    and #$00FF
    tax
    and #$001F
    ora mvU
    sta mvU
    txa
    and #$0020
    asl a
    asl a
    asl a
    asl a
    asl a
    ora mvU
    asl a
    tax
    sep #$20
.a8
    rts

; Marks the cursor's cell dirty. Entry: M8, X 16-bit. A, X kept.
MarkDirtyN:
.a8
.i16
    phx
    rep #$20
.a16
    lda mvNRow
    and #$00FF
    tay
    sep #$20
.a8
    lda mvNDirtyLo,y
    cmp mvNCol
    bcc @hi
    lda mvNCol
    sta mvNDirtyLo,y
@hi:
    lda mvNDirtyHi,y
    cmp mvNCol
    bcs @done
    lda mvNCol
    sta mvNDirtyHi,y
@done:
    plx
    rts

; The cursor one cell on along the row, the next row after column 63. M8.
NextCellN:
.a8
    inc mvNCol
    lda mvNCol
    cmp #$40
    bcc @ok
    stz mvNCol
    lda mvNRow
    inc a
    and #$3F
    sta mvNRow
@ok:
    rts

; WHAT IT DOES: Reads the SNES word at the cursor and moves on. Exit: A its low byte, X its high byte, Y kept.
MenuGetCell_:
GetCellN:
.a8
.i8
    phy
    rep #$10
.i16
    jsr CellX
    lda f:MenuMap,x
    sta mvT
    lda f:MenuMap+1,x
    sta mvT+1
    jsr NextCellN
    sep #$10
.i8
    ply
    lda mvT
    ldx mvT+1
    rts

; WHAT IT DOES: Replaces the slot field of the SNES word at the cursor by A (0-255: the text block's slot = the game's code), the palette bits staying, and moves on.
MenuSetLow_:
SetLowN:
.a8
.i8
    phx
    phy
    sta mvT
    rep #$10
.i16
    jsr CellX
    rep #$20
.a16
    lda f:MenuMap,x
    and #$FC00
    sta mvU+2
    lda mvT
    and #$00FF
    ora mvU+2
    sta f:MenuMap,x
    sep #$20
.a8
    jsr MarkDirtyN
    jsr NextCellN
    sep #$10
.i8
    ply
    plx
    lda mvT
    rts

; WHAT IT DOES: Replaces the palette of the SNES word at the cursor by the SNES palette number A (0-7, from the build's constants), the slot staying, and moves on.
MenuSetHigh_:
SetHighN:
.a8
.i8
    phx
    phy
    sta mvT
    rep #$10
.i16
    jsr CellX
    rep #$20
.a16
    lda mvT
    and #$0007
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta mvU+4
    lda f:MenuMap,x
    and #$03FF
    ora mvU+4
    sta f:MenuMap,x
    sep #$20
.a8
    jsr MarkDirtyN
    jsr NextCellN
    sep #$10
.i8
    ply
    plx
    lda mvT
    rts

MenuMarkAllDirty_:
MarkAllDirtyN:
.a8
.i8
    pha
    phx
    ldx #$3F
@l:
    lda #$00
    sta mvNDirtyLo,x
    lda #$3F
    sta mvNDirtyHi,x
    dex
    bpl @l
    plx
    pla
    rts

; The shadow zeroed (the VRAM map was blanked with it), nothing dirty.
MenuClearMap_:
ClearMapN:
.a8
.i8
    rep #$30
.a16
.i16
    ldx #$1FFE
@l:
    lda #$0000
    sta f:MenuMap,x
    dex
    dex
    bpl @l
    sep #$30
.a8
.i8
    ldx #$3F
@c:
    lda #$FF
    sta mvNDirtyLo,x
    lda #$00
    sta mvNDirtyHi,x
    dex
    bpl @c
    stz mvNRow
    stz mvNCol
    rts

; WHAT IT DOES: Sends the dirty cells: per row, the columns first..last in runs that stay on one 32-column screen, straight from the shadow (it is the VRAM image: no conversion); a run the
; queue refuses stays dirty for the next frame. M = X = 8.
FlushMapN:
.a8
.i8
    lda mvNRow
    sta mvU+8
    lda mvNCol
    sta mvU+9
    ldy #$00
@row:
    cpy #$40
    bcc @r
    jmp @done
@r:
    lda mvNDirtyLo,y
    cmp #$FF
    bne :+
    jmp @next
:   cmp mvNDirtyHi,y
    beq @go
    bcc @go
    jmp @clear
@go:
    sty mvT+3
    sta mvT                     ; first column
    lda mvNDirtyHi,y
    sta mvT+1
    ldx mvT
    cpx #$20
    bcs @e                      ; first column on the right screen: the last is the dirty one
    cmp #$20
    bcc @e
    lda #$1F                    ; the run ends at the left screen's last column
@e:
    sta mvT+2
    lda mvT+3
    sta mvNRow
    lda mvT
    sta mvNCol
    rep #$10
.i16
    jsr CellX
    rep #$20
.a16
    txa
    pha
    lsr a
    clc
    adc #SCENE_MAP_BASE
    sta f:EngVqArg
    pla
    clc
    adc #.loword(MenuMap)
    sta f:EngVqArg+2
    sep #$20
.a8
    lda #^MenuMap
    sta f:EngVqArg+4
    lda mvT+2
    sec
    sbc mvT
    inc a
    asl a
    sta f:EngVqArg+5
    lda #$00
    sta f:EngVqArg+6
    sep #$10
.i8
    ldx #VQ_BG
    jsr CallVqAdd
    ldy mvT+3
    bcs @stop                   ; refused: stays dirty
    lda mvT+2
    inc a
    sta mvNDirtyLo,y
    cmp mvNDirtyHi,y
    beq @again
    bcc @again
@clear:
    lda #$FF
    sta mvNDirtyLo,y
    lda #$00
    sta mvNDirtyHi,y
    bra @next
@again:
    lda mvNDirtyLo,y
    jmp @go
@next:
    iny
    jmp @row
@stop:
@done:
    lda mvU+8
    sta mvNRow
    lda mvU+9
    sta mvNCol
    rts

; ---- the native glyph / text regions (menu_defs.inc nRegSnes ...): keyed by SNES VRAM word ----------------------------------------------------------------------------------------
; WHAT IT DOES: Puts the tile cursor on the SNES VRAM word A (low) / X (high) when a region of the loaded set holds it; the cursor is then the shadow offset from MenuSlotRam and the
; region is remembered for the dirty range. Not in a region: the sprite pattern place test of the legacy form (story scenes' text). Entry as MenuTileAt_ after its first stores.
TileAtN:
.a8
.i8
    rep #$30
.a16
.i16
    ldx #$0000
@next:
    sep #$20
.a8
    txa
    lsr a
    cmp mvNRegions
    rep #$20
.a16
    bcs @none
    lda mvT
    sec
    sbc nRegSnes,x
    bcc @step
    cmp nRegLen,x
    bcs @step
    asl a
    clc
    adc nRegOff,x
    sta mvTile
    txa
    lsr a
    sep #$30
.a8
.i8
    sta mvCurReg
    ply
    clc
    rts
.a16
.i16
@step:
    inx
    inx
    bra @next
@none:
    lda #$FFFF
    sta mvTile
    lda mvT
    sta mvSprAt
    sep #$30
.a8
.i8
    lda mvT
    ldx mvT+1
    CALL ObjVramPatternPlace
    bcs @notspr
    lda #1
    sta mvSprOn
@notspr:
    ply
    sec
    rts

; Marks the word at byte offset X (16-bit) of the slot space dirty in the region the tile cursor is in. M = 8, X = 16; A, X, Y kept.
SlotDirty:
SlotDirtyN:
.a8
.i16
    phx
    phy
    rep #$20
.a16
    lda mvCurReg
    and #$00FF
    asl a
    tay
    txa
    sec
    sbc nRegOff,y
    lsr a
    sta mvT+2
    lda nSlotLo,y
    cmp #$FFFF
    beq @first
    lda mvT+2
    cmp nSlotLo,y
    bcs @hi
@first:
    lda mvT+2
    sta nSlotLo,y
@hi:
    lda nSlotHi,y
    cmp mvT+2
    bcs @done
    lda mvT+2
    sta nSlotHi,y
@done:
    sep #$20
.a8
    ply
    plx
    rts

; WHAT IT DOES: Sends each region's changed words (first..last) as one record from the shadow; a refused record stays dirty. M = X = 8.
FlushSlotsN:
.a8
.i8
    rep #$30
.a16
.i16
    ldx #$0000
@next:
    sep #$20
.a8
    txa
    lsr a
    cmp mvNRegions
    rep #$20
.a16
    bcc @go
    sep #$30
.a8
.i8
    rts
.a16
.i16
@go:
    lda nSlotLo,x
    cmp #$FFFF
    beq @skip
    sta mvT
    lda nSlotHi,x
    sec
    sbc mvT
    inc a
    asl a
    sta f:EngVqArg+5
    lda mvT
    clc
    adc nRegSnes,x
    sta f:EngVqArg
    lda mvT
    asl a
    clc
    adc nRegOff,x
    clc
    adc #MenuSlotRam
    sta f:EngVqArg+2
    sep #$20
.a8
    lda #MENU_BANK
    sta f:EngVqArg+4
    phx
    sep #$10
.i8
    ldx #VQ_BG
    jsr CallVqAdd
    rep #$10
.i16
    plx
    rep #$20
.a16
    bcs @skip                   ; refused: stays dirty
    lda #$FFFF
    sta nSlotLo,x
    lda #$0000
    sta nSlotHi,x
@skip:
    inx
    inx
    bra @next
