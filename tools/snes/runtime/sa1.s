; sa1.s -- the SA-1's side of the prototype: its boot, the frame interrupt, and the hardware layer the
; translated game calls in place of the HuC6280's MPRs, block moves, VDC, VCE and the System Card.
;
; The game runs in native mode, A, X and Y 8-bit, D = $6000 (its zero page, BW-RAM block 1 seen through
; BMAP), S = $61xx (its stack), the data bank $40. Each helper saves everything, works with D = $3000
; (I-RAM) and the data bank $00, and puts everything back; interrupts stay off inside a helper, since the
; frame interrupt runs game code that uses the same helpers.

.p816
.smart -
.a8
.i8
.include "iram.inc"

.import EntryTable, EntryCount
.export HwFar, HwTam, HwTma, HwBlock, HwTst, HwSt0, HwSt1, HwSt2
.export HwStA, HwStX, HwStY, HwStZ, HwLdA, HwLdX, HwLdY, HwTsb, HwTrb, HwIoRead
.export HwCallInd, HwJmpDyn, HwJmpInd, HwRtsDispatch, HwTrapBranch, HwTrapInsn, Trap
.export Sa1Reset, Sa1Irq, Sa1Nmi
.export ProfEnd, Lookup, ReadPce, WritePce, PortWrite, PortRead, CopySectors, RingPut, ProtoStart
.import HomeBank, HomeHi
.import ProtoEntry

DISC_BANK   = $D0               ; ROM $100000: track 02's user sectors from 0, as the SA-1 sees them

; stack offsets after ENTER
S_Y = 1
S_X = 2
S_A = 3
S_D = 4
S_B = 6
S_P = 7
S_RET = 8

.macro ENTER
    php
    sei
    phb
    phd
    pha
    phx
    phy
    pea $3000
    pld
    pea $0000
    plb
    plb
.ifdef PROF
    lda a:$2302                 ; latch
    sta a:ProfH
    lda a:$2303
    sta a:ProfH+1
    lda a:$2304
    sta a:ProfV
    lda a:$2305
    sta a:ProfV+1
.endif
.ifdef DIAG
    lda 8,s
    sta a:LastRet
    lda 9,s
    sta a:LastRet+1
    lda 10,s
    sta a:LastRet+2
    rep #$30
    .a16
    .i16
    tsc
    sta a:LastS
    lda a:TraceIdx
    bmi :+                      ; frozen: the stack left its page earlier
    and #$1FF8
    tax
    lda 8,s
    sta f:TRACE,x
    lda 9,s
    sta f:TRACE+1,x
    lda a:LastS
    sta f:TRACE+3,x
    lda a:InFrame
    sta f:TRACE+5,x
    lda a:SaFrames
    sta f:TRACE+6,x
    txa
    clc
    adc #8
    and #$1FFF
    sta a:TraceIdx
    lda a:LastS
    cmp #$6100
    bcs :+
    lda a:TraceIdx
    ora #$8000
    sta a:TraceIdx
:   sep #$30
    .a8
    .i8
.endif
.endmacro

.macro LEAVE
.ifdef PROF
    jsr ProfEnd
.endif
    ply
    plx
    pla
    pld
    plb
    plp
    rtl
.endmacro

; the inline bytes: Ptr = the JSL's return address (the last byte of the JSL); [dpPtr],y from y = 1
.macro INLINE
    lda S_RET,s
    sta a:Ptr
    lda S_RET+1,s
    sta a:Ptr+1
    lda S_RET+2,s
    sta a:Ptr+2
.endmacro

.macro SKIP n
    rep #$21
    .a16
    lda S_RET,s
    adc #n
    sta S_RET,s
    sep #$20
    .a8
.endmacro

.macro COUNT k
    rep #$20
    .a16
    inc a:Counters+2*k
    sep #$20
    .a8
.endmacro

.segment "SA1CODE"

; ------------------------------------------------------------------------------------------- boot

Sa1Reset:
    clc
    xce
    rep #$30
    .a16
    .i16
    lda #$3000
    tcd
    ldx #$61FF
    txs
    sep #$30
    .a8
    .i8
    pea $0000
    plb
    plb
    lda #$01
    sta a:$2225                 ; BMAP: BW-RAM block 1 ($40:2000, the work RAM) at $00:6000
    lda #$80
    sta a:$2227                 ; CBWE: the SA-1 writes BW-RAM
    lda #$FF
    sta a:$222A                 ; CIWP: the SA-1 writes all of I-RAM
    lda #$00
    sta a:$2210                 ; TMC: the H/V timer, no timer interrupt
    lda #$80
    sta a:$220B                 ; clear any pending interrupt from the S-CPU
    lda #$01
    sta a:BootStage
    ; the MPRs as the boot program leaves them for the kernel (codemap: kernel MPRs)
    ldx #7
@mpr:
    lda f:BootMpr,x
    sta a:Mpr,x
    tay
    lda HomeBank,y
    sta a:MmuBank,x
    lda HomeHi,y
    sta a:MmuHi,x
    dex
    bpl @mpr
    stz a:VdcSel
    stz a:VdcStatus
    lda #$01
    sta a:IncWord
    stz a:IncWord+1
    stz a:InFrame
    rep #$20
    .a16
    stz a:TimeIdx
    stz a:TrapCode
    stz a:SaFrames
    ldx #0
@cnt:
    stz a:Counters,x
    inx
    inx
    cpx #16
    bne @cnt
    sep #$20
    .a8
    ; the boot program's reads (codemap: the boot table's ops), each sector to the bank its MPRs give it
    ldx #0
@boot:
    lda f:BootReads,x            ; sector low, high; count; bank; offset high
    sta a:Tmp
    lda f:BootReads+1,x
    sta a:Tmp+1
    lda f:BootReads+2,x
    beq @booted
    sta a:Tmp2
    lda f:BootReads+3,x
    sta a:Tmp2+1
    lda f:BootReads+4,x
    phx
    jsr CopySectorsToBank
    plx
    txa
    clc
    adc #5
    tax
    bra @boot
@booted:
    lda #$02
    sta a:BootStage
.ifdef DIAG
    lda #$90
.else
    lda #$80
.endif
    sta a:$220A                 ; CIE: interrupts from the S-CPU on (and its NMI, in DIAG builds)
    lda #$01
    sta a:SaReady
    ; the game: D = $6000, S = $61FF (its stack page), data bank $40, zRamBaseBank as the boot sets it
    jml ProtoStart

ProtoStart:
    rep #$30
    .a16
    .i16
    lda #$6000
    tcd
    ldx #$61FF
    txs
    sep #$30
    .a8
    .i8
    lda #$40
    pha
    plb
    lda #$68
    sta z:$DB                   ; zRamBaseBank
    lda #$03
    sta f:BootStage
    jml ProtoEntry

BootMpr:
    .byte $FF, $F8, $69, $6A, $78, $79, $79, $00

; The boot program's reads: sector (16-bit), count, bank, offset high byte within the bank (0 or $10).
; Banks $75-$77 are read from ROM where they lie (HomeBank), so their read is not repeated.
BootReads:
    .word $0043
    .byte 4, $69, $00
    .word $0047
    .byte 4, $6A, $00
    .word $004B
    .byte 2, $72, $00
    .word $0059
    .byte 4, $78, $00
    .word $005D
    .byte 4, $79, $00
    .word 0
    .byte 0, 0, 0

; Copy Tmp2 (count) sectors from sector Tmp to bank Tmp2+1 at offset A<<8. D = $3000, DBR = $00, 8-bit.
CopySectorsToBank:
    sta a:Ea+1
    stz a:Ea
    ldy a:Tmp2+1                ; the bank
    lda HomeBank,y
    sta a:Ea+2
    lda HomeHi,y
    ora a:Ea+1
    sta a:Ea+1
@one:
    jsr CopyOneSector
    rep #$21
    .a16
    lda a:Tmp
    inc
    sta a:Tmp
    lda a:Ea
    adc #$0800
    sta a:Ea
    sep #$20
    .a8
    dec a:Tmp2
    bne @one
    rts

; One sector (2 KB) from ROM sector Tmp to the 24-bit address Ea, by MVN through the I-RAM stub.
CopyOneSector:
    rep #$30
    .a16
    .i16
    lda a:Tmp                   ; sector * 2048: bank = DISC_BANK + sector / 32, address = (sector % 32) * 2048
    and #$001F
    xba
    asl
    asl
    asl
    tax                         ; source address
    lda a:Tmp
    lsr
    lsr
    lsr
    lsr
    lsr
    sep #$20
    .a8
    clc
    adc #DISC_BANK
    sta a:MvnStub+2             ; source bank
    lda a:Ea+2
    sta a:MvnStub+1             ; destination bank
    lda #$54
    sta a:MvnStub
    lda #$6B
    sta a:MvnStub+3
    rep #$20
    .a16
    ldy a:Ea
    lda #$07FF
    phb
    jsl MvnStub
    plb
    sep #$30
    .a8
    .i8
    rts

CopySectors = CopySectorsToBank

; ------------------------------------------------------------------------------------- the frame

; The S-CPU's IRQ, once a frame at its NMI: the PC Engine's vertical blank. The game's handler (ex_setvec 1)
; is entered as from an interrupt, under a second interrupt frame whose return lands at Sa1FrameEnd, which
; logs the frame's time and returns from the first.
Sa1Irq:
    pha
    lda #$80
    sta f:$00220B               ; CIC: clear the S-CPU's interrupt
    lda f:VdcStatus
    ora #$20
    sta f:VdcStatus
    lda f:IrqCount
    inc a
    sta f:IrqCount              ; vertical blanks seen (a frame that overruns sees the next ones nested)
    lda f:InFrame
    inc a
    sta f:InFrame
    cmp #$01
    bne @nested
    lda f:IrqCount
    sta f:IrqAtStart
.ifdef PROF
    lda f:ProfAcc
    sta f:ProfAt
    lda f:ProfAcc+1
    sta f:ProfAt+1
    lda f:ProfAcc+2
    sta f:ProfAt+2
.endif
    lda f:$002302               ; latch the H/V counters
    sta f:TimeTmp+2
    lda f:$002303
    sta f:TimeTmp+3
    lda f:$002304
    sta f:TimeTmp
    lda f:$002305
    sta f:TimeTmp+1
@nested:
    pla
    phk
    pea Sa1FrameEnd
    php
    jml [IrqVec]

Sa1FrameEnd:
    php
    pha
    phx
    phy
    phb
    pea $0000
    plb
    plb
    lda a:InFrame
    dec a
    sta a:InFrame
    bne @out
    rep #$30
    .a16
    .i16
    ldx a:TimeIdx
    lda a:TimeTmp
    sta a:TimeLog,x
    lda a:TimeTmp+2
    sta a:TimeLog+2,x
    sep #$20
    .a8
    lda a:$2302
    sta a:TimeLog+6,x
    lda a:$2303
    sta a:TimeLog+7,x
    lda a:$2304
    sta a:TimeLog+4,x
    lda a:$2305
    sta a:TimeLog+5,x
    rep #$20
    .a16
    txa
    lsr
    lsr
    lsr
    tay
    sep #$20
    .a8
    lda a:IrqCount
    sec
    sbc a:IrqAtStart
    sta a:TimeK,y               ; the vertical blanks the frame ran past
.ifdef PROF
    rep #$20
    .a16
    tya
    asl
    sta a:Tmp2
    tya
    clc
    adc a:Tmp2
    tay                         ; y * 3
    sep #$20
    .a8
    sec
    lda a:ProfAcc
    sbc a:ProfAt
    sta a:ProfLog,y
    lda a:ProfAcc+1
    sbc a:ProfAt+1
    sta a:ProfLog+1,y
    lda a:ProfAcc+2
    sbc a:ProfAt+2
    sta a:ProfLog+2,y
.endif
    rep #$20
    .a16
    txa
    clc
    adc #8
    and #$01FF
    sta a:TimeIdx
    inc a:SaFrames
    sep #$30
    .a8
    .i8
@out:
    plb
    ply
    plx
    pla
    plp
    rti

; DIAG builds: the S-CPU sends an NMI every frame and this notes where the SA-1 was (a sample of its PC).
; PROF builds: the master clocks since the helper's start (ProfV/ProfH) added to ProfAcc. 8-bit, D = $3000,
; DBR = 0; A, X, Y free (the helper's caller's are on the stack).
ProfEnd:
.ifdef PROF
    lda a:$2302                 ; latch: H to Ea, V read below (latched with it)
    sta a:Ea
    lda a:$2303
    sta a:Ea+1
    rep #$30
    .a16
    .i16
    lda a:$2304
    sec
    sbc a:ProfV
    bpl :+
    clc
    adc #262                    ; the counter's frame wrapped
:   tax                         ; whole lines
    lda a:Ea
    and #$07FF
    asl
    asl
    clc
    adc a:ProfAcc
    sta a:ProfAcc
    bcc :+
    inc a:ProfAcc+2
:   lda a:ProfH
    and #$07FF
    asl
    asl
    sta a:Tmp2
    lda a:ProfAcc
    sec
    sbc a:Tmp2
    sta a:ProfAcc
    bcs @lines
    dec a:ProfAcc+2
@lines:
    cpx #0
    beq @done
    lda a:ProfAcc
    clc
    adc #1364
    sta a:ProfAcc
    bcc :+
    inc a:ProfAcc+2
:   dex
    bra @lines
@done:
    sep #$30
    .a8
    .i8
.endif
    rts

Sa1Nmi:
    rep #$20                    ; (it can come in a helper's 16-bit stretch: A saved whole)
    .a16
    pha
    sep #$20
    .a8
    ; (no CIC write: taking the NMI already blocks it again, and a CIC write with bit 7 clear would let
    ; an IRQ the frame handler has cleared fire again)
    lda 4,s
    sta f:SampPc
    lda 5,s
    sta f:SampPc+1
    lda 6,s
    sta f:SampPc+2
    rep #$20
    .a16
    pla
    sep #$20
    .a8
    rti

; ------------------------------------------------------------------------------------------ traps

HwTrapBranch:
    ENTER
    lda #$01
    bra Trap1
HwTrapInsn:
    ENTER
    lda #$02
Trap1:
    sta a:TrapCode
    lda S_RET,s
    sta a:TrapWhere
    lda S_RET+1,s
    sta a:TrapWhere+1
    lda S_RET+2,s
    sta a:TrapWhere+2
@stop:
    bra @stop

; Trap with A the code (from inside a helper: D = $3000, DBR = 0)
Trap:
    sta a:TrapCode
@stop:
    bra @stop

; --------------------------------------------------------------------------------------- the MMU

; TAM: A the bank, the inline byte the MPR mask.
HwTam:
    ENTER
    COUNT 0
    INLINE
    ldy #1
    lda [dpPtr],y
    sta a:Tmp
    SKIP 1
    lda S_A,s
    tay
    ldx #0
@w:
    lsr a:Tmp
    bcc @next
    tya
    sta a:Mpr,x
    lda HomeBank,y
    sta a:MmuBank,x
    lda HomeHi,y
    sta a:MmuHi,x
@next:
    inx
    cpx #8
    bne @w
    LEAVE

; TMA: A the MPR the inline mask names (its lowest bit); flags kept.
HwTma:
    ENTER
    INLINE
    ldy #1
    lda [dpPtr],y
    ldx #0
@f:
    lsr a
    bcs @got
    inx
    cpx #7
    bne @f
@got:
    lda a:Mpr,x
    sta S_A,s
    SKIP 1
    LEAVE

; Ea = the home of the 16-bit logical address in Tmp (the window's bank, as the MPRs map it).
; Returns C set for the I/O window ($0000-$1FFF, MPR0 = $FF), whose bytes are ports.
Resolve:
    lda a:Tmp+1
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda a:Mpr,x
    cmp #$FF
    beq @io
    lda a:MmuBank,x
    beq @nohome
    sta a:Ea+2
    lda a:Tmp+1
    and #$1F
    ora a:MmuHi,x
    sta a:Ea+1
    lda a:Tmp
    sta a:Ea
    clc
    rts
@nohome:                        ; a window whose bank has no home (the card's ROM, an unloaded bank): stop
    lda a:Mpr,x
    sta a:TrapWhere+2
    lda a:Tmp
    sta a:TrapWhere
    lda a:Tmp+1
    sta a:TrapWhere+1
    lda #$15
    jmp Trap
@io:
    sec
    rts

; A = the byte at logical Tmp
ReadPce:
    jsr Resolve
    bcs @port
    lda [dpEa]
    rts
@port:
    jmp PortRead

; the byte A to logical Tmp
WritePce:
    pha
    jsr Resolve
    bcs @port
    pla
    sta [dpEa]
    rts
@port:
    pla
    jmp PortWrite

; An operand whose home the code map could not name: inline op (the 65816 long opcode), kind (0 (zp),Y,
; 1 (zp), 2 (zp,X), 3 abs, 4 abs,X, 5 abs,Y), two operand bytes. The instruction is run on the home by a
; stub in I-RAM, with the caller's A and flags.
HwFar:
    ENTER
    COUNT 1
    INLINE
    ldy #1
    lda [dpPtr],y
    sta a:FarStub
    iny
    lda [dpPtr],y
    sta a:Tmp2
    iny
    lda [dpPtr],y
    sta a:Tmp2+1                ; zero page byte, or address low
    iny
    lda [dpPtr],y
    sta a:Ea                    ; address high (kinds 3-5)
    SKIP 4
    lda a:Tmp2
    cmp #3
    bcs @abs
    cmp #2
    bne @zp
    lda S_X,s                   ; (zp,X): the pointer at zp + X in the zero page
    clc
    adc a:Tmp2+1
    sta a:Tmp2+1
@zp:
    ldx a:Tmp2+1
    lda f:$402000,x
    sta a:Tmp
    inx
    lda f:$402000,x
    sta a:Tmp+1
    lda a:Tmp2
    bne @resolve                ; (zp) and (zp,X): no index
    lda S_Y,s
    bra @add
@abs:
    lda a:Tmp2+1
    sta a:Tmp
    lda a:Ea
    sta a:Tmp+1
    lda a:Tmp2
    cmp #4
    beq @x
    cmp #5
    bne @resolve
    lda S_Y,s
    bra @add
@x:
    lda S_X,s
@add:
    clc
    adc a:Tmp
    sta a:Tmp
    bcc @resolve
    inc a:Tmp+1
@resolve:
    jsr Resolve
    bcc @mem
    lda #$10                    ; an I/O operand through a pointer: not carried
    jmp Trap
@mem:
    lda a:Ea
    sta a:FarStub+1
    lda a:Ea+1
    sta a:FarStub+2
    lda a:Ea+2
    sta a:FarStub+3
    lda #$EA                    ; NOP, or CLI when the caller ran with interrupts on
    sta a:FarStub+4
    lda S_P,s
    and #$04
    bne @keepi
    lda #$58
    sta a:FarStub+4
    lda S_P,s
    ora #$04
    sta S_P,s
@keepi:
    lda #$6B
    sta a:FarStub+5
.ifdef PROF
    jsr ProfEnd
.endif
    ply
    plx
    pla
    pld
    plb
    plp
    jsl FarStub
    rtl

; ------------------------------------------------------------------------------------ dispatching

; C clear and JmpTarget = the translated address (GameBank) of run address Tmp in bank A; C set if the
; entry table has none. EntryTable: bank, run address, translated address, the code's first two disc bytes
; (7 bytes each), sorted by bank and run address. One bank and address can hold different code at different
; times (an overlay loaded or moved over another); the entry whose bytes are the ones loaded there now is
; the one taken (the first with the address, if none match).
Lookup:
    sta a:LkBank
    stz a:LkBank+1
    jsr Resolve                 ; the bytes now at Tmp (Tmp is the logical address, its window mapped to A)
    bcs @nosig
    lda [dpEa]
    sta a:LkSig
    ldy #1
    lda [dpEa],y
    sta a:LkSig+1
@nosig:
    rep #$30
    .a16
    .i16
    stz a:LkLo
    lda f:EntryCount
    sta a:LkHi
@loop:                          ; the first entry not below (bank, address)
    lda a:LkLo
    cmp a:LkHi
    bcs @first
    clc
    adc a:LkHi
    lsr
    sta a:LkMid
    asl
    asl
    asl
    sec
    sbc a:LkMid                 ; mid * 7
    tax
    lda f:EntryTable,x
    and #$00FF
    cmp a:LkBank
    bne @cmp
    lda f:EntryTable+1,x
    cmp a:Tmp
@cmp:
    bcc @above
    lda a:LkMid
    sta a:LkHi
    bra @loop
@above:
    lda a:LkMid
    inc
    sta a:LkLo
    bra @loop
@first:
    lda a:LkLo
    sta a:LkMid                 ; the first candidate, kept in case no bytes match
@scan:
    lda a:LkLo
    cmp f:EntryCount
    bcs @end
    asl
    asl
    asl
    sec
    sbc a:LkLo
    tax
    lda f:EntryTable,x
    and #$00FF
    cmp a:LkBank
    bne @end
    lda f:EntryTable+1,x
    cmp a:Tmp
    bne @end
    lda f:EntryTable+5,x
    cmp a:LkSig
    beq @found
    inc a:LkLo
    bra @scan
@end:                           ; no entry's bytes match: the first with the address, if there is one
    lda a:LkMid
    cmp f:EntryCount
    bcs @miss
    asl
    asl
    asl
    sec
    sbc a:LkMid
    tax
    lda f:EntryTable,x
    and #$00FF
    cmp a:LkBank
    bne @miss
    lda f:EntryTable+1,x
    cmp a:Tmp
    bne @miss
@found:
    lda f:EntryTable+3,x
    sta a:JmpTarget
    sep #$30
    .a8
    .i8
    lda #<GameBank
    sta a:JmpTarget+2
    clc
    rts
@miss:
    sep #$30
    .a8
    .i8
    sec
    rts

; JmpTarget = the translated address of logical Tmp, by the bank mapped there now; a trap if none.
Target:
    lda a:Tmp+1
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda a:Mpr,x
    jsr Lookup
    bcs @miss
    rts
@miss:
    lda #$11
    jmp Trap

; The ways out of a dispatch helper. The jump's target goes onto the stack as an RTL frame, just under the
; seven bytes ENTER saved, so nothing shared is read after interrupts may be back on.
; Write the RTL frame for JmpTarget at S_RET (lo, hi, bank: the address less one).
.macro RTLFRAME
    rep #$20
    .a16
    lda a:JmpTarget
    dec
    sta S_RET,s
    sep #$20
    .a8
    lda a:JmpTarget+2
    sta S_RET+2,s
.endmacro

; the seven saved bytes moved down (toward lower addresses) by n, making n bytes of room under them
.macro MAKEROOM n
    rep #$20
    .a16
    tsc
    sec
    sbc #n
    tcs
    sep #$20
    .a8
    .repeat 7, I
    lda 1+I+n,s
    sta 1+I,s
    .endrepeat
.endmacro

; JSR to an address whose bank differs by path: inline the run address. The JSL's three bytes become the
; JSR's two (the last inline byte, an RTS adding one) under the jump's RTL frame.
HwCallInd:
    ENTER
    COUNT 2
    INLINE
    ldy #1
    lda [dpPtr],y
    sta a:Tmp
    iny
    lda [dpPtr],y
    sta a:Tmp+1
    jsr Target
    rep #$21
    .a16
    lda S_RET,s
    adc #2
    sta a:Tmp2                  ; the JSR frame's address
    sep #$20
    .a8
    MAKEROOM 2
    lda a:Tmp2
    sta S_RET+3,s
    lda a:Tmp2+1
    sta S_RET+4,s
    RTLFRAME
    LEAVE

; JMP to an address whose bank differs by path: inline the run address; the JSL's frame becomes the jump's.
HwJmpDyn:
    ENTER
    INLINE
    ldy #1
    lda [dpPtr],y
    sta a:Tmp
    iny
    lda [dpPtr],y
    sta a:Tmp+1
    jsr Target
    RTLFRAME
    LEAVE

; JMP (abs) (inline 0) or JMP (abs,X) (inline 1), then the address; the pointer read through the MPRs.
HwJmpInd:
    ENTER
    COUNT 3
    INLINE
    ldy #1
    lda [dpPtr],y
    sta a:Tmp2
    iny
    lda [dpPtr],y
    sta a:Tmp
    iny
    lda [dpPtr],y
    sta a:Tmp+1
    lda a:Tmp2
    beq @read
    lda S_X,s
    clc
    adc a:Tmp
    sta a:Tmp
    bcc @read
    inc a:Tmp+1
@read:
    jsr ReadPce
    pha
    rep #$20
    .a16
    inc a:Tmp
    sep #$20
    .a8
    jsr ReadPce
    sta a:Tmp+1
    pla
    sta a:Tmp
    jsr Target
    RTLFRAME
    LEAVE

; RTS to an address the code pushed (entered by JML, no frame of its own): the two bytes on the stack are
; the target less one; they make room for the RTL frame with one more.
HwRtsDispatch:
    ENTER
    COUNT 4
    lda S_RET,s
    sta a:Tmp
    lda S_RET+1,s
    sta a:Tmp+1
    rep #$20
    .a16
    inc a:Tmp
    sep #$20
    .a8
    jsr Target
    MAKEROOM 1
    RTLFRAME
    LEAVE

; ------------------------------------------------------------------------------------ block moves

; TII 0, TDD 1, TIN 2, TIA 3, TAI 4: inline kind, source, destination, length (0 = 65536). A byte at a
; time through ReadPce and WritePce, so a port (the VDC's data, the VCE's) takes its bytes as the
; HuC6280's would give them.
HwBlock:
    ENTER
    COUNT 5
    INLINE
    ldy #1
    lda [dpPtr],y
    sta a:BlkKind
    iny
    lda [dpPtr],y
    sta a:BlkSrc
    iny
    lda [dpPtr],y
    sta a:BlkSrc+1
    iny
    lda [dpPtr],y
    sta a:BlkDst
    iny
    lda [dpPtr],y
    sta a:BlkDst+1
    iny
    lda [dpPtr],y
    sta a:BlkLen
    iny
    lda [dpPtr],y
    sta a:BlkLen+1
    SKIP 7
    stz a:BlkAlt
@byte:
    rep #$20
    .a16
    lda a:BlkSrc
    sta a:Tmp
    sep #$20
    .a8
    lda a:BlkKind
    cmp #4
    bne @src
    lda a:BlkAlt                ; TAI: the source alternates
    and #1
    clc
    adc a:Tmp
    sta a:Tmp
    bcc @src
    inc a:Tmp+1
@src:
    jsr ReadPce
    pha
    rep #$20
    .a16
    lda a:BlkDst
    sta a:Tmp
    sep #$20
    .a8
    lda a:BlkKind
    cmp #3
    bne @dst
    lda a:BlkAlt                ; TIA: the destination alternates
    and #1
    clc
    adc a:Tmp
    sta a:Tmp
    bcc @dst
    inc a:Tmp+1
@dst:
    pla
    jsr WritePce
    inc a:BlkAlt
    rep #$20
    .a16
    lda a:BlkKind
    and #$00FF
    cmp #1
    beq @dec
    cmp #4
    beq @sfix
    inc a:BlkSrc
@sfix:
    lda a:BlkKind
    and #$00FF
    cmp #2
    beq @next
    cmp #3
    beq @next
    inc a:BlkDst
    bra @next
@dec:
    dec a:BlkSrc
    dec a:BlkDst
@next:
    dec a:BlkLen
    sep #$20
    .a8
    lda a:BlkLen
    ora a:BlkLen+1
    beq @end
    jmp @byte
@end:
    LEAVE

; TST #imm, addr (inline imm, indexed (1: by X), address): N and V from the byte, Z from imm AND byte.
HwTst:
    ENTER
    COUNT 6
    INLINE
    ldy #1
    lda [dpPtr],y
    sta a:Tmp2
    iny
    lda [dpPtr],y
    sta a:Tmp2+1
    iny
    lda [dpPtr],y
    sta a:Tmp
    iny
    lda [dpPtr],y
    sta a:Tmp+1
    SKIP 4
    lda a:Tmp2+1
    beq @read
    lda S_X,s
    clc
    adc a:Tmp
    sta a:Tmp
    bcc @read
    inc a:Tmp+1
@read:
    jsr ReadPce
    sta a:Tmp
    lda S_P,s
    and #$3D                    ; N, V and Z out
    sta a:Tmp+1
    lda a:Tmp
    and #$C0
    ora a:Tmp+1
    sta a:Tmp+1
    lda a:Tmp
    and a:Tmp2
    bne @nz
    lda a:Tmp+1
    ora #$02
    sta a:Tmp+1
@nz:
    lda a:Tmp+1
    sta S_P,s
    LEAVE

; ------------------------------------------------------------------------------------------- ports

; ST0/ST1/ST2: A the value (the caller saved its own A and flags around the call)
HwSt0:
    ENTER
    lda S_A,s
    ldx #$00
    ldy #$00
    jsr PortWrite
    LEAVE
HwSt1:
    ENTER
    lda S_A,s
    ldx #$02
    ldy #$00
    jsr PortWrite
    LEAVE
HwSt2:
    ENTER
    lda S_A,s
    ldx #$03
    ldy #$00
    jsr PortWrite
    LEAVE

; STA/STX/STY/STZ to a port: inline the port's address
.macro PORTSTORE src
    ENTER
    INLINE
    ldy #1
    lda [dpPtr],y
    tax
    iny
    lda [dpPtr],y
    tay
    SKIP 2
    src
    jsr PortWrite
    LEAVE
.endmacro
HwStA: PORTSTORE {lda S_A,s}
HwStX: PORTSTORE {lda S_X,s}
HwStY: PORTSTORE {lda S_Y,s}
HwStZ: PORTSTORE {lda #0}

; LDA/LDX/LDY from a port: the register and N, Z from the byte
.macro PORTLOAD slot
    ENTER
    INLINE
    ldy #1
    lda [dpPtr],y
    tax
    iny
    lda [dpPtr],y
    tay
    SKIP 2
    jsr PortRead
    sta slot,s
    lda slot,s
    php
    pla
    and #$82
    sta a:Tmp
    lda S_P,s
    and #$7D
    ora a:Tmp
    sta S_P,s
    LEAVE
.endmacro
HwLdA: PORTLOAD S_A
HwLdX: PORTLOAD S_X
HwLdY: PORTLOAD S_Y

; a port read into IoTemp for the ALU instruction that follows; nothing else changes
HwIoRead:
    ENTER
    INLINE
    ldy #1
    lda [dpPtr],y
    tax
    iny
    lda [dpPtr],y
    tay
    SKIP 2
    jsr PortRead
    sta a:IoTempAddr
    LEAVE

; TSB/TRB on a port: Z from A AND the byte, then the byte with A's bits set or cleared
.macro PORTRMW set
    ENTER
    INLINE
    ldy #1
    lda [dpPtr],y
    sta a:Tmp
    iny
    lda [dpPtr],y
    sta a:Tmp+1
    SKIP 2
    ldx a:Tmp
    ldy a:Tmp+1
    jsr PortRead
    sta a:Tmp2
    lda S_P,s
    and #$FD
    sta S_P,s
    lda a:Tmp2
    and S_A,s
    bne :+
    lda S_P,s
    ora #$02
    sta S_P,s
:   lda S_A,s
.if set
    ora a:Tmp2
.else
    eor #$FF
    and a:Tmp2
.endif
    ldx a:Tmp
    ldy a:Tmp+1
    jsr PortWrite
    LEAVE
.endmacro
HwTsb: PORTRMW 1
HwTrb: PORTRMW 0

; ---------------------------------------------------------------- the VDC's data port, lean
; The game's stores to the VDC's data port ($0002 low, $0003 high) are most of its port traffic (the stage's
; tiles and map are streamed through it every frame), so they have helpers of their own: no inline bytes,
; long addressing instead of a data bank change, and only what they use saved. With VWR selected the low
; byte is latched and the high byte logs the word at MAWR and moves MAWR on by IncWord (kept from CR); any
; other register goes the general way (PortWrite). Flags, A, X, Y, D and the data bank as they were.
.macro VDCLO src
    php
    sei
    pha
src
    pha
    lda f:VdcSel
    cmp #$02
    bne :+
    pla
    sta f:VdcLatch
    pla
    plp
    rtl
:   pla
    jmp VdcGeneralLo
.endmacro
.macro VDCHI src
    php
    sei
    pha
src
    pha
    lda f:VdcSel
    cmp #$02
    bne :+
    pla
    jmp VramWordFast
:   pla
    jmp VdcGeneralHi
.endmacro
.export HwVdcLoA, HwVdcLoX, HwVdcLoY, HwVdcLoZ, HwVdcHiA, HwVdcHiX, HwVdcHiY, HwVdcHiZ
HwVdcLoA: VDCLO {}
HwVdcLoX: VDCLO {txa}
HwVdcLoY: VDCLO {tya}
HwVdcLoZ: VDCLO {lda #0}
HwVdcHiA: VDCHI {}
HwVdcHiX: VDCHI {txa}
HwVdcHiY: VDCHI {tya}
HwVdcHiZ: VDCHI {lda #0}

; entered by JMP with A the value and the stack: the caller's A, P (I set since), the JSL's return. The
; store goes through PortWrite with everything saved as ENTER saves it.
VdcGeneralLo:
    sta f:Tmp2
    lda #$02
    bra VdcGeneral
VdcGeneralHi:
    sta f:Tmp2
    lda #$03
VdcGeneral:
    sta f:Tmp2+1
    pla                         ; the caller's A; P stays where ENTER keeps it
    phb
    phd
    pha
    phx
    phy
    pea $3000
    pld
    pea $0000
    plb
    plb
    lda a:Tmp2
    ldx a:Tmp2+1
    ldy #$00
    jsr PortWrite
    ply
    plx
    pla
    pld
    plb
    plp
    rtl

; A = the high byte of a VRAM word (VWR selected): the event to the ring, MAWR moved on. Stack: A, P.
VramWordFast:
    phx
    phb
    pha
    pea $0000
    plb
    plb
    rep #$30
    .a16
    .i16
@space:
    lda a:RingRp
    sec
    sbc a:RingWp
    dec
    and #RINGSIZE-1
    cmp #16
    bcc @space
    ldx a:RingWp
    cpx #RINGSIZE-8
    bcc @put
    sep #$20
    .a8
    lda #$FF
    sta f:RING,x
    rep #$20
    .a16
    ldx #$0000
@put:
    lda a:VdcReg+0
    sta f:RING+1,x
    sep #$20
    .a8
    lda #$00
    sta f:RING,x
    lda a:VdcLatch
    sta f:RING+3,x
    pla
    sta f:RING+4,x
    rep #$21
    .a16
    txa
    adc #5
    sta a:RingWp
    lda a:VdcReg+0
    clc
    adc a:IncWord
    sta a:VdcReg+0
    sep #$30
    .a8
    .i8
    plb
    plx
    pla
    plp
    rtl

; ---------------------------------------------------------------- the VDC, the VCE and the rest

; PortWrite: A the value, X:Y the port (X low, Y high). D = $3000, DBR = 0.
PortWrite:
    cpy #$00
    bne @notvdc
    cpx #$00
    beq @sel
    cpx #$02
    beq @lo
    cpx #$03
    beq @hi
    rts
@sel:
    and #$1F
    sta a:VdcSel
    rts
@lo:
    pha
    lda a:VdcSel
    cmp #$02
    bne @reglo
    pla
    sta a:VdcLatch
    rts
@reglo:
    asl a
    tax
    pla
    sta a:VdcReg,x
    lda a:VdcSel
    jmp RegEvent
@hi:
    pha
    lda a:VdcSel
    cmp #$02
    bne @reghi
    pla
    jmp VramWrite
@reghi:
    asl a
    tax
    pla
    sta a:VdcReg+1,x
    lda a:VdcSel
    cmp #$01
    bne @nomarr
    stz a:VramCache+1           ; a new read address: the next VRR read fetches afresh
@nomarr:
    jmp RegEvent
@notvdc:
    cpy #$04
    bne @notvce
    cpx #$02
    beq @caddrlo
    cpx #$03
    beq @caddrhi
    cpx #$04
    beq @clo
    cpx #$05
    beq @chi
    rts
@caddrlo:
    sta a:VceAddr
    rts
@caddrhi:
    and #$01
    sta a:VceAddr+1
    rts
@clo:
    pha
    rep #$30
    .a16
    .i16
    lda a:VceAddr
    asl
    tax
    sep #$20
    .a8
    pla
    sta a:ColShadow,x
    sep #$10
    .i8
    jmp ColEvent
@chi:
    pha
    rep #$30
    .a16
    .i16
    lda a:VceAddr
    asl
    tax
    sep #$20
    .a8
    pla
    and #$01
    sta a:ColShadow+1,x
    sep #$10
    .i8
    jsr ColEvent
    rep #$20
    .a16
    lda a:VceAddr
    inc
    and #$01FF
    sta a:VceAddr
    sep #$20
    .a8
    rts
@notvce:
    rts                         ; PSG, timer, pad, interrupt control, CD: not carried in the prototype

; the high byte of VWR in A: the word to VRAM at MAWR, MAWR moved on by CR's increment
VramWrite:
    sta a:EvBuf+4
    lda a:VdcLatch
    sta a:EvBuf+3
    lda a:VdcReg+0
    sta a:EvBuf+1
    lda a:VdcReg+1
    sta a:EvBuf+2
    stz a:EvBuf
    lda #5
    sta a:EvLen
    jsr RingPut
    jsr Increment
    rep #$21
    .a16
    lda a:VdcReg+0
    adc a:Tmp
    sta a:VdcReg+0
    sep #$20
    .a8
    rts

; Tmp = the VDC's address increment from CR bits 11-12 (1, 32, 64, 128)
Increment:
    lda a:VdcReg+2*5+1
    lsr a
    lsr a
    lsr a
    and #$03
    tax
    lda f:IncTable,x
    sta a:Tmp
    stz a:Tmp+1
    rts
IncTable:
    .byte 1, 32, 64, 128

; a register the S-CPU's picture needs (CR, BXR, BYR, MWR, DVSSR): its value to the ring. A = the register.
; CR also sets IncWord, VWR's increment for the lean data-port helpers.
RegEvent:
    cmp #$05
    bne :+
    pha
    jsr Increment
    lda a:Tmp
    sta a:IncWord
    stz a:IncWord+1
    pla
:   cmp #$05
    beq @send
    cmp #$07
    beq @send
    cmp #$08
    beq @send
    cmp #$09
    beq @send
    cmp #$13
    beq @send
    rts
@send:
    sta a:EvBuf+1
    asl a
    tax
    lda a:VdcReg,x
    sta a:EvBuf+2
    lda a:VdcReg+1,x
    sta a:EvBuf+3
    lda #$01
    sta a:EvBuf
    lda #4
    sta a:EvLen
    jmp RingPut

; the colour at VceAddr to the ring
ColEvent:
    lda #$02
    sta a:EvBuf
    lda a:VceAddr
    sta a:EvBuf+1
    lda a:VceAddr+1
    sta a:EvBuf+2
    rep #$30
    .a16
    .i16
    lda a:VceAddr
    asl
    tax
    lda a:ColShadow,x
    sta a:EvBuf+3
    sep #$30
    .a8
    .i8
    lda #5
    sta a:EvLen
    jmp RingPut

; PortRead: X:Y the port; A the byte.
PortRead:
    cpy #$00
    bne @notvdc
    cpx #$00
    beq @status
    cpx #$02
    beq @lo
    cpx #$03
    beq @hi
    lda #0
    rts
@status:
    lda a:VdcStatus
    stz a:VdcStatus
    rts
@lo:
    lda a:VdcSel
    cmp #$02
    bne @reglo
    jsr VramRead
    lda a:VramCache
    rts
@reglo:
    asl a
    tax
    lda a:VdcReg,x
    rts
@hi:
    lda a:VdcSel
    cmp #$02
    bne @reghi
    lda a:VramCache+1
    pha
    jsr Increment
    rep #$21
    .a16
    lda a:VdcReg+2*1
    adc a:Tmp
    sta a:VdcReg+2*1
    sep #$20
    .a8
    pla
    rts
@reghi:
    asl a
    tax
    lda a:VdcReg+1,x
    rts
@notvdc:
    cpy #$04
    bne @other
    cpx #$04
    beq @clo
    cpx #$05
    beq @chi
    lda #0
    rts
@clo:
    rep #$30
    .a16
    .i16
    lda a:VceAddr
    asl
    tax
    sep #$20
    .a8
    lda a:ColShadow,x
    sep #$10
    .i8
    rts
@chi:
    rep #$30
    .a16
    .i16
    lda a:VceAddr
    asl
    tax
    sep #$20
    .a8
    lda a:ColShadow+1,x
    ora #$FE
    pha
    rep #$20
    .a16
    lda a:VceAddr
    inc
    and #$01FF
    sta a:VceAddr
    sep #$30
    .a8
    .i8
    pla
    rts
@other:
    lda #0                      ; PSG, timer, pad, interrupt status, CD: nothing pending, nothing busy
    rts

; VramCache = the VRAM word at MARR, asked of the S-CPU (which answers after every write before it)
VramRead:
    stz a:VramReqFlag
    lda #$03
    sta a:EvBuf
    lda a:VdcReg+2
    sta a:EvBuf+1
    lda a:VdcReg+3
    sta a:EvBuf+2
    lda #3
    sta a:EvLen
    jsr RingPut
@wait:
    lda a:VramReqFlag
    beq @wait
    lda a:VramReqData
    sta a:VramCache
    lda a:VramReqData+1
    sta a:VramCache+1
    rts

; EvBuf[0 .. EvLen-1] to the ring; waits while the S-CPU has not made room
RingPut:
    rep #$30
    .a16
    .i16
@wait:
    lda a:RingRp
    sec
    sbc a:RingWp
    dec
    and #RINGSIZE-1
    cmp #16
    bcc @wait
    ldx a:RingWp
    cpx #RINGSIZE-8
    bcc @put
    sep #$20
    .a8
    lda #$FF
    sta f:RING,x
    rep #$20
    .a16
    ldx #0
@put:
    ldy #0
    sep #$20
    .a8
@byte:
    lda a:EvBuf,y
    sta f:RING,x
    inx
    iny
    tya
    cmp a:EvLen
    bne @byte
    stx a:RingWp
    sep #$30
    .a8
    .i8
    rts

.segment "SA1DATA"
