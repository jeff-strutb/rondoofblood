; The kernel's boot, both processors (ENGINE.md section 1). Raw bank-0 code (the vectors are 16 bits): the S-CPU's reset, the SA-1's reset,
; its interrupt and its frame loop. The S-CPU's blank is kernel_scpu_nmi.s, its main loop kernel_scpu_main.s. Replaces snes/boot/reset.s and sa1.s
; in the --game build (header.s and ports.s stay).

.p816
.include "hardware.inc"
.include "memory.inc"
.include "engine.inc"

.export Reset, Unused, Sa1Reset, Sa1Irq, Sa1Unused
.import ClearPorts, Main
.import MsuInit, SpcInit
.import Sa1Boot__L, Sa1GameFrame__L
.import Sa1LateProbe, HaltScreen

.segment "CODE"

; WHAT IT DOES: The S-CPU's start: the console and the cartridge's chips made ready, the engine's BW-RAM zeroed and its queues emptied, the
; PPU shadow set to the General profile with the screen forced off, the MSU-1 and the SPC700 started, the SA-1 released; then the blank
; interrupt on at the end of a blank, and the main loop.
; HOW: native mode, 16-bit X and Y, stack $1FFF, direct page 0, data bank 0. The SA-1 is held in reset while its vectors, the ROM and
; BW-RAM mapping are set; the BW-RAM bank $41 is cleared with one block move (the SA-1 is not running); OAM is all hidden (Y $E0).
; Entry: reset. Exit: never.
Reset:
.a8
.i8
    sei
    clc
    xce
    rep #$18
.i16
    sep #$20
.a8
    ldx #$1FFF
    txs
    pea $0000
    pld
    pea $0000
    plb
    plb
    lda #$8F
    sta INIDISP
    stz NMITIMEN
    lda #$CB                    ; the S-CPU's wait in WRAM (SCPU_WAIT: WAI, RTS): while it waits there its bus address is not ROM, so the SA-1's ROM
    sta SCPU_WAIT               ; fetches take 1 cycle, not 2 (snes/native_plan/snes_facts.md 9.2)
    lda #$60
    sta SCPU_WAIT+1
    jsr ClearPorts

    lda #$20
    sta SA1_CCNT                ; the SA-1 stays in reset
    ldx #Sa1Reset
    stx SA1_CRV
    ldx #Sa1LateProbe
    stx SA1_CNV                 ; the S-CPU's way to ask where a late frame is (kernel_halt.s)
    ldx #Sa1Irq
    stx SA1_CIV
    stz SA1_CXB                 ; ROM megabytes 0 to 3 in their own places
    lda #$01
    sta SA1_DXB
    inc a
    sta SA1_EXB
    inc a
    sta SA1_FXB
    lda #S_CPU_BWRAM_BLOCK
    sta SA1_BMAPS               ; the S-CPU's $6000 window: BW-RAM block 3 ($40:6000-$7FFF), the sound driver's direct page (engine.inc SND_DP)
    lda #$80
    sta SA1_SWBE
    stz SA1_BWPA
    lda #$FF
    sta SA1_SIWP
    stz SA1_SIE
    lda #$A0
    sta SA1_SIC

    lda #$00                    ; BW-RAM bank $41: all zero (one block move: $41:0000 := 0, then $41:0001 := $41:0000 ...)
    sta f:ENG
    rep #$30
.a16
.i16
    ldx #$0000
    ldy #$0001
    lda #$FFFE
    mvn #$41, #$41
    pea $0000
    plb
    plb                         ; MVN left the data bank at $41
    sep #$20
.a8
    ldx #$0000                  ; every OAM entry hidden: Y $E0 (the high table stays zero)
@hide:
    lda #$E0
    sta f:EngOam+1,x
    inx
    inx
    inx
    inx
    cpx #$0200
    bne @hide
    lda #$FF                    ; the queues empty: a record can never begin with $FFFF
    sta f:EngVq0
    sta f:EngVq0+1
    sta f:EngVq1
    sta f:EngVq1+1
    sta f:EngVq2
    sta f:EngVq2+1
    sta f:EngBulk
    sta f:EngBulk+1
    lda #$80
    sta f:EngDisplayWant        ; the screen off until the game turns it on
    lda #$01
    sta f:EngHdmaShown          ; the SA-1 builds set 0 first, the first blank shows it
    lda #$0F
    sta f:EngPpu+PPU_INIDISP
    lda #$01
    sta f:EngPpu+PPU_BGMODE     ; Mode 1
    lda #(($3000 >> 10) << 2) | $03
    sta f:EngPpu+PPU_BG1SC      ; General profile: BG1 map $3000, 64 x 64
    lda #($5000 >> 10) << 2
    sta f:EngPpu+PPU_BG2SC      ; the HUD map $5000, 32 x 32
    lda #(($4000 >> 12) << 4) | ($0000 >> 12)
    sta f:EngPpu+PPU_BG12NBA    ; BG1 tiles $0000, HUD tiles $4000
    lda #$13
    sta f:EngPpu+PPU_TM         ; BG1, BG2 (the HUD) and OBJ
    lda #$03
    sta f:EngObsel              ; OBJ tables at $6000, 16 x 16 large
    lda #$01
    sta f:EngPpuDirty
    sta f:EngOamOn

    jsr MsuInit                 ; the sound agents' (snes/sound/msu.s, spc/apu.s); before the SA-1 posts anything
    jsr SpcInit
    lda #$80
    sta SA1_SIE                 ; the SA-1's interrupt to the S-CPU on (SCpuIrq, kernel_scpu_main.s: the paged-cell copy), before the SA-1 can ask
    cli
    stz SA1_CCNT                ; the SA-1 runs
@starting:
    lda f:EngHalt
    beq @running
    jmp HaltScreen              ; the SA-1 stopped before its first frame
@running:
    lda f:EngSa1Ready
    beq @starting

@notvblank:                     ; the blank interrupt goes on at the end of a blank, so that its first run is a whole one
    bit HVBJOY
    bmi @notvblank
@vblank:
    bit HVBJOY
    bpl @vblank
@out:
    bit HVBJOY
    bmi @out
    lda RDNMI
    lda #$81
    sta NMITIMEN                ; the NMI and the pad's automatic read
    cli
    jmp Main

; WHAT IT DOES: Where the vectors nothing should take point: stops there.
.a8
Unused:
.a8
.i8
    bra Unused

; WHAT IT DOES: The SA-1's start: its RAM and BW-RAM opened, the stack at the top of internal RAM, the S-CPU's interrupt let in; it says it
; is ready, runs the game's start (Sa1Boot: KernelStart and the first frame's video part) and then each video frame (Sa1GameFrame)
; when the S-CPU's blank asks, forever.
; HOW: native mode, 8-bit A, 16-bit X and Y; internal RAM is write-protected at reset, so it is opened before the stack is used. The direct page
; is $3000 (the converted routines' convention), the data bank 0. EngWait is set until the game's start is through, so a blank that finds no
; frame is not counted late. The S-CPU's interrupt only wakes the SA-1 (WAI) and sets EngFrameGo there; the frame runs here, not in the interrupt.
; Entry: the SA-1's reset. Exit: never.
Sa1Reset:
.a8
.i8
    sei
    clc
    xce
    rep #$18
.i16
    sep #$20
.a8
    lda #$FF
    sta SA1_CIWP
    lda #$80
    sta SA1_CBWE
    stz SA1_BMAP
    ldx #IRAM_STACK_TOP
    txs
    pea IRAM
    pld
    pea $0000
    plb
    plb
    lda #$01
    sta f:EngWait
    lda #$90
    sta SA1_CIC
    sta SA1_CIE                 ; the S-CPU's interrupt in (bit 7) and its NMI (bit 4: Sa1LateProbe)
    lda #$01
    sta f:EngSa1Ready
    cli
    sep #$30
    .a8
    .i8
    jsl Sa1Boot__L
    rep #$10
    .i16
    lda #$01
    sta f:EngFrameDone          ; frame 0's queues are the first blank's
    lda #$00
    sta f:EngWait
@loop:
    wai
    lda f:EngFrameGo
    beq @loop
    lda #$00
    sta f:EngFrameGo
    sep #$30
    .a8
    .i8
    jsl Sa1GameFrame__L
    rep #$10
    .i16
    lda f:EngLoadSeen
    beq @notyet
    lda f:EngBlankAck
    bne @notyet
    lda #$01
    sta f:EngLateArmed          ; a frame has finished with the screen on since the first room or scene load
@notyet:
    rep #$20
.a16
    lda f:EngSa1Frames
    inc a
    sta f:EngSa1Frames
    sep #$20
.a8
    lda #$01
    sta f:EngFrameDone
    bra @loop

; WHAT IT DOES: The S-CPU's frame interrupt, taken by the SA-1: acknowledges it and tells the loop (EngFrameGo is already set by the blank;
; this only wakes the WAI).
; Entry: interrupt. Exit: RTI; every register as it was.
Sa1Irq:
.a8
.i8
    php
    sep #$20
.a8
    pha
    lda #$80
    sta SA1_CIC
    pla
    plp
    rti

; WHAT IT DOES: Where the SA-1's NMI vector points while nothing uses it: stops there.
.a8
Sa1Sink:
Sa1Unused:
    bra Sa1Unused
