; raster.s -- the raster bands, native (ANALYSIS-NATIVE.md 3, step 2): the game's raster effect hand-ported to write the
; SNES's BG1 scroll HDMA table directly, from raster.c / asm/rondo/system/raster.s.
;
; On the PC Engine the frame interrupt starts the effect (RasterStart copies the game's scroll into the frame's
; bands; the first compare line goes in) and each raster interrupt runs one step: a band's scroll (BXR, BYR) and the
; next compare line. Here the effect's steps run once, after the frame's logic (frame.s): each step's game RAM as the
; original's leaves it (RasterStep, the working band 8), and each band straight into the HDMA table, one entry a
; band: its line count, BG1HOFS, BG1VOFS. A band that starts after line L shows, on line n, row BYR + (n - L) at X
; BXR (measured against Beetle PCE, the core's own VDC); on the SNES line s shows row VOFS + s, so the band is
; BG1HOFS = BXR, BG1VOFS = BYR - L. The stage's BG1 map is 64 x 64 entries like its BAT, so no fold. The S-CPU
; copies the table to WRAM in the vertical blank and runs it on HDMA channel 5 (RasterVblank).
;
; The effects in this cart: 0 (no bands: frame.s's VBg1H/VBg1V) and $0C (stage 0's ground). Another stops (trap
; $FFD0) until its stage is ported.

.p816
.smart -
.include "native.inc"
.include "ram.inc"
.include "ovl.inc"

.export NativeRasterFrame, RasterVblank
.export Native_RasterStart, Native_CopyBands7Down, Native_CopyBands6Down, Native_CopyBands4Down
.export Native_CopyBands3Down, Native_CopyBandsYFrom3, Native_CopyBandsWaterDown, Native_CopyBand1
.export Native_CopyNoBands
.import NJ_RasterStartEntries

; ---- the SA-1's work bytes (bank $40, RasterPal's 128 bytes)
RW      = .loword(RasterPal)
RLen    = RW + $02              ; 16: the table's bytes, its end included (the S-CPU copies them)
RLineB  = RW + $04              ; the line the step runs at (the band before it ends there)
RStepI  = RW + $05              ; the step, 1 to 3
RNextL  = RW + $06              ; the step's next compare line
RPtr    = RW + $07              ; the table's next byte

.segment "GAME"
.a8
.i8

; ------------------------------------------------------------------------------------------- RasterStart

; RasterStart (0043:3FC): the frame's bands for its effect, copied from the game's scroll (RasterStartEntries by
; effect); then the copies, each running on into the next (0043:444-4E0), as the original's.
Native_RasterStart:
    lda a:RasterEffectNow
    asl a
    tax
    jmp (NJ_RasterStartEntries,x)
Native_CopyBands7Down:
    lda a:ScrollXLo+7
    sta a:ScrollBgxLo+7
Native_CopyBands6Down:
    lda a:ScrollXLo+6
    sta a:ScrollBgxLo+6
    lda a:ScrollXHi+6
    sta a:ScrollBgxHi+6
    lda a:ScrollYLo+6
    sta a:ScrollBgyLo+6
    lda a:ScrollYHi+6
    sta a:ScrollBgyHi+6
    lda a:ScrollXLo+5
    sta a:ScrollBgxLo+5
    lda a:ScrollXHi+5
    sta a:ScrollBgxHi+5
    lda a:ScrollYLo+5
    sta a:ScrollBgyLo+5
    lda a:ScrollYHi+5
    sta a:ScrollBgyHi+5
Native_CopyBands4Down:
    lda a:ScrollXLo+4
    sta a:ScrollBgxLo+4
    lda a:ScrollXHi+4
    sta a:ScrollBgxHi+4
    lda a:ScrollYLo+4
    sta a:ScrollBgyLo+4
    lda a:ScrollYHi+4
    sta a:ScrollBgyHi+4
Native_CopyBands3Down:
    lda a:ScrollXLo+3
    sta a:ScrollBgxLo+3
    lda a:ScrollXHi+3
    sta a:ScrollBgxHi+3
Native_CopyBandsYFrom3:
    lda a:ScrollYLo+3
    sta a:ScrollBgyLo+3
    lda a:ScrollYHi+3
    sta a:ScrollBgyHi+3
Native_CopyBandsWaterDown:
    lda a:RasterWaterWanted
    sta a:RasterWaterLine
    lda a:ScrollXLo+2
    sta a:ScrollBgxLo+2
    lda a:ScrollXHi+2
    sta a:ScrollBgxHi+2
    lda a:ScrollYLo+2
    sta a:ScrollBgyLo+2
    lda a:ScrollYHi+2
    sta a:ScrollBgyHi+2
Native_CopyBand1:
    lda a:ScrollXLo+1
    sta a:ScrollBgxLo+1
    lda a:ScrollXHi+1
    sta a:ScrollBgxHi+1
    lda a:ScrollYLo+1
    sta a:ScrollBgyLo+1
    lda a:ScrollYHi+1
    sta a:ScrollBgyHi+1
Native_CopyNoBands:
    rts

; ------------------------------------------------------------------------------------------- the frame's bands

; NativeRasterFrame: the frame's effect, all its steps (frame.s calls it for a non-zero effect, after the frame's
; logic; LateFrame again when that logic ran past a vertical blank). Entry and exit: A, X, Y 8-bit, D 0, the data
; bank $40.
NativeRasterFrame:
    php
    lda a:RasterEffectNow
    cmp #$0C
    beq Effect12
    jsl NativeTrap              ; an effect not yet ported (its stage's)
    .word $FFD0

; Effect $0C (RasterEffect12, 0044:0CE): from the first compare line (RasterLine), band 2 to line 63; three steps
; from the effect's tables (Effect12Bands, Effect12YAdds, Effect12Lines: the band, its Y added, the next line): bands
; 3, 4 and 1 to lines 79, 127 and 183; then band 5's X at Y low $B8 to the screen's end (line 224).
Effect12:
    ldx #$00
    stx a:RPtr
    stz a:RasterStep
    lda a:RasterLine
    cmp #63
    bcc :+
    jsl NativeTrap              ; a first line at or past step 0's next line: the steps run otherwise
    .word $FFD4
:   lda a:RasterLine
    beq :+
    ldy #$00                    ; lines 1 to RasterLine: band 0, as the frame interrupt wrote it (from line 0)
    stz a:RLineB
    jsr Entry
:   lda a:RasterLine
    sta a:RLineB
    ; step 0 (at RasterLine): band 2; the next line $7F - $40
    lda #63
    sec
    sbc a:RLineB
    ldy #$02
    jsr Entry
    inc a:RasterStep
    lda #63
    sta a:RLineB
    ; steps 1-3: the working band 8, band Effect12Bands[step] with Effect12YAdds[step] added to its Y
    ldy #$01
@mid:
    sty a:RStepI
    tyx
    lda f:0+PCE($69, $4931),x   ; Effect12Bands
    tay
    lda a:ScrollBgxLo,y
    sta a:ScrollBgxLo+8
    lda a:ScrollBgxHi,y
    sta a:ScrollBgxHi+8
    lda a:ScrollBgyLo,y
    clc
    adc f:0+PCE($69, $4934),x   ; Effect12YAdds
    sta a:ScrollBgyLo+8
    lda #$00                    ; CLA (C kept for the ADC)
    adc a:ScrollBgyHi,y
    sta a:ScrollBgyHi+8
    lda f:0+PCE($69, $4935),x   ; Effect12Lines: the next compare line, less $40
    sta a:RNextL
    sec
    sbc a:RLineB
    beq @bad
    bcc @bad
    ldy #$08
    jsr Entry
    inc a:RasterStep
    lda a:RNextL
    sta a:RLineB
    ldy a:RStepI
    iny
    cpy #$04
    bne @mid
    ; step 4: band 5's X, Y low $B8 (its high byte the last step's), to the end
    lda a:ScrollBgxLo+5
    sta a:ScrollBgxLo+8
    lda a:ScrollBgxHi+5
    sta a:ScrollBgxHi+8
    lda #$B8
    sta a:ScrollBgyLo+8
    lda #224
    sec
    sbc a:RLineB
    beq @bad
    bcc @bad
    ldy #$08
    jsr Entry
    ldx a:RPtr
    lda #$00                    ; the table's end
    sta f:RasterTableBig,x
    inx
    stx a:RLen
    stz a:RLen+1
    lda #$01
    sta f:VRaster
    plp
    rts
@bad:
    jsl NativeTrap              ; a step's line at or before the last: the steps run otherwise
    .word $FFD4

; The table's next entry: A the lines, band Y from line RLineB + 1 (BG1HOFS its X, BG1VOFS its Y less RLineB). A count
; of 128 or more would be HDMA's repeat mode: none here (the lines are at most 63 apart). X, A used.
Entry:
    cmp #$80
    bcc :+
    jsl NativeTrap
    .word $FFD1
:   ldx a:RPtr
    sta f:RasterTableBig,x
    inx
    lda a:ScrollBgxLo,y
    sta f:RasterTableBig,x
    inx
    lda a:ScrollBgxHi,y
    sta f:RasterTableBig,x
    inx
    lda a:ScrollBgyLo,y
    sec
    sbc a:RLineB
    sta f:RasterTableBig,x
    inx
    lda a:ScrollBgyHi,y
    sbc #$00
    sta f:RasterTableBig,x
    inx
    stx a:RPtr
    rts

; ------------------------------------------------------------------------------------------- the S-CPU's part

.segment "SCPU"

HScroll = $7E2000

; RasterVblank (scpu.s, the FrameReady block, after the buffers moved): the finished frame's table to WRAM and HDMA
; channel 5 on it (BG1HOFS, BG1VOFS: two registers, each written twice), with channel 7 (OBSEL, scpu.s SprHdma).
; A 8-bit, X and Y 16-bit, the data bank $00.
.a8
.i16
RasterVblank:
    lda f:$400000+RasterEffectNow
    beq @off
    lda $3000+VRaster
    beq @off
    ldx #.loword(HScroll)       ; the table to WRAM, its length
    stx $2181
    stz $2183
    ldx #$8000                  ; A to B, one register: $2180
    stx $4300
    ldx #.loword(RasterTableBig)
    stx $4302
    lda #^RasterTableBig
    sta $4304
    rep #$20
    .a16
    lda f:RasterPal+2
    and #$07FF
    tax
    sep #$20
    .a8
    stx $4305
    lda #$01
    sta $420B
    lda #$03                    ; 5: BG1's scroll
    sta $4350
    lda #$0D
    sta $4351
    ldx #.loword(HScroll)
    stx $4352
    lda #^HScroll
    sta $4354
    lda #$A0                    ; channels 5 and 7
    sta $420C
    rts
@off:
    lda #$80                    ; channel 7 alone
    sta $420C
    rts
