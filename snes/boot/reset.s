; The S-CPU's start: the console and the cartridge's two chips made ready, the SA-1 started.
; The S-CPU's part of the port is the frame's housekeeping (video, sound, pads); the game
; itself runs on the SA-1.

.p816
.include "hardware.inc"
.include "memory.inc"

.export Reset, Nmi, Unused
.import Sa1Reset, Sa1Irq, Sa1Unused

BOOT_BACKDROP = $03E0           ; the colour the empty cartridge shows: full green

.segment "CODE"

; WHAT IT DOES: Runs at power on and reset. Leaves the screen showing one colour, the SA-1
; running from Sa1Reset, the MSU-1 probed and playing track 1, and the vblank NMI on; then
; waits for interrupts forever.
; HOW: native mode, 8-bit A and 16-bit X and Y, stack at $1FFF, direct page 0. The screen is
; blanked before any port is written. The SA-1 is held in reset while its vectors and the
; ROM and RAM mapping are set, then released; the NMI goes on only once the SA-1 says it
; is ready, so both processors count the same frames.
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
    sta INIDISP
    stz NMITIMEN
    jsr ClearPorts
    stz NmiCount
    stz NmiCount+1

    lda #$20
    sta SA1_CCNT                ; the SA-1 stays in reset
    ldx #Sa1Reset
    stx SA1_CRV
    ldx #Sa1Unused
    stx SA1_CNV
    ldx #Sa1Irq
    stx SA1_CIV
    stz SA1_CXB                 ; ROM megabytes 0 to 3 in their own places
    lda #$01
    sta SA1_DXB
    inc a
    sta SA1_EXB
    inc a
    sta SA1_FXB
    stz SA1_BMAPS
    lda #$80
    sta SA1_SWBE
    stz SA1_BWPA
    lda #$FF
    sta SA1_SIWP
    stz SA1_SIE
    lda #$A0
    sta SA1_SIC

    jsr ProbeMsu
    stz BootSa1Ready
    stz SA1_CCNT                ; the SA-1 runs
@starting:
    lda BootSa1Ready            ; no frame is counted before the SA-1 can be told of it
    beq @starting

    stz CGADD
    lda #<BOOT_BACKDROP
    sta CGDATA
    lda #>BOOT_BACKDROP
    sta CGDATA
    lda #$0F
    sta INIDISP
    lda #$81
    sta NMITIMEN
@wait:
    wai
    bra @wait

; WHAT IT DOES: Puts every S-PPU and S-CPU port the port does not set later into a known
; state: no layers, no windows, no colour math, scroll and Mode 7 zero.
; HOW: $2101-$210C, $2123-$2133 and $4202-$420D get zero; the scroll and Mode 7 ports
; ($210D-$2114, $211B-$2120) are written twice, as they latch two bytes.
; Entry: 8-bit A, 16-bit X. Exit: A, X changed.
ClearPorts:
    ldx #$0000
@once:
    stz OBSEL,x                 ; $2101-$210C
    inx
    cpx #$000C
    bne @once
    ldx #$0000
@twice:
    stz $210D,x                 ; $210D-$2114
    stz $210D,x
    inx
    cpx #$0008
    bne @twice
    lda #$80
    sta VMAIN
    stz $2116
    stz $2117
    stz $211A
    ldx #$0000
@mode7:
    stz $211B,x                 ; $211B-$2120
    stz $211B,x
    inx
    cpx #$0006
    bne @mode7
    ldx #$0000
@rest:
    stz $2123,x                 ; $2123-$2133
    inx
    cpx #$0011
    bne @rest
    lda #$FF
    sta WRIO
    ldx #$0000
@cpu:
    stz $4202,x                 ; $4202-$420D
    inx
    cpx #$000C
    bne @cpu
    rts

; WHAT IT DOES: Finds the MSU-1 and records what it answers in the boot record: its name,
; the first four bytes of its data file, and its status as track 1 is opened and played.
; HOW: the name is six bytes at $2002. A seek is the four offset bytes; a track is its two
; number bytes; each is followed by a wait on the busy bit it raises.
; Entry: 8-bit A, 16-bit X. Exit: A, X changed.
ProbeMsu:
    stz BootMsuFound
    ldx #$0000
@name:
    lda MSU_ID,x
    cmp MsuName,x
    bne @done
    inx
    cpx #$0006
    bne @name
    lda #$01
    sta BootMsuFound

    stz MSU_SEEK
    stz MSU_SEEK+1
    stz MSU_SEEK+2
    stz MSU_SEEK+3
@seeking:
    bit MSU_STATUS
    bmi @seeking
    ldx #$0000
@data:
    lda MSU_READ
    sta BootMsuData,x
    inx
    cpx #$0004
    bne @data

    lda #$01
    sta MSU_TRACK
    stz MSU_TRACK+1
@opening:
    bit MSU_STATUS
    bvs @opening
    lda MSU_STATUS
    sta BootMsuOpened
    lda #$FF
    sta MSU_VOLUME
    lda #$03
    sta MSU_CONTROL
    lda MSU_STATUS
    sta BootMsuPlaying
@done:
    rts

MsuName:
    .byte "S-MSU1"

; WHAT IT DOES: The vblank interrupt: counts the frame and tells the SA-1 of it.
; HOW: the NMI is acknowledged by reading RDNMI; the SA-1 is told by its interrupt line.
; Entry: interrupt. Exit: RTI; every register as it was.
Nmi:
    rep #$30
.a16
    pha
    phb
    phd
    phk
    plb
    lda #$0000
    tcd
    inc NmiCount
    sep #$20
.a8
    lda RDNMI
    lda #$80
    sta SA1_CCNT
    rep #$20
.a16
    pld
    plb
    pla
    rti

; WHAT IT DOES: Where the vectors nothing should take point: stops there.
.a8
Unused:
    bra Unused
