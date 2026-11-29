; sprites.s -- the sprite table writer's hardware acts, native (native.py, SPLICES): its logic (the object walk, each
; object's frame and parts, the screen tests) stays the game's translated code, which builds each sprite table entry
; in zp $00-$07 as the original does; these put it into the SNES's OAM.
;
; The entry (layer_draw.s, EmitObjectSprites): $07/$06 Y + 64, $05/$04 X + 32, $03/$02 the pattern word (the 16 x
; 16 cell in bits 1-10), $01 the attribute's low byte (palette in bits 0-3, bit 7 in front of the background),
; $00 its high byte (bit 0 32 wide, bits 4-5 the height 16/32/64, bit 3 the horizontal flip, bit 7 the vertical).
;
; The SNES's objects are 16 x 16 and 32 x 32 (OBSEL $62, scpu.s; CENSUS.md: the pair that builds all six PC
; Engine shapes). A 16-wide sprite is 16 x 16 objects down its height; a 32-wide one 32 x 32 objects (two for 32 x
; 64), or two 16 x 16 side by side for 32 x 16. OAM Y is the PC Engine's line less one: the SNES draws an object
; from the line after its Y.
;
; Each finished table goes up whole (ruling 3: the OAM never shows a cell not uploaded yet). The tables are built in
; two OAM buffers by turns, each with its own sprite colours (SprCg); at the table's end (NativeSatDone, where the
; original starts the VDC's SAT DMA) its buffer, the cell uploads it needs (PendMark: the upload count at its end)
; and its frame (PendSpr) are handed to the S-CPU (OamSeq). In a vertical blank where the uploads up to the mark are
; done, the S-CPU moves that OAM and its 256 colours (scpu.s, OamPart) and says which table is shown (ShownSpr).
;
; Cell slots: 128 slots of a 16 x 16 cell in the 512 object tiles (32 quads of four, a 32 x 32 object's). A cell
; keeps its slot while it is used. A slot is free when neither the table being built, nor the last one finished
; (the one the S-CPU shows next), nor the one on screen uses it (SlotUse, ShownUse), so an upload never changes a cell
; a shown or pending table draws; free slots last used more than three tables ago are taken first. With none free the
; SA-1 waits for the S-CPU to show the last table finished; a 32 x 32 sprite with no quad free and nothing to wait for
; is drawn as four 16 x 16 objects.
;
; Sprite palettes: a PC Engine palette keeps its SNES palette while used. A table with more than eight (the prologue
; has nine in two frames: CENSUS.md) merges each extra one into a SNES palette whose colours agree with it on every
; index both use (the indices from the cells drawn: ncart.py CELL_MASKS), so every pixel shows the original's
; colour; the extra palette's colours fill the indices only it uses. No agreeing palette: the SA-1 stops ($FFF4).

.p816
.smart -
.include "native.inc"
.include "ram.inc"

.export NativeSatOpen, NativeSatEntry, NativeSatClear, NativeSatDone

OamIdx  = $400B40               ; 16-bit: the next OAM entry (0-127)
SX      = $400B42               ; 16-bit: the screen X of the piece
SY      = $400B44               ; 16-bit
SCell   = $400B46               ; 16-bit: the PC Engine cell
SAttr   = $400B48               ; the OAM attribute byte without the tile's ninth bit
SBig    = $400B49               ; 1: a 32 x 32 object
SH      = $400B4A               ; 16-bit: the sprite's height
SFl     = $400B4C               ; the entry's high attribute byte
SlotTmp = $400B50               ; 2
SlotTmp2 = $400B52              ; 2
CellTmp = $400B54               ; 2
QuadCell = $400B56              ; 2
QuadSlot = $400B58              ; 2
PalQ    = $400B5A               ; 2
PalP    = $400B5C               ; 2
PalN    = $400B5E               ; 2
OamW    = $400B60               ; 16: this table's OAM buffer: 0 (OamBuf) or $220 (the second)
PalOver = $400B62               ; 16: PC Engine palettes this table with no SNES palette of their own (merged at its end)
SPal    = $400B64               ; 16: the entry's PC Engine palette
MI2     = $400B66               ; 16
Cand    = $400B68               ; 16: a free slot or quad used too lately to prefer ($FFFF none)
MI3     = $400B6A               ; 16
MQ      = $400B6C               ; 16: a palette's colour index mask
MP      = $400B6E               ; 16: the PC Engine palette whose cells' mask is taken
MSlot   = $400B70               ; 16
MI      = $400B72               ; 16
MBuf    = $400B74               ; 16: this table's buffer (0, 1)
TableOn = $400B76               ; a table opened and not handed over
MSnes   = $400B78               ; 16: a SNES palette's byte offset in SprCg (merge)
MSh     = $400B7A               ; 16: the extra palette's offset in SprPalShadow
ObjPal  = $421200               ; 128: each OAM object's PC Engine palette
ObjCell = $421280               ; 128 x 2: each OAM object's first PC Engine cell, bit 15 a 32 x 32 object's
SlotMask = $421380              ; 8 x 2: the colour indices each SNES palette's colours serve this table (merge)
SPRBANK = SprCg & $FF0000
CELL_MASKS = $CF0000            ; ncart.py: 2 bytes for each 128 of the VRAM lists' blob (ROM $D0 on)
; diagnosis (nsat.py reads them from a BW-RAM dump): the sprite table's entries as the PC Engine's SAT would hold them
VSatLog = $420000               ; 64 x 8: this table's entries so far (zp $00-$07 at each NativeSatEntry)
VSatN   = $420F00               ; 2: entries so far
VSatDone = $423000              ; 2 x $800, by buffer: the last whole table's entries (64 x 8), at + $200 its OAM, at
                                ; + $700 its entries' count (2) and SprFrame (2)
VTabLog = $421500               ; 64 x 4 by SprFrame AND 63: uploads the table queued (2), NmiCount at its hand-over
VShownLog = $421600             ; 64 x 2 by SprFrame AND 63: NmiCount when the S-CPU showed it (scpu.s)

.segment "GAME"
.a8
.i8

; jsr VecSelectVdcControl, st2 #0, jsr VecSelectVramWriteAddress, st1 #0, st2 #$10, jsr VecSelectVramData: the
; table opened at its first entry. Exit: A 2 (the data port's number), zVdcReg 2.
.a8
.i8
NativeSatOpen:
    lda #$00                    ; diagnosis: the entries this table gets, as the PC Engine's SAT would hold them
    sta f:VSatN
    sta f:VSatN+1
    lda f:SprFrame              ; a new frame for the cell slots and sprite palettes
    inc a
    sta f:SprFrame
    lda #$01
    sta f:TableOn
    rep #$20
    .a16
    lda #$0000
    sta f:OamIdx
    sta f:PalOver
    lda f:OamSeq                ; this table's buffer: the other one from the last handed over
    inc a
    and #$0001
    sta f:MBuf
    beq :+
    lda #$0220
:   sta f:OamW
    lda f:MBuf                  ; this table's slots used: none yet
    asl a
    asl a
    asl a
    asl a
    tax
    lda #$0000
    sta f:SlotUse,x
    sta f:SlotUse+2,x
    sta f:SlotUse+4,x
    sta f:SlotUse+6,x
    sta f:SlotUse+8,x
    sta f:SlotUse+10,x
    sta f:SlotUse+12,x
    sta f:SlotUse+14,x
    sep #$20
    .a8
    lda #$02
    sta z:zVdcReg
    rts

; ldy #7, then the eight bytes $2007 down to $2000 to the data port: one entry. Exit: A zp $00, Y $FF, N 1, Z 0;
; X kept.
.a8
.i8
NativeSatEntry:
    phx
    rep #$30
    .a16
    .i16
    lda f:VSatN                 ; diagnosis: the entry (zp $00-$07) into VSatLog
    cmp #64
    bcs :+
    asl a
    asl a
    asl a
    tax
    lda z:$00
    sta f:VSatLog,x
    lda z:$02
    sta f:VSatLog+2,x
    lda z:$04
    sta f:VSatLog+4,x
    lda z:$06
    sta f:VSatLog+6,x
    lda f:VSatN
    inc a
    sta f:VSatN
:
    lda z:$06                   ; Y + 64, high byte first in zp
    xba
    sec
    sbc #64
    sta f:SY
    lda z:$04
    xba
    sec
    sbc #32
    sta f:SX
    lda z:$02
    xba
    lsr a
    and #$03FF
    sta f:SCell
    sep #$20
    .a8
    lda z:$00
    sta f:SFl
    ; OAM attribute: V flip bit 7, H flip bit 6, priority 2 (in front of BG1) or 1 (behind), the SNES sprite
    ; palette the PC Engine's has this frame
    lda z:$01
    jsr PalSlot
    asl a
    sta f:SAttr
    lda z:$01
    bmi :+
    lda #$10
    bra :++
:   lda #$20
:   ora f:SAttr
    sta f:SAttr
    lda z:$00
    and #$08
    beq :+
    lda #$40
    ora f:SAttr
    sta f:SAttr
:   lda z:$00
    bpl :+
    lda #$80
    ora f:SAttr
    sta f:SAttr
:   ; the height
    rep #$20
    .a16
    lda f:SFl
    and #$0030
    beq @h16
    cmp #$0010
    beq @h32
    lda #64
    bra @hset
@h16:
    lda #16
    bra @hset
@h32:
    lda #32
@hset:
    sta f:SH
    sep #$20
    .a8
    lda f:SFl
    and #$01
    bne @wide
    ; 16 wide: 16 x 16 pieces down the height, cells c, c+2, c+4, c+6 (the height's low cell bits ignored)
    lda #$00
    sta f:SBig
    rep #$20
    .a16
    lda f:SH
    cmp #16
    beq :++
    cmp #32
    bne :+
    lda f:SCell
    and #$FFFD                  ; 32 tall: bit 1 ignored
    sta f:SCell
    bra :++
:   lda f:SCell
    and #$FFF9                  ; 64 tall: bits 1-2 ignored
    sta f:SCell
:   ldx #$0000                  ; the piece's offset down
@tall:
    jsr Piece16Tall
    txa
    clc
    adc #16
    tax
    cpx a:.loword(SH)
    bcc @tall
    brl @out
@wide:
    rep #$20
    .a16
    lda f:SCell
    and #$FFFE                  ; 32 wide: bit 0 ignored
    sta f:SCell
    lda f:SH
    cmp #16
    bne @big
    ; 32 x 16: two 16 x 16, c and c+1 (swapped when flipped)
    sep #$20
    .a8
    lda #$00
    sta f:SBig
    rep #$20
    .a16
    lda f:SAttr
    and #$0040
    beq :+
    lda f:SX
    clc
    adc #16
    sta f:SX
    jsr EmitCell
    lda f:SX
    sec
    sbc #16
    sta f:SX
    inc a:.loword(SCell)
    jsr EmitCell
    brl @out
:   jsr EmitCell
    lda f:SX
    clc
    adc #16
    sta f:SX
    inc a:.loword(SCell)
    jsr EmitCell
    brl @out
@big:
    ; 32 x 32 (one) or 32 x 64 (two: c, c+4)
    sep #$20
    .a8
    lda #$01
    sta f:SBig
    rep #$20
    .a16
    lda f:SCell
    and #$FFFC
    sta f:SCell
    lda f:SH
    cmp #32
    bne :+
    jsr EmitCell
    brl @out
:   lda f:SCell
    and #$FFF8
    sta f:SCell
    lda f:SAttr
    and #$0080                  ; vertically flipped: the lower half first
    beq :+
    lda f:SCell
    clc
    adc #4
    sta f:SCell
    jsr EmitCell
    lda f:SY
    clc
    adc #32
    sta f:SY
    lda f:SCell
    sec
    sbc #4
    sta f:SCell
    jsr EmitCell
    brl @out
:   jsr EmitCell
    lda f:SY
    clc
    adc #32
    sta f:SY
    lda f:SCell
    clc
    adc #4
    sta f:SCell
    jsr EmitCell
@out:
    sep #$30
    .a8
    .i8
    plx
    lda z:$00
    ldy #$FF                    ; N 1, Z 0
    rts

; one 16 x 16 piece of a 16-wide sprite, X its offset down (0, 16, 32, 48); cell c + 2 (X / 16), counted from
; the bottom when vertically flipped. 16-bit.
.a8
.i8
Piece16Tall:
    .a16
    .i16
    phx
    lda f:SCell
    pha
    lda f:SY
    pha
    txa
    lsr a
    lsr a
    lsr a                       ; 2 x (X / 16)
    sta f:NativeScratch+20
    lda f:SAttr
    and #$0080
    beq :+
    lda f:SH                    ; flipped: the cell from the other end
    lsr a
    lsr a
    lsr a
    sec
    sbc #2
    sec
    sbc f:NativeScratch+20
    sta f:NativeScratch+20
:   lda f:SCell
    clc
    adc f:NativeScratch+20
    sta f:SCell
    txa
    clc
    adc f:SY
    sta f:SY
    jsr EmitCell
    pla
    sta f:SY
    pla
    sta f:SCell
    plx
    rts

; one object: SCell at SX, SY, SBig its size. Off the screen, or past 128 objects, nothing. 16-bit.
.a8
.i8
EmitCell:
    .a16
    .i16
    phx
    lda f:SY
    cmp #224
    bmi :+
    jmp @skip                   ; below the picture
:   cmp #$FFE0
    bpl :+
    jmp @skip                   ; above it by more than an object
:   lda f:SX
    cmp #256
    bmi :+
    jmp @skip
:   cmp #$FFE0
    bpl :+
    jmp @skip
:   lda f:OamIdx
    cmp #128
    bcc :+
    jmp @skip
:   ; the cell's OAM slot (one 16 x 16 cell, or a 32 x 32 object's four in a quad), its graphics queued for upload
    ; when the slot is new to it
    lda f:SBig
    and #$00FF
    beq @single
    lda f:SCell
    jsr SlotQuad
    bcc @tile
    jsr EmitFour                ; no quad: four 16 x 16 objects
    jmp @skip
@single:
    lda f:SCell
    jsr SlotSingle
@tile:
    jsr SlotTile
    pha
    lda f:OamIdx
    asl a
    asl a
    clc
    adc f:OamW
    tax                         ; OAM byte offset in this table's buffer
    sep #$20
    .a8
    lda f:SX
    sta f:OamBuf,x
    lda f:SY                    ; the SNES draws an object from the line after its Y
    dec a
    sta f:OamBuf+1,x
    rep #$20
    .a16
    pla
    sep #$20
    .a8
    sta f:OamBuf+2,x
    xba
    and #$01
    ora f:SAttr
    sta f:OamBuf+3,x
    rep #$20
    .a16
    lda f:OamIdx                ; what the table's end needs of the object: its PC Engine palette and cell
    tax
    sep #$20
    .a8
    lda f:SPal
    sta f:ObjPal,x
    rep #$20
    .a16
    txa
    asl a
    tax
    lda f:SBig
    and #$00FF
    beq :+
    lda #$8000
:   ora f:SCell
    sta f:ObjCell,x
    ; the high table: two bits for the object, X's ninth bit and the size
    lda f:OamIdx
    lsr a
    lsr a
    clc
    adc f:OamW
    tax
    lda f:OamIdx
    and #$0003
    asl a
    sta f:NativeScratch+28      ; the bits' place
    lda f:SX
    and #$0100
    beq :+
    lda #$0001
:   sta f:NativeScratch+30
    sep #$20
    .a8
    lda f:SBig
    beq :+
    lda #$02
    ora f:NativeScratch+30
    sta f:NativeScratch+30
:   lda #$03
    sta f:NativeScratch+31
    lda f:NativeScratch+28
    beq @put
@sh:
    asl a:.loword(NativeScratch+30)
    asl a:.loword(NativeScratch+31)
    dec a
    bne @sh
@put:
    lda f:NativeScratch+31
    eor #$FF
    and f:OamBuf+$200,x
    ora f:NativeScratch+30
    sta f:OamBuf+$200,x
    rep #$20
    .a16
    lda f:OamIdx
    inc a
    sta f:OamIdx
@skip:
    plx
    rts

; a 32 x 32 sprite with no quad free: its cells c, c+1 over c+2, c+3 as four 16 x 16 objects (the columns swapped when
; flipped across, the rows when flipped down). SX, SY, SCell and SBig as they came. 16-bit.
.a8
.i8
EmitFour:
    .a16
    .i16
    lda f:SX
    pha
    lda f:SY
    pha
    lda f:SCell
    pha
    sep #$20
    .a8
    lda #$00
    sta f:SBig
    rep #$20
    .a16
    ldy #$0000
@one:
    tya                         ; piece y: column y AND 1, row y >> 1; on the screen flipped as the object is
    and #$0001
    sta f:CellTmp
    lda f:SAttr
    and #$0040
    beq :+
    lda f:CellTmp
    eor #$0001
    sta f:CellTmp
:   lda f:CellTmp
    asl a
    asl a
    asl a
    asl a
    clc
    adc 5,s
    sta f:SX
    tya
    lsr a
    sta f:CellTmp
    lda f:SAttr
    and #$0080
    beq :+
    lda f:CellTmp
    eor #$0001
    sta f:CellTmp
:   lda f:CellTmp
    asl a
    asl a
    asl a
    asl a
    clc
    adc 3,s
    sta f:SY
    tya
    clc
    adc 1,s
    sta f:SCell
    phy
    jsr EmitCell
    ply
    iny
    cpy #$0004
    bne @one
    pla
    sta f:SCell
    pla
    sta f:SY
    pla
    sta f:SX
    sep #$20
    .a8
    lda #$01
    sta f:SBig
    rep #$20
    .a16
    rts

; ------------------------------------------------------------------------------------------- the cell slots

; A (16-bit): a slot -> its first tile: 4 (q AND 3) + 64 (q >> 2) + 2 (s AND 1) + 32 (s >> 1 AND 1). 16-bit.
SlotTile:
    .a16
    .i16
    sta f:SlotTmp
    and #$0001
    asl a
    sta f:SlotTmp2              ; 2 (s AND 1)
    lda f:SlotTmp
    and #$0002
    asl a
    asl a
    asl a
    asl a
    ora f:SlotTmp2
    sta f:SlotTmp2              ; + 32 (s >> 1 AND 1)
    lda f:SlotTmp
    and #$000C                  ; 4 (q AND 3)
    ora f:SlotTmp2
    sta f:SlotTmp2
    lda f:SlotTmp
    and #$0070                  ; 64 (q >> 2) = 4 (s AND $70)
    asl a
    asl a
    ora f:SlotTmp2
    rts

; X (16-bit): a slot. C clear: free, Z set as well when it is one to prefer (empty, or last used more than three
; tables ago); C set: busy, because the table being built, the last one finished (which the S-CPU may show next) or
; the one on screen uses it (SlotUse by buffer, ShownUse). A changed; X kept. 16-bit.
SlotFree:
    .a16
    .i16
    phx
    txa
    asl a
    tax
    lda f:SlotCell,x
    plx
    cmp #$FFFF
    beq @prefer
    txa
    and #$0007
    sta f:MI2                   ; its bit
    txa
    lsr a
    lsr a
    lsr a
    phx
    tax                         ; its byte
    sep #$20
    .a8
    lda f:SlotUse,x
    ora f:SlotUse+16,x
    ora f:ShownUse,x
    pha
    lda f:MI2
    tax
    pla
    and f:Bit8T,x
    sta f:MI2
    plx
    rep #$20
    .a16
    lda f:MI2
    and #$00FF
    bne @busy
    sep #$20
    .a8
    lda f:SprFrame
    sec
    sbc f:SlotFrame,x           ; its age
    rep #$20
    .a16
    and #$00FF
    cmp #$0004
    bcs @prefer
    lda #$0001                  ; free, Z clear
    clc
    rts
@prefer:
    lda #$0000
    clc
    rts
@busy:
    sec
    rts

; X (16-bit): a slot used by this table: SlotFrame, and its bit in this table's SlotUse. 8-bit A; X, Y kept.
UseSlot:
    .a8
    .i16
    lda f:SprFrame
    sta f:SlotFrame,x
    phx
    rep #$20
    .a16
    txa
    and #$0007
    sta f:MI2
    txa
    lsr a
    lsr a
    lsr a
    sta f:MI3
    lda f:MBuf
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:MI3
    pha
    lda f:MI2
    tax
    sep #$20
    .a8
    lda f:Bit8T,x
    plx
    ora f:SlotUse,x
    sta f:SlotUse,x
    plx
    rts

Bit8T:
    .byte $01, $02, $04, $08, $10, $20, $40, $80

; The SA-1 waits for the S-CPU to show the last table finished, whose slots it then holds as the shown one's. C set:
; it is on screen already, so nothing frees more: nothing waited. 16-bit.
WaitShown:
    .a16
    .i16
    lda f:OamSeq
    and #$0001
    tax
    sep #$20
    .a8
    lda f:PendSpr,x
    cmp f:ShownSpr
    beq @none
:   cmp f:ShownSpr
    bne :-
    rep #$20
    .a16
    clc
    rts
@none:
    rep #$20
    .a16
    sec
    rts

; A (16-bit): a PC Engine cell -> its slot this table. 16-bit.
SlotSingle:
    .a16
    .i16
    sta f:CellTmp
    tax
    lda f:CellSlot,x
    and #$00FF
    cmp #$00FF
    beq @new
    sta f:SlotTmp2              ; bit 7: the graphics changed
    and #$007F
    sta f:SlotTmp
    asl a
    tax
    lda f:SlotCell,x
    cmp f:CellTmp
    bne @new
    lda f:SlotTmp
    tax
    sep #$20
    .a8
    jsr UseSlot
    rep #$20
    .a16
    lda f:SlotTmp2
    bit #$0080
    beq :+
    jsr TakeSlot                ; the same slot, its graphics up again
:   lda f:SlotTmp
    rts
@new:
    lda #$FFFF                  ; a free slot from the cursor on: the first to prefer, else the first free
    sta f:Cand
    ldy #$0080
    lda f:SlotCursor
    tax
@look:
    jsr SlotFree
    bcs @next
    beq @found
    lda f:Cand
    bpl @next
    txa
    sta f:Cand
@next:
    inx
    txa
    and #$007F
    tax
    dey
    bne @look
    lda f:Cand
    bmi :+
    tax
    bra @found
:   jsr WaitShown               ; none free: the next table shown frees the shown one's
    bcs :+
    lda f:CellTmp
    bra @new
:   jsl NativeTrap              ; more cells in one table than the 128 slots
    .word $FFF6
@found:
    txa
    sta f:SlotTmp
    inc a
    and #$007F
    sta f:SlotCursor
    jsr TakeSlot
    lda f:SlotTmp
    rts

; A (16-bit): a 32 x 32 sprite's first PC Engine cell (a multiple of four) -> the first slot of its quad, C clear;
; C set: no quad free and none to wait for. 16-bit.
SlotQuad:
    .a16
    .i16
    sta f:QuadCell
    tax
    lda f:CellSlot,x
    and #$00FF
    cmp #$00FF
    bne :+
    jmp @new
:   and #$007F
    bit #$0003
    beq :+
    jmp @new
:
    sta f:QuadSlot
    ldy #$0000                  ; the four cells in the quad's four slots, each slot still theirs
@chk:
    tya
    clc
    adc f:QuadSlot
    asl a
    tax
    tya
    clc
    adc f:QuadCell
    cmp f:SlotCell,x
    bne @new
    tax
    lda f:CellSlot,x
    and #$007F
    sta f:SlotTmp
    tya
    clc
    adc f:QuadSlot
    cmp f:SlotTmp
    bne @new
    iny
    cpy #$0004
    bne @chk
    ldy #$0000                  ; all four used this table; those whose graphics changed up again
@use:
    tya
    clc
    adc f:QuadSlot
    sta f:SlotTmp
    tax
    sep #$20
    .a8
    jsr UseSlot
    rep #$20
    .a16
    tya
    clc
    adc f:QuadCell
    sta f:CellTmp
    tax
    lda f:CellSlot,x
    bit #$0080
    beq :+
    phy
    jsr TakeSlot
    ply
:   iny
    cpy #$0004
    bne @use
    lda f:QuadSlot
    clc
    rts
@new:
    lda #$FFFF                  ; a quad all of whose slots are free: the first to prefer, else the first free
    sta f:Cand
    ldy #$0020
    lda f:SlotCursor
    and #$007C
    tax
@look:
    phy
    ldy #$0004
    lda #$0000
    sta f:MI                    ; 0: all four to prefer
@q:
    jsr SlotFree
    bcs @busy
    beq :+
    sta f:MI
:   inx
    dey
    bne @q
    dex
    dex
    dex
    dex
    ply
    lda f:MI
    beq @found
    lda f:Cand
    bpl @next
    txa
    sta f:Cand
    bra @next
@busy:
    txa                         ; back to the quad's first slot
    and #$007C
    tax
    ply
@next:
    txa
    clc
    adc #$0004
    and #$007F
    tax
    dey
    bne @look
    lda f:Cand
    bmi :+
    tax
    bra @found
:   jsr WaitShown
    bcs :+
    lda f:QuadCell
    brl @new
:   sec                         ; none: four 16 x 16 objects
    rts
@found:
    txa
    sta f:QuadSlot
    clc
    adc #$0004
    and #$007F
    sta f:SlotCursor
    ldy #$0000
@take:
    tya
    clc
    adc f:QuadCell
    sta f:CellTmp
    tya
    clc
    adc f:QuadSlot
    sta f:SlotTmp
    phy
    jsr TakeSlot
    ply
    iny
    cpy #$0004
    bne @take
    lda f:QuadSlot
    clc
    rts

; Slot SlotTmp to cell CellTmp: the slot's last cell loses it, the cell's graphics queued for upload (the S-CPU takes
; the ring of 128 in order; a full ring is waited on). 16-bit.
TakeSlot:
    .a16
    .i16
    lda f:SlotTmp
    asl a
    tax
    lda f:SlotCell,x
    cmp #$FFFF
    beq :+
    cmp f:CellTmp
    beq :+                      ; the same cell (its graphics again)
    tax                         ; the cell it held, if that cell still says so, has no slot now
    lda f:CellSlot,x
    and #$007F
    cmp f:SlotTmp
    bne :+
    sep #$20
    .a8
    lda #$FF
    sta f:CellSlot,x
    rep #$20
    .a16
:   lda f:SlotTmp
    asl a
    tax
    lda f:CellTmp
    sta f:SlotCell,x
    tax
    sep #$20
    .a8
    lda f:SlotTmp
    sta f:CellSlot,x
    lda f:SlotTmp
    rep #$20
    .a16
    and #$00FF
    tax
    sep #$20
    .a8
    jsr UseSlot
    rep #$20
    .a16
    lda f:CellTmp               ; its graphics, if a list has loaded the cell
    asl a
    adc f:CellTmp
    tax
    lda f:CellSrc+2,x
    and #$00FF
    beq @none
:   lda f:CellUpCount           ; the ring full: wait for the S-CPU
    sec
    sbc f:CellUpDone
    cmp #$0080
    bcs :-
    lda f:CellUpCount
    and #$007F
    asl a
    asl a
    tay
    lda f:CellSrc,x
    phx
    tyx
    sta f:CellUpList,x
    plx
    lda f:CellSrc+2,x
    and #$00FF
    sta f:SlotTmp2
    lda f:SlotTmp
    xba
    ora f:SlotTmp2
    tyx
    sta f:CellUpList+2,x
    lda f:CellUpCount
    inc a
    sta f:CellUpCount
@none:
    rts

; A (8-bit): a PC Engine sprite palette (its low four bits) -> the SNES sprite palette it has this table (0-7), SPal
; the PC Engine one. A new one takes a palette no object used this table. When all eight are used this table the
; extra one is marked in PalOver and given 0 for now: the table's end merges it (MergeExtra). 8-bit A, 16-bit X.
PalSlot:
    .a8
    .i16
    and #$0F
    sta f:PalQ
    sta f:SPal
    rep #$20
    .a16
    and #$000F
    tax
    sep #$20
    .a8
    lda f:PalSlotOf,x
    cmp #$08
    bcs @new
    rep #$20
    .a16
    and #$0007
    tax
    sep #$20
    .a8
    lda f:SprFrame
    sta f:SlotPalFrame,x
    txa
    rts
@new:
    ldx #$0000
@look:
    lda f:SlotPalFrame,x
    cmp f:SprFrame
    bne @take
    inx
    cpx #$0008
    bne @look
    rep #$20                    ; none: merged at the table's end
    .a16
    lda f:PalQ
    and #$000F
    tax
    lda f:PalOver
    ora f:Bit16,x
    sta f:PalOver
    sep #$20
    .a8
    lda #$00
    rts
@take:
    stx a:.loword(PalP)
    lda f:SlotPal,x             ; the PC Engine palette it held has none now
    cmp #$FF
    beq :+
    rep #$20
    .a16
    and #$000F
    tax
    sep #$20
    .a8
    lda #$FF
    sta f:PalSlotOf,x
    ldx a:.loword(PalP)
:   lda f:PalQ
    sta f:SlotPal,x
    lda f:SprFrame
    sta f:SlotPalFrame,x
    rep #$20
    .a16
    lda f:PalQ
    and #$000F
    tax
    sep #$20
    .a8
    lda a:.loword(PalP)
    sta f:PalSlotOf,x
    rts

Bit16:
    .word $0001, $0002, $0004, $0008, $0010, $0020, $0040, $0080
    .word $0100, $0200, $0400, $0800, $1000, $2000, $4000, $8000

; ldx zMultiplierHi; beq; st1/st2 zero words, four a sprite, X + 1 times: the room left emptied (natively nothing:
; NativeSatDone ends the OAM). Exit X $FF, N 1, Z 0; A kept.
.a8
.i8
NativeSatClear:
    ldx #$FF
    rts

; ------------------------------------------------------------------------------------------- the table's end

; Where the original starts the VDC's sprite table DMA (frame.s, after the sprite writer): the rest of this table's
; OAM emptied, its extra palettes merged, its sprite colours built, and the table handed to the S-CPU. A table not
; opened since the last: nothing. 8-bit A, X and Y on entry and exit; registers kept.
.a8
.i8
NativeSatDone:
    php
    rep #$30
    .a16
    .i16
    pha
    phx
    phy
    lda f:TableOn
    and #$00FF
    bne :+
    jmp @out
:   lda f:OamIdx                ; the objects past the table's: below the picture
@clr:
    cmp #128
    bcs @cleared
    pha
    asl a
    asl a
    clc
    adc f:OamW
    tax
    sep #$20
    .a8
    lda #$E0
    sta f:OamBuf+1,x
    rep #$20
    .a16
    pla
    inc a
    bra @clr
@cleared:
    ; the table's sprite colours: each SNES palette used this table, the PC Engine one's sixteen from SprPalShadow
    lda f:MBuf
    xba
    clc
    adc #.loword(SprCg)
    sta f:MSnes                 ; this table's SprCg
    ldy #$0000
@pal:
    tya
    tax
    sep #$20
    .a8
    lda f:SlotPalFrame,x
    cmp f:SprFrame
    bne @palnext
    lda f:SlotPal,x
    cmp #$10
    bcs @palnext
    rep #$20
    .a16
    and #$000F
    xba
    lsr a
    lsr a
    lsr a                       ; 32 x the PC Engine palette
    clc
    adc #.loword(SprPalShadow)
    tax
    phy
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:MSnes
    tay
    lda #$001F
    phb
    mvn #^SprPalShadow, #^SprCg
    plb
    ply
@palnext:
    rep #$20
    .a16
    iny
    cpy #$0008
    bne @pal
    lda f:MBuf                  ; the table's map of PC Engine palettes to SNES ones, for the raster effects
    asl a
    asl a
    asl a
    asl a
    clc
    adc #.loword(TablePalOf)
    tay
    ldx #.loword(PalSlotOf)
    lda #$000F
    phb
    mvn #^PalSlotOf, #^TablePalOf
    plb
    lda f:PalOver
    beq :+
    jsr MergeExtra
:   lda f:MSnes                 ; CgBuf's sprite half the table's colours as well (what the raster effects read)
    tax
    ldy #.loword(CgBuf) + $100
    lda #$00FF
    phb
    mvn #^SprCg, #^CgBuf
    plb
    lda f:MBuf                  ; diagnosis: the table whole, its entries and its OAM, by buffer (VSatDone)
    xba
    asl a
    asl a
    asl a
    sta f:MI
    clc
    adc #.loword(VSatDone)
    tay
    ldx #.loword(VSatLog)
    lda #$01FF
    phb
    mvn #^VSatLog, #^VSatDone
    plb
    lda f:MI
    clc
    adc #.loword(VSatDone) + $200
    tay
    lda f:OamW
    clc
    adc #.loword(OamBuf)
    tax
    lda #$021F
    phb
    mvn #^OamBuf, #^VSatDone
    plb
    lda f:MI
    tax
    lda f:VSatN
    sta f:VSatDone + $700,x
    lda f:SprFrame
    and #$00FF
    sta f:VSatDone + $702,x
    and #$003F                  ; diagnosis: the uploads this table queued, the vertical blanks so far
    asl a
    asl a
    tax
    lda f:MBuf
    eor #$0001
    asl a
    tay
    phx
    tyx
    lda f:PendMark,x            ; the last table's mark
    plx
    eor #$FFFF
    sec
    adc f:CellUpCount
    sta f:VTabLog,x
    lda f:NmiCount
    sta f:VTabLog+2,x
    ; the hand-over: this table's upload mark and frame, then its number (OamSeq last: the S-CPU reads it first)
    lda f:MBuf
    asl a
    tax
    lda f:CellUpCount
    sta f:PendMark,x
    lda f:MBuf
    tax
    sep #$20
    .a8
    lda f:SprFrame
    sta f:PendSpr,x
    lda #$00
    sta f:TableOn
    lda f:OamSeq
    inc a
    sta f:OamSeq
    rep #$20
    .a16
@out:
    ply
    plx
    pla
    plp
    rts

; Each PC Engine palette in PalOver into a SNES palette used this table whose colours agree with it on every index
; both serve; its colours put at the indices only it uses, its objects' OAM palette set to that one. 16-bit.
MergeExtra:
    .a16
    .i16
    ldy #$0000                  ; each SNES palette's indices: those its PC Engine palette's cells use
@m0:
    tya
    tax
    sep #$20
    .a8
    lda f:SlotPalFrame,x
    cmp f:SprFrame
    bne :+
    lda f:SlotPal,x
    cmp #$10
    bcs :+
    rep #$20
    .a16
    and #$00FF
    bra :++
:   rep #$20
    .a16
    lda #$FFFF                  ; not used this table: no PC Engine palette's objects
:   jsr PalCellMask
    tya
    asl a
    tax
    lda f:MQ
    sta f:SlotMask,x
    iny
    cpy #$0008
    bne @m0
    ldy #$0000                  ; each extra palette
@q:
    tya
    asl a
    tax
    lda f:PalOver
    and f:Bit16,x
    bne :+
    jmp @qnext
:   tya
    jsr PalCellMask             ; MQ: the indices its objects' cells use
    tya
    xba
    lsr a
    lsr a
    lsr a
    sta f:MSh                   ; its colours in SprPalShadow
    lda #$0000
    sta f:MSlot
@try:
    lda f:MSlot                 ; SNES palette MSlot: used this table, and agreeing on the indices both serve
    tax
    sep #$20
    .a8
    lda f:SlotPalFrame,x
    cmp f:SprFrame
    rep #$20
    .a16
    bne @no
    txa
    asl a
    tax
    lda f:SlotMask,x
    and f:MQ
    sta f:MI                    ; the shared indices
    lda f:MSlot
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:MSnes
    sta f:PalP                  ; the SNES palette's colours in SprCg
    phy
    ldy #$0000
@agree:
    tyx
    lda f:Bit16,x
    and f:MI
    beq @agreenext
    tya
    clc
    adc f:PalP
    tax
    lda f:SPRBANK,x
    pha
    tya
    clc
    adc f:MSh
    tax
    pla
    cmp f:SprPalShadow,x
    bne @disagree
@agreenext:
    iny
    iny
    cpy #$0020
    bne @agree
    ply
    bra @merge
@disagree:
    ply
@no:
    lda f:MSlot
    inc a
    sta f:MSlot
    cmp #$0008
    bne @try
    jsl NativeTrap              ; no SNES palette agrees with it: not merged (PLAN.md)
    .word $FFF4
@merge:
    phy
    ldy #$0000                  ; its colours at the indices only it uses
@put:
    tyx
    lda f:Bit16,x
    and f:MQ
    beq @putnext
    tya
    clc
    adc f:MSh
    tax
    lda f:SprPalShadow,x
    pha
    tya
    clc
    adc f:PalP
    tax
    pla
    sta f:SPRBANK,x
@putnext:
    iny
    iny
    cpy #$0020
    bne @put
    ply
    lda f:MSlot                 ; the SNES palette serves its indices too
    asl a
    tax
    lda f:SlotMask,x
    ora f:MQ
    sta f:SlotMask,x
    lda f:MBuf                  ; the table's map
    asl a
    asl a
    asl a
    asl a
    sta f:MI
    tya
    clc
    adc f:MI
    tax
    sep #$20
    .a8
    lda f:MSlot
    sta f:TablePalOf,x
    rep #$20
    .a16
    ldx #$0000                  ; its objects' OAM palette
@obj:
    txa
    cmp f:OamIdx
    bcs @qnext
    sep #$20
    .a8
    tya
    cmp f:ObjPal,x
    bne @objnext
    rep #$20
    .a16
    phx
    txa
    asl a
    asl a
    clc
    adc f:OamW
    tax
    sep #$20
    .a8
    lda f:MSlot
    asl a
    sta f:MI
    lda f:OamBuf+3,x
    and #$F1
    ora f:MI
    sta f:OamBuf+3,x
    rep #$20
    .a16
    plx
@objnext:
    rep #$20
    .a16
    inx
    bra @obj
@qnext:
    rep #$20
    .a16
    iny
    cpy #$0010
    beq :+
    jmp @q
:   rts

; A (16-bit): a PC Engine palette ($FFFF none) -> MQ: the colour indices the cells of this table's objects drawn with
; it use (a cell changed in place, in CellPool: all fifteen). X, Y kept. 16-bit.
PalCellMask:
    .a16
    .i16
    phx
    phy
    sta f:MP
    lda #$0000
    sta f:MQ
    ldx #$0000
@obj:
    txa
    cmp f:OamIdx
    bcs @out
    sep #$20
    .a8
    lda f:ObjPal,x
    cmp f:MP
    rep #$20
    .a16
    bne @next
    lda f:MP+1
    and #$00FF
    bne @next
    phx
    txa
    asl a
    tax
    lda f:ObjCell,x
    ldy #$0001
    bit #$8000
    beq :+
    ldy #$0004                  ; a 32 x 32 object: its four cells
:   and #$03FF
@cell:
    pha
    jsr CellMaskOf
    ora f:MQ
    sta f:MQ
    pla
    inc a
    dey
    bne @cell
    plx
@next:
    inx
    bra @obj
@out:
    ply
    plx
    rts

; A (16-bit): a PC Engine cell -> A its colour index mask: from CELL_MASKS for graphics in the lists' blob, all
; fifteen for graphics in CellPool or none loaded. X changed. 16-bit.
CellMaskOf:
    .a16
    .i16
    sta f:MI
    asl a
    adc f:MI
    tax
    lda f:CellSrc+2,x
    and #$00FF
    cmp #$00D0
    bcc @all
    sec
    sbc #$00D0
    xba
    asl a
    asl a                       ; (bank - $D0) << 10 ...
    sta f:MI
    lda f:CellSrc,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a                       ; ... | address >> 6: the 128-byte block's mask, 2 bytes each
    ora f:MI
    tax
    lda f:CELL_MASKS,x
    rts
@all:
    lda #$FFFE
    rts
