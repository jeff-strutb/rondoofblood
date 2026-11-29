; scpu.s -- the S-CPU: the cart's start, and in each vertical blank the PPU's part of the frame the SA-1 drew:
; it moves the SA-1's buffers (CGRAM, OAM, the tilemap rows that changed, the tile uploads it queued) with DMA,
; sets the registers it left (native.inc), reads the pad, and gives the SA-1 its frame interrupt.
;
; The S-CPU runs from work RAM ($00:0200) so its loop does not hold the SA-1 off the ROM.

.p816
.smart -
.include "native.inc"

.import Sa1Reset, Sa1Irq, Sa1Nmi
.import __SCPU_LOAD__, __SCPU_RUN__, __SCPU_SIZE__

IR      = $3000                 ; I-RAM as the S-CPU sees it: IR+TrapCode etc.

.segment "SCPUBOOT"
.a8
.i8

Reset:
    sei
    clc
    xce
    rep #$38
    .a16
    .i16
    ldx #$01FF
    txs
    lda #$0000
    tcd
    sep #$20
    .a8
    lda #$80
    sta $2100                   ; forced blank
    stz $4200
    rep #$30
    .a16
    lda #__SCPU_SIZE__-1
    ldx #.loword(__SCPU_LOAD__)
    ldy #.loword(__SCPU_RUN__)
    mvn #^__SCPU_LOAD__, #$00
    sep #$20
    .a8
    phk
    plb
    lda #$20
    sta $2200                   ; the SA-1 held in reset while it is set up
    rep #$20
    .a16
    lda #.loword(Sa1Reset)
    sta $2203
    lda #.loword(Sa1Nmi)
    sta $2205
    lda #.loword(Sa1Irq)
    sta $2207
    sep #$20
    .a8
    stz $2220                   ; the Super MMC at its power-on banks: $C0-$FF the 4 MB, $00-$1F:$8000 the first MB
    lda #$01
    sta $2221
    lda #$02
    sta $2222
    lda #$03
    sta $2223
    stz $2224                   ; BMAPS
    lda #$80
    sta $2226                   ; SBWE: the S-CPU writes BW-RAM
    stz $2228
    lda #$FF
    sta $2229                   ; SIWP: the S-CPU writes I-RAM
    stz $2201
    ldx #$0000
@iram:
    stz $3000,x
    inx
    cpx #$0800
    bne @iram
    jml Boot

NmiRom:
    jml Nmi
IrqRom:
CopRom:
    rti

.segment "SCPU"
.a8
.i16

Boot:
    ; VRAM, CGRAM and OAM cleared by DMA from a zero byte
    stz Zero
    lda #$80
    sta $2115
    stz $2116
    stz $2117
    ldx #$1809                  ; fixed source, $2118/9
    stx $4300
    ldx #.loword(Zero)
    stx $4302
    stz $4304
    ldx #$0000                  ; 65536 bytes
    stx $4305
    lda #$01
    sta $420B
    stz $2121
    ldx #$2208
    stx $4300
    ldx #$0200
    stx $4305
    lda #$01
    sta $420B
    stz $2102
    stz $2103
    ldx #$0408
    stx $4300
    ldx #$0220
    stx $4305
    lda #$01
    sta $420B
    ; the picture: mode 1; BG1 64 x 64 tilemap at word $0000, its tiles from word $1000; objects 16 x 16 and
    ; 32 x 32 (the census: the two sizes that build all six of the PC Engine's shapes), at word $4000
    lda #$01
    sta $2105
    lda #$03
    sta $2107
    lda #$01
    sta $210B
    lda #$A2
    sta $2101
    stz $212C
    stz $2133
    lda #$80
    sta IR+VInidisp
    stz $2200                   ; the SA-1 runs
    lda #$81
    sta $4200                   ; NMI and the pad's auto-read on
Main:
    wai
    bra Main

Nmi:
    rep #$30
    .a16
    .i16
    pha
    phx
    phy
    phb
    phd
    lda #$0000
    tcd
    sep #$20
    .a8
    phk
    plb
    lda $4210
    lda IR+FrameReady
    beq @regs
    stz IR+FrameReady
    lda IR+VCgDirty
    beq :+
    stz IR+VCgDirty
    stz $2121
    ldx #$2200                  ; CGRAM from the SA-1's buffer in BW-RAM
    stx $4300
    ldx #.loword(CgBuf)
    stx $4302
    lda #^CgBuf
    sta $4304
    ldx #$0200
    stx $4305
    lda #$01
    sta $420B
:   lda IR+VOamDirty
    beq :+
    stz IR+VOamDirty
    stz $2102
    stz $2103
    ldx #$0400
    stx $4300
    ldx #.loword(OamBuf)
    stx $4302
    lda #^OamBuf
    sta $4304
    ldx #$0220
    stx $4305
    lda #$01
    sta $420B
:   jsr MoveMap
@regs:
    lda IR+VInidisp
    sta $2100
    lda IR+VTm
    sta $212C
    lda IR+VBg1H
    sta $210D
    lda IR+VBg1H+1
    sta $210D
    lda IR+VBg1V
    sta $210E
    lda IR+VBg1V+1
    sta $210E
@pad:
    lda $4212
    and #$01
    bne @pad
    ldx $4218
    stx IR+PadNow
    lda IR+SaReady
    beq :+
    lda #$80
    sta $2200                   ; the SA-1's frame interrupt
:   rep #$30
    .a16
    .i16
    pld
    plb
    ply
    plx
    pla
    rti

; BG1's tilemap: each group of four rows MapBuf marks (VMapDirty, 16 bits) is two 256-byte blocks, its left
; screen's and its right's (MapBuf is in the SNES's layout: native/map.s); at most six groups a vertical blank,
; the rest the next.
MoveMap:
    rep #$20
    .a16
    lda IR+VMapDirty
    sta MapBits
    lda #6
    sta MapBudget
    ldx #$0000
@g:
    lsr MapBits
    bcc @next
    lda MapBudget
    beq @out
    dec MapBudget
    txa
    and #$0007
    xba
    lsr a                       ; x 128 words: four rows of 32
    cpx #8
    bcc :+
    ora #$0800                  ; the lower two screens
:   sta MapWord
    jsr MoveMapBlock
    lda MapWord
    ora #$0400                  ; the right screen
    sta MapWord
    jsr MoveMapBlock
    lda f:Bit16,x               ; the group moved
    eor #$FFFF
    and IR+VMapDirty
    sta IR+VMapDirty
@next:
    inx
    cpx #16
    bne @g
@out:
    sep #$20
    .a8
    rts

MoveMapBlock:
    .a16
    lda MapWord
    sta $2116
    asl a
    clc
    adc #.loword(MapBuf)
    sta $4302
    sep #$20
    .a8
    lda #$80
    sta $2115
    lda #^MapBuf
    sta $4304
    lda #$01
    sta $4300
    lda #$18
    sta $4301
    rep #$20
    .a16
    lda #$0100
    sta $4305
    sep #$20
    .a8
    lda #$01
    sta $420B
    rep #$20
    .a16
    rts

Bit16:
    .word $0001, $0002, $0004, $0008, $0010, $0020, $0040, $0080
    .word $0100, $0200, $0400, $0800, $1000, $2000, $4000, $8000

MapBits:
    .word 0
MapBudget:
    .word 0
MapWord:
    .word 0
Zero:
    .byte 0

.segment "VECTORS"
    .word 0, 0                  ; $FFE0
    .word .loword(CopRom)       ; $FFE4 COP
    .word .loword(CopRom)       ; $FFE6 BRK
    .word 0                     ; $FFE8
    .word .loword(NmiRom)       ; $FFEA NMI
    .word 0                     ; $FFEC
    .word .loword(IrqRom)       ; $FFEE IRQ
    .word 0, 0, 0, 0            ; $FFF0
    .word .loword(CopRom)       ; $FFF8
    .word 0                     ; $FFFA
    .word .loword(Reset)        ; $FFFC RESET
    .word .loword(IrqRom)       ; $FFFE
