; vram.s -- the routines that change VRAM words in place, native: SetVramAddresses, AndVramData, OrVramData and the
; stage's in-place edits (BlendStageTileRows, ClearStageBitRows, MaskVramRowsRandom). Written from each routine's
; assembly (map_draw.s, stage_tile_rows.s, stage_clear_bits.s, stage_vram_mask.s): every RAM write in its order,
; the same exit registers.
;
; The original points the VDC's read and write addresses at a word and reads, changes and writes words back, each
; address moving on a word as its word is read or written. Natively the two places are NVRd and NVWr, and a word
; is read from and written to what holds it on the SNES's side, by where it lies in stage 0's VRAM (vlists.py,
; REGIONS):
;   - the BAT: BatWords (the entries as the game wrote them), written through NativeMapWrite into MapBuf;
;   - a sprite cell: its graphics in the SNES's format (CellSrc). A cell whose graphics are still in ROM is copied
;     first into a cell of CellPool (BW-RAM), CellSrc then pointing there; a written cell's OAM slot is given up
;     (CellSlot's bit 7), so the sprite writer uploads it again;
;   - background tiles: no stage 0 routine changes them in place; a word there stops the SA-1 rather than guess.
; A PC Engine sprite word (cell c, plane k, row r: word 64c + 16k + r) is two bytes of the SNES's cell: its high
; byte (the left eight pixels) in tile 2 (r >> 3), its low byte in the tile after (32 bytes on), each at (k >> 1) x
; 16 + 2 (r AND 7) + (k AND 1) (vlists.py, cell_tiles).

.p816
.smart -
.include "native.inc"
.include "ram.inc"
.include "homes.inc"

.export Native_SetVramAddresses, Native_AndVramData, Native_OrVramData, Native_BlendStageTileRows, Native_ClearStageBitRows
.export NVReadWord, NVWriteWord, NativeTileOpWord, Native_WriteTile, Native_SetVramFromScript, Native_NextVramLine
.import NativeMapWrite, NativeTileWord

; I-RAM $0380-$039F (the native direct page $0300, offsets $80 on)
NVRd    = $80                   ; 16-bit: the word the next read takes
NVWr    = $82                   ; 16-bit: the word the next write puts
NVLo    = $84                   ; the word read or to write, low byte
NVHi    = $85                   ; and high
NVTmp   = $86                   ; 2
NVOff   = $88                   ; 2: the high byte's place in the cell
NVPtr   = $8A                   ; 3: the cell's graphics
NVCell  = $8E                   ; 2
NVPool  = $90                   ; 3: a pool cell
NVI     = $94                   ; 2
NVSb    = $96                   ; the tile script's bank from $8000 (native.py SCRIPT_BANK sets it: $000396)
NVSp    = $97                   ; 3: the script's byte as a long address
NVN     = $9A                   ; 2: NVGetN/NVPutN: words left
NVBuf   = $421800               ; 256: NVGetN's and NVPutN's words, low byte then high
.exportzp NVRd, NVWr, NVLo, NVHi
NV      = $000300               ; their long addresses: NV+NVRd ...
CellPool = $414000              ; 64 cells, in pairs of 256 bytes (quad rows): sprite cells the game changes, the SNES's form
PoolOwner = $401800             ; 64 x 2: the cell each pool cell holds ($FFFF none)
POOL    = 64

.segment "GAME"
.a8
.i8

; SetVramAddresses (024F:37D): both places at the word X (low) Y (high), the data port selected. Exit: A 2, N 0,
; Z 0; X and Y kept.
.a8
.i8
Native_SetVramAddresses:
    txa
    sta f:NV+NVRd
    sta f:NV+NVWr
    tya
    sta f:NV+NVRd+1
    sta f:NV+NVWr+1
    lda #$02
    sta z:zVdcReg
    rts

; AndVramData (024F:392), OrVramData (024F:3A1): the word at the places, low byte with X, high with Y. Exit: A the
; high byte written, N and Z from it; X and Y kept.
.a8
.i8
Native_AndVramData:
    jsr NVReadWord
    txa
    and f:NV+NVLo
    sta f:NV+NVLo
    tya
    and f:NV+NVHi
    sta f:NV+NVHi
    jsr NVWriteWord
    lda f:NV+NVHi
    rts
.a8
.i8
Native_OrVramData:
    jsr NVReadWord
    txa
    ora f:NV+NVLo
    sta f:NV+NVLo
    tya
    ora f:NV+NVHi
    sta f:NV+NVHi
    jsr NVWriteWord
    lda f:NV+NVHi
    rts

;
; The tile scripts (tile_script.s): each word they write goes to the write place whole, and the write place is set
; whole; nothing is stepped a byte at a time. The script is read where RunTileScript's translated copy reads it:
; below $8000 bank $40, from $8000 the bank NVSb its caller's copy gives (native.py, SCRIPT_BANK).

; RunTileScript's op 0 (0047:4CB-4DA): the script's next two bytes, a literal tile word (low byte first), written at
; the write place; the script on two bytes. Exit: A the high byte, N and Z from the last step of the script's
; pointer (AdvanceTileScript), C and V kept; X and Y kept. On into RunTileScript.
.a8
.i8
NativeTileOpWord:
    jsr ScriptByte
    sta f:NV+NVLo
    jsr ScriptStep
    jsr ScriptByte
    sta f:NV+NVHi
    jsr NVWriteWord
    jmp ScriptStep

; WriteTile (0047:513): the tile A with the attribute zTemp04 above it, one word at the write place. Exit: A kept,
; N and Z from it; X, Y, C and V kept.
.a8
.i8
Native_WriteTile:
    pha
    sta f:NV+NVLo
    lda z:zTemp04
    sta f:NV+NVHi
    jsr NVWriteWord
    pla
    rts

; SetVramFromScript (0047:51E): the write register selected, the script's next two bytes the write place and the
; line's start (zTemp00-01), the script on two bytes, the data port selected. Exit: A 2, N 0, Z 0; X, Y, C, V kept.
.a8
.i8
Native_SetVramFromScript:
    stz z:zVdcReg                       ; SelectVramWriteAddress
    jsr ScriptByte
    sta z:zTemp00
    jsr ScriptStep
    jsr ScriptByte
    sta z:zTemp01
    jsr ScriptStep
    jsr LineToWritePlace
    lda #$02                            ; SelectVramData
    sta z:zVdcReg
    rts

; NextVramLine (0047:538): the line's start (zTemp00-01) $40 words on, the write place there, the data port
; selected. Exit: A 2, N 0, Z 0, C and V from the high byte's add; X and Y kept.
.a8
.i8
Native_NextVramLine:
    stz z:zVdcReg                       ; SelectVramWriteAddress
    lda z:zTemp00
    clc
    adc #$40
    sta z:zTemp00
    lda #$00
    adc z:zTemp01
    sta z:zTemp01
    jsr LineToWritePlace
    lda #$02                            ; SelectVramData: N 0, Z 0; C and V the add's
    sta z:zVdcReg
    rts

; the write place to the line's start, zTemp00-01. A and P kept.
.a8
.i8
LineToWritePlace:
    php
    rep #$20
    .a16
    pha
    lda z:zTemp00
    sta f:NV+NVWr
    pla
    plp
    rts

; A: the script's byte at zTemp02-03. X, Y and P kept.
.a8
.i8
ScriptByte:
    php
    lda z:zTemp02
    sta f:NV+NVSp
    lda z:zTemp03
    sta f:NV+NVSp+1
    bmi :+
    lda #$40
    bra :++
:   lda f:NV+NVSb
:   sta f:NV+NVSp+2
    phd
    pea $0300
    pld
    lda [NVSp]
    pld
    plp
    rts

; AdvanceTileScript (0047:550): the script's pointer one on. N and Z from the byte stepped; A, X, Y, C, V kept.
.a8
.i8
ScriptStep:
    inc z:zTemp02
    bne :+
    inc z:zTemp03
:   rts

; ------------------------------------------------------------------------------------------- one word

; The word at NVRd into NVLo-NVHi, NVRd one on. A, X, Y, P, D and the data bank kept.
.a8
.i8
NVReadWord:
    php
    rep #$30
    .a16
    .i16
    pha
    phx
    phy
    phd
    lda #$0300
    tcd
    lda z:NVRd
    inc z:NVRd
    cmp #$1000
    bcs @notbat
    and #$0FFF
    asl a
    tax
    lda f:BatWords,x
    sta z:NVLo
    bra @out
@notbat:
    cmp #$2000
    bcs :+
    jsl NativeTrap                      ; a background tile word changed in place: none in stage 0
    .word $FFF9
:   jsr NVCellPlace
    sep #$20
    .a8
    ldy z:NVOff
    lda [NVPtr],y
    sta z:NVHi
    rep #$21
    .a16
    tya
    adc #32
    tay
    sep #$20
    .a8
    lda [NVPtr],y
    sta z:NVLo
    rep #$20
    .a16
@out:
    pld
    ply
    plx
    pla
    plp
    rts

; NVLo-NVHi to the word at NVWr, NVWr one on. A, X, Y, P, D and the data bank kept.
.a8
.i8
NVWriteWord:
    php
    rep #$30
    .a16
    .i16
    pha
    phx
    phy
    phd
    lda #$0300
    tcd
    lda z:NVWr
    inc z:NVWr
    cmp #$1000
    bcs @notbat
    and #$0FFF
    tax
    lda z:NVLo
    jsr NativeMapWrite
    bra @out
@notbat:
    cmp #$2000
    bcs :+
    tax                                 ; a background tile word: menu.s NativeTileWord
    lda z:NVLo
    jsr NativeTileWord
    bra @out
:   jsr NVCellPlace
    sep #$20                            ; a word written as it was changes nothing: no upload
    .a8
    ldy z:NVOff
    lda [NVPtr],y
    cmp z:NVHi
    bne @change
    rep #$21
    .a16
    tya
    adc #32
    tay
    sep #$20
    .a8
    lda [NVPtr],y
    cmp z:NVLo
    bne @change
    rep #$20
    .a16
    bra @out
@change:
    .a8
    rep #$20
    .a16
    jsr NVCellOwn
    sep #$20
    .a8
    ldy z:NVOff
    lda z:NVHi
    sta [NVPtr],y
    rep #$21
    .a16
    tya
    adc #32
    tay
    sep #$20
    .a8
    lda z:NVLo
    sta [NVPtr],y
    ldx z:NVCell
    jsl SprCellDirty                    ; its fixed places given its edited graphics at the table's end
    rep #$20
    .a16
@out:
    pld
    ply
    plx
    pla
    plp
    rts

; ------------------------------------------------------------------------------------------- runs of words
; NVGetN: A (8-bit) words from the read place on into NVBuf (low byte, high byte each), the read place moved on past
; them, as NVReadWord would read them one at a time. NVPutN: A words from NVBuf to the write place on, as NVWriteWord
; would write them (a word that changes takes its cell into the pool and marks the cell's slots to go up again).
; Each word of a sprite cell is placed from the cell's graphics worked out once for the cell (NVCellPlace keeps
; them) with no per-word entry and exit; other words go through NVReadWord/NVWriteWord. Entry and exit 8-bit; X and
; Y and the flags kept; A changed.
.a8
.i8
NVGetN:
    php
    phx
    phy
    phd
    pea $0300
    pld
    rep #$30
    .a16
    .i16
    and #$00FF
    sta z:NVN
    ldx #$0000
@w:
    lda z:NVRd
    cmp #$2000
    bcs @spr
    jsr NVReadWord              ; (keeps P, D and the registers)
    lda z:NVLo
    sta f:NVBuf,x
    bra @n
@spr:
    phx                         ; NVCellPlace leaves X its own (the cell x 3): the buffer index kept
    jsr NVCellPlace
    plx
    sep #$20
    .a8
    ldy z:NVOff
    lda [NVPtr],y
    sta f:NVBuf+1,x
    rep #$21
    .a16
    tya
    adc #32
    tay
    sep #$20
    .a8
    lda [NVPtr],y
    sta f:NVBuf,x
    rep #$20
    .a16
    inc z:NVRd
@n:
    inx
    inx
    dec z:NVN
    bne @w
    sep #$30
    .a8
    .i8
    pld
    ply
    plx
    plp
    rts

.a8
.i8
NVPutN:
    php
    phx
    phy
    phd
    pea $0300
    pld
    rep #$30
    .a16
    .i16
    and #$00FF
    sta z:NVN
    ldx #$0000
@w:
    lda z:NVWr
    cmp #$2000
    bcs @spr
    lda f:NVBuf,x
    sta z:NVLo
    jsr NVWriteWord             ; (keeps P, D and the registers)
    bra @n
@spr:
    phx                         ; NVCellPlace leaves X its own (the cell x 3): the buffer index kept
    jsr NVCellPlace
    plx
    sep #$20
    .a8
    ldy z:NVOff                 ; a word written as it was changes nothing
    lda [NVPtr],y
    cmp f:NVBuf+1,x
    bne @change
    rep #$21
    .a16
    tya
    adc #32
    tay
    sep #$20
    .a8
    lda [NVPtr],y
    cmp f:NVBuf,x
    beq @same
@change:
    rep #$20
    .a16
    phx
    jsr NVCellOwn
    plx
    sep #$20
    .a8
    ldy z:NVOff
    lda f:NVBuf+1,x
    sta [NVPtr],y
    rep #$21
    .a16
    tya
    adc #32
    tay
    sep #$20
    .a8
    lda f:NVBuf,x
    sta [NVPtr],y
    phx
    ldx z:NVCell
    jsl SprCellDirty            ; its fixed places given its edited graphics at the table's end
    plx
@same:
    rep #$20
    .a16
    inc z:NVWr
@n:
    inx
    inx
    dec z:NVN
    bne @w
    sep #$30
    .a8
    .i8
    pld
    ply
    plx
    plp
    rts

; A (16-bit): a sprite word's address. NVCell its cell, NVPtr the cell's graphics, NVOff its high byte's place in
; them. 16-bit, D $0300.
.a8
.i8
NVCellPlace:
    .a16
    .i16
    sta z:NVI
    and #$003F                          ; the word's place in its cell's graphics, by address bits 0-5
    asl a
    tax
    lda f:NVOffTab,x
    sta z:NVOff
    lda z:NVI
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    cmp z:NVCell
    bne @new
    asl a                               ; the cell of the last call: its graphics, if still where they were
    adc z:NVCell
    tax
    lda f:CellSrc,x
    cmp z:NVPtr
    bne @load
    lda f:CellSrc+2,x
    and #$00FF
    cmp z:NVPtr+2
    bne @load
    rts
@new:
    sta z:NVCell
    asl a
    adc z:NVCell
    tax
@load:
    lda f:CellSrc,x
    sta z:NVPtr
    lda f:CellSrc+2,x
    and #$00FF
    sta z:NVPtr+2
    bne :+
    jsl NativeTrap                      ; a cell no list has loaded
    .word $FFF8
:   rts

; by a sprite word's address AND 63: its high byte's place in its cell's graphics (the SNES's form, quad rows:
; vlists.py): 2 (row AND 7), + 1 for plane bit 0 (address bit 4), + 16 for plane bit 1 (bit 5), + 128 for rows 8-15
NVOffTab:
.repeat 64, n
    .word 2 * (n & 7) + ((n >> 4) & 1) + 16 * ((n >> 5) & 1) + 128 * ((n >> 3) & 1)
.endrepeat

; The cell NVCell's graphics in CellPool, copied there from where they are the first time the cell is written
; after a list loaded it. NVPtr their place on exit. 16-bit, D $0300.
.a8
.i8
NVCellOwn:
    .a16
    .i16
    lda z:NVPtr+2
    cmp #^CellPool
    bne :+
    rts                                 ; in the pool already
:   ldx #$0000
@find:
    ; pool cell k = X/2, in pairs as the lists' cells are (quad rows): its top half at CellPool + 256 (k >> 1) +
    ; 64 (k AND 1), its bottom 128 bytes on; free if no owner, or its owner's graphics are elsewhere now
    txa
    and #$0002
    asl a
    asl a
    asl a
    asl a
    asl a                               ; 64 (k AND 1)
    sta z:NVTmp
    txa
    and #$FFFC
    xba
    lsr a
    lsr a                               ; 256 (k >> 1) = 64 (X AND $FFFC)
    ora z:NVTmp
    clc
    adc #.loword(CellPool)
    sta z:NVPool
    lda f:PoolOwner,x
    cmp #$FFFF
    beq @take
    sta z:NVTmp
    asl a
    adc z:NVTmp
    tay
    phx
    tyx
    lda f:CellSrc+2,x
    and #$00FF
    cmp #^CellPool
    bne @freed
    lda f:CellSrc,x
    cmp z:NVPool
    bne @freed
    plx
    inx
    inx
    cpx #2 * POOL
    bne @find
    jsl NativeTrap                      ; more cells changed in place than the pool holds
    .word $FFF7
@freed:
    plx
@take:
    lda z:NVCell
    sta f:PoolOwner,x
    lda #^CellPool
    sta z:NVPool+2
    ldy #$0000
@copy:
    lda [NVPtr],y                       ; the top half, then the bottom (128 bytes on in both)
    sta [NVPool],y
    iny
    iny
    cpy #64
    bne :+
    ldy #128
:   cpy #192
    bne @copy
    lda z:NVCell                        ; the cell's graphics are the pool cell's now
    asl a
    adc z:NVCell
    tax
    lda z:NVPool
    sta z:NVPtr
    sta f:CellSrc,x
    sep #$20
    .a8
    lda #^CellPool
    sta z:NVPtr+2
    sta f:CellSrc+2,x
    rep #$20
    .a16
    rts

; ------------------------------------------------------------------------------------------- the stage's edits

; BlendStageTileRows (024E:584), its callers' banks MPR5-6 $78-$79 (codemap): five colour values from a row of
; StageTileRows ($C534 + 5 x row, window 6: bank $79, read from its ROM home), or while a blend runs from two rows,
; into five words at the step's VRAM address (StageTileVramAddress, window 4: bank $6B, in bank $40). Entry: X the
; step, A the first row, Y the second. Exit: A the last byte written, X the blend step, Y 5, N 0, Z 1, C 1, V from
; the last add.
.a8
.i8
Native_BlendStageTileRows:
    stx z:zTemp04
    sta z:zTemp00
    asl a
    asl a
    adc z:zTemp00
    adc #$34
    sta z:zTemp00
    lda #$00
    adc #$C5
    sta z:zTemp01
    tya
    sta z:zTemp06
    asl a
    asl a
    adc z:zTemp06
    adc #$34
    sta z:zTemp06
    lda #$00
    adc #$C5
    sta z:zTemp07
    jsr StageTileAt
    lda z:zTemp04
    lsr a
    bcs @odd
    lda #$05                    ; the five words, read as one run, changed, written as one run
    jsr NVGetN
    ldy #$00
    ldx a:StageBlendStep
@even:
    jsr BlendValue
    stz z:zTemp03
    asl a
    rol z:zTemp03
    asl a
    rol z:zTemp03
    sta z:zTemp02
    phx
    tya
    asl a
    tax
    lda f:NVBuf,x
    and #$0F
    ora z:zTemp02
    sta f:NVBuf,x
    sta f:NV+NVLo
    lda f:NVBuf+1,x
    and #$FC
    ora z:zTemp03
    sta f:NVBuf+1,x
    sta f:NV+NVHi
    plx
    iny
    cpy #$05
    bne @even
    lda #$05
    jsr NVPutN
    lda f:NV+NVHi               ; A the last word's high byte, the flags from the count, as one word at a time left
    cpy #$05
    rts
@odd:
    lda #$05
    jsr NVGetN
    ldy #$00
    ldx a:StageBlendStep
@odd1:
    jsr BlendValue
    asl a
    asl a
    sta z:zTemp02
    phx
    tya
    asl a
    tax
    lda f:NVBuf+1,x
    and #$0F
    ora z:zTemp02
    sta f:NVBuf+1,x
    plx
    iny
    cpy #$05
    bne @odd1
    lda #$05
    jsr NVPutN
    inc z:zTemp04
    jsr StageTileAt
    lda #$05
    jsr NVGetN
    ldy #$00
    ldx a:StageBlendStep
@odd2:
    jsr BlendValue
    stz z:zTemp02
    asl a
    rol z:zTemp02
    asl a
    rol z:zTemp02
    phx
    tya
    asl a
    tax
    lda f:NVBuf,x
    and #$FC
    ora z:zTemp02
    sta f:NVBuf,x
    sta f:NV+NVLo
    lda f:NVBuf+1,x
    sta f:NV+NVHi
    plx
    iny
    cpy #$05
    bne @odd2
    lda #$05
    jsr NVPutN
    lda f:NV+NVHi
    cpy #$05
    rts

; ClearStageBitRows (024F:2DF; its overlay's tables StageClearBitLo $9327 and StageClearBitHi $932F, bank $6B at its
; logical address in bank $40): four words, from zTemp08-09 + zTemp0F's high nibble, $10 apart, each ANDed with the
; stage's bit (by zTemp0F's low nibble: its low byte with StageClearBitLo, its high with StageClearBitHi); zTemp0F
; then moves on by $23. Entry: X kept. Exit: A zTemp0F's new value, N and Z from it, Y the stage index, C and V from
; that add.
.a8
.i8
Native_ClearStageBitRows:
    lda z:zTemp0F
    and #$0F
    tay
    lda z:zTemp0F
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc z:zTemp08
    sta z:zTemp0A
    lda z:zTemp09
    sta z:zTemp0B
    lda #$04
    sta z:zTemp0E
@row:
    phx
    phy
    ldx z:zTemp0A
    ldy z:zTemp0B
    jsr Native_SetVramAddresses
    ply
    phy
    ldx a:StageClearBitLo,y     ; the word ANDed: low byte with X, high with Y
    lda a:StageClearBitHi,y
    tay
    jsr Native_AndVramData
    ply
    plx
    lda z:zTemp0A
    clc
    adc #$10
    sta z:zTemp0A
    dec z:zTemp0E
    bne @row
    lda z:zTemp0F
    clc
    adc #$23
    sta z:zTemp0F
    rts

; SetStageTileVramAddress (024E:687): the step zTemp04 (rounded down to even) picks a word of StageTileVramAddress
; ($8E96, bank $6B at its logical address in bank $40); both places there. Exit: A 2, N 0, Z 0, X and Y the address.
.a8
.i8
StageTileAt:
    lda z:zTemp04
    and #$FE
    tax
    lda a:$8E96,x
    ldy a:$8E97,x
    tax
    jmp Native_SetVramAddresses

; The value at place Y of the row (or the blend's two rows): the code each of BlendStageTileRows's loops runs, as
; it runs it (its flags: N and Z from the byte, C and V from the blend's add). X the blend step.
.a8
.i8
BlendValue:
    cpx #$05
    beq @plain
    lda a:StageBlendOn
    beq @plain
    sty z:zTemp05
    txa
    clc
    adc z:zTemp05
    cmp #$05
    bcs @first
    phy
    tay
    jsr Rd06
    ply
    ora #$00
    rts
@first:
    sbc #$05
    phy
    tay
    jsr Rd00
    ply
    ora #$00
    rts
@plain:
.a8
.i8
Rd00:
    phb
    pea ^Home_79_6 * $101
    plb
    plb
    lda (zTemp00),y
    plb
    ora #$00
    rts
.a8
.i8
Rd06:
    phb
    pea ^Home_79_6 * $101
    plb
    plb
    lda (zTemp06),y
    plb
    ora #$00
    rts

; MaskVramRowsRandom (024F:0B1), called with MPR5-6 $70-$71 (StepStageEndingFade): $40 words from the VRAM address
; zTemp10-11 into StageMaskBuffer (each word's low byte at the higher place, from the top down), rows of the buffer
; masked by random bytes (MaskStageRowCopy, MaskStageRow: translated), as many as SpritesLeft says ($10 or more:
; all cleared), and the words written back. Exit: A the last byte written, X 0, N 0, Z 1, C and V from the last
; masking, Y 0 or the row count when cleared.
.import R_MaskStageRowCopy__6A6B7071, R_MaskStageRow__6A6B7071
.export Native_MaskVramRowsRandom
.a8
.i8
Native_MaskVramRowsRandom:
    ldx z:zTemp10
    ldy z:zTemp11
    jsr Native_SetVramAddresses
    lda #$40                    ; the $40 words as one run
    jsr NVGetN
    ldx #$80
    ldy #$00
@rd:
    phx
    tyx
    lda f:NVBuf,x
    plx
    sta a:StageMaskBuffer-1,x
    phx
    tyx
    lda f:NVBuf+1,x
    plx
    sta a:StageMaskBuffer-2,x
    iny
    iny
    dex
    dex
    bne @rd
    ldy z:SpritesLeft
    cpy #$10
    bcc @some
    ldx #$7F
@clr:
    stz a:StageMaskBuffer,x
    dex
    bpl @clr
    jmp @back
@some:
    dey
    beq @last
    ldx #$00
@copy:
    lda z:zRandom2
    sec
    ror a
    ora z:zRandom2
    sta z:zTemp00
    jsr R_MaskStageRowCopy__6A6B7071
    inx
    inx
    dey
    bne @copy
@last:
    ldy z:SpritesLeft
    ldx #$00
@row:
    lda z:zRandom2
    ora z:zRandom3
    sta z:zTemp00
    jsr R_MaskStageRow__6A6B7071
    inx
    inx
    dey
    bne @row
@back:
    php                         ; (C and V as the masking left them)
    phy
    ldx #$80
    ldy #$00
@wr:
    lda a:StageMaskBuffer-1,x
    phx
    tyx
    sta f:NVBuf,x
    plx
    lda a:StageMaskBuffer-2,x
    phx
    tyx
    sta f:NVBuf+1,x
    plx
    iny
    iny
    dex
    dex
    bne @wr
    lda #$40
    jsr NVPutN
    ply
    plp
    lda a:StageMaskBuffer       ; A the last byte written, X 0, N 0 and Z 1 as the word loop's end left them
    ldx #$00
    rts
