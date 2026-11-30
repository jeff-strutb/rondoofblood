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
