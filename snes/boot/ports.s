; The S-PPU's and the S-CPU's ports put into a known state: shared by the S-CPU's start and the
; test cartridges.

.p816
.include "hardware.inc"

.export ClearPorts

.segment "CODE"

.a8
.i16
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
