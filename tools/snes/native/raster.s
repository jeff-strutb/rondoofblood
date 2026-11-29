; raster.s -- the raster effects, native (PLAN.md 5.1.4 and 5.4). Written from raster.c / asm/rondo/system/raster.s.
;
; On the PC Engine the frame interrupt sets the first compare line and each raster interrupt runs one step of the
; frame's effect: it writes a band's scroll (BXR, BYR), sometimes the VDC's control (CR) or sprite palette 0's
; colours, and the next compare line. Here the SA-1 runs the effect's steps for the whole frame at once
; (NativeRasterFrame, called by the frame interrupt after band 0 and CR, where the original's raster interrupts
; follow), makes every RAM write each step makes, and records what each step shows as HDMA tables: BG1's scroll by
; line (RasterTable), TM by line (RasterTm), and the line sprite palette 0 is flattened from (RasterPal). The S-CPU
; latches them with the frame's other buffers and runs them on HDMA channels (RasterVblank, RasterEveryVblank).
;
; What a step shows, and from which line (measured against Beetle PCE, the core's own VDC; PLAN.md 5.4): a step run at
; line L (its compare value R, L = R - $40) writes during line L, so its scroll and control take effect from line L + 1,
; and the first line after a BYR write shows row BYR + 1: line n >= L + 1 shows row BYR + (n - L), X BXR. On the SNES,
; line s shows row VOFS + s, so a band is BG1VOFS = BYR - L. A step's next compare line fires if it is past the
; current line and no later than line 225 (the compare at 225 comes before the vertical blank's interrupt). The SNES
; shows the PC Engine's lines 1-224 as its lines 1-224 (BG1VOFS = BYR for band 0, as frame.s already has it).

.p816
.smart -
.include "native.inc"
.include "ram.inc"

.export NativeRasterFrame, RasterVblank, RasterEveryVblank

; ---- the SA-1's work bytes (bank $40, in RasterPal's 128 bytes: +0 the flatten line, the rest the builder's)
RW      = .loword(RasterPal)
RFlat   = RW + $00              ; 16: the first SNES line sprite palette 0 is flat on ($FFFF none)
RLine   = RW + $40              ; 16: the line the step runs at
RNext   = RW + $42              ; 16: the compare value the step writes ($FFFF: none)
RCurH   = RW + $44              ; 16: the scroll band being drawn: BG1HOFS
RCurV   = RW + $46              ; 16: BG1VOFS
RSDone  = RW + $48              ; 16: SNES lines the scroll table covers so far
RTo     = RW + $4A              ; 16
RCnt    = RW + $4C              ; 16
RNewH   = RW + $4E              ; 16
RNewV   = RW + $50              ; 16
RTDone  = RW + $52              ; 16: lines the TM table covers so far
RLen    = RW + $02              ; 16: the scroll table's bytes, its end included (the S-CPU copies them)
RSPtr   = RW + $5E              ; 16: the scroll table's next byte
RTPtr   = RW + $55              ; the TM table's next byte
RTmCur  = RW + $56              ; TM of the band being drawn
RTmNew  = RW + $57
RBits   = RW + $58              ; VRaster's bits
RIdx    = RW + $59              ; the effect doubled
RTmp    = RW + $5A              ; 16
RCol    = RW + $5C              ; 16
RT_SIZE = 1024
RTm     = .loword(RasterTm)     ; 128

COLOUR_FLAT_LO = $00            ; the PC Engine's $007 (blue 7) as the SNES's: blue 31
COLOUR_FLAT_HI = $7C

.segment "GAME"

; ------------------------------------------------------------------------------------------- helpers (A8 X8 Y8)

; The working band's X from band b.
.macro WXF b
    lda a:ScrollBgxLo+b
    sta a:ScrollBgxLo+8
    lda a:ScrollBgxHi+b
    sta a:ScrollBgxHi+8
.endmacro
; The working band's Y, low then high.
.macro WYSET lo, hi
    lda #lo
    sta a:ScrollBgyLo+8
    lda #hi
    sta a:ScrollBgyHi+8
.endmacro
; The working band's Y is band b's plus a byte (work_y_from_plus).
.macro WYPLUS b, add
    lda a:ScrollBgyLo+b
    clc
    adc #add
    sta a:ScrollBgyLo+8
    lda #$00
    adc a:ScrollBgyHi+b
    sta a:ScrollBgyHi+8
.endmacro
; RasterBandThenLine: band b's scroll, the step counted, compare value r (high byte 0).
.macro BTL b, r
    ldx #b
    lda #r
    jmp BandThenLine
.endmacro
; The middle steps of the many-band effects (band_table_step): a band by step, Y plus a byte by step, the next line
; by step plus $40.
.macro TSTEP bands, yadds, lines
    ldy a:RasterStep
    ldx a:bands,y
    jsr WorkXFromX
    lda a:ScrollBgyLo,x
    clc
    adc a:yadds,y
    sta a:ScrollBgyLo+8
    lda #$00
    adc a:ScrollBgyHi,x
    sta a:ScrollBgyHi+8
    ldx #$08
    jsr ScrollEv
    inc a:RasterStep
    lda a:lines,y
    jmp NextPlus40
.endmacro
; The same with Y plus a word (band_table_step_word): the words by step doubled in a byte, the line by that over two.
.macro WSTEP bands, yadds, lines
    ldy a:RasterStep
    ldx a:bands,y
    jsr WorkXFromX
    tya
    asl a
    tay
    lda a:ScrollBgyLo,x
    clc
    adc a:yadds,y
    sta a:ScrollBgyLo+8
    lda a:ScrollBgyHi,x
    adc a:yadds+1,y
    sta a:ScrollBgyHi+8
    ldx #$08
    jsr ScrollEv
    inc a:RasterStep
    tya
    lsr a
    tay
    lda a:lines,y
    jmp NextPlus40
.endmacro

.a8
.i8
WorkXFromX:
    lda a:ScrollBgxLo,x
    sta a:ScrollBgxLo+8
    lda a:ScrollBgxHi,x
    sta a:ScrollBgxHi+8
    rts

; RasterBandThenLine (0045:0F0): X band, A the compare value.
.a8
.i8
BandThenLine:
    pha
    jsr ScrollEv
    pla
    inc a:RasterStep
.a8
.i8
NextRaw:                        ; the compare value A, high byte 0 (st2 #0)
    sta a:RNext
    stz a:RNext+1
    rts
; RasterSetNextLine (0045:0ED): the step counted, compare value A.
.a8
.i8
SetNextLine:
    inc a:RasterStep
    bra NextRaw
; the compare value A + $40, the carry into its high byte (line_word_of)
.a8
.i8
NextPlus40:
    clc
    adc #$40
    sta a:RNext
    lda #$00
    adc #$00
    sta a:RNext+1
    rts
; the compare value A + $40 in a byte, high byte 0 (line_byte_tail)
.a8
.i8
NextByteTail:
    clc
    adc #$40
    bra NextRaw

; The sprites off (CR bit 6 clear; raster.c's "background off") or on below the line, from zVdcCrLo.
.a8
.i8
CrOff:
    lda z:zVdcCrLo
    and #$BF
    jmp CrEv
.a8
.i8
CrOn:
    lda z:zVdcCrLo
    ora #$40
    jmp CrEv

; ------------------------------------------------------------------------------------------- the tables

; TM for a CR byte A: VTm with BG1 (CR bit 7) and OBJ (bit 6) as CR has them. Into RTmNew. X, Y kept.
.a8
.i8
TmOfCr:
    pha
    lda f:VTm
    and #$EE
    sta a:RTmNew
    pla
    pha
    bpl :+
    lda a:RTmNew
    ora #$01
    sta a:RTmNew
:   pla
    and #$40
    beq :+
    lda a:RTmNew
    ora #$10
    sta a:RTmNew
:   rts

; A step's WriteBandScroll of band X: the band's scroll from line RLine + 1. X, Y kept.
.a8
.i8
ScrollEv:
    phx
    phy
    lda a:ScrollBgxLo,x
    sta a:RNewH
    lda a:ScrollBgxHi,x
    sta a:RNewH+1
    lda a:ScrollBgyLo,x
    sta a:RNewV
    lda a:ScrollBgyHi,x
    sta a:RNewV+1
    rep #$20
    .a16
    lda a:RLine
    cmp #224
    bcs @out                    ; from line 225 on: not shown
    jsr ScrollCloseTo           ; the band before it ends at line RLine
    lda a:RNewH
    sta a:RCurH
    lda a:RNewV
    sec
    sbc a:RLine
    sta a:RCurV                 ; line n shows row BYR + n - L
@out:
    sep #$20
    .a8
    ply
    plx
    rts

; The scroll table's entries for lines RSDone + 1 to A (16-bit) with the band being drawn. A16; Y used.
.a16
.i8
ScrollCloseTo:
    sta a:RTo
@loop:
    lda a:RTo
    sec
    sbc a:RSDone
    beq @done
    bcc @done
    cmp #128
    bcc :+
    lda #127
:   sta a:RCnt
    clc
    adc a:RSDone
    sta a:RSDone
    sep #$20
    .a8
    rep #$10
    .i16
    ldx a:RSPtr
    cpx #RT_SIZE-6
    bcc :+
    jsl NativeTrap              ; more bands than the table holds
    .word $FFD1
:   lda a:RCnt
    sta f:RasterTableBig,x
    inx
    lda a:RCurH
    sta f:RasterTableBig,x
    inx
    lda a:RCurH+1
    sta f:RasterTableBig,x
    inx
    lda a:RCurV
    sta f:RasterTableBig,x
    inx
    lda a:RCurV+1
    sta f:RasterTableBig,x
    inx
    stx a:RSPtr
    sep #$10
    .i8
    rep #$20
    .a16
    bra @loop
@done:
    rts

; A step's write of the VDC's control A: TM from line RLine + 1. X, Y kept.
.a8
.i8
CrEv:
    jsr TmOfCr
    phy
    rep #$20
    .a16
    lda a:RLine
    cmp #224
    bcs @out
    jsr TmCloseTo
    sep #$20
    .a8
    lda a:RTmNew
    sta a:RTmCur
    lda a:RBits
    ora #$02
    sta a:RBits
@out:
    sep #$20
    .a8
    ply
    rts

.a16
.i8
TmCloseTo:
    sta a:RTo
@loop:
    lda a:RTo
    sec
    sbc a:RTDone
    beq @done
    bcc @done
    cmp #128
    bcc :+
    lda #127
:   sta a:RCnt
    clc
    adc a:RTDone
    sta a:RTDone
    sep #$20
    .a8
    ldy a:RTPtr
    lda a:RCnt
    sta a:RTm,y
    iny
    lda a:RTmCur
    sta a:RTm,y
    iny
    sty a:RTPtr
    rep #$20
    .a16
    bra @loop
@done:
    rts

; ------------------------------------------------------------------------------------------- the frame

; NativeRasterFrame: the frame's raster effect, all its steps, from the first compare line (RasterLine) as the frame
; interrupt left it, with RasterStep zero. Entry and exit: A, X, Y 8-bit, D 0, the data bank $40.
.a8
.i8
NativeRasterFrame:
    php
    rep #$20
    .a16
    stz a:RSDone
    stz a:RTDone
    lda #$FFFF
    sta a:RFlat
    sep #$20
    .a8
    stz a:RSPtr
    stz a:RSPtr+1
    stz a:RTPtr
    lda #$01
    sta a:RBits
    lda a:ScrollBgxLo           ; band 0, as the frame interrupt wrote it (line 0's row BYR)
    sta a:RCurH
    lda a:ScrollBgxHi
    sta a:RCurH+1
    lda a:ScrollBgyLo
    sta a:RCurV
    lda a:ScrollBgyHi
    sta a:RCurV+1
    lda a:VdcCrShadow
    jsr TmOfCr
    lda a:RTmNew
    sta a:RTmCur
    lda a:RasterEffectNow       ; the handler: the effect doubled in a byte ($80-$FF read $00-$7F's)
    asl a
    cmp #64
    bcc :+
    jsl NativeTrap              ; effects 32-127: the original jumps through the code after its table
    .word $FFD0
:   sta a:RIdx
    lda a:RasterLine            ; the first compare: RasterLine + $40, so its line is RasterLine
    sta a:RLine
    stz a:RLine+1
@step:
    rep #$20
    .a16
    lda a:RLine
    cmp #226
    bcs @end
    lda #$FFFF
    sta a:RNext
    sep #$20
    .a8
    ldx a:RIdx
    jsr Dispatch
    rep #$20
    .a16
    lda a:RNext
    cmp #$FFFF
    beq @end
    and #$03FF                  ; RCR is ten bits; it matches the line counter at RCR - $40
    sec
    sbc #$0040
    bmi @end
    cmp a:RLine
    beq @end
    bcc @end                    ; at or above the line it was set on: not this frame
    sta a:RLine
    bra @step
@end:
    .a16
    lda #224
    jsr ScrollCloseTo
    sep #$20
    .a8
    rep #$10
    .i16
    ldx a:RSPtr
    lda #$00
    sta f:RasterTableBig,x
    inx
    stx a:RLen
    sep #$10
    .i8
    lda a:RBits
    and #$02
    beq :+
    rep #$20
    .a16
    lda #224
    jsr TmCloseTo
    sep #$20
    .a8
    ldy a:RTPtr
    lda #$00
    sta a:RTm,y
:   lda a:RBits
    sta f:VRaster
    plp
    rts

.a8
.i8
Dispatch:
    jmp (Handlers,x)

Handlers:
    .addr RasterDone, RasterEndBand1, Effect2, Effect3, Effect4, Effect5, Effect6, Effect7
    .addr Effect8, Effect9, Effect10, Effect11, Effect12, Effect13, Effect14, Effect15
    .addr Effect16, Effect17, Effect18, Effect19, Effect20, Effect21, Effect22, Effect23
    .addr Effect24, Effect25, Effect26, Effect27, Effect28, Effect29, Effect30, Effect31

; ------------------------------------------------------------------------------------------- the effects

.a8
.i8
RasterDone:
    rts

.a8
.i8
RasterEndBand1:
    ldx #$01
    jmp ScrollEv

.a8
.i8
EndWork:                        ; RasterEndWorkBand
    ldx #$08
    jmp ScrollEv

; 2: band 1 to line $BF (compare $BF: line $7F), then band 0's X, its Y high, Y low $7F.
.a8
.i8
Effect2:
    lda a:RasterStep
    bne :+
    BTL 1, $BF
:   WXF 0
    lda a:ScrollBgyHi
    sta a:ScrollBgyHi+8
    lda #$7F
    sta a:ScrollBgyLo+8
    jmp EndWork

; 3: the first split from band 3's Y over two.
.a8
.i8
Effect3:
    lda a:RasterStep
    bne @s1
    lda a:ScrollBgyLo+3
    lsr a
    sta a:ScrollBgyLo+8
    lda #$AF
    sec
    sbc a:ScrollBgyLo+8
    ldx #$01
    jmp BandThenLine
@s1:
    cmp #$01
    bne @s2
    WXF 2
    WYPLUS 2, $6F
    lda #$FF
    sec
    sbc a:ScrollBgyLo+3
    ldx #$08
    jmp BandThenLine
@s2:
    WXF 0
    lda #$BF
    sta a:ScrollBgyLo+8
    jmp EndWork

.a8
.i8
Effect4:
    WXF 0
    lda a:ScrollBgyLo+1
    sta a:ScrollBgyLo+8
    lda a:ScrollBgyHi+1
    sta a:ScrollBgyHi+8
    jmp EndWork

.a8
.i8
Effect5:
    lda a:RasterStep
    bne @s1
    BTL 1, $5F
@s1:
    cmp #$01
    bne @s2
    WXF 2
    WYPLUS 2, $1F
    BTL 8, $7F
@s2:
    cmp #$02
    bne @s3
    WXF 1
    WYPLUS 1, $3F
    BTL 8, $FF
@s3:
    WXF 0
    WYPLUS 0, $BF
    jmp EndWork

.a8
.i8
Effect6:
    lda a:RasterStep
    bne @s1
    BTL 4, $67
@s1:
    cmp #$06
    bne @mid
    WXF 1
    lda #$DB
    sta a:ScrollBgyLo+8
    jmp EndWork
@mid:
    TSTEP Effect6Bands, Effect6YAdds, Effect6Lines

.a8
.i8
Effect7:
    lda a:RasterStep
    bne @s1
    BTL 4, $67
@s1:
    cmp #$06
    bne @mid
    WXF 1
    WYSET $1B, $01
    jmp EndWork
@mid:
    WSTEP Effect6Bands, Effect7YAdds, Effect6Lines

; 8: band 5 a line further, two table steps, band 0 at Y $6F, the sprites off, the flatten, the colours back.
.a8
.i8
Effect8:
    lda a:RasterStep
    bne @s1
    inc a:ScrollBgyHi+5         ; RasterEffect8Step0
    ldx #$05
    jsr ScrollEv
    dec a:ScrollBgyHi+5
    lda #$5F
    jmp SetNextLine
@s1:
    cmp #$03
    bcs @s3
    WSTEP Effect8Bands, Effect8YAdds, Effect8Lines
@s3:
    bne @s4
    WXF 0                       ; RasterEffect8Step3
    WYSET $6F, $00
    BTL 8, $DF
@s4:
    cmp #$04
    bne @s5
    jsr CrOff                   ; RasterEffect8Step4
    lda #$E0
    jmp SetNextLine
@s5:
    cmp #$05
    bne @s6
    jmp Flatten
@s6:
    jmp Restore

.a8
.i8
Effect9:
    lda a:RasterStep
    bne @s1
    BTL 0, $7F
@s1:
    cmp #$01
    bne @s2
    WXF 1
    WYSET $3F, $01
    BTL 8, $BF
@s2:
    WXF 0
    WYSET $7F, $00
    jmp EndWork

.a8
.i8
Effect10:
    lda a:RasterStep
    bne @s1
    BTL 0, $9F
@s1:
    cmp #$01
    bne @s2
    WXF 1
    WYSET $5F, $01
    BTL 8, $DF
@s2:
    WXF 0
    WYSET $9F, $00
    jmp EndWork

.a8
.i8
Effect11:
    jmp CrOff

; 12 (stage 0, the prologue's ground band): band 2; three steps from the tables; band 5's X at Y $B8.
.a8
.i8
Effect12:
    lda a:RasterStep
    bne @s1
    BTL 2, $7F
@s1:
    cmp #$04
    bne @mid
    WXF 5
    lda #$B8
    sta a:ScrollBgyLo+8
    jmp EndWork
@mid:
    TSTEP Effect12Bands, Effect12YAdds, Effect12Lines

.a8
.i8
Effect13:
    lda a:RasterStep
    bne @s1
    inc a:ScrollBgyHi+4
    ldx #$04
    jsr ScrollEv
    dec a:ScrollBgyHi+4
    lda #$5F
    jmp SetNextLine
@s1:
    cmp #$05
    bne @mid
    WXF 0
    lda #$CF
    sta a:ScrollBgyLo+8
    ldx #$08
    jsr ScrollEv
    lda a:ScrollXLo+7
    beq :+
    jmp CrOff
:   rts
@mid:
    WSTEP Effect13Bands, Effect13YAdds, Effect13Lines

.a8
.i8
Effect14:
    lda a:RasterStep
    bne @s1
    BTL 4, $6F
@s1:
    cmp #$02
    bne @s3
    jmp Flatten
@s3:
    cmp #$03
    bne @other
    jmp Restore
@other:
    WXF 0
    lda a:ScrollBgyHi
    sta a:ScrollBgyHi+8
    lda #$2F
    sta a:ScrollBgyLo+8
    ldx #$08
    jsr ScrollEv
    inc a:RasterStep
    lda #$11
    sta a:RNext
    lda #$01
    sta a:RNext+1
    rts

; 15: the water wave: band 2 to the water line, twenty two-line steps from band 1 plus the wave, then band 0.
.a8
.i8
Effect15:
    lda a:RasterStep
    bne @s1
    lda #$CF
    sec
    sbc a:RasterWaterLine
    ldx #$02
    jmp BandThenLine
@s1:
    cmp #$15
    bcc @wave
    WXF 0
    WYSET $B7, $01
    jmp EndWork
@wave:
    dec a                       ; (step - 1) doubled, plus band 1's Y low, plus $8F; the carry of the last add
    asl a
    clc
    adc a:ScrollBgyLo+1
    clc
    adc #$8F
    sta a:ScrollBgyLo+8
    lda #$00
    adc a:ScrollBgyHi+1
    sta a:ScrollBgyHi+8
    lda z:zFrameTick
    jsr WaveIndex3
    tay
    lda a:WaterWave,y
    clc
    adc a:ScrollBgxLo+1
    sta a:ScrollBgxLo+8
    lda a:WaterWave+1,y
    adc a:ScrollBgxHi+1
    sta a:ScrollBgxHi+8
    ldx #$08
    jsr ScrollEv
    lda a:RasterStep
    asl a
    sta a:ScrollBgyLo+8
    lda #$CF
    sec
    sbc a:RasterWaterLine
    clc
    adc a:ScrollBgyLo+8
    sta a:RNext
    lda #$00
    adc #$00
    sta a:RNext+1
    inc a:RasterStep
    rts

; ((A >> 3) + RasterStep) AND 7, doubled (wave_index, shift 3)
.a8
.i8
WaveIndex3:
    lsr a
    lsr a
    lsr a
    clc
    adc a:RasterStep
    and #$07
    asl a
    rts

.a8
.i8
Effect16:
    lda a:RasterStep
    bne @s1
    BTL 5, $57
@s1:
    cmp #$05
    bne @mid
    WXF 1
    lda #$BF
    sta a:ScrollBgyLo+8
    jmp EndWork
@mid:
    TSTEP Effect16Bands, Effect16YAdds, Effect16Lines

.a8
.i8
Effect17:
    lda a:RasterStep
    bne @s1
    BTL 4, $67
@s1:
    cmp #$05
    bne @mid
    WXF 2
    lda #$D7
    sta a:ScrollBgyLo+8
    jmp EndWork
@mid:
    TSTEP Effect17Bands, Effect17YAdds, Effect17Lines

.a8
.i8
Effect18Work:
    lda a:ScrollBgxLo
    sta a:ScrollBgxLo+8
    lda #$01
    sta a:ScrollBgxHi+8
    lda #$68
    sta a:ScrollBgyLo+8
    lda #$01
    sta a:ScrollBgyHi+8
    rts

.a8
.i8
Effect18:
    lda a:RasterStep
    bne @s1
    jsr Effect18Work
    ldx #$08
    jsr ScrollEv
    inc a:RasterStep
    lda a:ScrollBgyLo+2
    jmp NextByteTail
@s1:
    cmp #$01
    bne @s2
    lda a:ScrollBgxLo
    sta a:ScrollBgxLo+1
    lda a:ScrollBgxHi
    sta a:ScrollBgxHi+1
    lda a:ScrollBgyLo
    clc
    adc a:ScrollBgyLo+2
    sta a:ScrollBgyLo+1
    lda #$00
    adc #$00
    sta a:ScrollBgyHi+1
    ldx #$01
    jsr ScrollEv
    inc a:RasterStep
    lda #$E0
    sec
    sbc a:ScrollBgyLo+2
    jmp NextPlus40
@s2:
    jsr Effect18Work
    jmp EndWork

.a8
.i8
Effect19:
    lda a:RasterStep
    bne @s1
    ldx #$00
    jsr ScrollEv
    jsr CrOff
    inc a:RasterStep
    lda a:ScrollBgyLo+5
    jmp NextByteTail
@s1:
    cmp #$01
    bne @s2
    ldx #$01
    jsr ScrollEv
    jsr CrOn
    inc a:RasterStep
    lda a:ScrollBgyLo+6
    jmp NextPlus40
@s2:
    lda a:ScrollBgyHi+6
    bne :+
    jsr CrOff
:   ldx #$02
    jmp ScrollEv

.a8
.i8
Effect20:
    lda a:RasterStep
    bne @s1
    ldx #$03
    jsr ScrollEv
    inc a:RasterStep
    lda a:ScrollBgyLo+5
    cmp #$60
    bcc :+
    lda #$5F
    jmp NextByteTail
:   inc a:RasterStep
    jmp NextByteTail
@s1:
    cmp #$01
    bne @s2
    ldx #$00
    jsr ScrollEv
    lda a:ScrollBgyLo+5
    cmp #$77
    bcc :+
    lda #$04
    sta a:RasterStep
    lda #$A7
    jmp NextByteTail
:   inc a:RasterStep
    lda a:ScrollBgyLo+5
    jmp NextByteTail
@s2:
    cmp #$02
    bne @s3
    ldx #$01
    jsr ScrollEv
    jsr CrOff
    inc a:RasterStep
    lda a:ScrollBgyLo+6
    cmp #$BF
    bne :+
    rts                         ; no compare written: the last one stands, already passed
:   cmp #$A7
    bcc :+
    inc a:RasterStep
:   jmp NextByteTail
@s3:
    cmp #$03
    bne @s4
    ldx #$06
    jsr ScrollEv
    jsr CrOn
    inc a:RasterStep
    lda a:ScrollBgyLo+6
    cmp #$A8
    bcs :+
    lda #$A7
:   jmp NextByteTail
@s4:
    jsr CrOn
    ldx #$04
    jmp ScrollEv

.a8
.i8
Effect21:
    lda a:RasterStep
    bne @s1
    BTL 2, $7F
@s1:
    cmp #$01
    bne @s2
    BTL 1, $87
@s2:
    cmp #$02
    bne @s3
    BTL 3, $FF
@s3:
    cmp #$03
    bne @s4
    WXF 0
    WYSET $BF, $00
    ldx #$08
    jsr ScrollEv
    inc a:RasterStep
    lda #$07
    sta a:RNext
    lda #$01
    sta a:RNext+1
    rts
@s4:
    lda z:zRasterStage
    cmp #$03
    bne :+
    jsr CrOff
:   WXF 0
    WYSET $C7, $00
    jmp EndWork

.a8
.i8
Effect22:
    lda a:RasterStep
    bne @s1
    WYSET $10, $01
    WXF 2
    BTL 8, $67
@s1:
    WXF 0
    lda #$27
    clc
    adc a:ScrollBgyLo
    sta a:ScrollBgyLo+8
    stz a:ScrollBgyHi+8
    jmp EndWork

; 23 and 29: a first compare, then the flatten, then the colours back.
.a8
.i8
Effect23:
    lda #$01
    bra FlattenAfterLine
.a8
.i8
Effect29:
    lda #$18
.a8
.i8
FlattenAfterLine:
    pha
    lda a:RasterStep
    bne @s1
    pla
    inc a:RasterStep
    sta a:RNext
    lda #$01
    sta a:RNext+1
    rts
@s1:
    pla
    lda a:RasterStep
    cmp #$01
    bne :+
    jmp Flatten
:   jmp Restore

.a8
.i8
Effect25:
    lda a:RasterStep
    bne :+
    jmp Flatten
:   jmp Restore

; 24: water under a line with the deep wave, sixteen steps; the next compare kept in band 2's X.
.a8
.i8
Effect24:
    lda a:RasterStep
    bne @s1
    lda #$FF
    sta a:ScrollBgxLo+2
    stz a:ScrollBgxHi+2
    BTL 0, $FF
@s1:
    cmp #$11
    bcc @wave
    jmp RasterEndBand1
@wave:
    dec a
    asl a
    clc
    adc a:ScrollBgyLo+1
    sta a:ScrollBgyLo+8
    stz a:ScrollBgyHi+8
    lda z:zWaveCounter
    jsr WaveIndex3
    tay
    lda a:DeepWave,y
    clc
    adc a:ScrollBgxLo+1
    sta a:ScrollBgxLo+8
    lda a:DeepWave+1,y
    adc a:ScrollBgxHi+1
    sta a:ScrollBgxHi+8
    ldx #$08
    jsr ScrollEv
    lda z:zWaveCounter          ; the beat: (((counter >> 3) + step) >> 3) AND 1
    lsr a
    lsr a
    lsr a
    clc
    adc a:RasterStep
    lsr a
    lsr a
    lsr a
    and #$01
    clc
    adc #$02
    clc
    adc a:ScrollBgxLo+2
    sta a:ScrollBgxLo+2
    sta a:RNext
    lda #$00
    adc a:ScrollBgxHi+2
    sta a:ScrollBgxHi+2
    sta a:RNext+1
    inc a:RasterStep
    rts

; 26 and 27: the marked bands (marked_band_step): A the step count's limit, X the shift.
.a8
.i8
Effect26:
    lda #$71
    ldx #$01
    bra MarkedStep
.a8
.i8
Effect27:
    lda #$1D
    ldx #$03
.a8
.i8
MarkedStep:
    sta a:RTmp
    stx a:RTmp+1
    lda a:RasterStep
    bne @s1
    BTL 0, $41
@s1:
    cmp a:RTmp
    bcc @band
    jmp RasterEndBand1
@band:
    dec a                       ; ((step - 1) << shift) + 1
    jsr ShiftByRTmp1
    inc a
    sta a:ScrollBgyLo+8
    ldy a:RasterStep
    lda a:RasterMarks,y
    bmi @wave
    stz a:ScrollBgxLo+8
    stz a:ScrollBgyHi+8
    lda #$01
    sta a:ScrollBgxHi+8
    bra @mark
@wave:
    lda #$01
    sta a:ScrollBgyHi+8
    lda z:zWaveCounter
    lsr a
    lsr a
    clc
    adc a:RasterStep
    and #$07
    asl a
    tax
    lda a:DeepWave,x
    sta a:ScrollBgxLo+8
    lda a:DeepWave+1,x
    sta a:ScrollBgxHi+8
@mark:
    lda a:RasterMarks,y
    and #$7F
    clc
    adc a:ScrollBgxLo+8
    sta a:ScrollBgxLo+8
    ldx #$08
    jsr ScrollEv
    lda a:RasterStep
    jsr ShiftByRTmp1
    clc
    adc #$41
    sta a:RNext
    lda #$00
    adc #$00
    sta a:RNext+1
    inc a:RasterStep
    rts

.a8
.i8
ShiftByRTmp1:
    ldx a:RTmp+1
:   asl a
    dex
    bne :-
    rts

; 28: two-line bands from line $A7, now and then shaken a pixel or two at random.
.a8
.i8
Effect28:
    lda a:RasterStep
    bne @s1
    BTL 3, $A7
@s1:
    cmp #$0C
    bcc @band
    WXF 0
    WYSET $7F, $00
    jmp EndWork
@band:
    asl a
    clc
    adc #$67
    sta a:ScrollBgyLo+8
    lda a:RasterStep
    cmp #$01
    bne :+
    dec a:ScrollBgyLo+8
    dec a:ScrollBgyLo+8
:   stz a:ScrollBgyHi+8
    WXF 3
    lda z:zFrameTick
    lsr a
    lsr a
    lsr a
    clc
    adc a:RasterStep
    lsr a
    and #$0F
    bne :+
    lda z:zRandom3
    and #$01
    inc a
    clc
    adc a:ScrollBgxLo+8
    sta a:ScrollBgxLo+8
    lda #$00
    adc a:ScrollBgxHi+8
    sta a:ScrollBgxHi+8
:   ldx #$08
    jsr ScrollEv
    lda a:RasterStep
    asl a
    clc
    adc #$A9
    sta a:RNext
    lda #$00
    adc #$00
    sta a:RNext+1
    inc a:RasterStep
    rts

.a8
.i8
Effect30:
    lda a:RasterStep
    bne @s1
    BTL 1, $8F
@s1:
    cmp #$04
    bne @mid
    WXF 0
    WYSET $AF, $00
    jmp EndWork
@mid:
    TSTEP Effect30Bands, Effect30YAdds, Effect30Lines

.a8
.i8
Effect31:
    lda a:RasterStep
    bne @s1
    jsr CrOff
    inc a:RasterStep
    lda #$57
    jmp NextRaw
@s1:
    cmp #$02
    bne @s2
    WXF 0
    WYSET $A7, $00
    jmp EndWork
@s2:
    jsr CrOn
    lda #$17
    sta a:ScrollBgyLo+1
    BTL 1, $E7

; ------------------------------------------------------------------------------------------- sprite colours

; The flatten (raster.c flatten_colours): colours $101-$10F (sprite palette 0's 1-15) kept in SavedColours as the
; VCE reads them back (colour $101 at index 15 down to $10F at index 1; the high byte's top seven bits read 1),
; all fifteen made $007, the control with the frame's flicker mask, compare $121 (line 225). Measured on Beetle (stage 9,
; effect 23): the writes land during line L + 1, which shows the low colours flat and the high not yet; line L + 2 is the
; first wholly flat line and the first with the flicker's control, so both are taken from L + 2.
.a8
.i8
Flatten:
    ldy #$0F
    rep #$30
    .a16
    .i16
    ldx #$0002                  ; colour 1's word in sprite palette 0's shadow
@save:
    lda f:SprPalShadow,x        ; the SNES colour (BGR555) back to the PC Engine's GRB333
    sta a:RCol
    and #$001C
    asl a
    sta a:RTmp
    lda a:RCol
    xba
    lsr a
    lsr a
    lsr a
    lsr a
    and #$0007
    ora a:RTmp
    sta a:RTmp
    lda a:RCol
    and #$0380
    lsr a
    ora a:RTmp
    sep #$20
    .a8
    sta a:SavedColoursLo,y
    xba
    and #$01
    ora #$FE
    sta a:SavedColoursHi,y
    rep #$20
    .a16
    inx
    inx
    dey
    bne @save
    sep #$30
    .a8
    .i8
    rep #$20
    .a16
    lda a:RFlat
    cmp #$FFFF
    bne :+
    lda a:RLine
    cmp #223
    bcs :+
    inc a
    inc a                       ; the first line wholly flat: L + 2 (measured, PLAN.md 5.4)
    sta a:RFlat
    sep #$20
    .a8
    lda a:RBits
    ora #$04
    sta a:RBits
:   sep #$20
    .a8
    lda z:zFrameCount
    and #$01
    tax
    lda z:zVdcCrLo
    and a:FlickerMasks,x
    inc a:RLine                 ; written after the fifteen colours: it shows from L + 2 (measured)
    jsr CrEv
    dec a:RLine
    inc a:RasterStep
    lda #$21
    sta a:RNext
    lda #$01
    sta a:RNext+1
    rts

; The colours put back (restore_saved_colours): the VCE only, at line 225 (no RAM written). On the SNES the
; S-CPU puts them back in the vertical blank (RasterEveryVblank).
.a8
.i8
Restore:
    rts

; ------------------------------------------------------------------------------------------- the S-CPU

; In the S-CPU's vertical blank, from work RAM. The tables in WRAM bank $7E: the scroll at $2000 (1,024), TM at $2400
; (128), the three palette channels' at $2500, $2540, $2580. HDMA channels: 5 BG1HOFS/BG1VOFS (mode 3), 6 TM
; (mode 0), 2-4 CGRAM (mode 3 to $2121: the address twice, a colour), one colour a line each.

.segment "SCPU"

HScroll = $7E2000
HTm     = $7E2400
HPal    = $7E2500

; RasterVblank (scpu.s, the FrameReady block, after the buffers moved): the finished frame's tables latched. The last
; flatten's colours first put back from the shown table's SprCg (what CGRAM holds for it).
; A 8-bit, X and Y 16-bit, the data bank $00.
.a8
.i16
RasterVblank:
    lda RLatch
    and #$04
    beq :+
    jsr PalFromSprCg            ; RSlot's colours 1-15 into RSave
    jsr PalRestore
:   lda f:$400000+RasterEffectNow
    bne :+
    jmp @off
:   lda $3000+VRaster
    bne :+
    jmp @off
:   sta RNew
    ldx #.loword(HScroll)       ; the scroll table to WRAM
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
    lda f:RasterPal+2           ; its length (NativeRasterFrame)
    and #$07FF
    tax
    sep #$20
    .a8
    stx $4305
    lda #$01
    sta $420B
    lda RNew
    and #$02
    beq :+
    ldx #.loword(HTm)
    stx $2181
    stz $2183
    ldx #.loword(RasterTm)
    stx $4302
    lda #^RasterTm
    sta $4304
    ldx #128
    stx $4305
    lda #$01
    sta $420B
:   lda RNew
    and #$04
    beq @prog
    jsr ShownPal0               ; the SNES palette PC Engine sprite palette 0 has in the table on screen
    cmp #$08
    bcs @noflat
    sta RSlot
    rep #$20
    .a16
    lda f:RasterPal             ; the first flat line
    sta RFirst
    sep #$20
    .a8
    jsr PalFromSprCg
    jsr BuildPal
    bra @prog
@noflat:
    lda RNew
    and #$FB
    sta RNew
@prog:
    lda #$03                    ; 5: BG1's scroll
    sta $4350
    lda #$0D
    sta $4351
    ldx #.loword(HScroll)
    stx $4352
    lda #^HScroll
    sta $4354
    stz $4360                   ; 6: TM
    lda #$2C
    sta $4361
    ldx #.loword(HTm)
    stx $4362
    lda #^HTm
    sta $4364
    ldx #$2103                  ; 2-4: CGRAM
    stx $4320
    stx $4330
    stx $4340
    ldx #.loword(HPal)
    stx $4322
    ldx #.loword(HPal)+$40
    stx $4332
    ldx #.loword(HPal)+$80
    stx $4342
    lda #^HPal
    sta $4324
    sta $4334
    sta $4344
    lda RNew
    sta RLatch
    stz RMask
    lsr a
    bcc :+
    lda #$20
    tsb RMask
:   lda RLatch
    and #$02
    beq :+
    lda #$40
    tsb RMask
:   lda RLatch
    and #$04
    beq :+
    lda #$1C
    tsb RMask
:   lda RMask
    sta $420C
    rts
@off:
    stz RLatch
    stz $420C
    rts

; RasterEveryVblank (scpu.s, every vertical blank): a latched flatten's fifteen colours put back before the next
; picture, also when the SA-1's frame was late (no FrameReady). A 8-bit, X and Y 16-bit.
.a8
.i16
RasterEveryVblank:
    lda RLatch
    and #$04
    beq :+
    jsr PalFromSprCg
    jsr PalRestore
:   rts

; A: the SNES palette of PC Engine sprite palette 0 in the sprite table on screen (TablePalOf of OamShownBuf; $FF
; none). A 8-bit, X 16-bit.
.a8
.i16
ShownPal0:
    rep #$20
    .a16
    lda $3000+OamShownBuf
    and #$0001
    asl a
    asl a
    asl a
    asl a
    tax
    sep #$20
    .a8
    lda f:TablePalOf,x
    rts

; RSave: RSlot's colours 1-15 from the sprite colours of the table on screen (SprCg + 256 OamShownBuf: what CGRAM
; holds for it), 30 bytes.
.a8
.i16
PalFromSprCg:
    rep #$20
    .a16
    lda RSlot
    and #$0007
    xba
    lsr a
    lsr a
    lsr a                       ; x 32
    ora #$0002                  ; colour 1
    sta RTmpS
    lda $3000+OamShownBuf
    and #$0001
    xba                         ; x 256
    ora RTmpS
    tax
    ldy #$0000
@c:
    lda f:SprCg,x
    sta RSave,y
    inx
    inx
    iny
    iny
    cpy #30
    bne @c
    sep #$20
    .a8
    rts

; CGRAM's RSlot colours 1-15 from RSave.
.a8
.i16
PalRestore:
    lda RSlot
    asl a
    asl a
    asl a
    asl a
    ora #$81                    ; 128 + 16 slot + 1
    sta $2121
    ldx #$0000
@c:
    lda RSave,x
    sta $2122
    inx
    cpx #30
    bne @c
    rts

; The three palette channels' tables: lines 1 to RFirst - 1 rewrite a colour as it is (nothing seen), then from
; line RFirst one colour a line each: channel j colours 1+j, 4+j, 7+j, 10+j, 13+j made the flat colour.
.a8
.i16
BuildPal:
    lda RSlot
    asl a
    asl a
    asl a
    asl a
    ora #$80
    sta RBase                   ; CGRAM word address of the slot's colour 0
    ldx #$0000                  ; the table's byte (WRAM $7E:2500 + $40 j)
    lda #$00
    sta RJ
@chan:
    rep #$20
    .a16
    lda RFirst
    dec a
    sta RLeft                   ; lines before the flat ones
    sep #$20
    .a8
@pre:
    rep #$20
    .a16
    lda RLeft
    beq @flat
    cmp #128
    bcc :+
    lda #127
:   sta RCnt2
    lda RLeft
    sec
    sbc RCnt2
    sta RLeft
    sep #$20
    .a8
    lda RCnt2
    sta f:HPal,x
    lda RJ                      ; colour 1 + j as it is
    inc a
    clc
    adc RBase
    sta f:HPal+1,x
    sta f:HPal+2,x
    phx
    lda RJ
    asl a
    rep #$20
    .a16
    and #$00FF
    tax
    lda RSave,x
    plx
    sta f:HPal+3,x
    sep #$20
    .a8
    inx
    inx
    inx
    inx
    inx
    bra @pre
@flat:
    .a16
    sep #$20
    .a8
    lda RJ
    inc a
    sta RC                      ; the colour
@f:
    lda #$01
    sta f:HPal,x
    lda RC
    clc
    adc RBase
    sta f:HPal+1,x
    sta f:HPal+2,x
    lda #COLOUR_FLAT_LO
    sta f:HPal+3,x
    lda #COLOUR_FLAT_HI
    sta f:HPal+4,x
    inx
    inx
    inx
    inx
    inx
    lda RC
    clc
    adc #$03
    sta RC
    cmp #$10
    bcc @f
    lda #$00
    sta f:HPal,x
    lda RJ
    inc a
    sta RJ
    cmp #$03
    beq @done
    rep #$20                    ; the next channel's table
    .a16
    lda RJ
    and #$00FF
    xba
    lsr a
    lsr a                       ; x $40
    tax
    sep #$20
    .a8
    jmp @chan
@done:
    rts

RLatch: .byte 0                 ; VRaster's bits as latched (the tables the HDMA channels run)
RNew:   .byte 0
RMask:  .byte 0
RSlot:  .word 0
RFirst: .word 0
RLeft:  .word 0
RCnt2:  .word 0
RBase:  .byte 0
RJ:     .byte 0
RC:     .byte 0
RSave:  .res 30
RTmpS:  .word 0
