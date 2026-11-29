; sa1.s -- the SA-1's own code: its start, the frame interrupt the S-CPU gives it at each vertical blank, and
; the stops (a site native.py could not resolve, or a native routine not written yet).

.p816
.smart -
.include "native.inc"
.export Sa1Reset, Sa1Irq, Sa1Nmi, NativeTrap, NativeMissing, Sa1Brk
ProfIdx = $43E000                ; the profile's ring index (bytes)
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
    lda #$FFFF                  ; no PC Engine sprite cell has an OAM slot yet in either window (native.inc
    ldx #$03FE                  ; CellSlotW)
:   sta f:CellSlotW,x
    dex
    dex
    bpl :-
    ldx #$01FE                  ; the cell slots of both windows: no cell in any (sprites.s)
:   sta f:SlotCellW,x
    dex
    dex
    bpl :-
    lda #$0000                  ; none used
    ldx #$00FE
:   sta f:SlotFrameW,x
    dex
    dex
    bpl :-
    lda #$0000
    sta f:SprFrame
    sta f:$000434               ; sprites.s TableOn: no table open
    lda #128                    ; sprites.s OamHigh: both buffers' tables filled every entry
    sta f:$00043C
    sta f:$00043E
    lda #$0000
    sta f:$421700               ; sprites.s VWait (diagnosis)
    sta f:$421702
    ldx #$003E                  ; no slot used by either buffer's table (native.inc SlotUseW)
:   sta f:SlotUseW,x
    dex
    dex
    bpl :-
    sta f:SlotCursor
    lda #$FFFF                  ; no PC Engine sprite palette in a SNES one
    ldx #$000E
:   sta f:PalSlotOf,x
    dex
    dex
    bpl :-
    sta f:SlotPal
    sta f:SlotPal+2
    sta f:SlotPal+4
    sta f:SlotPal+6
    lda #$0000
    sta f:SlotPalFrame
    sta f:SlotPalFrame+2
    sta f:SlotPalFrame+4
    sta f:SlotPalFrame+6
    lda #$FFFF
    ldx #$007E
:   sta f:$401800,x             ; vram.s PoolOwner: no pool cell taken
    dex
    dex
    bpl :-
    lda #$0000
    ldx #$05FE
:   sta f:CellSrc,x
    dex
    dex
    bpl :-
    sep #$30
    .a8
    .i8
    pea $4040
    plb
    plb
    lda #$68
    sta z:$DB                   ; zRamBaseBank
.ifdef PROFILE
    lda #$00                    ; the profile (ncart.py --prof): the SA-1's timer at H 200 of every line, its IRQ
    sta f:ProfIdx               ; recording where the SA-1 was (Sa1Irq)
    sta f:ProfIdx+1
    lda #$C8
    sta f:$002212               ; HCNT
    lda #$00
    sta f:$002213
    lda #$01
    sta f:$002210               ; TMC: H timer, HV mode
    lda #$C0
    sta f:$00220A               ; CIE: the S-CPU's interrupt and the timer's
.else
    lda #$80
    sta f:$00220A               ; CIE: the S-CPU's interrupt on
.endif
    lda #$01
    sta f:SaReady
    jml Native_KernelStart

; The S-CPU's IRQ, once a frame at its NMI: the PC Engine's vertical blank interrupt. The game's handler is
; entered as the VDC's interrupt enters it; the time is logged around the outer one (a frame that overruns
; takes the next interrupts nested, as the original does).
Sa1Irq:
.ifdef PROFILE
    php                         ; the timer's interrupt: where the SA-1 was (PB:PC) into the ring at $43:0000
    rep #$20                    ; (A whole: an 8-bit A's hidden high byte kept too)
    .a16
    pha
    sep #$20
    .a8
    lda f:$002301               ; CFR: bit 6 the timer
    bit #$40
    beq @frame
    and #$80                    ; CIC: the timer's interrupt taken; the S-CPU's kept as it is (a clear bit in CIC
    eor #$C0                    ; arms an interrupt again): taken already unless its flag is up
    sta f:$00220B
    rep #$30
    .a16
    .i16
    phx
    lda f:ProfIdx
    tax
    lda 7,s                     ; PC (the IRQ's frame: P, PC, PB above our P, A (2), X (2))
    sta f:$430000,x
    lda 9,s                     ; PB (and the byte above)
    sta f:$430002,x
    txa
    clc
    adc #4
    cmp #$E000
    bcc :+
    lda #$0000
:   sta f:ProfIdx
    plx
    pla
    plp
    rti
@frame:
    rep #$20
    .a16
    pla
    plp
.endif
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
    lda f:IrqCount              ; where each interrupt came in (PB, PC, the data bank and the stack), in a ring
    and #$003F                  ; of 64 at $40:0C00, by interrupt (diagnosis; nlook.py prints the last ones)
    asl a
    asl a
    asl a
    tax
    lda 11,s
    sta f:$400C00,x
    lda 13,s
    sta f:$400C02,x
    lda 4,s
    sta f:$400C03,x
    tsc
    sta f:$400C04,x
    lda f:InFrame
    sta f:$400C06,x
    tsc                         ; a stack run down to $0140: stopped, with where the interrupt came in
    cmp #$0140
    bcs :+
    lda 11,s
    sta f:TrapWhere
    lda 13,s
    sta f:TrapWhere+2
    lda #$FFF0
    sta f:TrapCode
    sei
@stop:
    bra @stop
:   sep #$30
    .a8
    .i8
    pea $4040
    plb
    plb
.ifdef PROFILE
    lda f:$002301               ; CIC: the S-CPU's interrupt taken; the timer's kept as it is (see above)
    and #$40
    eor #$C0
.else
    lda #$80
.endif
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
    rep #$30                    ; the stack's depth kept by nesting level, checked when the frame returns
    .a16                        ; (diagnosis: a handler that returns with the stack moved stops the SA-1)
    .i16
    lda f:InFrame
    and #$000F
    asl a
    tax
    tsc
    sta f:$400BE0,x
    sep #$30
    .a8
    .i8
    jsl NativeFrame
    rep #$30
    .a16
    .i16
    lda f:InFrame
    and #$000F
    asl a
    tax
    tsc
    cmp f:$400BE0,x
    beq :+
    sta f:NativeScratch+$D2
    lda #$FFEF
    sta f:TrapCode
    sei
@hang:
    bra @hang
:   sep #$30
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
    lda #$34
    sta f:$400BF0
    rep #$30
    .a16
    .i16
    pld
    plb
    ply
    plx
    pla
    pha                         ; the frame's return: into the code banks ($C1-$C7) or bank $00, else stopped
    php                         ; (diagnosis)
    sep #$20
    .a8
    lda 7,s
    beq @ok
    cmp #$C1
    bcc @notcode
    cmp #$C8
    bcc @ok
@notcode:
    sei
    lda #$EE
    sta f:TrapCode
    lda #$FF
    sta f:TrapCode+1
    lda 7,s
    sta f:TrapWhere+2
    rep #$20
    .a16
    lda 5,s
    sta f:TrapWhere
    tsc
    sta f:NativeScratch+$D2
@bad:
    bra @bad
@ok:
    plp
    pla
    rti

Sa1Nmi:
    rti

; BRK or COP on the SA-1 (the vectors at $FFE4-$FFE6 and $FFFE; the S-CPU takes neither): nothing the game's code
; holds, so the SA-1 ran into something not code. It stops, with where (diagnosis): native mode, PB at 4,s and PC at
; 2-3,s; emulation, PC at 2-3,s.
Sa1Brk:
    sei
    rep #$30
    .a16
    .i16
    lda 2,s
    sta f:TrapWhere
    sep #$20
    .a8
    lda 4,s
    sta f:TrapWhere+2
    rep #$20
    .a16
    tsc
    sta f:NativeScratch+$D2
    lda #$FFEC
    sta f:TrapCode
@stop:
    bra @stop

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
