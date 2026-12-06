; The S-CPU's main loop: between blanks, the work that takes longer than a blank allows, with the screen forced off (bulk loads, ENGINE.md section 3),
; the MSU-1 data fetches, and the SPC700 keeper's service (snes/sound/spc/apu.s; its loads of a sample set can take a second, which is why it is not in
; the blank). It also notices a halt (EngHalt) and shows the halt screen (kernel_halt.s). Raw bank-0 code.

.p816
.include "hardware.inc"
.include "engine.inc"
.include "msu.inc"

.export Main, SCpuIrq
.import SpcService, HaltScreen

.segment "CODE"

; WHAT IT DOES: Waits for each blank (WAIT FOR INTERRUPT wakes on the NMI, which has then run), shows the halt screen if something stopped, runs a bulk request
; or an MSU fetch if the SA-1 made one, and gives the SPC700's keeper its turn. Forever.
; Entry: from Reset, interrupts on, 8-bit A, 16-bit X. Exit: never.
.a8
.i16
Main:
.a8
.i16
    lda #$80
    sta SA1_SIE                 ; the SA-1's interrupt to the S-CPU on (SCpuIrq: the paged-cell copy); the same byte each pass
    jsr SCPU_WAIT               ; WAI in WRAM (kernel_boot.s)
    lda f:EngHalt
    beq @running
    jmp HaltScreen
@running:
    lda f:EngBulkBusy
    cmp #$01
    bne @nobulk
    jsr BulkRun
@nobulk:
    lda f:EngMsuBusy
    cmp #$01
    bne @nomsu
    jsr MsuFetchRun
@nomsu:
    jsr SpcService
    bra Main

; WHAT IT DOES: Seeks the MSU-1's data to the virtual bank byte A, address word Y (a 64 KB bank of rondo.msu's bank images) and waits until it is ready.
; HOW: the file offset is MSU_BANKS_OFF + bank * $10000 + address; its four bytes go to $2000-$2003, the last one starts the seek.
; Entry: 8-bit A, 16-bit X Y. Exit: A changed; the MSU-1's data port reads on from there.
.a8
.i16
MsuSeekBank:
.a8
.i16
    pha
    rep #$20
.a16
    tya
    sep #$20
.a8
    sta $2000
    xba
    sta $2001
    pla
    clc
    adc #(MSU_BANKS_OFF >> 16)
    sta $2002
    stz $2003
@busy:
    lda $2000
    bmi @busy
    rts

; WHAT IT DOES: Runs the records of EngBulk into VRAM (the same records as the blank's queues, VMAIN $80), then empties the queue and tells the SA-1
; (EngBulkBusy 0). Only with the screen forced off (EngBlankAck): else it waits for a later pass.
; A record is VMADD word, source address word, source bank byte, length word. A record whose VMADD has bit 15 set (and is not $FFFF, the end) takes its
; bytes from rondo.msu: the source bank byte is a virtual bank number (64 KB) and the address word the offset in it (MsuSeekBank); VMADD is its low 15 bits.
; HOW: DMA channel 1 (the blank's is channel 0, so a blank that comes in the middle cannot upset it). The blank skips its VRAM step while
; EngBulkBusy is not 0 (2 from here to the end), so VMADD is the loader's alone. The MSU-1's data port ($2001) is the DMA's fixed A-bus source.
; Entry: 8-bit A, 16-bit X. Exit: A and X changed.
.a8
.i16
BulkRun:
.a8
.i16
    lda f:EngBlankAck
    bne @go0
    rts
@go0:
    lda #$02
    sta f:EngBulkBusy
    lda #$80
    sta VMAIN
    ldx #.loword(EngBulk - ENG)
@record:
    rep #$20
.a16
    lda f:ENG,x
    cmp #$FFFF
    bne @notend
    jmp @done
@notend:
    cmp #$8000
    bcc @rom
    jmp @msu
@rom:
    sta VMADD
    lda #$1801                  ; DMAP1 = 1 (pattern 1, A to B, A steps), BBAD1 = $18 (VMDATA)
    sta $4310
    lda f:ENG+2,x
    sta $4312
    lda f:ENG+4,x
    and #$00FF
    cmp #$00C0
    bcs @paged                  ; a source bank of $C0 or more is a PAGED ROM source (the same form as RunQueue's)
    sta $4314
    lda f:ENG+5,x
    sta $4315
    bra @go
@paged:                         ; label bank = $C0 + t: DMA from bank $F0 + (t and $0F) with window F on block ($30 + t) >> 4 for this DMA only, then block 3 again.
    sec                         ; The blank does not touch window F while EngBulkBusy is set (it skips its queues), and the SA-1 asks for no paged cell copy while it waits here.
    sbc #$00C0
    pha
    and #$000F
    ora #$00F0
    sta $4314
    pla
    clc
    adc #$0030
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
.a8
    sta SA1_FXB
    rep #$20
.a16
    lda f:ENG+5,x
    sta $4315
    sep #$20
.a8
    lda #$02
    sta MDMAEN
    lda #$03
    sta SA1_FXB
    rep #$20
.a16
    bra @advance
@msu:
    and #$7FFF
    sta VMADD
    lda #$1809                  ; DMAP1 = 9: pattern 1, the A address fixed
    sta $4310
    lda #MSU_READ
    sta $4312                   ; A1T1 = $2001, A1B1 = 0
    lda #$0000
    sta $4314
    lda f:ENG+5,x
    sta $4315
    lda f:ENG+2,x               ; the address word
    tay
    sep #$20
.a8
    phx
    lda f:ENG+4,x               ; the bank
    jsr MsuSeekBank
    plx
    rep #$20                    ; (the other path into @go, the ROM source, arrives 16-bit)
.a16
@go:
    sep #$20
.a8
    lda #$02
    sta MDMAEN
    rep #$20
.a16
@advance:
    txa
    clc
    adc #VQ_RECORD
    tax
    sep #$20                    ; (@record is entered 8-bit the first time too)
.a8
    jmp @record
@done:
.a16
.i16
    lda #$FFFF
    sta f:EngBulk
    lda #$0000
    sta f:EngVqEnd+6
    sep #$20
.a8
    lda #$00
    sta f:EngBulkBusy
@out:
    rts

; WHAT IT DOES: Copies bytes of the MSU-1 data into BW-RAM for the SA-1's MsuFetch (kernel_sa1_queue.s), then tells it (EngMsuBusy 0).
; The request: EngMsuArg = virtual bank, source address word, destination word, destination bank, length word (0 = 64 KB). Bank images (64 KB each) are in
; rondo.msu from MSU_BANKS_OFF (ENGINE.md section 6). Without an MSU-1 the destination is zeroed. The destination bank must be $40-$43.
; Entry: 8-bit A, 16-bit X. Exit: A, X changed (direct page $10-$14 is scratch: D is 0 here).
.a8
.i16
MsuFetchRun:
.a8
.i16
    lda #$02
    sta f:EngMsuBusy
    rep #$20
.a16
    lda f:EngMsuArg+3
    sta $10
    lda f:EngMsuArg+6
    sta $13
    sep #$20
.a8
    lda f:EngMsuArg+5
    sta $12
    lda f:MsuPresent
    bne @present
    ldy #$0000                  ; no MSU-1: zeroes
@zero:
    lda #$00
    sta [$10],y
    iny
    cpy $13
    bne @zero
    bra @end
@present:
    rep #$20
.a16
    lda f:EngMsuArg+1
    tay
    sep #$20
.a8
    lda f:EngMsuArg
    jsr MsuSeekBank
    ldy #$0000
@copy:
    lda MSU_READ
    sta [$10],y
    iny
    cpy $13
    bne @copy
@end:
    lda #$00
    sta f:EngMsuBusy
    rts

; WHAT IT DOES: The S-CPU's IRQ, raised by the SA-1 (SCNT $C0 with SIV = this routine): copies the 128 bytes of one PAGED ROM cell into BW-RAM for the SA-1, which waits for it
; (obj2_dyn.s Obj2CellFetch: Obj2DynBind's copy of a ROM cell it is about to edit). The request is EngCellReq = 1, EngCellSrc (the cell's far address in the paged form: bank $C0 + t,
; the same as a queue record's source) and EngCellDst (a BW-RAM address, bank $40-$43); the answer is EngCellReq = 0.
; HOW: window F is put on the cell's block ($30 + t) >> 4 and the S-CPU reads the cell at bank $F0 + (t and $0F) through two direct-page pointers ($18-$1A, $1B-$1D), then window F is on
; block 3 again. Nothing else puts window F elsewhere meanwhile: the blank does only while EngFrameDone is set (the SA-1 has ended its frame; it asks only inside one), bulk loads
; and MSU fetches are run by the main loop, which this IRQ interrupts, but the SA-1 does not ask while it waits for them (it is one processor). A blank that comes in the middle only
; saves and restores everything; the registers, the data bank and the direct page are the interrupted code's again at the RTI (the sound driver keeps its direct page elsewhere: D is set here).
; Entry: IRQ. Exit: RTI.
SCpuIrq:
.a8
.i8
    rep #$30
.a16
.i16
    pha
    phx
    phy
    phd
    phb
    lda #$0000
    tcd
    phk
    plb
    sep #$20
.a8
    lda #$80
    sta SA1_SIC                 ; the SA-1's interrupt acknowledged
    lda f:EngCellReq
    cmp #$01
    bne @out
    rep #$20
.a16
    lda f:EngCellSrc
    sta $18
    lda f:EngCellDst
    sta $1B
    sep #$20
.a8
    lda f:EngCellDst+2
    sta $1D
    lda f:EngCellSrc+2
    sec
    sbc #$C0
    pha
    and #$0F
    ora #$F0
    sta $1A                     ; the source's bank in window F
    pla
    clc
    adc #$30
    lsr a
    lsr a
    lsr a
    lsr a
    sta SA1_FXB
    rep #$20
.a16
    ldy #$0000
@copy:
    lda [$18],y
    sta [$1B],y
    iny
    iny
    cpy #128
    bcc @copy
    sep #$20
.a8
    lda #$03
    sta SA1_FXB                 ; the reset mapping again
    lda #$00
    sta f:EngCellReq
@out:
    rep #$30
.a16
.i16
    plb
    pld
    ply
    plx
    pla
    rti
