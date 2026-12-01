; The SA-1's start. The SA-1 is the processor the game runs on: ROM, its internal RAM and
; BW-RAM are all it can reach, so nothing here touches the console's own ports.

.p816
.include "hardware.inc"
.include "memory.inc"

.export Sa1Reset, Sa1Irq, Sa1Unused

.segment "CODE"

; WHAT IT DOES: Runs when the S-CPU releases the SA-1. Opens its RAM for writing, signs the
; boot record, clears its frame count, lets the S-CPU's frame interrupt in and says it is
; ready; then waits for interrupts forever.
; HOW: native mode, 8-bit A and 16-bit X and Y. Internal RAM is write-protected at reset,
; so it is opened before the stack (at its top) is first used. The direct page is the
; start of internal RAM.
; Entry: the SA-1's reset. Exit: never.
.a8
.i16
Sa1Reset:
    sei
    clc
    xce
    rep #$18
    sep #$20
    lda #$FF
    sta SA1_CIWP
    lda #$80
    sta SA1_CBWE
    stz SA1_BMAP
    ldx #IRAM_STACK_TOP
    txs
    pea IRAM
    pld
    ldx #$0000
@sign:
    lda Signature,x
    sta BootSignature,x
    inx
    cpx #$0009
    bne @sign
    stz Sa1FrameCount
    stz Sa1FrameCount+1
    lda #$80
    sta SA1_CIC
    sta SA1_CIE
    lda #$01
    sta BootSa1Ready
    cli
@wait:
    wai
    bra @wait

Signature:
    .byte "RONDO SA1"

; WHAT IT DOES: The S-CPU's frame interrupt: counts the frame.
; HOW: acknowledged by SA1_CIC bit 7.
; Entry: interrupt. Exit: RTI; every register as it was.
Sa1Irq:
    rep #$30
.a16
    pha
    sep #$20
.a8
    lda #$80
    sta SA1_CIC
    rep #$20
.a16
    inc Sa1FrameCount
    pla
    rti

; WHAT IT DOES: Where the SA-1's NMI vector points while nothing uses it: stops there.
.a8
Sa1Unused:
    bra Sa1Unused
