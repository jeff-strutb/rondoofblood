; menu.s -- the file menu's and the name entry's text on the screen, native (PLAN.md 5.5). Written from each routine's
; assembly (asm/rondo/menu/file_select.s, file_menu.s, name_entry.s): every RAM write it makes, in its order, and the
; exit registers its header gives.
;
; The original selects the VDC's write (or read) address, writes the address, selects the data port and writes BAT
; words, the address moving on a word each word. Natively the place is vram.s's NVWr (NVRd for reads), each word goes
; through NVWriteWord (the BAT: BatWords and the SNES's map, map.s) and is read back through NVReadWord; the selects'
; RAM write (zVdcReg: 0 the write address, 1 the read address, 2 the data) is made as theirs is.
;
; The menu's tables are read where the file menu's memory has them: window 4 ($8000-$9FFF, bank $6B, at its logical
; address in bank $40) as the data bank reads it; window 5 ($A000-$BFFF, bank $6F) from its home (MW5).
; Not yet built into the cart: the title's memory (PLAN.md 5.5); MW5 and the calls into the translated menu
; (R_..._6A6B6Fxx) come with it.

.p816
.smart -
.include "native.inc"
.include "ram.inc"

.export NativeTileWord

; ------------------------------------------------------------------------------------------- BG tile words

TileShadow  = $426000           ; 8 KB: PC Engine tiles $100-$1FF (VRAM words $1000-$1FFF) in the SNES's form
TILE_FIRST  = $1000             ; the shadow's first word: the SNES's BG1 tiles start at word $1000 with PCE tile $100

.segment "GAME"

; NativeTileWord: X (16-bit) a PC Engine VRAM word address of a background tile ($1000-$1FFF: tiles $100-$1FF), A
; (16-bit) the word. The PC Engine's and the SNES's 4bpp tiles lay their words out alike (word w of a tile: rows 0-7
; of planes 0-1, then of planes 2-3), so the word goes to the same place: into the shadow and, from there, to the
; SNES's VRAM at the same word address, through the S-CPU's upload ring (native.inc VUpQueue), one word an entry;
; while the ring is full it waits for the S-CPU's vertical blank. Called by vram.s NVWriteWord (D $0300, 16-bit A and
; X); A, X, Y, P, D and the data bank kept.
.a8
.i8
NativeTileWord:
    .a16
    .i16
    php
    rep #$30
    pha
    phx
    phy
    pha
    txa
    sec
    sbc #TILE_FIRST
    asl a
    tax
    pla
    sta f:TileShadow,x
    txa
    clc
    adc #.loword(TileShadow)
    tay                         ; the word's place in the shadow
    sep #$20
    .a8
@wait:
    lda f:VUpTail
    inc a
    and #VUpSize-1
    cmp f:VUpHead
    beq @wait
    rep #$20
    .a16
    lda f:VUpTail
    and #$00FF
    asl a
    asl a
    asl a
    tax
    tya
    sta f:VUpQueue,x            ; the source: the shadow's word
    lda #^TileShadow
    sta f:VUpQueue+2,x          ; its bank (the next store puts the address's low byte over the high half)
    lda 3,s
    sta f:VUpQueue+3,x          ; the VRAM word address: the PC Engine's, the SNES's BG1 tiles being at the same words
    lda #$0002
    sta f:VUpQueue+5,x
    sep #$20
    .a8
    lda f:VUpTail
    inc a
    and #VUpSize-1
    sta f:VUpTail
    rep #$20
    .a16
    ply
    plx
    pla
    plp
    rts

; ------------------------------------------------------------------------------------------- the menu's text
; (built with the title's memory: PLAN.md 5.5)
.ifdef TITLE_MEMORY

.export Native_WriteDigitTile, Native_DrawSelectedFileDigit, Native_DrawCursorRowDigit, Native_DrawChosenItemDigit
.export Native_DrawSlotScore, Native_DrawSlotDetails, Native_DrawSlotName, Native_DrawSlotPercent
.export Native_BlankTextRow, Native_RecolorTextRun, Native_DrawSlotRecord, Native_DrawEntryName
.export Native_DrawUnknownName, Native_ShowNameCursor
.import NVReadWord, NVWriteWord
.importzp NVRd, NVWr, NVLo, NVHi
.import R_SlotCompletionPercent__6A6B6Fxx, R_SlotScoreReaches__6A6B6Fxx
.import MW5                     ; the home of bank $6F as window 5 reads it (title memory's homes)

NV          = $000300           ; vram.s's places, as long addresses
; the menu's tables (file_menu.s, file_select.s)
SlotOffsets         = $9252     ; window 4
TextRowAddresses    = $A894     ; window 5 from here on
PercentAddresses    = $A845
TextColorAddresses  = $A901
TextPalettes        = $A91B
FaceTiles           = $A9BE
RecordScores        = $AD01
ClearedMasks        = $B993
EntryPlaces         = $BA2F     ; ram.inc's RichterItemUseScripts: each record entry's place on the menu
EntryNames          = $BA4B
UnknownName         = $BA67
W5 = MW5 - $A000                ; window 5's address $A000 + n is W5 + $A000 + n

.segment "GAME"

; ------------------------------------------------------------------------------------------- the helpers

; SelectVramWriteAddress then the address A (low) X (high), then SelectVramData: the write place. A kept.
.a8
.i8
SetWrite:
    pha
    lda #$00
    sta z:zVdcReg
    pla
    sta f:NV+NVWr
    pha
    txa
    sta f:NV+NVWr+1
    lda #$02
    sta z:zVdcReg
    pla
    rts

; The word A (low) X (high) to the write place, the place one on. A, X kept.
.a8
.i8
PutWord:
    sta f:NV+NVLo
    pha
    txa
    sta f:NV+NVHi
    pla
    jmp NVWriteWord

; WriteDigitTile (00DE:17B): the digit tile: A OR $10, palette 1 ($11 the high byte). Exit: A the value, N and Z from
; it, C kept, X and Y kept.
.a8
.i8
Native_WriteDigitTile:
    ora #$10
DigitOut:
    phx
    ldx #$11
    jsr PutWord
    plx
    ora #$00                    ; N and Z from A
    rts

; WriteLowDigitTile (00DE:179): the low nibble.
.a8
.i8
LowDigit:
    and #$0F
    bra Native_WriteDigitTile

; WriteHexByteTiles (00DE:171): two digits, high first. Exit: A the low digit's tile, N and Z clear, C bit 3 of the
; byte; X and Y kept.
.a8
.i8
HexByte:
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    jsr Native_WriteDigitTile
    pla
    php                         ; C: bit 3 of the byte (the last LSR's)
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    pla
    plp
    bra Native_WriteDigitTile

; WriteDimHexByte (00DE:4EF): as HexByte with palette 6 ($61). Exit as HexByte.
.a8
.i8
DimHexByte:
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    jsr @dim
    pla
    and #$0F
    php
    pha
    lda 2,s                     ; C bit 3 of the byte: the PLA'd byte AND $0F keeps it at bit 3
    pla
    plp
@dim:
    ora #$10
    phx
    ldx #$61
    jsr PutWord
    plx
    ora #$00
    rts

; ------------------------------------------------------------------------------------------- the digits

; DrawSelectedFileDigit (00DE:0CC): MenuSelectedSlot + $10 at $00CE. Exit: A the value plus $10, N, Z, C and V from
; that add; X and Y kept.
.a8
.i8
Native_DrawSelectedFileDigit:
    phx
    lda #$CE
    ldx #$00
    jsr SetWrite
    plx
    lda a:MenuSelectedSlot
DigitAdd:
    clc
    adc #$10
    php
    phx
    ldx #$11
    jsr PutWord
    plx
    plp
    rts

; DrawCursorRowDigit (00C4:0E2): MenuChosenItem at $012B, as DrawSelectedFileDigit's last part.
.a8
.i8
Native_DrawCursorRowDigit:
    phx
    lda #$2B
    ldx #$01
    jsr SetWrite
    plx
    lda a:MenuChosenItem
    bra DigitAdd

; DrawChosenItemDigit (00C4:0F1): MenuChosenItem at $01C7 (into DrawCursorRowDigit at its high byte).
.a8
.i8
Native_DrawChosenItemDigit:
    phx
    lda #$C7
    ldx #$01
    jsr SetWrite
    plx
    lda a:MenuChosenItem
    bra DigitAdd

; ------------------------------------------------------------------------------------------- the slot

; DrawSlotContinuesAndFace (00DE:183): the continues at $06AD (the byte at $1E as one digit, $1D as two), the
; character's face tile pair at $0229. Exit: A the second tile number, X the slot's offset, Y the table index, N and
; Z from A, C bit 7 of the character.
.a8
.i8
ContinuesAndFace:
    lda #$AD
    ldx #$06
    jsr SetWrite
    ldy z:zSaveSlot
    ldx a:SlotOffsets,y
    lda a:SaveContinues+1,x
    jsr LowDigit
    lda a:SaveContinues,x
    jsr HexByte
    phx
    lda #$29
    ldx #$02
    jsr SetWrite
    plx
    ldy z:zSaveSlot
    lda a:MenuSlotProgress,y
    asl a                       ; C: bit 7 of the character
    php
    tay
    phx
    tyx
    lda f:W5+FaceTiles,x
    ldx #$11
    jsr PutWord
    plx
    phx
    tyx
    lda f:W5+FaceTiles+1,x
    ldx #$11
    jsr PutWord
    plx
    plp
    ora #$00                    ; N and Z from A (the C of the ASL kept by the PLP above... and set again below)
    php
    pla
    and #$FE
    sta f:NativeScratch+24
    lda f:W5+FaceTiles+1,y
    rts

; the score's three bytes, high first, at the write place (DrawSlotDetails from $A95C)
.a8
.i8
ScoreDigits:
    lda #$02
    sta z:zVdcReg               ; jsr VecSelectVramData
    ldy z:zSaveSlot
    ldx a:SlotOffsets,y
    lda a:SaveScoreTotal+2,x
    jsr HexByte
    lda a:SaveScoreTotal+1,x
    jsr HexByte
    lda a:SaveScoreTotal,x
    jmp HexByte

; DrawSlotDetails (00DE:153): DrawSlotContinuesAndFace, then the score's six digits at $022E. Exit: A the last digit
; tile, N and Z from it, C bit 3 of the last score byte, X the slot's offset, Y the slot.
.a8
.i8
Native_DrawSlotDetails:
    jsr ContinuesAndFace
    lda #$00
    sta z:zVdcReg
    lda #$2E
    sta f:NV+NVWr
    lda #$02
    sta f:NV+NVWr+1
    bra ScoreDigits

; DrawSlotScore (00DE:14A): the score's six digits at $01D4. Exit as DrawSlotDetails.
.a8
.i8
Native_DrawSlotScore:
    lda #$00
    sta z:zVdcReg
    lda #$D4
    sta f:NV+NVWr
    lda #$01
    sta f:NV+NVWr+1
    bra ScoreDigits

; DrawSlotName (00DD:7D2): the slot's name, eight characters from its byte $15 on, palette 1, at the row's place.
; Entry: A the row. Exit: A the last character, Y the slot's offset plus 8, X kept (N and Z from it), C set, V as
; the last subtraction left it.
.a8
.i8
Native_DrawSlotName:
    phx
    pha
    asl a
    tay
    pla
@slot:
    cmp #$03
    bcc :+
    sbc #$03
    bra @slot
:   tax
    phx
    tyx
    lda f:W5+TextRowAddresses,x
    pha
    lda f:W5+TextRowAddresses+1,x
    tax
    pla
    jsr SetWrite
    plx
    ldy a:SlotOffsets,x
    ldx #$00
@char:
    lda a:SaveBuffer+21,y
    phx
    ldx #$11
    jsr PutWord
    plx
    iny
    inx
    cpx #$08
    bne @char
    plx
    rts

; DrawSlotPercent (00DE:006): the slot's completion, "100" or a blank and two digits, at the row's place. Entry: A the
; row. Exit: A the last digit tile, N and Z from X, C bit 3 of the low byte, V as the last subtraction, X kept, Y the
; slot.
.a8
.i8
Native_DrawSlotPercent:
    phx
    pha
    asl a
    tay
    pla
@slot:
    cmp #$03
    bcc :+
    sbc #$03
    bra @slot
:   tax
    phx
    tyx
    lda f:W5+PercentAddresses,x
    pha
    lda f:W5+PercentAddresses+1,x
    tax
    pla
    jsr SetWrite
    plx
    txy                         ; sxy: X the row doubled, Y the slot
    tyx
    phx
    phy
    jsr R_SlotCompletionPercent__6A6B6Fxx
    ply
    plx
    lda z:zTemp09
    beq @two
    lda #$01
    jsr Native_WriteDigitTile
    lda #$00
    bra @low
@two:
    lda #$20
    phx
    ldx #$11
    jsr PutWord
    plx
    lda z:zTemp08
@low:
    jsr HexByte
    plx
    rts

; ------------------------------------------------------------------------------------------- the text rows

; BlankTextRow (00DE:05D): the row's eight tiles' numbers made $3D, their palette bytes kept. Entry: A the row. Exit:
; A the last high byte, Y the row doubled, X kept (N and Z from it), C set.
.a8
.i8
Native_BlankTextRow:
    phx
    asl a
    tay
    tyx
    lda f:W5+TextRowAddresses,x
    sta f:NV+NVWr
    sta f:NV+NVRd
    lda f:W5+TextRowAddresses+1,x
    sta f:NV+NVWr+1
    sta f:NV+NVRd+1
    lda #$02
    sta z:zVdcReg               ; write address, read address, then the data selected
    ldx #$00
@w:
    jsr NVReadWord
    lda #$3D
    sta f:NV+NVLo
    jsr NVWriteWord
    inx
    cpx #$08
    bne @w
    lda f:NV+NVHi
    plx
    sec
    rts

; RecolorTextRun (00DE:0B2): from the row's place, each tile with a number takes the palette byte, until a tile whose
; high nibble is 3; those whose high nibble is 0 are written back as they are. Entry: A the row, Y the palette index.
; Exit: A $30, Y the last tile's low byte, Z and C set, N clear; X kept. zBiosAl the palette byte, zBiosAh the last
; high byte.
.a8
.i8
Native_RecolorTextRun:
    phx
    pha
    tyx
    lda f:W5+TextPalettes,x
    sta z:zBiosAl
    pla
    asl a
    tax
    lda f:W5+TextColorAddresses,x
    sta f:NV+NVRd
    sta f:NV+NVWr
    lda f:W5+TextColorAddresses+1,x
    sta f:NV+NVRd+1
    sta f:NV+NVWr+1
    lda #$02
    sta z:zVdcReg
@next:
    jsr NVReadWord
    lda f:NV+NVLo
    tay
    lda f:NV+NVHi
    sta z:zBiosAh
    and #$F0
    beq @same
    cmp #$30
    beq @end
    lda z:zBiosAl
    sta f:NV+NVHi
    jsr NVWriteWord
    bra @next
@same:
    jsr NVWriteWord
    bra @next
@end:
    plx
    sec
    rts

; ------------------------------------------------------------------------------------------- the records

; DrawSlotRecord (00DE:48D): the score line at $0556 for the entry the cursor object X is on. Exit: A the last digit
; tile, N and Z clear, C bit 3 of the last byte, X kept, Y the entry's byte index.
.a8
.i8
Native_DrawSlotRecord:
    phx
    lda #$56
    ldx #$05
    jsr SetWrite
    plx
    lda a:OBJ_WORK_H,x
    cmp #$07
    bne :+
    lda #$0E
    bra @entry
:   ldy a:OBJ_WORK_D,x
    beq @entry
    clc
    adc #$07
@entry:
    sta z:zBiosBl
    phx
    tax
    ldy z:zSaveSlot
    lda a:SlotOffsets,y
    tay
    cpx #$08
    bcc :+
    iny
:   lda a:SaveScoreTotal+3,y
    and f:W5+ClearedMasks,x
    bne @cleared
    plx
    lda z:zBiosBl
    asl a
    tay
    jsr R_SlotScoreReaches__6A6B6Fxx
    bcc @dim
@bright:
    lda #$00
    jsr HexByte
    phx
    tyx
    lda f:W5+RecordScores+1,x
    plx
    jsr HexByte
    phx
    tyx
    lda f:W5+RecordScores,x
    plx
    jmp HexByte
@cleared:
    plx
    ldy #$1C
    bra @bright
@dim:
    lda #$00
    jsr DimHexByte
    phx
    tyx
    lda f:W5+RecordScores+1,x
    plx
    jsr DimHexByte
    phx
    tyx
    lda f:W5+RecordScores,x
    plx
    jmp DimHexByte

; DrawEntryName (00E0:202), DrawUnknownName (00E0:1E2): entry A's name (or the unknown name) at its place, twelve tiles
; with X the high byte. Exit: A the last tile, Y $0C, Z and C set, N clear; X kept; zTemp00-01 the string.
.a8
.i8
Native_DrawEntryName:
    asl a
    tay
    jsr EntryPlace
    phx
    tyx
    lda f:W5+EntryNames,x
    sta z:zTemp00
    lda f:W5+EntryNames+1,x
    sta z:zTemp01
    plx
    bra EntryTiles
.a8
.i8
Native_DrawUnknownName:
    asl a
    tay
    jsr EntryPlace
    lda f:W5+UnknownName
    sta z:zTemp00
    lda f:W5+UnknownName+1
    sta z:zTemp01
.a8
.i8
EntryTiles:
    ldy #$00
@t:
    phx
    tyx                         ; the string's byte through zTemp00 (window 5)
    rep #$20
    .a16
    lda z:zTemp00
    clc
    adc 1,s
    and #$00FF
    sep #$20
    .a8
    plx
    phy
    pha
    rep #$30
    .a16
    .i16
    tya
    clc
    adc z:zTemp00
    tax
    sep #$20
    .a8
    lda f:W5,x
    sep #$10
    .i8
    sta f:NV+NVLo
    pla
    ply
    plx
    phx
    txa
    sta f:NV+NVHi
    plx
    lda f:NV+NVLo
    jsr NVWriteWord
    iny
    cpy #$0C
    bne @t
    sec
    rts

; the write place from EntryPlaces by Y (the entry doubled); X kept
.a8
.i8
EntryPlace:
    phx
    tyx
    lda f:W5+EntryPlaces+1,x
    pha
    lda f:W5+EntryPlaces,x
    plx
    jsr SetWrite
    plx
    rts

; ------------------------------------------------------------------------------------------- the name entry

; ShowNameCursor (00C3:605): the blank tile ($10FF) where the next character goes (row place $00D0 + the count), and a
; space in the name at the count. Exit: A $20, N and Z clear, C and V from the add of the place, Y the count; X kept.
.a8
.i8
Native_ShowNameCursor:
    phx
    lda a:MenuNameLength
    clc
    adc #$D0
    php
    ldx #$00
    jsr SetWrite
    lda #$FF
    ldx #$10
    jsr PutWord
    ldy a:MenuNameLength
    lda #$20
    sta a:MenuName,y
    plp
    plx
    lda #$20                    ; N and Z clear, C and V from the add
    rts

.endif
