; sa1.s -- the SA-1's own code: its start, the frame interrupt the S-CPU gives it at each vertical blank, and
; the stops (a site native.py could not resolve, or a native routine not written yet).

.p816
.smart -
.include "native.inc"
.export Sa1Reset, Sa1Irq, Sa1Nmi, NativeTrap, NativeMissing
.import Native_KernelStart, NativeFrame, BW40Image

.segment "SA1CODE"
.a8
.i8

; The SA-1 starts here (the S-CPU set the vector and released it). Bank $40 is laid out as native.py's Homes
; says: work RAM, the kernel ($69, $6A) and the stage's banks $6B, $6D and $6E at their logical addresses, the
; bytes the disc puts there (BW40Image, built by cart.py); zRamBaseBank is $68, as the boot program leaves it
; on a 3.0 card; then the kernel's start.
Sa1Reset:
    sei
    clc
    xce
    rep #$30
    .a16
    .i16
    lda #$0000
    tcd
    ldx #$01FF
    txs
    sep #$20
    .a8
    pea $0000
    plb
    plb
    lda #$80
    sta a:$2227                 ; CBWE: the SA-1 writes BW-RAM
    lda #$FF
    sta a:$222A                 ; CIWP: the SA-1 writes all of I-RAM
    stz a:$2210                 ; TMC: H/V counters, no timer interrupt
    lda #$80
    sta a:$220B                 ; clear an interrupt from the S-CPU
    rep #$20
    .a16
    lda #$C000-1                ; $40:2000-$DFFF
    ldx #.loword(BW40Image)
    ldy #$2000
    mvn #^BW40Image, #$40
    sep #$30
    .a8
    .i8
    pea $4040
    plb
    plb
    lda #$68
    sta z:$DB                   ; zRamBaseBank
    lda #$80
    sta f:$00220A               ; CIE: the S-CPU's interrupt on
    lda #$01
    sta f:SaReady
    jml Native_KernelStart

; The S-CPU's IRQ, once a frame at its NMI: the PC Engine's vertical blank interrupt. The game's handler is
; entered as the VDC's interrupt enters it; the time is logged around the outer one (a frame that overruns
; takes the next interrupts nested, as the original does).
Sa1Irq:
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
    sep #$30
    .a8
    .i8
    pea $4040
    plb
    plb
    lda #$80
    sta f:$00220B               ; CIC: the S-CPU's interrupt taken
    lda f:IrqCount
    inc a
    sta f:IrqCount
    lda f:InFrame
    inc a
    sta f:InFrame
    cmp #$01
    bne @nested
    lda f:IrqCount
    sta f:IrqAtStart
    lda f:$002302               ; the H/V counters latch on this read
    sta f:TimeTmp
    lda f:$002303
    sta f:TimeTmp+1
    lda f:$002304
    sta f:TimeTmp+2
    lda f:$002305
    sta f:TimeTmp+3
@nested:
    jsl NativeFrame
    sep #$30
    .a8
    .i8
    lda f:InFrame
    dec a
    sta f:InFrame
    bne @out
    rep #$30
    .a16
    .i16
    lda f:TimeIdx
    tax
    lda f:TimeTmp
    sta f:TimeLog,x
    lda f:TimeTmp+2
    sta f:TimeLog+2,x
    sep #$20
    .a8
    lda f:$002302
    sta f:TimeLog+4,x
    lda f:$002303
    sta f:TimeLog+5,x
    lda f:$002304
    sta f:TimeLog+6,x
    lda f:$002305
    sta f:TimeLog+7,x
    rep #$20
    .a16
    txa
    lsr
    lsr
    lsr
    tax
    sep #$20
    .a8
    lda f:IrqCount
    sec
    sbc f:IrqAtStart
    sta f:TimeK,x
    rep #$20
    .a16
    txa
    asl
    asl
    asl
    clc
    adc #8
    and #$01FF
    sta f:TimeIdx
    lda f:SaFrames
    inc a
    sta f:SaFrames
    sep #$20
    .a8
    lda #$01
    sta f:FrameReady
@out:
    rep #$30
    .a16
    .i16
    pld
    plb
    ply
    plx
    pla
    rti

Sa1Nmi:
    rti

; jsl NativeTrap, .word n: a site native.py could not resolve was reached. The SA-1 stops, with the number in
; TrapCode and where in TrapWhere (snesbox: iram; look.py names it).
NativeTrap:
    sei
    rep #$30
    .a16
    .i16
    lda 1,s
    sta f:TrapWhere
    sep #$20
    .a8
    lda 3,s
    sta f:TrapWhere+2
    rep #$20
    .a16
    phd
    lda #$0300
    tcd
    lda f:TrapWhere
    inc a
    sta z:$F0
    sep #$20
    .a8
    lda f:TrapWhere+2
    sta z:$F2
    rep #$20
    .a16
    lda [$F0]
    sta f:TrapCode
@stop:
    bra @stop

; jsl NativeMissing, .word n: a native routine not written yet (stubs.s; game.json natives_missing[n]).
NativeMissing:
    sei
    rep #$30
    .a16
    .i16
    lda 1,s
    sta f:TrapWhere
    sep #$20
    .a8
    lda 3,s
    sta f:TrapWhere+2
    rep #$20
    .a16
    lda #$0300
    tcd
    lda f:TrapWhere
    inc a
    sta z:$F0
    sep #$20
    .a8
    lda f:TrapWhere+2
    sta z:$F2
    rep #$20
    .a16
    lda [$F0]
    ora #$8000
    sta f:TrapCode
@stop:
    bra @stop
