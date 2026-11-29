; scpu.s -- the S-CPU's side of the prototype: the cart's boot, and the PC Engine's video chips.
;
; The SA-1 runs the game and logs every VRAM word, colour and display register the game writes (sa1.s,
; RingPut) into a ring in BW-RAM. The S-CPU keeps the PC Engine's VRAM and colour table in work RAM from
; that log ($7F:0000 and SPal), converts what changed into the SNES's forms (the BAT into a BG1 tilemap,
; the colours into CGRAM; tiles need no change: the PC Engine's 4bpp tile is the SNES's), and moves it to
; the PPU in vertical blank, or at once while the PC Engine's display is off (forced blank). Each NMI it
; gives the SA-1 its frame interrupt.
;
; Not carried yet: sprites (the SAT, and the pattern layout the SNES needs), raster bands (the scroll is
; the one the game writes at the start of the frame), PC Engine palettes 8-15 of each kind (the SNES has
; eight of each).

.p816
.smart -
.include "iram.inc"

.import Sa1Reset, Sa1Irq, Sa1Nmi
.import __SCPU_LOAD__, __SCPU_RUN__, __SCPU_SIZE__

VMODEL  = $7F0000               ; the PC Engine's VRAM, a word per word
DIRTY   = $7E2000               ; 512: a raw VRAM block (64 words) changed and queued
BATDIRTY = $7E2200              ; 64: a BAT block changed, to convert
TMDIRTY = $7E2240               ; 128: a tilemap row (32 words) converted and queued
SPAL    = $7E2400               ; 512 words: the colour table
CGBUF   = $7E2800               ; 256 words: CGRAM as converted
DIRTYQ  = $7E3000               ; 1024 words: raw blocks to move
TMQ     = $7E3800               ; 256 words: tilemap rows to move
TMBUF   = $7E4000               ; 4096 words: the BG1 tilemap as converted

; direct page ($00:0000)
SReg    = $00                   ; 20 words: the VDC registers the picture needs, as written
SDisp   = $28                   ; the PC Engine's display is on
SBatW   = $29                   ; BAT width in entries (32 or 64)
SBatBlk = $2A                   ; 16-bit: BAT words / 64
SBusy   = $2C                   ; the main loop is moving data itself (forced blank)
SPalDirty = $2D
SCgDirty = $2E
Va      = $30
Vd      = $32
T0      = $34
T1      = $36
T2      = $38
DqHead  = $3A                   ; 16-bit: DIRTYQ, words
DqTail  = $3C
TqHead  = $3E
TqTail  = $40
SNmis   = $42                   ; 16-bit
SScSize = $44
SWide   = $45
SReq    = $46                   ; frame interrupts requested (DIAG: compared with the SA-1's IrqCount)
SSampled = $47
SSampleAt = $48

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
    ; the S-CPU's code to work RAM ($00:0200), so its loop does not hold the SA-1 off the ROM
    rep #$30
    .a16
    lda #__SCPU_SIZE__-1
    ldx #.loword(__SCPU_LOAD__)
    ldy #.loword(__SCPU_RUN__)
    mvn #^__SCPU_LOAD__, #$00     ; ca65: source bank, then destination
    sep #$20
    .a8
    phk
    plb
    ; the SA-1: held in reset while it is set up
    lda #$20
    sta $2200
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
    stz $2220                   ; the Super MMC as at power on: $C0-$FF the first 4 MB
    lda #$01
    sta $2221
    lda #$02
    sta $2222
    lda #$03
    sta $2223
    stz $2224                   ; BMAPS
    lda #$80
    sta $2226                   ; SBWE: the S-CPU writes BW-RAM
    stz $2228                   ; BWPA
    lda #$FF
    sta $2229                   ; SIWP: the S-CPU writes all of I-RAM
    stz $2201                   ; no interrupts from the SA-1
    ; I-RAM cleared
    ldx #$0000
@iram:
    stz $3000,x
    inx
    cpx #$0800
    bne @iram
    jml Boot

; the native vectors' ROM ends: the handlers run from work RAM
NmiRom:
    jml Nmi
IrqRom:
CopRom:
    rti

.segment "SCPU"
.a8
.i16

Boot:
    ; DMA fills from a zero: VRAM, the VRAM model, the work RAM tables, CGRAM, OAM
    rep #$20
    .a16
    stz T0
    sep #$20
    .a8
    lda #$80
    sta $2115
    stz $2116
    stz $2117
    ldx #$1809                  ; fixed source, $2118/$2119
    stx $4300
    ldx #T0
    stx $4302
    stz $4304
    ldx #$0000                  ; 65536 bytes
    stx $4305
    lda #$01
    sta $420B
    ; VMODEL ($7F, 64 KB) through WMDATA
    stz $2181
    stz $2182
    lda #$01
    sta $2183
    ldx #$8008                  ; fixed source, $2180
    stx $4300
    ldx #T0
    stx $4302
    stz $4304
    ldx #$0000
    stx $4305
    lda #$01
    sta $420B
    ; $7E:2000-$5FFF
    ldx #$2000
    stx $2181
    stz $2183
    ldx #$4000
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
    ; the picture: mode 1, BG1's tilemap at $0000, its tiles at $0000 (the PC Engine's tile n is at word
    ; 16n in both), forced blank until the game turns its display on
    lda #$01
    sta $2105
    stz $2107
    stz $210B
    stz $212C
    stz $212D
    stz $2133
    rep #$20
    .a16
    stz DqHead
    stz DqTail
    stz TqHead
    stz TqTail
    stz SNmis
    lda #16
    sta SBatBlk                 ; until MWR comes: 32 x 32, the VDC's at reset
    sep #$20
    .a8
    lda #32
    sta SBatW
    stz SDisp
    stz SBusy
    stz SPalDirty
    stz SCgDirty
    stz SScSize
    ; the SA-1 runs; NMI and the pad's auto-read on
    stz $2200
    lda #$81
    sta $4200

Main:
.ifdef DIAG
    jsr Sample
.endif
    jsr Drain
    jsr ConvertBat
    jsr ConvertPal
    lda SDisp
    bne Main
    lda #1
    sta SBusy
    lda SDisp
    bne @done
    jsr MoveCg
    ldx #$FFFF
    jsr MoveTm
    ldx #$FFFF
    jsr MoveRaw
@done:
    stz SBusy
    bra Main

.ifdef DIAG
; DIAG builds: once a frame, at a line that moves from frame to frame, an NMI to the SA-1, whose handler
; notes where it was (SampPc). Only when the SA-1 has taken every frame interrupt asked of it: a write to
; $2200 with bit 7 clear would drop one it has not.
Sample:
    lda SSampled
    bne @no
    lda $213F
    lda $2137
    lda $213D
    xba
    lda $213D
    and #$01
    bne @late
    xba
    cmp SSampleAt
    bcc @no
@late:
    lda #1
    sta SSampled
    lda IrqCount
    cmp SReq
    beq @taken
    sta SReq                    ; a request the SA-1 has not taken (or two it took as one): no sample now
    rts
@taken:
    lda #$10
    sta $2200
@no:
    rts
.endif

; ---------------------------------------------------------------------------------- the event log

Drain:
    ldx RingRp
@loop:
    cpx RingWp
    bne @event
    rts
@event:
    lda f:RING,x
    cmp #$FF
    bne @type
    ldx #$0000
    stx RingRp
    bra @loop
@type:
    cmp #$00
    beq @vram
    cmp #$01
    bne :+
    jmp @reg
:   cmp #$02
    bne :+
    jmp @col
:   cmp #$03
    bne :+
    jmp @req
:   stp                         ; an event the S-CPU does not know: stop where a debugger sees it
@vram:
    rep #$20
    .a16
    lda f:RING+3,x
    sta Vd
    lda f:RING+1,x
    and #$7FFF
    sta Va
    phx
    asl
    tax
    lda Vd
    sta f:VMODEL,x
    lda Va
    lsr
    lsr
    lsr
    lsr
    lsr
    lsr
    cmp SBatBlk
    bcc @bat
    tax
    sep #$20
    .a8
    lda f:DIRTY,x
    bne @vdone
    lda #1
    sta f:DIRTY,x
    rep #$20
    .a16
    txa
    ldx DqTail
    sta f:DIRTYQ,x
    inx
    inx
    txa
    and #$07FF
    sta DqTail
    sep #$20
    .a8
    bra @vdone
@bat:
    .a16
    tax
    sep #$20
    .a8
    lda #1
    sta f:BATDIRTY,x
@vdone:
    plx
    rep #$21
    .a16
    txa
    adc #5
    tax
    sep #$20
    .a8
    stx RingRp
    jmp @loop
@reg:
    lda f:RING+1,x
    and #$1F
    asl a
    rep #$20
    .a16
    and #$00FF
    tay
    lda f:RING+2,x
    sta SReg,y
    sep #$20
    .a8
    cpy #2*9
    bne :+
    jsr Mwr
:   rep #$21
    .a16
    txa
    adc #4
    tax
    sep #$20
    .a8
    stx RingRp
    jmp @loop
@col:
    rep #$20
    .a16
    lda f:RING+1,x
    and #$01FF
    asl
    tay
    lda f:RING+3,x
    phx
    tyx
    sta f:SPAL,x
    plx
    txa
    clc
    adc #5
    tax
    sep #$20
    .a8
    lda #1
    sta SPalDirty
    stx RingRp
    jmp @loop
@req:
    rep #$20
    .a16
    lda f:RING+1,x
    and #$7FFF
    asl
    phx
    tax
    lda f:VMODEL,x
    sta VramReqData
    plx
    txa
    clc
    adc #3
    tax
    sep #$20
    .a8
    lda #1
    sta VramReqFlag
    stx RingRp
    jmp @loop

; MWR: the BAT's size (32 or 64 a side; 128 is not carried) and BG1's tilemap size
Mwr:
    lda SReg+2*9
    lsr a
    lsr a
    lsr a
    lsr a
    and #$03
    beq @w32
    lda #64
    sta SBatW
    lda #$01
    sta SScSize
    bra @h
@w32:
    lda #32
    sta SBatW
    stz SScSize
@h:
    lda SReg+2*9
    and #$40
    beq @h32
    lda SScSize
    ora #$02
    sta SScSize
@h32:
    ; BAT words / 64 = W * H / 64
    rep #$20
    .a16
    lda #16                     ; 32 x 32
    sep #$20
    .a8
    lda SScSize
    beq @set
    cmp #$03
    bne @two
    rep #$20
    .a16
    lda #64
    bra @set16
@two:
    rep #$20
    .a16
    lda #32
@set16:
    sta SBatBlk
    sep #$20
    .a8
    rts
@set:
    rep #$20
    .a16
    lda #16
    sta SBatBlk
    sep #$20
    .a8
    rts

; ------------------------------------------------------------------------------------- conversions

; Every BAT block marked: its 64 entries into the SNES tilemap (tile, palette), its rows queued.
ConvertBat:
    ldx #$0000
@blk:
    lda f:BATDIRTY,x
    bne @conv
@next:
    inx
    cpx SBatBlk
    bne @blk
    rts
@conv:
    lda #0
    sta f:BATDIRTY,x
    phx
    rep #$20
    .a16
    txa
    xba
    lsr
    lsr                         ; the block's first word: x * 64
    sta T0
    lda #64
    sta T1
@entry:
    ; r, c of word T0
    lda SBatW
    and #$00FF
    cmp #64
    beq @w64
    lda T0
    and #$001F
    sta T2                      ; c
    lda T0
    lsr
    lsr
    lsr
    lsr
    lsr                         ; r
    bra @rc
@w64:
    lda T0
    and #$003F
    sta T2
    lda T0
    lsr
    lsr
    lsr
    lsr
    lsr
    lsr
@rc:
    ; the tilemap word: (c >= 32) * $400 + (r >= 32) * ($800 for 64 wide, $400 for 32) + (r & 31) * 32 + (c & 31)
    sta Va                      ; r
    and #$001F
    asl
    asl
    asl
    asl
    asl
    sta Vd
    lda T2
    and #$001F
    ora Vd
    sta Vd
    lda T2
    and #$0020
    beq :+
    lda Vd
    clc
    adc #$0400
    sta Vd
:   lda Va
    and #$0020
    beq @addr
    lda SBatW
    and #$00FF
    cmp #64
    beq :+
    lda Vd
    clc
    adc #$0400
    sta Vd
    bra @addr
:   lda Vd
    clc
    adc #$0800
    sta Vd
@addr:
    lda T0
    asl
    tax
    lda f:VMODEL,x
    sta Va                      ; the BAT entry: tile in bits 0-11, palette in 12-15
    and #$03FF
    sta T2
    lda Va
    xba
    lsr
    lsr
    and #$001C                  ; palette & 7, at bit 2 of the high byte: bits 10-12
    xba
    ora T2
    pha
    lda Vd
    asl
    tax
    pla
    sta f:TMBUF,x
    ; its row queued once
    lda Vd
    lsr
    lsr
    lsr
    lsr
    lsr
    tax
    sep #$20
    .a8
    lda f:TMDIRTY,x
    bne @queued
    lda #1
    sta f:TMDIRTY,x
    rep #$20
    .a16
    txa
    ldx TqTail
    sta f:TMQ,x
    inx
    inx
    txa
    and #$01FF
    sta TqTail
@queued:
    rep #$20
    .a16
    inc T0
    dec T1
    beq :+
    jmp @entry
:   sep #$20
    .a8
    plx
    jmp @next

; the colour table into CGRAM: PC Engine background palettes 0-7 to SNES 0-7, sprite palettes 0-7 (its
; colours 256-383) to SNES 8-15; each 3-bit component to 5 bits
ConvertPal:
    lda SPalDirty
    bne :+
    rts
:   stz SPalDirty
    ldx #$0000
@c:
    rep #$20
    .a16
    txa
    cmp #$0080
    bcc :+
    adc #$007F                  ; (carry set) +128: SNES 128-255 from PC Engine 256-383
:   asl
    tay
    phx
    tyx
    lda f:SPAL,x
    plx
    sta Va
    and #$0007                  ; blue
    tay
    lda Expand,y
    and #$00FF
    xba
    asl
    asl
    sta Vd                      ; bits 10-14
    lda Va
    lsr
    lsr
    lsr
    and #$0007                  ; red
    tay
    lda Expand,y
    and #$00FF
    ora Vd
    sta Vd
    lda Va
    lsr
    lsr
    lsr
    lsr
    lsr
    lsr
    and #$0007                  ; green
    tay
    lda Expand,y
    and #$00FF
    asl
    asl
    asl
    asl
    asl
    ora Vd
    pha
    txa
    asl
    tay
    pla
    phx
    tyx
    sta f:CGBUF,x
    plx
    sep #$20
    .a8
    inx
    cpx #$0100
    bne @c
    lda #1
    sta SCgDirty
    rts
Expand:
    .byte 0, 4, 9, 13, 18, 22, 27, 31

; --------------------------------------------------------------------------------------- moves

MoveCg:
    lda SCgDirty
    bne :+
    rts
:   stz SCgDirty
    stz $2121
    ldy #$2200
    sty $4300
    ldy #.loword(CGBUF)
    sty $4302
    lda #^CGBUF
    sta $4304
    ldy #$0200
    sty $4305
    lda #$01
    sta $420B
    rts

; up to X tilemap rows (32 words each) from the queue
MoveTm:
    stx T2
@row:
    ldx TqHead
    cpx TqTail
    bne :+
    rts
:   rep #$20
    .a16
    lda f:TMQ,x
    sta Va                      ; the row
    inx
    inx
    txa
    and #$01FF
    sta TqHead
    ldx Va
    sep #$20
    .a8
    lda #0
    sta f:TMDIRTY,x
    rep #$20
    .a16
    lda Va
    asl
    asl
    asl
    asl
    asl
    sta $2116                   ; the row's VRAM word
    asl
    clc
    adc #.loword(TMBUF)
    sta $4302
    sep #$20
    .a8
    lda #$80
    sta $2115
    ldy #$1801
    sty $4300
    lda #^TMBUF
    sta $4304
    ldy #64
    sty $4305
    lda #$01
    sta $420B
    rep #$20
    .a16
    dec T2
    sep #$20
    .a8
    bne @row
    rts

; up to X raw VRAM blocks (64 words) from the queue, the model's words as they are
MoveRaw:
    stx T2
@blk:
    ldx DqHead
    cpx DqTail
    bne :+
    rts
:   rep #$20
    .a16
    lda f:DIRTYQ,x
    sta Va
    inx
    inx
    txa
    and #$07FF
    sta DqHead
    ldx Va
    sep #$20
    .a8
    lda #0
    sta f:DIRTY,x
    rep #$20
    .a16
    lda Va
    xba
    lsr
    lsr
    sta $2116                   ; block * 64
    asl
    sta $4302                   ; block * 128 in $7F
    sep #$20
    .a8
    lda #$80
    sta $2115
    ldy #$1801
    sty $4300
    lda #^VMODEL
    sta $4304
    ldy #128
    sty $4305
    lda #$01
    sta $420B
    rep #$20
    .a16
    dec T2
    sep #$20
    .a8
    bne @blk
    rts

; ------------------------------------------------------------------------------------------- NMI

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
    rep #$20
    .a16
    inc SNmis
    sep #$20
    .a8
    lda SBusy
    bne @regs
    lda SDisp
    beq @regs
    jsr MoveCg
    ldx #8
    jsr MoveTm
    ldx #16
    jsr MoveRaw
@regs:
    ; CR: bit 7 the background, bit 6 sprites; both off is the display off (forced blank)
    lda SReg+2*5
    and #$C0
    bne @on
    lda #$80
    sta $2100
    stz SDisp
    bra @scroll
@on:
    lda #$0F
    sta $2100
    lda #1
    sta SDisp
    lda SReg+2*5
    and #$80
    beq :+
    lda #$01
:   sta $212C
@scroll:
    lda SScSize
    sta $2107
    lda SReg+2*7
    sta $210D
    lda SReg+2*7+1
    and #$03
    sta $210D
    lda SReg+2*8
    sta $210E
    lda SReg+2*8+1
    and #$01
    sta $210E
@pad:
    lda $4212
    and #$01
    bne @pad
    ldx $4218
    stx PadNow
    ; the SA-1's frame interrupt: the PC Engine's vertical blank
    lda SaReady
    beq :+
    lda #$80
    sta $2200
.ifdef DIAG
    inc SReq
    stz SSampled
    lda SNmis                   ; this frame's sample line: spread over the frame
    asl a
    asl a
    asl a
    adc SNmis
    adc SNmis+1
    and #$FF
    cmp #224
    bcc :+
    sbc #224
:   sta SSampleAt
.endif
:   rep #$30
    .a16
    pld
    plb
    ply
    plx
    pla
    rti

.segment "VECTORS"
    .word 0, 0                  ; $FFE0
    .word .loword(CopRom)       ; $FFE4 COP
    .word .loword(CopRom)       ; $FFE6 BRK
    .word 0                     ; $FFE8 ABORT
    .word .loword(NmiRom)       ; $FFEA NMI
    .word 0                     ; $FFEC
    .word .loword(IrqRom)       ; $FFEE IRQ
    .word 0, 0, 0, 0            ; $FFF0
    .word .loword(CopRom)       ; $FFF8
    .word 0                     ; $FFFA
    .word .loword(Reset)        ; $FFFC RESET
    .word .loword(IrqRom)       ; $FFFE
