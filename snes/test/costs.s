; A test cartridge, not the port: times what the S-CPU's frame housekeeping will cost on bsnes,
; by marking the moment before and after each thing. A mark is a write to $21FF, a port nothing
; answers (the expansion port's, with no device); the core's patch 0002 records the S-CPU's
; master clock and its V and H counters at each one, and snesbox's `marks` command writes them
; out. tools/snes/costs.py runs it and prints the table. tools/snes/build.py --costs assembles it
; with snes/boot's header.s, sa1.s and ports.s, linked by snes/test/costs.cfg.
;
; Every measurement is a mark with a value below $80 before the thing and the same value with
; bit 7 set after it, except the vertical blank's, which starts at the NMI's own first
; instruction (mark $00). Each runs on REPEATS frames in a row, one measurement a frame, in this
; order, counted by the NMIs taken:
;
;   frames  0-7    $01  the vertical blank: the NMI's first instruction to the first mark on line 0
;   frames  8-15   $02  two marks with nothing between: the price of a mark itself
;   frames 16-23   $10-$14  DMA from ROM to VRAM of 64, 128, 512, 2048, 4096 bytes, every register
;                           written; $18-$1C the same sizes again at once, only size and start written
;   frames 24-31   $20-$24, $28-$2C  the same from BW-RAM ($40:0000)
;   frames 32-39   $30  OAM by DMA, 544 bytes, every register written; $31 CGRAM by DMA, 512 bytes
;   frames 40-79   $40-$44  a fixed busy loop on the visible lines with 0, 1, 2, 4 and 8 HDMA
;                           channels active (8 frames each)
;
; The code runs from slow ROM (bank $00; the header's map mode $23), with 8-bit A and 16-bit X
; and Y everywhere, and the screen blanked throughout. The SA-1 stays in reset.

.p816
.include "hardware.inc"

.export Reset, Nmi, Unused
.import ClearPorts

MARK        = $21FF             ; the mark port
COLDATA     = $2132             ; the fixed colour: the HDMA channels' harmless target
HDMAEN      = $420C
HVBJOY      = $4212             ; bit 7 in vertical blank, bit 6 in horizontal blank

REPEATS     = 8                 ; frames each measurement runs on
TESTS       = 10                ; the phases below
LOOPS       = 6800              ; the busy loop's passes: about 180 lines with no HDMA

; work RAM, direct page
Frame       = $00               ; word: NMIs taken
Go          = $02               ; the busy loop's mark ($40-$44) for the main program, 0 for none

; WHAT IT DOES: Marks a moment with the value v.
; HOW: 8-bit A written to MARK: 2 bytes of LDA and 3 of STA fetched from slow ROM, then the write.
.macro MARK_AT v
    lda #v
    sta MARK
.endmacro

; WHAT IT DOES: DMA channel 0 sends n bytes from src to VRAM at word 0, every register written:
; VRAM address, mode, port, source address and bank, size, start; marked id before and id | $80
; after. Then sends n bytes more, writing only the size and the start (the source and the VRAM
; address carry on from where the first left them), marked id + 8 and id + 8 | $80.
.macro DMA_VRAM id, src, n
    MARK_AT id
    ldx #$0000
    stx VMADD
    lda #$01
    sta DMAP0                   ; mode 1: each pair of bytes to $2118 and $2119
    lda #<VMDATA
    sta BBAD0
    ldx #.loword(src)
    stx A1T0
    lda #^src
    sta A1B0
    ldx #n
    stx DAS0
    lda #$01
    sta MDMAEN
    MARK_AT id | $80
    MARK_AT id + 8
    ldx #n
    stx DAS0
    lda #$01
    sta MDMAEN
    MARK_AT (id + 8) | $80
.endmacro

.segment "CODE"

; WHAT IT DOES: Runs at power on and reset. Blanks the screen, clears the ports, turns the NMI
; on at the end of a vertical blank so that the first NMI is a whole one, and then waits for
; NMIs; after each, runs the busy loop when the NMI has asked for it.
; HOW: native mode, 8-bit A and 16-bit X and Y, stack at $1FFF, direct page 0, as bgshow.s.
; The busy loop: waits for line 1 to begin (vertical blank over, then out of, into and out of
; the horizontal blank), marks Go, runs LOOPS passes of DEX / BNE, marks Go | $80. It starts
; after line 0's HDMA set-up and first transfer, and ends before line 225 with 8 channels.
; Entry: reset. Exit: never.
.a8
.i16
Reset:
    sei
    clc
    xce
    rep #$18                    ; 16-bit index, decimal off
    sep #$20
    ldx #$1FFF
    txs
    pea $0000
    pld
    lda #$8F
    sta INIDISP                 ; blanked, and stays so
    stz NMITIMEN
    jsr ClearPorts
    stz HDMAEN
    stz Frame
    stz Frame+1
    stz Go
    lda #$80
    sta VMAIN
@notvblank:
    bit HVBJOY
    bmi @notvblank
    lda RDNMI                   ; any NMI flag left from before is cleared
    lda #$80
    sta NMITIMEN                ; the NMI on; no IRQ, no pad reading
Main:
    wai
    lda Go
    beq Main
@vblank:
    bit HVBJOY
    bmi @vblank                 ; line 0
@out0:
    bit HVBJOY
    bvs @out0
@in0:
    bit HVBJOY
    bvc @in0                    ; line 0's horizontal blank
@out1:
    bit HVBJOY
    bvs @out1                   ; line 1
    lda Go
    sta MARK
    ldx #LOOPS
@loop:
    dex
    bne @loop
    lda Go
    ora #$80
    sta MARK
    stz Go
    bra Main

; WHAT IT DOES: The vertical blank: marks its own start, runs this frame's measurement, counts
; the frame.
; HOW: the first instruction is the mark ($00; A is 8-bit wherever this cartridge can be
; interrupted, so STZ writes one byte). The measurement is TestTable's entry for Frame /
; REPEATS; none once Frame / REPEATS reaches TESTS. HDMA is turned off before it (the HDMA
; measurement turns it on for the frame to come).
; Entry: interrupt. Exit: RTI; every register as it was.
Nmi:
    stz MARK
    rep #$30
.a16
    pha
    phx
    phy
    lda Frame
    lsr a
    lsr a
    lsr a                       ; REPEATS is 8
    cmp #TESTS
    bcs @counted
    asl a
    tax
    sep #$20
.a8
    stz HDMAEN
    jsr (TestTable,x)
@counted:
    rep #$20
.a16
    inc Frame
    sep #$20
.a8
    lda RDNMI
    rep #$30
.a16
    ply
    plx
    pla
    rti
.a8

TestTable:
    .word TestVblank, TestMark, TestRom, TestBwram, TestOamCgram
    .word TestHdma0, TestHdma1, TestHdma2, TestHdma4, TestHdma8

; WHAT IT DOES: The vertical blank's length: waits for it to end and marks $81.
; HOW: polls the vertical blank flag ($4212 bit 7); the mark's V and H, recorded by the core,
; say where on line 0 the mark fell.
; Entry: 8-bit A, 16-bit X. Exit: A changed.
TestVblank:
@wait:
    bit HVBJOY
    bmi @wait
    MARK_AT $81
    rts

; WHAT IT DOES: A mark's own price: marks $02 and $82 with nothing between.
TestMark:
    MARK_AT $02
    MARK_AT $82
    rts

; WHAT IT DOES: DMA from ROM ($01:8000) to VRAM, five sizes, both ways (DMA_VRAM).
; Entry: 8-bit A, 16-bit X. Exit: A, X changed.
TestRom:
    DMA_VRAM $10, RomSource, 64
    DMA_VRAM $11, RomSource, 128
    DMA_VRAM $12, RomSource, 512
    DMA_VRAM $13, RomSource, 2048
    DMA_VRAM $14, RomSource, 4096
    rts

; WHAT IT DOES: DMA from BW-RAM ($40:0000) to VRAM, five sizes, both ways (DMA_VRAM).
; Entry: 8-bit A, 16-bit X. Exit: A, X changed.
TestBwram:
    DMA_VRAM $20, $400000, 64
    DMA_VRAM $21, $400000, 128
    DMA_VRAM $22, $400000, 512
    DMA_VRAM $23, $400000, 2048
    DMA_VRAM $24, $400000, 4096
    rts

; WHAT IT DOES: OAM by DMA, 544 bytes from ROM, marked $30; CGRAM by DMA, 512 bytes from ROM,
; marked $31; every register written each time (the port's address, mode, port, source, size,
; start).
; Entry: 8-bit A, 16-bit X. Exit: A, X changed.
TestOamCgram:
    MARK_AT $30
    ldx #$0000
    stx OAMADD
    stz DMAP0                   ; mode 0: every byte to one port
    lda #<OAMDATA
    sta BBAD0
    ldx #.loword(RomSource)
    stx A1T0
    lda #^RomSource
    sta A1B0
    ldx #544
    stx DAS0
    lda #$01
    sta MDMAEN
    MARK_AT $B0
    MARK_AT $31
    stz CGADD
    stz DMAP0
    lda #<CGDATA
    sta BBAD0
    ldx #.loword(RomSource)
    stx A1T0
    lda #^RomSource
    sta A1B0
    ldx #512
    stx DAS0
    lda #$01
    sta MDMAEN
    MARK_AT $B1
    rts

; WHAT IT DOES: Sets up the frame to come for the busy loop with 0, 1, 2, 4 or 8 HDMA channels.
; HOW: every channel is pointed at HdmaTable (mode 0, one byte a line to COLDATA, on all 225
; visible lines); HDMAEN gets the first n channels; Go gets the loop's mark, $40 + the entry.
; Entry: 8-bit A, 16-bit X. Exit: A, X, Y changed.
TestHdma0:
    ldy #$0000
    bra HdmaSetup
TestHdma1:
    ldy #$0001
    bra HdmaSetup
TestHdma2:
    ldy #$0002
    bra HdmaSetup
TestHdma4:
    ldy #$0003
    bra HdmaSetup
TestHdma8:
    ldy #$0004
HdmaSetup:
    ldx #$0000
@channel:
    stz DMAP0,x
    lda #<COLDATA
    sta BBAD0,x
    lda #<HdmaTable
    sta A1T0,x
    lda #>HdmaTable
    sta A1T0+1,x
    lda #^HdmaTable
    sta A1B0,x
    rep #$20
.a16
    txa
    clc
    adc #$0010
    tax
    sep #$20
.a8
    cpx #$0080
    bne @channel
    lda HdmaMasks,y
    sta HDMAEN
    tya
    ora #$40
    sta Go
    rts

HdmaMasks:
    .byte $00, $01, $03, $0F, $FF

; One byte a line for 225 lines: 127 lines, then 98, then the end.
HdmaTable:
    .byte $80 | 127
    .res 127, $00
    .byte $80 | 98
    .res 98, $00
    .byte $00

; WHAT IT DOES: Where the vectors nothing should take point: stops there.
Unused:
    bra Unused

.segment "SOURCE": far
; What the ROM DMAs send: two 4,096-byte runs and more; the bytes do not matter.
RomSource:
    .res $8000, $00
