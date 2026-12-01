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
;   frames 80-87   $50  the vertical blank's fixed part as the port will run it: OAM by DMA (544
;                       bytes), CGRAM by DMA (256 bytes from colour $80), two map strips of 64
;                       bytes down a column, and 12 PPU registers written from direct page
;   frames 88-159  $60-$68  the cell loader (LoadCells) on nine lists of runs from BW-RAM, one
;                           list a phase (8 frames each); before each, $51 the loader's set-up
;
; The code runs from slow ROM (bank $00; the header's map mode $23), with 8-bit A and 16-bit X
; and Y everywhere except inside LoadCells, and the screen blanked throughout. The SA-1 stays in
; reset.

.p816
.include "hardware.inc"

.export Reset, Nmi, Unused
.import ClearPorts

MARK        = $21FF             ; the mark port
COLDATA     = $2132             ; the fixed colour: the HDMA channels' harmless target
HDMAEN      = $420C
HVBJOY      = $4212             ; bit 7 in vertical blank, bit 6 in horizontal blank

BG2HOFS     = $210F             ; layer 2's scroll, written twice as layer 1's
BG2VOFS     = $2110
WMDATA      = $2180             ; work RAM's port, at WMADDL-WMADDH
WMADDL      = $2181
WMADDH      = $2183
DMA0        = $4300             ; channel 0's registers: the direct page while LoadCells runs

REPEATS     = 8                 ; frames each measurement runs on
TESTS       = 20                ; the phases below
LOOPS       = 6800              ; the busy loop's passes: about 180 lines with no HDMA

; work RAM, direct page
Frame       = $00               ; word: NMIs taken
Go          = $02               ; the busy loop's mark ($40-$44) for the main program, 0 for none
Bg1H        = $04               ; word: the scroll values the fixed part writes, as the port's
Bg1V        = $06               ; frame will leave them
Bg2H        = $08               ; word
Bg2V        = $0A               ; word
ObSel       = $0C               ; the OBSEL, TM, BGMODE and INIDISP values the fixed part writes
Tm          = $0D
BgMode      = $0E
IniDisp     = $0F               ; $8F: the screen stays blanked

; work RAM: the lists of runs, copied there from Lists by TestFixed
RAM_LISTS   = $0200
RUN_SIZE    = 7                 ; a run: VRAM word address, source (3 bytes), byte count

CELLS       = $6000             ; the streamed cell table's VRAM word address
CELL_SRC    = $400000           ; the cells' graphics: BW-RAM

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

; WHAT IT DOES: DMA channel 0 sends 64 bytes from src to VRAM at word address vram, every
; register written (a map strip; VMAIN, set before, says where each word after the first goes).
.macro STRIP vram, src
    ldx #vram
    stx VMADD
    lda #$01
    sta DMAP0
    lda #<VMDATA
    sta BBAD0
    ldx #.loword(src)
    stx A1T0
    lda #^src
    sta A1B0
    ldx #64
    stx DAS0
    lda #$01
    sta MDMAEN
.endmacro

; WHAT IT DOES: One phase of the cell loader: the loader's set-up, marked $51 and $D1, then
; LoadCells on the list of runs at list, marked id and id | $80.
; HOW: the set-up is what the loader needs once a frame, before any run: the direct page on DMA
; channel 0's registers, VMAIN stepping one word, the channel's mode and port, and Y's start
; value. The second interval holds the list's offset, the call and return, and putting the
; direct page back.
; Entry: 8-bit A, 16-bit X. Exit: A, X, Y changed; the direct page as it was.
.macro CELL_TEST id, list
    MARK_AT $51
    phd
    pea DMA0
    pld
    lda #$80
    sta VMAIN
    lda #$01
    sta z:DMAP0 - DMA0          ; mode 1: each pair of bytes to $2118 and $2119
    lda #<VMDATA
    sta z:BBAD0 - DMA0
    ldy #$0001                  ; channel 0; the high byte is HDMAEN, here no channels
    MARK_AT $D1
    MARK_AT id
    ldx #list - Lists
    jsr LoadCells
    pld
    MARK_AT id | $80
    rts
.endmacro

; A run in a list: the order LoadCells reads it in, which is also DMA channel 0's register order
; from A1T0: VRAM word address (word), source (low, high, bank), byte count (word).
.macro RUN vram, src, n
    .word vram
    .faraddr src
    .word n
.endmacro

; A list's end: a VRAM address with bit 15 set, which no VRAM word address has.
.macro LIST_END
    .word $FFFF
.endmacro

; N 16 x 16 cells, each as two runs of 64 bytes: its top two tiles, then its bottom two, 16 tiles
; on. Cell k is at tile (k mod 8) x 2 + (k / 8) x 32 of the table; its 128 bytes are at k x 128.
.macro FRAGMENTED cells
    .repeat cells, k
        RUN CELLS + ((k .mod 8) * 2 + (k / 8) * 32) * 16, CELL_SRC + k * 128, 64
        RUN CELLS + ((k .mod 8) * 2 + (k / 8) * 32 + 16) * 16, CELL_SRC + k * 128 + 64, 64
    .endrepeat
    LIST_END
.endmacro

; N cells laid in rows of 8: each row as two runs of 512 bytes, its 16 top tiles, then its 16
; bottom tiles.
.macro ROWS cells
    .repeat cells / 8, r
        RUN CELLS + r * 32 * 16, CELL_SRC + r * 1024, 512
        RUN CELLS + (r * 32 + 16) * 16, CELL_SRC + r * 1024 + 512, 512
    .endrepeat
    LIST_END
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
    .word TestFixed
    .word TestFrag8, TestFrag16, TestFrag24
    .word TestRows8, TestRows16, TestRows24, TestRows32
    .word TestWorst30, TestWorst27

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

; WHAT IT DOES: The vertical blank's fixed part, as the port will run it, marked $50 and $D0: the
; sprite table, the sprite palettes, two map strips and the frame's PPU registers.
; HOW: OAM by DMA, 544 bytes from ROM; CGRAM by DMA, 256 bytes from ROM from colour $80 (the 8
; sprite palettes); VMAIN stepping 32 words (a column), then two strips of 64 bytes from ROM to
; two map columns (STRIP); then BG1's and BG2's scrolls (each written twice) and OBSEL, TM,
; BGMODE and INIDISP, each from its direct page value. Every DMA writes all its registers. VMAIN
; is left stepping 32 words; the loader's set-up puts it back.
; Unmarked, before: the direct page values set. Unmarked, after: the lists copied from Lists to
; RAM_LISTS by DMA to $2180, ready for the loader's phases. Both are done here, not at reset, so
; that the earlier phases run exactly as they did before these were added (the reset's length
; moves the clock phase at which every later NMI is taken).
; Entry: 8-bit A, 16-bit X. Exit: A, X changed.
TestFixed:
    ldx #$0000
    stx Bg1H
    stx Bg1V
    stx Bg2H
    stx Bg2V
    stx ObSel                   ; and Tm
    stx BgMode                  ; and IniDisp
    lda #$8F
    sta IniDisp
    MARK_AT $50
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
    lda #$80
    sta CGADD
    stz DMAP0
    lda #<CGDATA
    sta BBAD0
    ldx #.loword(RomSource)
    stx A1T0
    lda #^RomSource
    sta A1B0
    ldx #256
    stx DAS0
    lda #$01
    sta MDMAEN
    lda #$81
    sta VMAIN                   ; a word, then 32 words on
    STRIP $5000, RomSource
    STRIP $5400, RomSource + 64
    lda Bg1H
    sta BG1HOFS
    lda Bg1H+1
    sta BG1HOFS
    lda Bg1V
    sta BG1VOFS
    lda Bg1V+1
    sta BG1VOFS
    lda Bg2H
    sta BG2HOFS
    lda Bg2H+1
    sta BG2HOFS
    lda Bg2V
    sta BG2VOFS
    lda Bg2V+1
    sta BG2VOFS
    lda ObSel
    sta OBSEL
    lda Tm
    sta TM
    lda BgMode
    sta BGMODE
    lda IniDisp
    sta INIDISP
    MARK_AT $D0
    ldx #RAM_LISTS
    stx WMADDL
    stz WMADDH                  ; $7E:0200, which bank $00 sees at $0200
    stz DMAP0
    lda #<WMDATA
    sta BBAD0
    ldx #.loword(Lists)
    stx A1T0
    lda #^Lists
    sta A1B0
    ldx #ListsEnd - Lists
    stx DAS0
    lda #$01
    sta MDMAEN
    rts

; WHAT IT DOES: The cell loader on each list (CELL_TEST).
TestFrag8:
    CELL_TEST $60, ListFrag8
TestFrag16:
    CELL_TEST $61, ListFrag16
TestFrag24:
    CELL_TEST $62, ListFrag24
TestRows8:
    CELL_TEST $63, ListRows8
TestRows16:
    CELL_TEST $64, ListRows16
TestRows24:
    CELL_TEST $65, ListRows24
TestRows32:
    CELL_TEST $66, ListRows32
TestWorst30:
    CELL_TEST $67, ListWorst30
TestWorst27:
    CELL_TEST $68, ListWorst27

; WHAT IT DOES: Loads a list of runs into VRAM by DMA, one run after another, until the list's
; end. A table-driven loader the port can keep.
; HOW: 16-bit A. For each run: its VRAM address to VMADD; its source's low and high bytes to
; A1T0, its bank (with the count's low byte after it) to A1B0, its count to DAS0, all through the
; direct page; Y to MDMAEN, which starts channel 0 (Y's high byte goes to HDMAEN, so it must hold
; the frame's HDMA channels); then the next run, RUN_SIZE bytes on. The list's end is a VRAM
; address with bit 15 set, so loading the address is the test.
; Entry: 8-bit A, 16-bit X: the list's offset from RAM_LISTS. The direct page at DMA0; channel
; 0's mode and port, and VMAIN, set; Y = $01 and the HDMA channels in the high byte.
; Exit: 8-bit A; A, X changed.
LoadCells:
    rep #$20
.a16
    lda RAM_LISTS,x
    bmi @done
@run:
    sta VMADD
    lda RAM_LISTS+2,x
    sta z:A1T0 - DMA0           ; the source's low and high bytes
    lda RAM_LISTS+4,x
    sta z:A1B0 - DMA0           ; its bank, and the count's low byte
    lda RAM_LISTS+5,x
    sta z:DAS0 - DMA0           ; the count
    sty MDMAEN
    txa
    clc
    adc #RUN_SIZE
    tax
    lda RAM_LISTS,x
    bpl @run
@done:
    sep #$20
.a8
    rts

; The lists of runs, copied to RAM_LISTS by TestFixed. The two worst recorded frames' shapes are 30
; cells (3,840 bytes) as ten runs of 384, and 27 cells (3,456 bytes) as four runs of 384 and six
; of 320.
Lists:
ListFrag8:
    FRAGMENTED 8
ListFrag16:
    FRAGMENTED 16
ListFrag24:
    FRAGMENTED 24
ListRows8:
    ROWS 8
ListRows16:
    ROWS 16
ListRows24:
    ROWS 24
ListRows32:
    ROWS 32
ListWorst30:
    .repeat 10, i
        RUN CELLS + i * 192, CELL_SRC + i * 384, 384
    .endrepeat
    LIST_END
ListWorst27:
    .repeat 4, i
        RUN CELLS + i * 192, CELL_SRC + i * 384, 384
    .endrepeat
    .repeat 6, i
        RUN CELLS + 768 + i * 160, CELL_SRC + 1536 + i * 320, 320
    .endrepeat
    LIST_END
ListsEnd:

; WHAT IT DOES: Where the vectors nothing should take point: stops there.
Unused:
    bra Unused

.segment "SOURCE": far
; What the ROM DMAs send: two 4,096-byte runs and more; the bytes do not matter.
RomSource:
    .res $8000, $00
