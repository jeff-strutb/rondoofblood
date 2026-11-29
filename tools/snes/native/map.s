; map.s -- the native routines of the background map's streaming: the game's map logic stays its own (translated);
; what these routines wrote into the BAT through the VDC they write into BG1's tilemap in MapBuf, as SNES entries
; (video.s, NativeBatEntry), marking the rows changed for the S-CPU. Written from each routine's assembly and C:
; every RAM write as it makes it, the same exit registers.
;
; The BAT is 64 x 64 entries (ex_scrsiz 5), word address = 64 x row + column, $0000-$0FFF.

.p816
.smart -
.include "native.inc"
.include "ram.inc"
.include "homes.inc"

.export Native_CopyTileBlockToVram, NativeMapWrite, NativeBatRead
.import NativeBatEntry, Native_ClearVdcControlHigh

.segment "GAME"
.a8
.i8

; X (16-bit) a BAT word address, A (16-bit) the BAT entry: the SNES entry into MapBuf, which is BG1's 64 x 64
; tilemap as the SNES lays it out (four 32 x 32 screens: column 32 on +$400 words, row 32 on +$800), and into
; MapCol, its column-major copy; the row's group of four and the column marked for the S-CPU, which moves whichever
; is less (a scroll across writes columns, one down rows). 16-bit A and X; A, X kept.
.a8
.i8
NativeMapWrite:
    .a16
    .i16
    pha
    phx
    pha
    txa
    and #$0FFF
    asl a
    tax
    pla
    sta f:BatWords,x            ; the entry as the game wrote it
    lda 1,s
    tax
    lda 3,s
    jsr NativeBatEntry
    sta f:NativeScratch+14
    txa
    and #$07C0
    lsr a
    sta f:NativeScratch+16
    txa
    and #$001F
    ora f:NativeScratch+16
    sta f:NativeScratch+16
    txa
    and #$0020
    beq :+
    lda #$0400
    ora f:NativeScratch+16
    sta f:NativeScratch+16
:   txa
    and #$0800
    ora f:NativeScratch+16
    asl a
    tax
    lda f:NativeScratch+14
    cmp f:MapBuf,x
    bne :+
    jmp @same                   ; the entry the picture has already: nothing to move
:   sta f:MapBuf,x
    lda 1,s                     ; the column copy (MapCol: column-major, 64 entries a column), its column marked
    and #$003F
    xba
    lsr a                       ; 128 x column
    sta f:NativeScratch+16
    lda 1,s
    and #$0FC0
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a                       ; 2 x row
    ora f:NativeScratch+16
    tax
    lda f:NativeScratch+14
    sta f:MapCol,x
    lda 1,s
    and #$003F
    lsr a
    lsr a
    lsr a
    tax                         ; the column's byte of VMapCols
    lda 1,s
    and #$0007
    phx
    tax
    sep #$20
    .a8
    lda f:Bit8,x
    plx
    ora f:VMapCols,x
    sta f:VMapCols,x
    rep #$20
    .a16
    lda 1,s                     ; the BAT address: its group of four rows, (address >> 8) AND 15
    xba
    and #$000F
    tax
    sep #$20
    .a8
    lda f:Bit8,x
    cpx #8
    bcs @hi
    ora f:VMapDirty
    sta f:VMapDirty
    bra @done
@hi:
    ora f:VMapDirty+1
    sta f:VMapDirty+1
@done:
    rep #$20
    .a16
@same:
    plx
    pla
    rts

.a8
.i8
Bit8:
    .byte $01, $02, $04, $08, $10, $20, $40, $80, $01, $02, $04, $08, $10, $20, $40, $80

; CopyTileBlockToVram (0255:000): one 4 x 4 block of BAT entries from the block graphics (bank base + $0B, plus
; the carry, through MPR6: 32 bytes a block from $C000) to the BAT at zTemp10-11, four to a row, a row down
; (64 words) after each four. Entry: A the block, C the carry into the bank, zTemp10-11 the BAT address. Exit:
; A $10, N 0, Z 1, C 1, Y $20; X kept; zTemp10-11 four rows on, zTemp12/zProduct0 the block's pointer,
; zMultiplierHi $10.
CB_Src = $00                    ; 3: the block's bytes in their home (the native direct page, I-RAM $0300)
.a8
.i8
Native_CopyTileBlockToVram:
    php                         ; entered with 8-bit A and X, else stopped with where from (diagnosis)
    sep #$20
    .a8
    pha
    lda 2,s
    and #$30
    cmp #$30
    beq :+
    sei
    rep #$20
    .a16
    lda 3,s
    sta f:TrapWhere
    lda #$FFEB
    sta f:TrapCode
@stop:
    bra @stop
    .a8
:   pla
    plp
    pha
    lda #$0B
    adc #$00
    clc
    adc z:zRamBaseBank
    sta f:NativeScratch+12      ; the block bank: $73 or $74
    pla
    stz z:zProduct0
    asl a
    rol z:zProduct0
    asl a
    rol z:zProduct0
    asl a
    rol z:zProduct0
    asl a
    rol z:zProduct0
    asl a
    rol z:zProduct0
    clc
    adc #$00
    sta z:zTemp12
    lda z:zProduct0
    adc #$C0
    sta z:zProduct0
    jsr Native_ClearVdcControlHigh
    stz z:zMultiplierHi
    phx
    phd
    rep #$30
    .a16
    .i16
    lda #$0300
    tcd
    lda f:zTemp12               ; the pointer, $C000 + 32 x block: its offset in the bank's home
    and #$1FFF
    clc
    adc #.loword(Home_73_6)
    sta z:CB_Src
    sep #$20
    .a8
    lda f:NativeScratch+12
    cmp #$74
    lda #^Home_73_6
    bcc :+
    lda #^Home_74_6
:   sta z:CB_Src+2
    rep #$20
    .a16
    ldy #$0000
@row:
    lda f:zTemp10
    and #$0FFF
    tax
@word:
    lda [CB_Src],y
    jsr NativeMapWrite
    inx
    iny
    iny
    tya
    and #$0007
    bne @word
    lda f:zTemp10               ; zTemp10-11 a row on, the high byte kept to the BAT
    clc
    adc #$0040
    and #$0FFF
    sta f:zTemp10
    cpy #$0020
    bne @row
    pld
    sep #$30
    .a8
    .i8
    plx
    lda #$10
    sta z:zMultiplierHi
    ldy #$20
    cmp #$10                    ; A $10, N 0, Z 1, C 1
    rts

; TerrainTileRead's read of the BAT (SPLICES in native.py: 024F:6CB-6E6): the entry at zTemp05 (low) and zTemp07
; (high) of the VRAM address, from the BAT as the game wrote it. Exit: zTemp08 its low byte, zTemp09 and A its
; high byte AND 7, zVdcReg 2 (the data port's); X and Y kept.
.a8
.i8
NativeBatRead:
    phx
    rep #$30
    .a16
    .i16
    lda z:zTemp05
    and #$00FF
    sta f:NativeScratch+18
    lda z:zTemp07
    xba
    and #$0F00
    ora f:NativeScratch+18
    asl a
    tax
    lda f:BatWords,x
    sep #$30
    .a8
    .i8
    sta z:zTemp08
    xba
    and #$07
    sta z:zTemp09
    pha
    lda #$02
    sta z:zVdcReg
    pla
    plx
    rts
