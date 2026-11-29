; sprites.s -- the sprite table writer's three hardware acts, native (native.py, SPLICES): its logic (the object
; walk, each object's frame and parts, the screen tests) stays the game's translated code, which builds each
; sprite table entry in zp $00-$07 as the original does; these put it into the SNES's OAM.
;
; The entry (layer_draw.s, EmitObjectSprites): $07/$06 Y + 64, $05/$04 X + 32, $03/$02 the pattern word (the 16 x
; 16 cell in bits 1-10), $01 the attribute's low byte (palette in bits 0-3, bit 7 in front of the background),
; $00 its high byte (bit 0 32 wide, bits 4-5 the height 16/32/64, bit 3 the horizontal flip, bit 7 the vertical).
;
; The SNES's objects are 16 x 16 and 32 x 32 (OBSEL $62, scpu.s; CENSUS.md: the pair that builds all six PC
; Engine shapes). A 16-wide sprite is 16 x 16 objects down its height; a 32-wide one 32 x 32 objects (two for 32 x
; 64), or two 16 x 16 side by side for 32 x 16. Cell c of the PC Engine's patterns is SNES cell slot c AND 127,
; whose tiles sit in groups of eight cells two wide and four tall (so a 32 x 32 sprite's cells c..c+3 and a 16 x
; 64's c, c+2, c+4, c+6 are the SNES's own arrangement): slot s at cell column (s AND 1) + 2 (s >> 3 AND 3), row
; (s >> 1 AND 3) + 4 (s >> 5), tile 2 column + 32 row. NOT DONE YET: the cells' graphics (the stage's sprite
; patterns converted at build time, Richter's streamed ones each frame) and a slot table in place of AND 127.

.p816
.smart -
.include "native.inc"
.include "ram.inc"

.export NativeSatOpen, NativeSatEntry, NativeSatClear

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

.segment "GAME"
.a8
.i8

; jsr VecSelectVdcControl, st2 #0, jsr VecSelectVramWriteAddress, st1 #0, st2 #$10, jsr VecSelectVramData: the
; table opened at its first entry. Exit: A 2 (the data port's number), zVdcReg 2.
.a8
.i8
NativeSatOpen:
    lda f:SprFrame              ; a new frame for the cell slots and sprite palettes
    inc a
    sta f:SprFrame
    lda #$00
    sta f:OamIdx
    sta f:OamIdx+1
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
    lda #$01
    sta f:VOamDirty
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
:   asl a
    asl a
    tax                         ; OAM byte offset
    sep #$20
    .a8
    lda f:SX
    sta f:OamBuf,x
    lda f:SY
    sta f:OamBuf+1,x
    rep #$20
    .a16
    ; the cell's OAM slot (one 16 x 16 cell, or a 32 x 32 object's four in a quad), its graphics uploaded with
    ; the OAM when the slot is new to it
    phx
    lda f:SBig
    and #$00FF
    beq @single
    lda f:SCell
    jsr SlotQuad
    bra @tile
@single:
    lda f:SCell
    jsr SlotSingle
@tile:
    jsr SlotTile
    plx
    sep #$20
    .a8
    sta f:OamBuf+2,x
    xba
    and #$01
    ora f:SAttr
    sta f:OamBuf+3,x
    rep #$20
    .a16
    ; the high table: two bits for the object, X's ninth bit and the size
    lda f:OamIdx
    lsr a
    lsr a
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

; ------------------------------------------------------------------------------------------- the cell slots
;
; The SNES's objects take their tiles from 512 tiles at VRAM word $4000: 128 slots of a 16 x 16 cell, in 32 quads
; of four (a 32 x 32 object's). Slot s is quad s >> 2's cell s AND 3: tile 4 (q AND 3) + 64 (q >> 2) + 2 (s AND 1)
; + 32 (s >> 1 AND 1). A PC Engine cell c (16 x 16, word 64 c) takes a slot the first time a frame draws it and
; keeps it while it is drawn; a 32 x 32 sprite's cells c..c+3 take a quad. A slot is taken from those no object
; used this frame; its cell's graphics (CellSrc: vlists.py's conversion, or CellPool) go up with the OAM.

; A (16-bit): a slot -> its first tile. 16-bit.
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

; A (16-bit): a PC Engine cell -> its slot this frame. 16-bit.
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
    lda f:SprFrame
    sta f:SlotFrame,x
    rep #$20
    .a16
    lda f:SlotTmp2
    bit #$0080
    beq :+
    jsr TakeSlot                ; the same slot, its graphics up again
:   lda f:SlotTmp
    rts
@new:
    ldy #$0080                  ; a slot no object used this frame, from the cursor on
    lda f:SlotCursor
    tax
@look:
    sep #$20
    .a8
    lda f:SlotFrame,x
    cmp f:SprFrame
    rep #$20
    .a16
    bne @found
    inx
    txa
    and #$007F
    tax
    dey
    bne @look
    jsl NativeTrap              ; more cells in one frame than the 128 slots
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

; A (16-bit): a 32 x 32 sprite's first PC Engine cell (a multiple of four) -> the first slot of its quad. 16-bit.
SlotQuad:
    .a16
    .i16
    sta f:QuadCell
    tax
    lda f:CellSlot,x
    and #$00FF
    cmp #$00FF
    beq @new
    and #$007F
    bit #$0003
    bne @new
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
    ldy #$0000                  ; all four used this frame; those whose graphics changed up again
@use:
    tya
    clc
    adc f:QuadSlot
    sta f:SlotTmp
    tax
    sep #$20
    .a8
    lda f:SprFrame
    sta f:SlotFrame,x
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
    rts
@new:
    ldy #$0020                  ; a quad none of whose slots an object used this frame
    lda f:SlotCursor
    and #$007C
    tax
@look:
    sep #$20
    .a8
    lda f:SprFrame
    cmp f:SlotFrame,x
    beq @busy
    cmp f:SlotFrame+1,x
    beq @busy
    cmp f:SlotFrame+2,x
    beq @busy
    cmp f:SlotFrame+3,x
    bne @found
@busy:
    rep #$20
    .a16
    txa
    clc
    adc #$0004
    and #$007F
    tax
    dey
    bne @look
    jsl NativeTrap              ; no quad free this frame
    .word $FFF5
@found:
    rep #$20
    .a16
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
    rts

; Slot SlotTmp to cell CellTmp: the slot's last cell loses it, the cell's graphics queued for upload. 16-bit.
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
    lda f:SprFrame
    sta f:SlotFrame,x
    rep #$20
    .a16
    lda f:CellTmp               ; its graphics, if a list has loaded the cell
    asl a
    adc f:CellTmp
    tax
    lda f:CellSrc+2,x
    and #$00FF
    beq @none
    lda f:CellUpCount           ; the ring's next entry (the S-CPU takes them from CellUpDone); full: the cell
    inc a                       ; keeps the slot, its graphics go up a later frame
    and #$007F
    cmp f:CellUpDone
    bne :+
    lda f:CellTmp
    tax
    sep #$20
    .a8
    lda f:CellSlot,x
    ora #$80
    sta f:CellSlot,x
    rep #$20
    .a16
    rts
:   lda f:CellUpCount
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
    and #$007F
    sta f:CellUpCount
@none:
    rts

; A (8-bit): a PC Engine sprite palette (its low four bits) -> the SNES sprite palette it has this frame (0-7).
; A new one takes a palette no object used this frame, its sixteen colours copied from SprPalShadow into CgBuf.
; When all eight are used this frame the ninth shares the eighth (the prologue has nine in two frames: CENSUS.md).
; 8-bit A, 16-bit X.
PalSlot:
    .a8
    .i16
    and #$0F
    sta f:PalQ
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
    ldx #$0007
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
    rep #$30                    ; its sixteen colours into the SNES palette
    .a16
    lda f:PalQ
    and #$000F
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    lda a:.loword(PalP)
    and #$0007
    asl a
    asl a
    asl a
    asl a
    asl a
    ora #$0100
    tay
    lda #$0010
    sta f:PalN
@copy:
    lda f:SprPalShadow,x
    phx
    tyx
    sta f:CgBuf,x
    plx
    inx
    inx
    iny
    iny
    lda f:PalN
    dec a
    sta f:PalN
    bne @copy
    sep #$20
    .a8
    lda #$01
    sta f:VCgDirty
    lda a:.loword(PalP)
    rts

; ldx zMultiplierHi; beq; st1/st2 zero words, four a sprite, X + 1 times: the room left emptied. Exit X $FF,
; N 1, Z 0; A kept.
.a8
.i8
NativeSatClear:
    pha
    rep #$30
    .a16
    .i16
    lda f:OamIdx
@more:
    cmp #128
    bcs @done
    pha
    asl a
    asl a
    tax
    sep #$20
    .a8
    lda #$E0
    sta f:OamBuf+1,x            ; Y below the picture
    rep #$20
    .a16
    pla
    inc a
    bra @more
@done:
    sep #$30
    .a8
    .i8
    lda #$01
    sta f:VOamDirty
    pla
    ldx #$FF
    rts
