; The S-CPU's vertical blank (ENGINE.md section 1): everything the SA-1's frame left for the picture goes to the PPU, in a fixed order, within the
; blank's budget (producers charge EngBudget when they queue; nothing here counts). Raw bank-0 code, direct page 0, data bank 0.
; S-CPU work RAM used: direct page $00-$07 (scratch of this file's routines).

.p816
.include "hardware.inc"
.include "state.inc"
.include "engine.inc"
.include "apu.inc"

.export Nmi, PadMap
.import MsuService

NmiMask  = $00                  ; word: the dirty palettes / the HDMA channels
NmiCgAdd = $02                  ; byte: the next palette's CGRAM address
NmiLoop  = $03                  ; byte: loop count

.segment "CODE"

; WHAT IT DOES: The vertical blank interrupt. If the SA-1's frame is done (EngFrameDone): sends OAM, the dirty palettes, the three VRAM queues
; (not while a bulk load runs), the PPU registers (INIDISP last) and the HDMA channels, reads the pads into the game's bytes, and asks the SA-1
; for the next frame. If not: counts it late (unless the SA-1 waits on purpose, EngWait or a bulk load) and only applies the screen-off request.
; Then, outside the blank, the MSU-1 player's service.
; HOW: see the routines below; every DMA is channel 0 (channel 1 is the main loop's bulk loader, 2-7 the HDMA).
; Entry: interrupt. Exit: RTI; every register as it was.
Nmi:
.a8
.i8                            ; (an interrupt: any width; the first instruction is rep #$30)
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
    phk
    plb
    sep #$20
.a8
    lda RDNMI
    rep #$20
.a16
    lda f:EngNmiCount
    inc a
    sta f:EngNmiCount
    sep #$20
.a8
    lda f:EngFrameDone
    bne @frame
    lda f:EngWait
    ora f:EngBulkBusy
    bne @idle
    rep #$20
.a16
    lda f:EngLateCount
    inc a
    sta f:EngLateCount
    sep #$20
.a8
.if LATE_HALT
    lda f:EngLateArmed
    beq @idle
    lda f:EngBlankAck
    bne @idle                   ; the screen is off: a load (never a late frame)
    lda f:EngMsuBusy
    ora f:EngBulkBusy
    bne @idle                   ; a bulk or MSU fetch is running
    lda f:SND_BLOCK + SB_SRC
    bne @idle                   ; a voice-set load is running (apu.s)                   ; not armed before the first frame after the first load has finished with the screen on (kernel_boot.s sets it)
    lda f:EngHalt               ; a late frame is a halt (the owner's rule: zero late frames): ask the SA-1's NMI where it is, and let the main loop show it
    bne @idle
    lda #$01
    sta f:EngLateProbe
    lda #$10
    sta SA1_CCNT                ; NMI to the SA-1 (Sa1LateProbe stores its program counter)
    lda #$03
    sta f:EngHalt
.endif
@idle:
    lda f:EngDisplayWant
    bpl @tail                   ; no forced-blank request: the screen stays as the last finished frame left it. A display-on asked for by the frame
    jsr ApplyDisplay            ; still being built waits for that frame's own blank (its queues, sized for a forced blank, go first; INIDISP last)
    bra @tail
@frame:
    lda #$00
    sta f:EngFrameDone
    jsr SendOam
    jsr SendCgram
    lda f:EngBulkBusy
    bne @novram
    jsr SendVram
@novram:
    jsr SendRegs
    jsr SendHdma
    jsr ReadPads
    lda #$01
    sta f:EngFrameGo
    lda #$80
    sta SA1_CCNT                ; the SA-1 runs its frame during the display
@tail:
    jsr MsuService
    rep #$30
.a16
.i16
    pld
    plb
    ply
    plx
    pla
    rti

; WHAT IT DOES: Writes INIDISP from the shadow's brightness and EngDisplayWant's bit 7 (the screen forced off), and tells the SA-1 (EngBlankAck).
; Entry: 8-bit A. Exit: A changed.
.a8
ApplyDisplay:
.a8
.i16
    lda f:EngPpu+PPU_INIDISP
    and #$0F
    sta z:NmiLoop
    lda f:EngDisplayWant
    and #$80
    ora z:NmiLoop
    sta INIDISP
    lda f:EngDisplayWant
    asl a
    lda #$00
    rol a
    sta f:EngBlankAck
    rts

; WHAT IT DOES: The sprite table, 544 bytes, from EngOam, unless EngOamOn is 0.
; HOW: OAM address 0, DMA channel 0 pattern 0 to $2104.
; Entry: 8-bit A, 16-bit X. Exit: A and X changed.
.a8
.i16
SendOam:
.a8
.i16
    lda f:EngOamOn
    beq @out
    rep #$20
.a16
    stz OAMADD
    sep #$20
.a8
    stz DMAP0
    lda #<OAMDATA
    sta BBAD0
    ldx #.loword(EngOam)
    stx A1T0
    lda #^EngOam
    sta A1B0
    ldx #544
    stx DAS0
    lda #$01
    sta MDMAEN
@out:
    rts

; WHAT IT DOES: Sends each palette whose EngCgDirty bit is set (16 colours, 32 bytes) from EngCgram to the same CGRAM place, then clears the mask.
; HOW: the mask shifted out a bit at a time; one DMA a dirty palette (channel 0 pattern 0 to $2122).
; Entry: 8-bit A, 16-bit X. Exit: A, X and Y changed.
.a8
.i16
SendCgram:
.a8
.i16
    rep #$20
.a16
    lda f:EngCgDirty
    beq @none
    sta z:NmiMask
    lda #$0000
    sta f:EngCgDirty
    sep #$20
.a8
    stz DMAP0
    lda #<CGDATA
    sta BBAD0
    lda #^EngCgram
    sta A1B0
    ldx #.loword(EngCgram)
    stz z:NmiCgAdd
    lda #16
    sta z:NmiLoop
@next:
    lsr z:NmiMask+1
    ror z:NmiMask
    bcc @skip
    lda z:NmiCgAdd
    sta CGADD
    stx A1T0
    ldy #32
    sty DAS0
    lda #$01
    sta MDMAEN
@skip:
    rep #$20
.a16
    txa
    clc
    adc #32
    tax
    sep #$20
.a8
    lda z:NmiCgAdd
    clc
    adc #16
    sta z:NmiCgAdd
    dec z:NmiLoop
    bne @next
    rts
@none:
.a16
.i16
    sep #$20
.a8
    rts

; WHAT IT DOES: Drains VRAM queues 0, 1 and 2 (rows and words with VMAIN $80, columns with $81, OBJ cells with $80), emptying each.
; HOW: DMA channel 0 pattern 1 to $2118; RunQueue does a queue.
; Entry: 8-bit A, 16-bit X. Exit: A and X changed.
.a8
.i16
SendVram:
.a8
.i16
    lda #$01
    sta DMAP0
    lda #<VMDATA
    sta BBAD0
    lda #$80
    sta VMAIN
    ldx #.loword(EngVq0 - ENG)
    jsr RunQueue
    lda #$81
    sta VMAIN
    ldx #.loword(EngVq1 - ENG)
    jsr RunQueue
    lda #$80
    sta VMAIN
    ldx #.loword(EngVq2 - ENG)
    jsr RunQueue
    rep #$20
.a16
    lda #$FFFF
    sta f:EngVq0
    sta f:EngVq1
    sta f:EngVq2
    lda #$0000
    sta f:EngVqEnd
    sta f:EngVqEnd+2
    sta f:EngVqEnd+4
    sep #$20
.a8
    rts

; WHAT IT DOES: Runs the records of one queue (ENGINE.md section 3): each sets VMADD and DMAs its bytes from ROM or BW-RAM to VRAM; stops at $FFFF.
; Entry: 8-bit A, X the queue's offset in bank $41; VMAIN and channel 0's mode and port set. Exit: 8-bit A; X changed.
.a8
.i16
RunQueue:
.a8
.i16
    rep #$20
.a16
@record:
    lda f:ENG,x
    bmi @done
    sta VMADD
    lda f:ENG+2,x
    sta A1T0
    lda f:ENG+4,x
    and #$00FF
    cmp #$00C0
    bcs @paged                  ; a source bank of $C0 or more is a PAGED ROM source (below)
    sta A1B0
    lda f:ENG+5,x
    sta DAS0
    sep #$20
.a8
    lda #$01
    sta MDMAEN
    rep #$20
.a16
    bra @next
@paged:                         ; ENGINE.md section 6: label bank = $C0 + t, t = (file offset - $300000) >> 16; the 1 MB block is ($30 + t) >> 4 (3-7),
    sec                         ; seen by window F ($F0-$FF) as the bank $F0 + (t and $0F); the page is selected for this DMA only and put back (block 3, the reset mapping)
    sbc #$00C0
    pha
    and #$000F
    ora #$00F0
    sta A1B0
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
    sta DAS0
    sep #$20
.a8
    lda #$01
    sta MDMAEN
    lda #$03
    sta SA1_FXB
    rep #$20
.a16
@next:
    txa
    clc
    adc #VQ_RECORD
    tax
    bra @record
@done:
    sep #$20
.a8
    rts

; WHAT IT DOES: Writes the PPU registers from the shadow: every blank OBSEL, TM, TS and BG1-BG3's scroll; when EngPpuDirty is set also the
; layer set-up, windows, colour math and fixed colour; then INIDISP.
; Entry: 8-bit A. Exit: A changed.
.a8
.i16
SendRegs:
.a8
.i16
    lda f:EngObsel
    sta OBSEL
    lda f:EngPpu+PPU_TM
    sta TM
    lda f:EngPpu+PPU_TS
    sta $212D
.macro SCROLL off, port
    lda f:EngScroll+off
    sta port
    lda f:EngScroll+off+1
    sta port
.endmacro
    SCROLL PPU_BG1HOFS, BG1HOFS
    SCROLL PPU_BG1VOFS, BG1VOFS
    SCROLL PPU_BG2HOFS, $210F
    SCROLL PPU_BG2VOFS, $2110
    SCROLL PPU_BG3HOFS, $2111
    SCROLL PPU_BG3VOFS, $2112
    lda f:EngPpuDirty
    bne @dirty
    jmp ApplyDisplay
@dirty:
.macro PPUW reg
    lda f:EngPpu+reg
    sta $2100+reg
.endmacro
    PPUW $05
    PPUW $06
    PPUW $07
    PPUW $08
    PPUW $09
    PPUW $0A
    PPUW $0B
    PPUW $0C
    PPUW $23
    PPUW $24
    PPUW $25
    PPUW $26
    PPUW $27
    PPUW $28
    PPUW $29
    PPUW $2A
    PPUW $2B
    PPUW $2E
    PPUW $2F
    PPUW $30
    PPUW $31
    lda f:EngPpu+PPU_COLDATA
    sta $2132
    lda f:EngPpu+PPU_COLDATA+1
    sta $2132
    lda f:EngPpu+PPU_COLDATA+2
    sta $2132
    lda f:EngPpu+$33
    sta SETINI
    lda #$00
    sta f:EngPpuDirty
    jmp ApplyDisplay

; WHAT IT DOES: Gives the HDMA channels 2-7 named in EngHdmaEn their records (mode, port, table address and bank), turns them on, and flips the
; table sets (what the SA-1 built is now shown, the other one is the next to build).
; Entry: 8-bit A, 16-bit X and Y. Exit: A, X and Y changed.
.a8
.i16
SendHdma:
.a8
.i16
    lda f:EngHdmaEn
    lsr a
    lsr a
    sta z:NmiMask
    lda #6
    sta z:NmiLoop
    ldx #.loword(EngHdmaCh - ENG)
    ldy #$4320
@chan:
    lsr z:NmiMask
    bcc @skip
    rep #$20
.a16
    lda f:ENG,x
    sta a:$0000,y               ; DMAP and BBAD
    lda f:ENG+2,x
    sta a:$0002,y               ; the table's address
    sep #$20
.a8
    lda f:ENG+4,x
    sta a:$0004,y               ; and its bank
@skip:
    rep #$20
.a16
    txa
    clc
    adc #8
    tax
    tya
    clc
    adc #$0010
    tay
    sep #$20
.a8
    dec z:NmiLoop
    bne @chan
    lda f:EngHdmaEn
    sta HDMAEN
    lda f:EngHdmaBuild
    sta f:EngHdmaShown
    eor #$01
    sta f:EngHdmaBuild
    rts

; WHAT IT DOES: Waits out the automatic pad read, keeps the raw pads, and hands pad 1 to the game in the PC Engine's form (PadFromCpu, the
; original's BiosPadState: I II Select Run Up Right Down Left from bit 0) and pad 2 the same (EngPad2Held). SNES B is I, Y is II.
; HOW: the pad's high byte ($4219: B Y Select Start Up Down Left Right) through PadMap. The SA-1's KernelPad makes BiosJoyTrigger from them.
; Entry: 8-bit A, 16-bit X. Exit: A and X changed.
.a8
.i16
ReadPads:
@auto:
    lda HVBJOY
    and #$01
    bne @auto
    rep #$20
.a16
    lda JOY1L
    sta f:EngPadRaw
    xba
    and #$00FF
    tax
    lda JOY2L
    sta f:EngPadRaw2
    xba
    and #$00FF
    tay
    sep #$20
.a8
    lda f:PadMap,x
    tyx
    lda f:PadMap,x
    rts

; The pad's high byte (B Y Select Start Up Down Left Right) as the PC Engine's (I II Select Run Up Right Down Left).
PadMap:
.repeat 256, i
    .byte (i >> 7 & 1) | (i >> 6 & 1) << 1 | (i >> 5 & 1) << 2 | (i >> 4 & 1) << 3 | (i >> 3 & 1) << 4 | (i & 1) << 5 | (i >> 2 & 1) << 6 | (i >> 1 & 1) << 7
.endrepeat
