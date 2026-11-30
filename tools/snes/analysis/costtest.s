; costtest.s -- the SNES costs the stage 0 analysis needs, measured on bsnes (ANALYSIS-STAGE0.md, costs.py reads the
; results at $7E:2000 on). Time by the PPU's H/V counters: latched ($2137), H in dots (4 master clocks each but two
; of 6 a line), V in lines of 1,364 master clocks. Each result: V then H at the start, V then H at the end (words).
;   R+$00  one 8 KB DMA ROM -> VRAM, forced blank
;   R+$10  64 DMA starts of 64 bytes, each a full set-up (source, bank, size, VRAM address, start)
;   R+$20  64 DMA starts of 64 bytes, only the size and the start written again (the rest kept)
;   R+$30  64 DMA starts of 1 byte, a full set-up
;   R+$40  the latch's own cost (two latches back to back)
;   R+$50  the vertical blank: the NMI handler's first instruction (V, H), the vblank flag clearing (V, H)
;   R+$60  the active display's loop count with 0, 1, 2, 4, 8 HDMA channels on (words, from line 0 to vblank)
;   R+$70  64 halves (64 bytes each) through the tightened ring loop (entries in work RAM, 8 bytes each: source 3,
;          unused, VRAM word 2, bytes 2; D on $4300; one 16-bit store starting the DMA and rewriting HDMAEN)
;   R+$80  64 halves chained, four a start (channels 0/2/4/6 the VRAM word to $2116, 1/3/5/7 the 64 bytes to $2118),
;          the list channel-major so each channel's source steps on by itself: only the sizes written again
;   R+$90  the same with each half's source and bank written again from a list (sources anywhere)
;   R+$A0  the cart's chained routine (ChainVb) on a list of 66 halves; R+$B0 on 34: set-up from the latch, the
;          channels' set-up, a cost check against the line budget each start of four, a partial last start
;   R+$C0  the cart's form (ChainVb3) on 66 halves; R+$D0 on 33: three halves a start on channels 0-5 (channel 7 is the
;          band line's HDMA), their modes, targets, banks and sizes' high bytes set once (at boot); each vertical blank
;          the latch and budget, the six sources from the list's header, then the starts
;   R+$E0  the same with each data channel's size read from the list per start (runs of any length; here all 64)
;   R+$F0  two halves a start (channels 0-3: 5 and 6 carry the raster's HDMA, 7 the band line's), sizes from the list,
;          channels 0-1's modes and targets set again each vertical blank (channel 0 is the other DMAs'); 66 halves;
;          R+$100 on 34
;   R+$110 the same tightened (the list read with the data bank on it, no index arithmetic); R+$120 on 34
.p816
.smart

R = $1000                       ; results (work RAM: bank $7E, $1000 on)

.segment "CODE"
Reset:
    sei
    clc
    xce
    rep #$38
    ldx #$1FFF
    txs
    lda #$0000
    tcd
    sep #$20
    .a8
    .i16
    pha
    plb
    lda #$80
    sta $2100                   ; forced blank
    stz $4200
    lda #$01
    sta $420D                   ; FastROM: banks $80-$FF at 6 clocks a byte, as the cart's vertical blank runs
    jml $800000 | Fast          ; on in bank $80
Fast:
    stz $420C
    ldx #$0000
:   stz R,x
    inx
    cpx #$0100
    bne :-
    lda #$80
    sta $2115                   ; VRAM: word steps after the high byte
    ; ---- R+$40: the latch's own cost
    jsr Latch
    ldx #R+$40
    jsr Store
    jsr Latch
    ldx #R+$44
    jsr Store
    ; ---- R+$00: one 8 KB DMA
    ldx #$1801
    stx $4300
    ldx #$0000
    stx $2116
    stx $4302
    lda #^DmaSrc
    sta $4304
    ldx #$2000
    stx $4305
    jsr Latch
    ldx #R+$00
    jsr Store
    lda #$01
    sta $420B
    jsr Latch
    ldx #R+$04
    jsr Store
    ; ---- R+$10: 64 full set-ups of 64 bytes
    jsr Latch
    ldx #R+$10
    jsr Store
    ldy #64
@full:
    ldx #$1801
    stx $4300
    ldx #.loword(DmaSrc)
    stx $4302
    lda #^DmaSrc
    sta $4304
    ldx #64
    stx $4305
    ldx #$1000
    stx $2116
    lda #$01
    sta $420B
    dey
    bne @full
    jsr Latch
    ldx #R+$14
    jsr Store
    ; ---- R+$20: 64 starts, the size and the start only
    ldx #$1801
    stx $4300
    ldx #.loword(DmaSrc)
    stx $4302
    lda #^DmaSrc
    sta $4304
    jsr Latch
    ldx #R+$20
    jsr Store
    ldy #64
@min:
    ldx #64
    stx $4305
    lda #$01
    sta $420B
    dey
    bne @min
    jsr Latch
    ldx #R+$24
    jsr Store
    ; ---- R+$30: 64 full set-ups of 1 byte
    jsr Latch
    ldx #R+$30
    jsr Store
    ldy #64
@one:
    ldx #$1801
    stx $4300
    ldx #.loword(DmaSrc)
    stx $4302
    lda #^DmaSrc
    sta $4304
    ldx #1
    stx $4305
    ldx #$1000
    stx $2116
    lda #$01
    sta $420B
    dey
    bne @one
    jsr Latch
    ldx #R+$34
    jsr Store
    ; ---- R+$70: the tightened ring loop, 64 entries (work RAM $7E:4000)
    rep #$20
    .a16
    ldx #$0000
:   lda #.loword(DmaSrc)
    sta f:$7E4000,x
    lda #^DmaSrc
    sta f:$7E4002,x
    txa
    sta f:$7E4004,x             ; the VRAM word: anywhere
    lda #64
    sta f:$7E4006,x
    txa
    clc
    adc #8
    tax
    cpx #64 * 8
    bne :-
    sep #$20
    .a8
    jsr Latch
    ldx #R+$70
    jsr Store
    jsr RingLoop
    jsr Latch
    ldx #R+$74
    jsr Store
    ; ---- R+$80 / R+$90: the chained forms (ANALYSIS-STAGE0.md 3.9)
    rep #$20
    .a16
    ldx #$0000
:   txa                         ; the VRAM words, channel-major (channel k's halves k, k+4, ... in a row)
    sta f:$7E5000,x
    inx
    inx
    cpx #128
    bne :-
    ldx #$0000
:   lda #.loword(DmaSrc)        ; the scattered form's list: source, bank and size (4 bytes a half, 64 halves)
    sta f:$7E6000,x
    lda #(64 << 8) | ^DmaSrc
    sta f:$7E6002,x
    inx
    inx
    inx
    inx
    cpx #256
    bne :-
    sep #$20
    .a8
    jsr ChainSet
    jsr Latch
    ldx #R+$80
    jsr Store
    jsr ChainRun
    jsr Latch
    ldx #R+$84
    jsr Store
    jsr ChainSet
    jsr Latch
    ldx #R+$90
    jsr Store
    jsr ChainList
    jsr Latch
    ldx #R+$94
    jsr Store
    ; ---- R+$A0 / R+$B0: the cart's chained routine on lists of 66 and 34 halves
    lda #66
    sta ListN
    jsr ChainHdr
    jsr Latch
    ldx #R+$A0
    jsr Store
    jsr ChainVb
    jsr Latch
    ldx #R+$A4
    jsr Store
    lda #34
    sta ListN
    jsr ChainHdr
    jsr Latch
    ldx #R+$B0
    jsr Store
    jsr ChainVb
    jsr Latch
    ldx #R+$B4
    jsr Store
    ; ---- R+$C0 / R+$D0: three halves a start
    jsr Chain3Boot
    lda #66
    sta ListN
    jsr Chain3Hdr
    jsr Latch
    ldx #R+$C0
    jsr Store
    jsr ChainVb3
    jsr Latch
    ldx #R+$C4
    jsr Store
    lda #33
    sta ListN
    jsr Chain3Hdr
    jsr Latch
    ldx #R+$D0
    jsr Store
    jsr ChainVb3
    jsr Latch
    ldx #R+$D4
    jsr Store
    ; ---- R+$E0: sizes from the list
    rep #$20
    .a16
    ldx #$0000
    lda #64
:   sta f:$7E7800,x
    inx
    inx
    cpx #$80
    bne :-
    sep #$20
    .a8
    lda #66
    sta ListN
    jsr Chain3Hdr
    jsr Latch
    ldx #R+$E0
    jsr Store
    jsr ChainVb3L
    jsr Latch
    ldx #R+$E4
    jsr Store
    ; ---- R+$F0 / R+$100: two a start
    lda #66
    sta ListN
    jsr Chain2Hdr
    jsr Latch
    ldx #R+$F0
    jsr Store
    jsr ChainVb2
    jsr Latch
    ldx #R+$F4
    jsr Store
    lda #34
    sta ListN
    jsr Chain2Hdr
    jsr Latch
    ldx #R+$100
    jsr Store
    jsr ChainVb2
    jsr Latch
    ldx #R+$104
    jsr Store
    ; ---- R+$110 / R+$120: two a start, tightened
    lda #66
    sta ListN
    jsr Chain2Hdr
    jsr Latch
    ldx #R+$110
    jsr Store
    jsr ChainVb2T
    jsr Latch
    ldx #R+$114
    jsr Store
    lda #34
    sta ListN
    jsr Chain2Hdr
    jsr Latch
    ldx #R+$120
    jsr Store
    jsr ChainVb2T
    jsr Latch
    ldx #R+$124
    jsr Store
    ; ---- the display on (a black screen), NMI on: the vertical blank, then HDMA's toll
    lda #$0F
    sta $2100
    lda #$80
    sta $4200
    stz Frames
    ; R+$50 in the NMI; then for each HDMA count, a frame's active display counted
    jsr WaitNmi
    jsr WaitNmi
    ldx #$0000
@h:
    lda HdmaEn,x
    pha
    jsr HdmaSetup
    pla
    jsr WaitNmi                 ; HDMA takes effect from the next frame's start
    sta $420C
    jsr WaitNmi
    jsr CountActive
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda Cnt
    sta R+$60,x
    sep #$20
    .a8
    plx
    inx
    cpx #5
    bne @h
    stz $420C
    lda #$01
    sta R+$7E                   ; done
@end:
    bra @end

; the tightened ring loop (the design scpu.s's SprRing is to use): 64 entries, the count given (no line reads)
RingLoop:
    .a8
    phd
    pea $4300
    pld
    ldx #$1801
    stx z:$00
    rep #$20
    .a16
    lda #64
    sta RCount
    ldx #$0000                  ; the head as a byte offset
@n:
    lda f:$7E4000,x
    sta z:$02                   ; source
    lda f:$7E4002,x
    sta z:$04                   ; bank (and $4305, written next)
    lda f:$7E4006,x
    sta z:$05                   ; bytes
    lda f:$7E4004,x
    sta $2116                   ; VRAM word
    lda #$0001                  ; $420B 1 (start), $420C 0 (HDMAEN as it is: none here)
    sta $420B
    txa
    clc
    adc #8
    tax
    dec RCount
    bne @n
    sep #$20
    .a8
    pld
    rts

; the loop counted from line 0 until the vertical blank starts ($4212 bit 7)
CountActive:
    .a8
    phx
:   bit $4212                   ; wait for the blank to end (line 0)
    bmi :-
    ldx #$0000
:   inx                         ; the measured loop: INX, BIT abs, BPL (a fixed count of cycles each)
    bit $4212
    bpl :-
    stx Cnt
    plx
    rts

HdmaSetup:
    .a8
    ; channels 0-7 all set up (mode 0, $2126 window 1 left: harmless on a black screen), the table: 1 line a row,
    ; repeat on, 128 rows, then 96 more, so a transfer every line
    phx
    ldx #$0000
:   lda #$00
    sta $4300,x
    lda #$26
    sta $4301,x
    rep #$20
    .a16
    lda #.loword(HdmaTab)
    sta $4302,x
    sep #$20
    .a8
    lda #^HdmaTab
    sta $4304,x
    rep #$20
    .a16
    txa
    clc
    adc #$0010
    tax
    sep #$20
    .a8
    cpx #$0080
    bne :-
    plx
    rts

; the eight channels for the chained forms: even ones the VRAM word ($2116, mode 1: two registers), odd ones the
; bytes ($2118, mode 1); channel 2k's source $7E:5000 + 32k (its sixteen words), channel 2k+1's DmaSrc + 1,024k
ChainSet:
    .a8
    phd
    pea $4300
    pld
    ldx #$0000
@c:
    lda #$01
    sta z:$00,x
    sta z:$10,x
    lda #$16
    sta z:$01,x
    lda #$18
    sta z:$11,x
    lda #$7E
    sta z:$04,x
    lda #^DmaSrc
    sta z:$14,x
    lda #2
    sta z:$05,x
    stz z:$06,x
    lda #64
    sta z:$15,x
    stz z:$16,x
    rep #$20
    .a16
    txa
    lsr a                       ; x / 32 = k; the word list's start + 32k = $5000 + x
    lsr a
    lsr a
    lsr a
    lsr a
    pha
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #$5000
    sta z:$02,x
    pla
    xba
    asl a
    asl a                       ; k x 1,024
    clc
    adc #.loword(DmaSrc)
    sta z:$12,x
    sep #$20
    .a8
    rep #$21
    .a16
    txa
    adc #$20
    tax
    sep #$20
    .a8
    cpx #$80
    bne @c
    pld
    rts

; 64 halves, four a start: the sizes written again (the sources step on by themselves)
ChainRun:
    .a8
    phd
    pea $4300
    pld
    ldy #16
@b:
    lda #$FF
    sta $420B
    lda #2
    sta z:$05
    sta z:$25
    sta z:$45
    sta z:$65
    lda #64
    sta z:$15
    sta z:$35
    sta z:$55
    sta z:$75
    dey
    bne @b
    pld
    rts

; the same, each half's source, bank and size from the list ($7E:6000, 4 bytes a half), the VRAM words as above
ChainList:
    .a8
    phd
    pea $4300
    pld
    ldx #$0000
    ldy #16
@b:
    rep #$20
    .a16
    lda f:$7E6000,x
    sta z:$12
    lda f:$7E6002,x
    sta z:$14                   ; bank and size's low byte
    lda f:$7E6004,x
    sta z:$32
    lda f:$7E6006,x
    sta z:$34
    lda f:$7E6008,x
    sta z:$52
    lda f:$7E600A,x
    sta z:$54
    lda f:$7E600C,x
    sta z:$72
    lda f:$7E600E,x
    sta z:$74
    lda #$0002
    sta z:$05
    sta z:$25
    sta z:$45
    sta z:$65
    txa
    clc
    adc #16
    tax
    sep #$20
    .a8
    lda #$FF
    sta $420B
    dey
    bne @b
    pld
    rts

; The cart's chained routine (ANALYSIS-STAGE0.md 3.9) on the list at $7E:7000 (as the SA-1 is to build it, here
; in work RAM): +0 the starts (four halves each), +1 the last start's channel mask, +2 the starts' cumulative cost
; (master clocks / 8, a word each); the VRAM words channel-major at $7E:5000 (channel k's at +32k); the data
; channel-major (DmaSrc + 1,024k here). The budget: line 262's distance from the latched line and dot, in clocks / 8,
; from a table by line (here line 230, dot 0, as the median start).
ChainHdr:
    .a8
    lda ListN                   ; the list's header (made here for the test, untimed)
    clc
    adc #3
    lsr a
    lsr a
    sta f:$7E7000               ; starts
    lda ListN
    and #$03
    tax
    lda f:LastMask,x
    sta f:$7E7001
    rep #$20
    .a16
    ldx #$0000
    lda #0
:   clc
    adc #(4 * 628) / 8
    sta f:$7E7002,x
    inx
    inx
    cpx #40
    bne :-
    sep #$20
    .a8
    rts

ChainVb:
    .a8
    phd
    pea $4300
    pld
    jsr Latch                   ; ---- as the cart: the latch and the budget
    lda $213D
    xba
    lda $213D
    and #$01
    xba
    rep #$30
    .a16
    lda #230                    ; (the test's line: the latched one is the test's own)
    sec
    sbc #225
    asl a
    tax
    lda f:Budget,x              ; clocks / 8 from that line's start to line 262
    sta Bud
    sep #$20
    .a8
    ldx #$0000                  ; the eight channels: modes, targets, sources, banks, sizes
@c:
    lda #$01
    sta z:$00,x
    sta z:$10,x
    lda #$16
    sta z:$01,x
    lda #$18
    sta z:$11,x
    lda #$7E
    sta z:$04,x
    lda #^DmaSrc
    sta z:$14,x
    lda #2
    sta z:$05,x
    stz z:$06,x
    lda #64
    sta z:$15,x
    stz z:$16,x
    rep #$21
    .a16
    lda f:ChanSrc,x
    sta z:$02,x
    lda f:ChanSrc+2,x
    sta z:$12,x
    txa
    adc #$20
    tax
    sep #$20
    .a8
    cpx #$80
    bne @c
    rep #$10
    .i16
    ldx #$0000                  ; the start's index (words)
    lda f:$7E7000
    sta Cnt
@b:
    rep #$20
    .a16
    lda f:$7E7002,x             ; this start's end, cumulative
    cmp Bud
    sep #$20
    .a8
    bcs @out                    ; past line 262: stop (the rest late)
    dec Cnt
    beq @last
    lda #$FF
    sta $420B
    lda #2
    sta z:$05
    sta z:$25
    sta z:$45
    sta z:$65
    lda #64
    sta z:$15
    sta z:$35
    sta z:$55
    sta z:$75
    inx
    inx
    bra @b
@last:
    lda f:$7E7001
    sta $420B
@out:
    pld
    rts

LastMask:
    .byte $FF, $03, $0F, $3F
ChanSrc:
.repeat 4, k
    .word $5000 + 32 * k, .loword(DmaSrc) + 1024 * k
    .res 28
.endrepeat
Budget:
.repeat 37, v
    .word ((262 - 225 - v) * 1364) / 8
.endrepeat

; channels 0-5 once (at boot): even ones the VRAM word ($2116), odd ones the bytes ($2118), both mode 1; banks
; (the word list's $7E, the data's); the sizes' high bytes 0
Chain3Boot:
    .a8
    ldx #$0000
@c:
    lda #$01
    sta $4300,x
    sta $4310,x
    lda #$16
    sta $4301,x
    lda #$18
    sta $4311,x
    lda #$7E
    sta $4304,x
    lda #^DmaSrc
    sta $4314,x
    stz $4306,x
    stz $4316,x
    rep #$21
    .a16
    txa
    adc #$20
    tax
    sep #$20
    .a8
    cpx #$60
    bne @c
    rts

; the list's header for three a start (untimed: the SA-1's work): +0 starts, +1 the last start's mask, +2 the six
; sources (word list's per channel pair, data's), +14 the starts' cumulative ends (clocks / 8)
Chain3Hdr:
    .a8
    lda ListN
    sta $4204
    stz $4205
    lda #3
    sta $4206
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda $4214
    ldx $4216
    beq :+
    inc a
:   sta f:$7E7000
    lda f:Mask3,x
    sta f:$7E7001
    rep #$20
    .a16
    ldx #$0000
:   lda f:Src3,x
    sta f:$7E7002,x
    inx
    inx
    cpx #12
    bne :-
    ldx #$0000
    lda #0
:   clc
    adc #(3 * 660) / 8
    sta f:$7E700E,x
    inx
    inx
    cpx #48
    bne :-
    sep #$20
    .a8
    rts

ChainVb3:
    .a8
    phd
    pea $4300
    pld
    lda $213F                   ; the latch: the line, then its budget from a table (clocks / 8 to line 262)
    lda $2137
    lda $213D
    xba
    lda $213D
    and #$01
    xba
    rep #$30
    .a16
    lda #230                    ; (the test's line in place of the latched one)
    sec
    sbc #225
    asl a
    tax
    lda f:Budget,x
    sta Bud
    lda f:$7E7002               ; the six sources
    sta z:$02
    lda f:$7E7004
    sta z:$12
    lda f:$7E7006
    sta z:$22
    lda f:$7E7008
    sta z:$32
    lda f:$7E700A
    sta z:$42
    lda f:$7E700C
    sta z:$52
    sep #$20
    .a8
    lda f:$7E7000
    sta Cnt
    ldx #$0000
@b:
    lda #2                      ; the sizes
    sta z:$05
    sta z:$25
    sta z:$45
    lda #64
    sta z:$15
    sta z:$35
    sta z:$55
    rep #$20
    .a16
    lda f:$7E700E,x             ; this start's end, cumulative
    cmp Bud
    sep #$20
    .a8
    bcs @out                    ; past line 262: stop
    dec Cnt
    beq @last
    lda #$3F
    sta $420B
    inx
    inx
    bra @b
@last:
    lda f:$7E7001
    sta $420B
@out:
    pld
    rts

ChainVb3L:
    .a8
    phd
    pea $4300
    pld
    lda $213F                   ; the latch: the line, then its budget from a table (clocks / 8 to line 262)
    lda $2137
    lda $213D
    xba
    lda $213D
    and #$01
    xba
    rep #$30
    .a16
    lda #230                    ; (the test's line in place of the latched one)
    sec
    sbc #225
    asl a
    tax
    lda f:Budget,x
    sta Bud
    lda f:$7E7002               ; the six sources
    sta z:$02
    lda f:$7E7004
    sta z:$12
    lda f:$7E7006
    sta z:$22
    lda f:$7E7008
    sta z:$32
    lda f:$7E700A
    sta z:$42
    lda f:$7E700C
    sta z:$52
    sep #$20
    .a8
    lda f:$7E7000
    sta Cnt
    ldx #$0000
@b:
    lda #2                      ; the words' sizes
    sta z:$05
    sta z:$25
    sta z:$45
    rep #$20
    .a16
    txy                         ; the data channels' sizes from the list (three words a start)
    lda f:$7E7800,x
    sta z:$15
    lda f:$7E7802,x
    sta z:$35
    lda f:$7E7804,x
    sta z:$55
    lda f:$7E700E,x             ; this start's end, cumulative
    cmp Bud
    sep #$20
    .a8
    bcs @outL                    ; past line 262: stop
    dec Cnt
    beq @lastL
    lda #$3F
    sta $420B
    inx
    inx
    bra @b
@lastL:
    lda f:$7E7001
    sta $420B
@outL:
    pld
    rts

; the list's header for two a start (untimed): +0 starts, +1 the last start's mask, +2 the four sources, +10 the
; starts' cumulative ends; sizes at $7E:7800 (two words a start)
Chain2Hdr:
    .a8
    lda ListN
    lsr a
    bcc :+
    inc a
:   sta f:$7E7000
    lda ListN
    and #$01
    beq :+
    lda #$03
    bra :++
:   lda #$0F
:   sta f:$7E7001
    rep #$20
    .a16
    lda #$5000
    sta f:$7E7002
    lda #.loword(DmaSrc)
    sta f:$7E7004
    lda #$5000 + 64
    sta f:$7E7006
    lda #.loword(DmaSrc) + 2112
    sta f:$7E7008
    ldx #$0000
    lda #0
:   clc
    adc #(2 * 600) / 8
    sta f:$7E700E,x
    inx
    inx
    cpx #80
    bne :-
    ldx #$0000
    lda #0
:   clc
    adc #(2 * 600) / 8
    sta f:$7E7A00,x
    pha
    lda #64
    sta f:$7E7A02,x
    sta f:$7E7A04,x
    pla
    inx
    inx
    inx
    inx
    inx
    inx
    cpx #6 * 40
    bne :-
    sep #$20
    .a8
    rts

ChainVb2:
    .a8
    phd
    pea $4300
    pld
    lda $213F                   ; the latch and the budget
    lda $2137
    lda $213D
    xba
    lda $213D
    and #$01
    xba
    rep #$30
    .a16
    lda #226                    ; (the test's line: room for all 66, so the check runs but never stops it)
    sec
    sbc #225
    asl a
    tax
    lda f:Budget,x
    sta Bud
    lda #$1601                  ; channel 0 again (the other DMAs use it): mode 1 to $2116; channel 1 the same
    sta z:$00                   ; to $2118 (set at boot like 2 and 3)
    lda #$1801
    sta z:$10
    sep #$20
    .a8
    lda #$7E
    sta z:$04
    lda #^DmaSrc
    sta z:$14
    stz z:$06
    stz z:$16
    rep #$20
    .a16
    lda f:$7E7002               ; the four sources
    sta z:$02
    lda f:$7E7004
    sta z:$12
    lda f:$7E7006
    sta z:$22
    lda f:$7E7008
    sta z:$32
    sep #$20
    .a8
    lda f:$7E7000
    sta Cnt
    ldx #$0000
@b:
    lda #2
    sta z:$05
    sta z:$25
    rep #$20
    .a16
    txa
    asl a
    tay                         ; (sizes: two words a start = 2 x the cost index)
    lda f:$7E7800,x
    sta z:$15
    lda f:$7E7802,x
    sta z:$35
    lda f:$7E700E,x
    cmp Bud
    sep #$20
    .a8
    bcs @o2
    dec Cnt
    beq @l2
    lda #$0F
    sta $420B
    inx
    inx
    bra @b
@l2:
    lda f:$7E7001
    sta $420B
@o2:
    pld
    rts

; two a start, tightened: B on the list's bank (absolute reads), the start's entry 6 bytes (end cost, two sizes)
; at $7E:7A00 made by Chain2Hdr, X stepping 6
ChainVb2T:
    .a8
    phb
    lda #$7E
    pha
    plb
    phd
    pea $4300
    pld
    lda $213F
    lda $2137
    lda $213D
    xba
    lda $213D
    and #$01
    xba
    rep #$30
    .a16
    lda #226
    sec
    sbc #225
    asl a
    tax
    lda f:Budget,x
    sta f:Bud
    lda #$1601
    sta z:$00
    lda #$1801
    sta z:$10
    lda $7002                   ; the four sources
    sta z:$02
    lda $7004
    sta z:$12
    lda $7006
    sta z:$22
    lda $7008
    sta z:$32
    sep #$20
    .a8
    lda #$7E
    sta z:$04
    lda #^DmaSrc
    sta z:$14
    stz z:$06
    stz z:$16
    lda $7000
    sta f:Cnt
    ldx #$7A00
@b:
    lda #2
    sta z:$05
    sta z:$25
    rep #$20
    .a16
    lda a:2,x                   ; the two sizes
    sta z:$15
    lda a:4,x
    sta z:$35
    lda a:0,x                   ; this start's end, cumulative
    cmp f:Bud
    sep #$20
    .a8
    bcs @o
    lda f:Cnt
    dec a
    sta f:Cnt
    beq @l
    lda #$0F
    sta f:$00420B               ; (long: B is on the list's bank)
    inx
    inx
    inx
    inx
    inx
    inx
    bra @b
@l:
    lda $7001
    sta f:$00420B               ; (long: B is on the list's bank)
@o:
    pld
    plb
    rts

Mask3:
    .byte $3F, $03, $0F
Src3:
    .word $5000, .loword(DmaSrc), $5000 + 32, .loword(DmaSrc) + 1408, $5000 + 64, .loword(DmaSrc) + 2816

WaitNmi:
    .a8
    pha
    lda Frames
:   cmp Frames
    beq :-
    pla
    rts

Latch:
    .a8
    lda $213F                   ; the counters' read flip-flops reset
    lda $2137                   ; latch
    rts

; the latched H and V at X: V (word), H (word)
Store:
    .a8
    lda $213D
    sta 0,x
    lda $213D
    and #$01
    sta 1,x
    lda $213C
    sta 2,x
    lda $213C
    and #$01
    sta 3,x
    rts

Nmi:
    rep #$30
    pha
    phx
    sep #$20
    .a8
    lda $2137                   ; the handler's first moment
    lda Frames
    cmp #$01                    ; the second vertical blank (the first may come with NMI enabled late)
    bne @n
    lda $213F
    lda $213D
    sta R+$50
    lda $213D
    and #$01
    sta R+$51
    lda $213C
    sta R+$52
    lda $213C
    and #$01
    sta R+$53
:   bit $4212                   ; the vblank flag: on until line 0
    bmi :-
    jsr Latch
    ldx #R+$54
    jsr Store
@n:
    lda $4210
    inc Frames
    rep #$30
    plx
    pla
    rti

Irq:
    rti

HdmaEn:
    .byte $00, $01, $03, $0F, $FF

Frames = $0300
Cnt    = $0302
RCount = $0304
ListN  = $0306
Bud    = $0308

.segment "HEADER"
    .byte "RONDO COST TEST      "
    .byte $20, $00, $07, $00, $00, $33, $00
    .word $FFFF, $0000

.segment "VECTORS"
    .word 0, 0, 0, 0, 0, .loword(Nmi), 0, .loword(Irq)
    .word 0, 0, 0, 0, 0, 0, .loword(Reset), 0

.segment "DATA"
HdmaTab:
    .byte $80 | 127
    .res 127, $10
    .byte $80 | 97
    .res 97, $10
    .byte 0
DmaSrc:
    .res $2000, $55
