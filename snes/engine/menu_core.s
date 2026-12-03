; The scene picture layer's core (menu_defs.inc says what the layer is): the map cursor and cell writes, the text-tile regions, and MenuFrame,
; which sends what changed through the kernel's queues. SA-1 code, CONVENTIONS entry/exit (D $3000, M = X = 1). Every access to the
; engine's and the subsystem's BW-RAM is long (`f:`); an index into it is a 16-bit X inside a `rep #$10` block.

.p816
.include "menu_defs.inc"
.include "state.inc"

.export MenuCursor, MenuPutCell, MenuGetCell, MenuSetLow, MenuSetHigh, MenuFillCells
.export MenuTileAt, MenuTileWriteWord, MenuTileReadWord, MenuTileOrLow, MenuTileFill, MenuTileClearCells, MenuTileOrRun16
.export MenuMarkAllDirty, MenuFrame, MenuClearMap

.segment "CODE"
.a8
.i8

MENU_STUB MenuCursor
MENU_STUB MenuPutCell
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

; WHAT IT DOES: Puts the map cursor on a cell. Entry: A row (0-31), X column (0-127). Exit: A, X, Y kept.
MenuCursor_:
.a8
.i8
    pha
    phx
    rep #$30
.a16
.i16
    and #$001F
    xba
    sta mvCur
    txa
    and #$007F
    asl a
    clc
    adc mvCur
    sta mvCur
    sep #$30
.a8
.i8
    plx
    pla
    rts

; Marks the cell at byte offset X (16-bit) dirty. M = 8, X = 16 on entry and exit; A, X kept.
MarkDirtyX:
.a8
.i16
    pha
    phx
    rep #$20
.a16
    txa
    xba
    and #$001F
    tay                         ; row
    txa
    and #$00FF
    lsr a                       ; column
    sep #$20
.a8
    sta mvT+2
    cpy #$0020
    bcs @done
    lda mvDirtyLo,y
    cmp mvT+2
    bcc @hi
    lda mvT+2
    sta mvDirtyLo,y
@hi:
    lda mvDirtyHi,y
    cmp #$FF
    beq @sethi
    cmp mvT+2
    bcs @done
@sethi:
    lda mvT+2
    sta mvDirtyHi,y
@done:
    plx
    pla
    rts

; Steps the cursor X (byte offset) on one cell, wrapping at the map's end. M = 8, X = 16.
NextCell:
.a8
.i16
    inx
    inx
    cpx #$2000
    bcc @ok
    ldx #$0000
@ok:
    stx mvCur
    rts

; WHAT IT DOES: Writes one map entry at the cursor and moves the cursor on a cell. Entry: A the entry's low byte, X its high byte (tile bits 8-11,
; palette bits 4-7). Exit: A, X, Y kept.
MenuPutCell_:
.a8
.i8
    sta mvT
    stx mvT+1
    phy
    rep #$10
.i16
    ldx mvCur
    lda mvT
    sta f:MenuMap,x
    lda mvT+1
    sta f:MenuMap+1,x
    jsr MarkDirtyX
    jsr NextCell
    sep #$10
.i8
    ply
    lda mvT
    ldx mvT+1
    rts

; WHAT IT DOES: Reads the entry at the cursor and moves the cursor on. Exit: A low byte, X high byte, Y kept.
MenuGetCell_:
.a8
.i8
    phy
    rep #$10
.i16
    ldx mvCur
    lda f:MenuMap,x
    sta mvT
    lda f:MenuMap+1,x
    sta mvT+1
    jsr NextCell
    sep #$10
.i8
    ply
    lda mvT
    ldx mvT+1
    rts

; WHAT IT DOES: Replaces the low byte of the entry at the cursor (the high byte stays) and moves on. Entry: A the byte. Exit: A, X, Y kept.
MenuSetLow_:
.a8
.i8
    phx
    phy
    rep #$10
.i16
    ldx mvCur
    sta f:MenuMap,x
    jsr MarkDirtyX
    jsr NextCell
    sep #$10
.i8
    ply
    plx
    rts

; WHAT IT DOES: Replaces the high byte of the entry at the cursor and moves on. Entry: A the byte. Exit: A, X, Y kept.
MenuSetHigh_:
.a8
.i8
    phx
    phy
    rep #$10
.i16
    ldx mvCur
    sta f:MenuMap+1,x
    jsr MarkDirtyX
    jsr NextCell
    sep #$10
.i8
    ply
    plx
    rts

; WHAT IT DOES: Writes the same entry Y times (0 = 256) from the cursor. Entry: A low, X high, Y count. Exit: A, X kept, Y 0.
MenuFillCells_:
.a8
.i8
    pha
    phx
@loop:
    jsr MenuPutCell_
    dey
    bne @loop
    plx
    pla
    rts

; WHAT IT DOES: Sets all of the map dirty (a scene's whole picture is sent again by MenuFrame).
MenuMarkAllDirty_:
.a8
.i8
    pha
    phx
    ldx #$1F
@l:
    lda #$00
    sta mvDirtyLo,x
    lda #$7F
    sta mvDirtyHi,x
    dex
    bpl @l
    lda #$FF
    sta mvHofs
    sta mvHofs+1
    plx
    pla
    rts

; WHAT IT DOES: Zeroes the map shadow and marks nothing dirty. Entry: none. Exit: A, X, Y changed.
MenuClearMap_:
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
    ldx #$1F
@c:
    lda #$FF
    sta mvDirtyLo,x
    lda #$00
    sta mvDirtyHi,x
    dex
    bpl @c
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
    rep #$30
.a16
.i16
    ldy #$0000
@next:
    cpy #$000A
    bcs @none
    lda mvT
    sec
    sbc mvRegPce,y
    bcc @step
    cmp mvRegLen,y
    bcs @step
    asl a                       ; word offset -> byte offset
    sta mvT+2
    tya
    lsr a                       ; slot number
    xba
    lsr a
    lsr a
    lsr a                       ; slot * $800
    xba
    and #$FFFF
    clc
    adc mvT+2
    sta mvTile
    sep #$30
.a8
.i8
    ply
    clc
    rts
.a16
.i16
@step:
    iny
    iny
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
    CALL ObjVramPatternPlace    ; no text-tile region holds it: is it a sprite pattern place (a cell a sprite frame names)? then writes go to the sprite cells
    bcs @notspr
    lda #1
    sta mvSprOn
@notspr:
    ply
    sec
    rts

; Marks the word at byte offset X (16-bit) of the slot space dirty. M = 8, X = 16.
SlotDirty:
.a8
.i16
    phx
    phy
    rep #$20
.a16
    txa
    xba
    lsr a
    lsr a
    lsr a
    and #$0007
    asl a
    tay                         ; slot * 2
    txa
    and #$07FF
    lsr a                       ; word offset in the slot
    sta mvT+2
    lda mvSlotLo,y
    cmp #$FFFF
    beq @first
    lda mvT+2
    cmp mvSlotLo,y
    bcs @hi
@first:
    lda mvT+2
    sta mvSlotLo,y
@hi:
    lda mvSlotHi,y
    cmp mvT+2
    bcs @done
    lda mvT+2
    sta mvSlotHi,y
@done:
    sep #$20
.a8
    ply
    plx
    rts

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
; WHAT IT DOES: Sends the changed cells of the map (and the changed words of the text-tile slots) through queue 0: each dirty row's cells
; (converted by MenuLut and mvPalMap) in runs that stay on one 32-column screen of the ring; a refused run waits for the next frame.
; Entry: none. Exit: A, X, Y changed. Called once a frame by the SA-1's frame (NEEDS in menu_NOTES.txt).
MenuFrame_:
.a8
.i8
    lda mvOn
    bne @go
    rts
@go:
    jsr FlushSlots
    jsr FlushMap
    rts

; Sends each dirty slot extent as one record.
FlushSlots:
.a8
.i8
    ldx #$00
@slot:
    cpx #MENU_SLOTS
    bcc @s
    rts
@s:
    phx
    rep #$30
.a16
.i16
    txa
    and #$00FF
    asl a
    tay
    lda mvSlotLo,y
    cmp #$FFFF
    beq @next
    sta mvT                   ; first word
    lda mvSlotHi,y
    sec
    sbc mvT
    inc a                       ; words
    asl a
    sta f:EngVqArg+5            ; length in bytes
    lda mvT
    clc
    adc mvRegSnes,y
    sta f:EngVqArg              ; VMADD
    tya
    lsr a
    xba
    lsr a
    lsr a
    lsr a
    xba
    and #$FFFF
    sta mvT+2                 ; slot * $800 (as a word)
    lda mvT
    asl a
    clc
    adc mvT+2
    clc
    adc #MenuSlotRam
    sta f:EngVqArg+2            ; source word
    sep #$30                    ; (CallVqAdd is entered 8-bit; Y is the slot's word offset, below 256)
.a8
.i8
    lda #MENU_BANK
    sta f:EngVqArg+4
    ldx #VQ_BG
    jsr CallVqAdd
    rep #$30
.a16
.i16
    bcs @next                   ; refused: stays dirty
    lda #$FFFF
    sta mvSlotLo,y
    lda #$0000
    sta mvSlotHi,y
@next:
    sep #$30
.a8
.i8
    plx
    inx
    bra @slot

CallVqAdd:
.a8
.i8
    jsl VqAdd__L
    rts

; Sends dirty map rows. One run per dirty row: columns lo..hi (ring screens split).
FlushMap:
.a8
.i8
    ldy #$00
@row:
    cpy #$20
    bcc @r
    rts
@r:
    lda mvDirtyLo,y
    cmp #$FF
    beq @nextrow
    cmp mvDirtyHi,y
    beq @doit
    bcs @clear
@doit:
    ; (the conversion and queueing of a row run is the one place that needs the scene's tables: see MenuSendRow)
    phy
    jsr MenuSendRow
    ply
    bcs @stop
@clear:
    lda #$FF
    sta mvDirtyLo,y
@nextrow:
    iny
    bra @row
@stop:
    rts

; WHAT IT DOES: Converts row Y's dirty columns into MenuStage and queues them, one record per 32-column screen. C set = refused.
; Row Y, columns mvDirtyLo[Y]..mvDirtyHi[Y]; each cell: tile t -> MenuLut word, palette p -> mvPalMap, word = tile | p << 10.
MenuSendRow:
.a8
.i8
    sty mvT+3
    lda mvDirtyLo,y
    sta mvT                   ; column
@run:
    lda mvT+3
    tay
    lda mvDirtyHi,y
    cmp mvT
    bcs @more
    clc
    rts
@more:
    ; run: from column mvT to the end of its 32-column group or mvDirtyHi
    rep #$30
.a16
.i16
    lda mvT
    and #$00FF
    sta mvU                 ; first column
    and #$001F
    eor #$001F
    clc
    adc mvU                 ; last column of the group
    sta mvU+2
    lda mvT+3
    and #$00FF
    tay
    sep #$20
.a8
    lda mvDirtyHi,y
    rep #$20
.a16
    and #$00FF
    cmp mvU+2
    bcs @lim
    sta mvU+2
@lim:
    ; cells mvU .. mvU+2 of row (mvT+3): convert
    lda mvT+3
    and #$00FF
    xba
    lsr a                       ; row * 128
    clc
    adc mvU
    asl a
    tax                         ; byte offset in MenuMap
    ldy #$0000                  ; output offset
    lda mvU+2
    sec
    sbc mvU
    inc a
    sta mvU+4                 ; count
@cell:
    lda f:MenuMap,x
    pha
    and #$0FFF
    asl a
    phx
    tax
    lda MenuLut,x
    plx
    sta mvU+6
    pla
    xba
    lsr a
    lsr a
    lsr a
    lsr a
    and #$000F
    phx
    tax
    lda mvPalMap,x
    and #$0007
    plx
    xba
    asl a
    asl a
    ora mvU+6
    sta MenuStage,y
    inx
    inx
    iny
    iny
    dec mvU+4
    bne @cell
    ; the record: ring column = column & 63, screen = (column >> 5) & 1
    lda mvU
    and #$003F
    sta mvU+6
    and #$0020
    xba
    lsr a
    lsr a
    lsr a                       ; screen * $400 ($20 -> $0400)
    sta mvU+8
    lda mvU+6
    and #$001F
    clc
    adc mvU+8
    sta mvU+8
    lda mvT+3
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a                       ; row * 32
    clc
    adc mvU+8
    clc
    adc mvMapSnes
    sta f:EngVqArg
    tya
    sta f:EngVqArg+5            ; bytes
    lda #MenuStage
    sta f:EngVqArg+2
    sep #$30
.a8
.i8
    lda #MENU_BANK
    sta f:EngVqArg+4
    ldx #VQ_BG
    jsr CallVqAdd
    bcc @sent
    sec
    rts
@sent:
    ; advance this row's first dirty column past the run
    lda mvU+2
    inc a
    sta mvT
    ldy mvT+3
    cmp #$80
    bcs @alldone
    sta mvDirtyLo,y
    jmp @run
@alldone:
    lda #$FF
    sta mvDirtyLo,y
    clc
    rts
