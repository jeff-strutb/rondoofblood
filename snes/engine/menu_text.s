; The file select's, file menu's and name entry's text and digit drawing (the hardware halves of snes/game/file_select.s, file_menu.s, name_entry.s:
; hw/file_select.txt, hw/file_menu.txt, hw/name_entry.txt), natively: entries are written to the scene's map shadow (menu_core.s: MenuCursor, MenuPutCell,
; MenuSetLow ...) and sent by MenuFrame. The original's "set the video write address, then write words" is "put the map cursor on a cell, then put
; entries": the cell is (row, column) of the scene's map, converted from the original's place by tools/snes/engine/menu_tables.py or here at assembly time.
; SA-1 code, CONVENTIONS entry/exit (D $3000, M = X = 1).

.p816
.include "menu_b_defs.inc"

.import ScZero32
.export WriteLowDigitTile, WriteHexByteTiles, WriteDimHexByte
.export DrawSlotDetails, DrawSlotContinuesAndFace
.export DrawSlotName, DrawSlotPercent, BlankTextRow, RecolorTextRun
.export FileMenuEraseStartRow, DrawSlotMarkAddress, DrawSlotRecordAddress, DrawEntryPlace, DrawEntryTiles
.export MapMenuOverlayBank, FileMenuBlankFirstRow
.export NameTypeCharacterDraw, ShowNameCursorDraw, NameBackspaceDraw

.segment "CODE"
.a8
.i8

.include "menu_t_slots.inc"
.include "menu_t_entries.inc"
.include "build/snes/native/scenes/scenes_text.inc"        ; SNES slots and palettes of the text (tools/snes/native/scenes.py)
.include "build/snes/native/scenes/scenes_textdata.inc"

; ---- digits ----

; (WriteDigitTile, DrawSelectedFileDigit, DrawCursorRowDigit, DrawChosenItemDigit and DrawSlotScore are hud_digits.s's: HWROUTINES lists them under hud_)
; This file's own copy of the digit tile write, not exported:
; WHAT IT DOES: Writes one digit at the map cursor: the SNES word of slot $10 + the digit (the digits are the text block's slots $10-$1F), the normal text palette, and moves the cursor on.
; Entry: A the digit. Exit: A the value ORed with $10, X and Y kept.
DigitTile:
.a8
.i8
    ora #$10
    phx
    ldx #SC_HI_NORMAL
    CALL MenuPutWord
    plx
    rts

; @original WriteLowDigitTile 6F:A979
; Writes the low nibble of A as a digit tile. Entry: A. Exit: as WriteDigitTile.
WriteLowDigitTile:
.a8
.i8
    and #$0F
    bra DigitTile

; @original WriteHexByteTiles 6F:A971
; WHAT IT DOES: Writes a byte as two hex digit tiles, high digit first. Entry: A the byte. Exit: A the low digit's tile, X and Y kept.
WriteHexByteTiles:
.a8
.i8
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    jsr DigitTile
    pla
    bra WriteLowDigitTile

; @original WriteDimHexByte 6F:ACEF
; WHAT IT DOES: Writes a byte as two digit tiles in the dim palette (SC_Q_DIM). Entry: A the byte. Exit: A the low digit's tile, X and Y kept.
WriteDimHexByte:
.a8
.i8
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    jsr @tile
    pla
    and #$0F
@tile:
    ora #$10
    phx
    ldx #SC_HI_DIM
    CALL MenuPutWord
    plx
    rts

; ---- the file select's digits ----

; @original DrawSlotDetails 6F:A953
; WHAT IT DOES: Draws the selected slot's continues and face (DrawSlotContinuesAndFace) and its score total at the place $022E.
DrawSlotDetails:
.a8
.i8
    jsr DrawSlotContinuesAndFace
    CELL $022E
ScoreDigits:
    ldy zSaveSlot
    ldx SlotOffsets,y
    lda f:SaveScoreTotal+2,x
    jsr WriteHexByteTiles
    lda f:SaveScoreTotal+1,x
    jsr WriteHexByteTiles
    lda f:SaveScoreTotal,x
    jmp WriteHexByteTiles

; @original DrawSlotContinuesAndFace 6F:A983
; WHAT IT DOES: Writes the chosen slot's continues left (two digits, from its bytes $1D and $1E) at the place $06AD and the character's face tile pair
; (FaceTiles by MenuSlotProgress) at $0229, palette 1. Exit: A the second tile, X the slot, Y the table index.
DrawSlotContinuesAndFace:
.a8
.i8
    CELL $06AD
    ldy zSaveSlot
    ldx SlotOffsets,y
    lda f:SaveContinues+1,x
    jsr WriteLowDigitTile
    lda f:SaveContinues,x
    jsr WriteHexByteTiles
    CELL $0229
    ldx zSaveSlot
    lda f:MenuSlotProgress,x
    asl a
    tay
    lda FaceTiles,y
    ldx #SC_HI_NORMAL
    CALL MenuPutWord
    lda FaceTiles+1,y
    ldx #SC_HI_NORMAL
    CALL MenuPutWord
    rts

; ---- the slots' text rows ----

; The slot (0-2) of a text row A and the table index (row doubled): the original's repeated subtraction of 3. Entry: A the row. Exit: A the slot, Y the row doubled.
RowToSlot:
.a8
.i8
    pha
    asl a
    tay
    pla
@sub:
    cmp #$03
    bcc @done
    sbc #$03
    bra @sub
@done:
    rts

; @original DrawSlotName 6F:A7D2
; WHAT IT DOES: Writes the eight characters of a save slot's name (from byte 21 of its slot of SaveBuffer) as tiles with palette 1 at the row's place.
; Entry: A the row. Exit: X kept.
DrawSlotName:
.a8
.i8
    phx
    jsr RowToSlot
    sta f:FB + mbT
    CELL_TABLE TextRowCells
    lda f:FB + mbT
    tax
    ldy SlotOffsets,x
    tyx
    ldy #$00
@char:
    lda f:SaveBuffer+21,x
    phx
    ldx #SC_HI_NORMAL
    CALL MenuPutWord
    plx
    inx
    iny
    cpy #$08
    bne @char
    plx
    rts

; @original DrawSlotPercent 6F:A806
; WHAT IT DOES: Writes a save slot's completion (SlotCompletionPercent) at the row's place (PercentCells): "1" and two digits for 100, else a blank tile
; and two digits. Entry: A the row. Exit: X kept.
DrawSlotPercent:
.a8
.i8
    phx
    jsr RowToSlot
    sta f:FB + mbT
    CELL_TABLE PercentCells
    lda f:FB + mbT
    tay
    CALL SlotCompletionPercent
    lda zTemp09
    beq @blank
    lda #$01
    jsr DigitTile
    lda #$00
    bra @hex
@blank:
    lda #$20
    ldx #SC_HI_NORMAL
    CALL MenuPutWord
    lda zTemp08
@hex:
    jsr WriteHexByteTiles
    plx
    rts

; @original BlankTextRow 6F:A85D
; WHAT IT DOES: Makes the slot of the eight words of a text row $3D (the blank character), the palette staying. Entry: A the row. Exit: X kept.
BlankTextRow:
.a8
.i8
    phx
    asl a
    tay
    CELL_TABLE TextRowCells
    ldx #$08
@cell:
    lda #$3D
    CALL MenuSetLow
    dex
    bne @cell
    plx
    rts

; @original RecolorTextRun 6F:A8B2
; WHAT IT DOES: Gives a run of the text a palette: from the place TextColorCells names on, each word whose palette is not "stays" (SC_Q_STAY, the original's palette 0) has its palette
; replaced by TextPalettesSnes[Y], until a word whose palette is the end marker (SC_Q_END, the original's palette 3) ends the run (words of the "stays" palette stay as they are).
; All the palette numbers are the build's SNES numbers (scenes_text.inc); the words are SNES map words and only their palette bits are read and written.
; Entry: A the row, Y the palette index. Exit: zBiosAl the SNES palette put on the run, zBiosAh the last word's high byte; X kept.
RecolorTextRun:
.a8
.i8
    phx
    pha
    lda TextPalettesSnes,y
    sta zBiosAl
    pla
    asl a
    tay
    lda TextColorCells,y
    sta f:FB + mbRow
    lda TextColorCells+1,y
    sta f:FB + mbCol
@entry:
    lda f:FB + mbCol
    tax
    lda f:FB + mbRow
    CALL MenuCursor
    CALL MenuGetCell                ; A, X: the word's low and high byte
    txa
    sta zBiosAh
    lsr a
    lsr a
    and #$07                        ; the word's SNES palette
    cmp #SC_Q_STAY
    beq @next                       ; stays
    cmp #SC_Q_END
    beq @end                        ; the run's end
    lda f:FB + mbCol
    tax
    lda f:FB + mbRow
    CALL MenuCursor
    lda zBiosAl
    CALL MenuSetHigh                ; the palette replaced, the slot staying
@next:
    lda f:FB + mbCol
    inc a
    and #((1 << MENU_PLACE_SHIFT) - 1)
    sta f:FB + mbCol
    beq :+
    jmp @entry
:   lda f:FB + mbRow
    inc a
    sta f:FB + mbRow
    jmp @entry
@end:
    plx
    rts

; ---- the file menu's hardware halves (hw/file_menu.txt) ----

; WHAT IT DOES: Puts the map cursor on the text row of the slot being erased (TextRowCells, the word at TextRowAddresses + 6 + Y) and writes eight blank
; tiles ($10FF) there. Entry: Y the row index doubled (kept). Exit: X 0.
FileMenuEraseStartRow:
.a8
.i8
    CELL_TABLE TextRowCells+6
    ldx #$08
@cell:
    phx
    lda #$00                        ; $10FF: tile $0FF draws nothing (slot 0), palette 1
    ldx #SC_HI_NORMAL
    CALL MenuPutWord
    plx
    dex
    bne @cell
    rts

; Puts the map cursor on the place of the selected slot's mark number ($02C4). A, X, Y kept.
DrawSlotMarkAddress:
.a8
.i8
    pha
    phx
    CELL $02C4
    plx
    pla
    rts

; Puts the map cursor on the record score line ($0556). A, X, Y kept.
DrawSlotRecordAddress:
.a8
.i8
    pha
    phx
    CELL $0556
    plx
    pla
    rts

; WHAT IT DOES: Puts the map cursor on the place of a record entry's name (EntryCells). Entry: Y the entry doubled. Exit: A changed, X, Y kept.
DrawEntryPlace:
.a8
.i8
    phx
    CELL_TABLE EntryCells
    plx
    rts

; WHAT IT DOES: Writes the twelve tiles of a record entry's name at the map cursor: the low bytes from the string at zTemp00/01 (in the caller's data bank), the
; high byte X (the palette). Entry: zTemp00/01 the string, X the high byte. Exit: A the last tile, Y $0C, X kept.
; @db caller
DrawEntryTiles:
.a8
.i8
    ldy #$00
@tile:
    lda (<zTemp00),y
    CALL MenuPutWord
    iny
    cpy #$0C
    bne @tile
    rts

; The file menu's overlay bank mapping half: nothing to map (the code is in the cartridge). A, X, Y kept.
; (The saved colours' bank mapping is gone and their fade is bg_pal_core.s's ColourFadeSaved: FileMenuLeaveStep calls it.)
MapMenuOverlayBank:
.a8
.i8
    rts

; The original's FileMenuBlankFirstRow (the file menu's tile $110: sixteen zero words from the place $1100)
; WHAT IT DOES: Blanks the tile $110 of the file menu's tile memory: the slot SC_TXT0 + $10 (VRAM word 16 * that), sixteen zero words, one queue record from the build's blank tile (ScZero32).
; A record the queue refuses is dropped. Entry: none. Exit: A, X, Y changed.
FileMenuBlankFirstRow:
.a8
.i8
    rep #$20
.a16
    lda #((SC_TXT0 + $10) * 16)
    sta f:EngVqArg
    lda #.loword(ScZero32)
    sta f:EngVqArg+2
    lda #32
    sta f:EngVqArg+5
    sep #$20
.a8
    lda #^ScZero32
    sta f:EngVqArg+4
    ldx #VQ_BG
    jsl VqAdd__L
    rts

; ---- the name entry's hardware halves (hw/name_entry.txt): the name's tiles are at the place $00D0 plus the count ----

; Puts the map cursor on the cell of the name's count. A, X, Y kept (the caller's).
NameCell:
.a8
.i8
    pha
    phx
    lda f:MenuNameLength
    clc
    adc #($D0 & ((1 << MENU_PLACE_SHIFT) - 1))
    tax
    lda #($D0 >> MENU_PLACE_SHIFT)
    CALL MenuCursor
    plx
    pla
    rts

; @original NameTypeCharacter's tile write 6B:95D2
; WHAT IT DOES: Shows the typed character at the place of the name's count: tile A, palette 1. A, X, Y and the flags kept.
NameTypeCharacterDraw:
.a8
.i8
    php
    pha
    phx
    jsr NameCell
    ldx #SC_HI_NORMAL
    CALL MenuPutWord
    plx
    pla
    plp
    rts

; WHAT IT DOES: Shows the blank cursor tile ($10FF) at the place of the name's count. A, X, Y and the flags kept.
ShowNameCursorDraw:
.a8
.i8
    php
    pha
    phx
    jsr NameCell
    lda #$00                        ; $10FF: tile $0FF draws nothing (slot 0), palette 1
    ldx #SC_HI_NORMAL
    CALL MenuPutWord
    plx
    pla
    plp
    rts

; WHAT IT DOES: Shows the erased tile ($113D) at the place of the name's count (not yet lowered). A, X, Y and the flags kept.
NameBackspaceDraw:
.a8
.i8
    php
    pha
    phx
    jsr NameCell
    lda #$3D
    ldx #SC_HI_NORMAL
    CALL MenuPutWord
    plx
    pla
    plp
    rts
