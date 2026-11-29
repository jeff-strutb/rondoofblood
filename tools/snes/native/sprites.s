; sprites.s -- the sprite table writer's three hardware acts, native (native.py, SPLICES): its logic (the object
; walk, each object's frame and parts, the screen tests) stays the game's translated code, which builds each
; sprite table entry in zp $00-$07 as the original does; these put it into the SNES's OAM.
;
; The entry (layer_draw.s, EmitObjectSprites): $07/$06 Y + 64, $05/$04 X + 32, $03/$02 the pattern word (the 16 x
; 16 cell in bits 1-10), $01 the attribute's low byte (palette in bits 0-3, bit 7 in front of the background),
; $00 its high byte (bit 0 32 wide, bits 4-5 the height 16/32/64, bit 3 the horizontal flip, bit 7 the vertical).
;
; The SNES's objects are 16 x 16 and 32 x 32 (OBSEL $A2, scpu.s; CENSUS.md: the pair that builds all six PC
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

.segment "GAME"
.a8
.i8

; jsr VecSelectVdcControl, st2 #0, jsr VecSelectVramWriteAddress, st1 #0, st2 #$10, jsr VecSelectVramData: the
; table opened at its first entry. Exit: A 2 (the data port's number), zVdcReg 2.
.a8
.i8
NativeSatOpen:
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
    ; OAM attribute: V flip bit 7, H flip bit 6, priority 2 (in front of BG1) or 1 (behind), palette AND 7
    lda z:$01
    and #$07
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
    ; the slot's tile: s = cell AND 127; column (s AND 1) + 2 (s >> 3 AND 3); row (s >> 1 AND 3) + 4 (s >> 5)
    lda f:SCell
    and #$007F
    sta f:NativeScratch+22
    and #$0001
    sta f:NativeScratch+24
    lda f:NativeScratch+22
    lsr a
    lsr a
    and #$0006
    ora f:NativeScratch+24      ; column
    asl a                       ; 2 x column
    sta f:NativeScratch+24
    lda f:NativeScratch+22
    lsr a
    and #$0003
    sta f:NativeScratch+26
    lda f:NativeScratch+22
    lsr a
    lsr a
    lsr a
    and #$0004
    ora f:NativeScratch+26      ; row
    asl a
    asl a
    asl a
    asl a
    asl a                       ; 32 x row
    clc
    adc f:NativeScratch+24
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
