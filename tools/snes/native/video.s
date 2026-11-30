; video.s -- the native routines for the screen's state: clearing it, and the colour table as the SNES's CGRAM.
; Written from video.s's routines (asm/rondo/system/video.s): their RAM writes as they make them; the VCE's
; colours become CGRAM words in CgBuf, the BAT's entries BG1 tilemap entries in MapBuf (native.inc), which the
; S-CPU moves in vertical blank.
;
; Colours: the PC Engine's word is GRB, three bits each (bits 0-2 blue, 3-5 red, 6-8 green); the SNES's is BGR,
; five bits each: each three-bit value v becomes (v << 2) | (v >> 1). Palettes: the PC Engine's background
; palette p (colours 16p to 16p+15) is CGRAM's background palette p AND 7, its sprite palette q (colours $100 +
; 16q on) CGRAM's sprite palette q AND 7 (CGRAM $80 + 16 (q AND 7)). The prologue uses three background and
; nine sprite palettes (CENSUS.md): the per-stage assignment the census proposes replaces AND 7 there.
;
; Tiles: the PC Engine's tile n is word 16n of its VRAM, in the SNES's own 4bpp layout; BG1's tiles start at
; word $1000 (scpu.s), so a BAT entry's tile n is the SNES's n - $100.

.p816
.smart -
.include "native.inc"
.include "ram.inc"

.export Native_ResetGameState, Native_ClearScreenState, NativeColour, NativeBatEntry
.import Native_WaitVblankDisplayOff, Native_ClearVdcControlHigh
.import R_SelectVramWriteAddress__6Axxxxxx, R_SelectVramData__6Axxxxxx

.ifdef DIAG
ColourLog = $428000
.endif
BgPalShadow = $429000           ; 16 x 32: the PC Engine's background palettes as SNES colours (NativeColour)
.segment "GAME"
.a8
.i8

; ResetGameState (0046:375): the display off at a vertical blank, colours 0 and $100 black, the level's stream
; place and the game's RAM zero, then ClearScreenState.
.a8
.i8
Native_ResetGameState:
    jsr Native_WaitVblankDisplayOff
    rep #$30
    .a16
    .i16
    lda #$0000
    ldx #$0000
    jsr NativeColour
    ldx #$0100
    jsr NativeColour
    sep #$20
    .a8
    ldx #LevelStreamLo
@a:
    stz a:$0000,x               ; tai KernelZeros,LevelStreamLo,LevelAxis+1-LevelStreamLo
    inx
    cpx #LevelAxis+1
    bne @a
    ldx #GameRamStart
@b:
    stz a:$0000,x               ; tai KernelZeros,GameRamStart,GameRamClearEnd-GameRamStart
    inx
    cpx #GameRamClearEnd
    bne @b
    sep #$10
    .i8
    ; runs on into ClearScreenState

; ClearScreenState (0046:3A0): the display off at a vertical blank, four frames before it comes back, no raster
; effect, timing 0, the scroll and band state zero, CR's high byte zero, and the 64 x 64 BAT filled with tile
; $0110, palette 0. Exit: A 2, X 0, Y $FF, N 1, Z 0.
.a8
.i8
Native_ClearScreenState:
    jsr Native_WaitVblankDisplayOff
    lda #$04
    sta z:zDisplayDelay
    stz z:zRasterEffect
    stz z:zVideoMode
    rep #$10
    .i16
    ldx #ScrollXFrac
@c:
    stz a:$0000,x               ; tai KernelZeros,ScrollXFrac,ScrollStateClearEnd-ScrollXFrac
    inx
    cpx #ScrollStateClearEnd
    bne @c
    sep #$10
    .i8
    jsr Native_ClearVdcControlHigh
    jsr R_SelectVramWriteAddress__6Axxxxxx
    jsr R_SelectVramData__6Axxxxxx
    rep #$30
    .a16
    .i16
    lda #$0010                  ; the BAT's clear entry $0110 as the SNES's: tile $110 - $100, palette 0
    ldx #$0000
@fill:
    sta f:MapBuf,x
    sta f:MapCol,x              ; and its column copy (map.s)
    inx
    inx
    cpx #$2000
    bne @fill
    lda #$0110
    ldx #$0000
@bat:
    sta f:BatWords,x            ; the front end's BAT reads' copy (menu.s, map.s NativeMapRebuild), until it is ported
    inx
    inx
    cpx #$2000
    bne @bat
    sep #$30
    .a8
    .i8
    lda #$FF
    sta f:VMapDirty
    sta f:VMapDirty+1
    sta f:VMapDirty+2
    sta f:VMapDirty+3
    sta f:VMapDirty+4
    sta f:VMapDirty+5
    sta f:VMapDirty+6
    sta f:VMapDirty+7
    ldx #$07
:   sta f:VMapCols,x
    dex
    bpl :-
    lda #$02
    ldx #$00
    ldy #$FF                    ; N 1, Z 0
    rts

; A (16-bit): a BAT entry (tile in bits 0-11, palette in 12-15) -> the SNES's BG1 entry (tile 0-9, palette 10-12).
; 16-bit A and X; X kept.
.a8
.i8
NativeBatEntry:
    .a16
    .i16
    pha
    and #$0FFF
    sec
    sbc #$0100
    and #$03FF
    sta f:NativeScratch+2
    pla
    xba
    lsr a
    lsr a
    and #$001C                  ; palette AND 7, at bits 10-12 of the entry's high byte
    xba
    ora f:NativeScratch+2
    rts

; A (16-bit) a PC Engine colour, X (16-bit) its index (0-$1FF): into CgBuf; a background colour that changes marks
; its palette's bit in VCgDirty (bit p: CGRAM colours 16p-16p+15). 16-bit A and X; A and X kept.
.a8
.i8
NativeColour:
    .a16
    .i16
    pha
    phx
.ifdef DIAG
    pha                         ; diagnosis: each PC Engine colour's writes counted, its last value and the frame
    txa                         ; (ColourLog: 512 x 8 at $42:8000; nlook-style dumps read it)
    asl a
    asl a
    asl a
    tax
    lda f:ColourLog,x
    inc a
    sta f:ColourLog,x
    lda 1,s
    sta f:ColourLog+2,x
    lda f:SaFrames
    sta f:ColourLog+4,x
    lda 3,s
    tax
    pla
.endif
    sta f:NativeScratch+4       ; GRB
    ; the CGRAM byte offset: 2 x (palette AND 7) x 16 + colour, + $100 for sprites
    txa
    and #$000F
    sta f:NativeScratch+6
    txa
    and #$0070
    ora f:NativeScratch+6
    sta f:NativeScratch+6
    txa
    and #$0100
    lsr a                       ; sprites: CGRAM $80 on
    ora f:NativeScratch+6
    asl a
    tax
    ; blue: bits 0-2 -> 10-14
    lda f:NativeScratch+4
    and #$0007
    jsr Five
    xba
    asl a
    asl a                       ; << 10
    sta f:NativeScratch+8
    ; red: bits 3-5 -> 0-4
    lda f:NativeScratch+4
    lsr a
    lsr a
    lsr a
    and #$0007
    jsr Five
    ora f:NativeScratch+8
    sta f:NativeScratch+8
    ; green: bits 6-8 -> 5-9
    lda f:NativeScratch+4
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$0007
    jsr Five
    asl a
    asl a
    asl a
    asl a
    asl a
    ora f:NativeScratch+8
    pha
    txa
    cmp #$0100                  ; CgBuf's byte offset: sprites from $100
    bcs @spr
    lda 3,s                     ; a background colour: into the shadow of all sixteen PC Engine palettes (as the
    asl a                       ; SNES's colours; NativeColourRead reads them back), and palettes 0-7 into the SNES's
    tax                         ; 0-7. The palette plan for stage 0: its BAT uses palettes 0-2 only (the census, every
    lda 1,s                     ; frame of the prologue), and the stage loads all sixteen (8-10 as zeros), so 8-15
    sta f:BgPalShadow,x         ; are not shown (with "AND 7" they wrote over 0-7: the ground band went black)
    lda 3,s
    and #$0080
    bne :+
    lda 3,s
    and #$007F
    asl a
    tax
    lda 1,s
    cmp f:CgBuf,x
    beq :+                      ; the same colour: its palette not marked
    sta f:CgBuf,x
    txa                         ; the palette changed: its bit in VCgDirty (ANALYSIS-STAGE0.md 3.13)
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a                       ; byte offset / 32: the palette (0-7)
    tax
    sep #$20
    .a8
    lda f:Bit8T,x
    ora f:VCgDirty
    sta f:VCgDirty
    rep #$20
    .a16
:   pla
    plx
    pla
    rts
@spr:
    ; a sprite colour: into the PC Engine palette's shadow, and into the SNES palette it has this frame if any
    ; (sprites.s gives the PC Engine's sixteen sprite palettes the SNES's eight as they are used)
    lda 3,s                     ; the colour's index, $100-$1FF
    and #$00FF
    asl a
    tax
    lda 1,s
    sta f:SprPalShadow,x
    lda 3,s
    lsr a
    lsr a
    lsr a
    lsr a
    and #$000F
    tax
    lda f:PalSlotOf,x
    and #$00FF
    cmp #$0008
    bcs :+
    asl a
    asl a
    asl a
    asl a
    asl a                       ; 32 x the SNES palette
    sta f:NativeScratch+10
    lda 3,s
    and #$000F
    asl a
    ora f:NativeScratch+10
    ora #$0100
    tax
    lda 1,s
    sta f:CgBuf,x               ; (the sprites' colours go with their table, objsprites.s Finish: no BG bit)
:   pla
    plx
    pla
    rts

Bit8T:
    .byte $01, $02, $04, $08, $10, $20, $40, $80

; a three-bit value v (16-bit A) -> five bits: (v << 2) | (v >> 1)
.a8
.i8
Five:
    .a16
    pha
    lsr a
    sta f:NativeScratch+10
    pla
    asl a
    asl a
    ora f:NativeScratch+10
    rts
