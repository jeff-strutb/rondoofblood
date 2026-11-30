; scpu.s -- the S-CPU: the cart's start, and in each vertical blank the PPU's part of the frame the SA-1 drew:
; it moves the SA-1's buffers (CGRAM, OAM, the tilemap rows that changed, the tile uploads it queued) with DMA,
; sets the registers it left (native.inc), reads the pad, and gives the SA-1 its frame interrupt.
;
; The S-CPU runs from work RAM ($00:0200) so its loop does not hold the SA-1 off the ROM.

.p816
.smart -
.include "native.inc"
.include "sprdata.inc"

.import Sa1Reset, Sa1Irq, Sa1Nmi, Sa1Brk
.import RasterVblank                      ; raster.s (the raster effects' HDMA)
.import SpcUpload, SoundInit, VoiceInit, SoundService   ; sndscpu.s (the sound: SOUND.md)
.import SPC_IMAGE                         ; ncart.py (layout.py): the SPC700's RAM image (build/snes/sound/spc.img)
.import __SOUNDCODE_LOAD__, __SOUNDCODE_RUN__, __SOUNDCODE_SIZE__
.import __SCPU_LOAD__, __SCPU_RUN__, __SCPU_SIZE__

IR      = $3000                 ; I-RAM as the S-CPU sees it: IR+TrapCode etc.
SPLIT   = 160                   ; sprites.s's: window B from this picture row (the V counter's line) down

; POWER_ON_INIT (inline in Reset: the work RAM it clears holds the stack, so no call): a console's PPU, CPU I/O and DMA registers, work RAM and BW-RAM come up holding anything (bsnes with
; entropy: the window registers left BG1 drawn in a strip 36 pixels wide). All of them get a defined value here,
; before the cart uses any: the PPU's registers $2101-$2133 (the scrolls and mode 7's matrix written twice, the
; matrix the identity, the windows, colour maths and mosaic off, the fixed colour black), the CPU's $4201-$420D,
; the eight DMA channels' registers, the 128 KB of work RAM (from a zero byte in ROM, before the code is copied into
; it) and the 256 KB of BW-RAM (with the S-CPU's writes to it allowed; before the sound's set-up writes the mailbox
; there and before the SA-1 runs). Boot sets the picture's own registers after. Forced blank and $4200 are the
; caller's. Entered with A 8-bit, X and Y 16-bit, D 0, the data bank 0; A, X and the flags changed, A 16-bit after.
.macro POWER_ON_INIT
.local ppu, twice, cpu, dma, bw
    .a8
    .i16
    ldx #$2101
ppu:
    stz $00,x                   ; $2101-$2133 (D is 0, the data bank 0: the registers)
    inx
    cpx #$2134
    bne ppu
    ldx #$210D
twice:
    stz $00,x                   ; BG1-4 HOFS and VOFS ($210D-$2114): the second write of each
    inx
    cpx #$2115
    bne twice
    lda #$80
    sta $2115                   ; VMAIN: word steps after the high byte
    lda #$01
    stz $211B                   ; M7A = $0100 (written low then high)
    sta $211B
    stz $211C                   ; M7B, M7C 0 (their second writes)
    stz $211D
    stz $211E                   ; M7D = $0100
    sta $211E
    stz $211F                   ; M7X, M7Y 0
    stz $2120
    lda #$E0
    sta $2132                   ; COLDATA: all three components 0
    lda #$FF
    sta $4201                   ; WRIO: the I/O port high
    ldx #$4202
cpu:
    stz $00,x                   ; $4202-$420D: no multiply/divide pending, timers 0, no DMA or HDMA, SlowROM
    inx
    cpx #$420E
    bne cpu
    ldx #$4300
dma:
    stz $00,x                   ; $4300-$437F: every channel's registers
    inx
    cpx #$4380
    bne dma
    stz $2181                   ; work RAM from $7E:0000, 128 KB, by DMA from ZeroRom (fixed source, to $2180)
    stz $2182
    stz $2183
    ldx #$8008
    stx $4300
    ldx #.loword(ZeroRom)
    stx $4302
    lda #^ZeroRom
    sta $4304
    ldx #$0000                  ; 65536 bytes
    stx $4305
    lda #$01
    sta $420B
    stx $4305                   ; the second 64 KB ($7F), the WRAM address running on
    sta $420B
    lda #$80
    sta $2226                   ; SBWE: the S-CPU writes BW-RAM
    stz $2224                   ; BMAPS
    stz $2228                   ; BWPA: none of BW-RAM protected
    rep #$20
    .a16
    lda #$0000
    tax
bw:
    sta f:$400000,x             ; BW-RAM $40-$43:0000-FFFF
    sta f:$410000,x
    sta f:$420000,x
    sta f:$430000,x
    inx
    inx
    bne bw
    sep #$20
    .a8
.endmacro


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
    POWER_ON_INIT               ; every register and RAM the cart uses, defined (a console's come up at random)
    rep #$30
    .a16
    lda #__SCPU_SIZE__-1
    ldx #.loword(__SCPU_LOAD__)
    ldy #.loword(__SCPU_RUN__)
    mvn #^__SCPU_LOAD__, #$00
    lda #__SOUNDCODE_SIZE__-1
    ldx #.loword(__SOUNDCODE_LOAD__)
    ldy #.loword(__SOUNDCODE_RUN__)
    mvn #^__SOUNDCODE_LOAD__, #$00
    sep #$20
    .a8
    phk
    plb
    lda #$20
    sta $2200                   ; the SA-1 held in reset while it is set up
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
    stz $2220                   ; the Super MMC at its power-on banks: $C0-$FF the 4 MB, $00-$1F:$8000 the first MB
    lda #$01
    sta $2221
    lda #$02
    sta $2222
    lda #$03
    sta $2223
    stz $2224                   ; BMAPS
    lda #$80
    sta $2226                   ; SBWE: the S-CPU writes BW-RAM
    stz $2228
    lda #$FF
    sta $2229                   ; SIWP: the S-CPU writes I-RAM
    stz $2201
    ldx #$0000
@iram:
    stz $3000,x
    inx
    cpx #$0800
    bne @iram
    jml Boot

ZeroRom: .byte 0

NmiRom:
    jml $C00000 | Nmi           ; the vertical blank's code from ROM at FastROM speed: the SCPU segment lies at ROM
                                ; $000200 on, the offset of its copy in work RAM, so $C0:xxxx runs the same bytes
; The line interrupt at SPLIT (sprites.s): the objects' tiles from window B ($6000) for the rows from there down;
; the vertical blank puts window A ($4000) back.
IrqRom:
    php
    sep #$20
    pha
    lda f:$004211               ; TIMEUP: taken
    lda #$63                    ; OBSEL: 16 x 16 and 32 x 32, names at word $6000
    sta f:$002101
    pla
    plp
    rti
CopRom:
    rti

.segment "SCPU"
.a8
.i16

Boot:
    ; VRAM, CGRAM and OAM cleared by DMA from a zero byte
    stz Zero
    lda #$80
    sta $2115
    stz $2116
    stz $2117
    ldx #$1809                  ; fixed source, $2118/9
    stx $4300
    ldx #.loword(Zero)
    stx $4302
    stz $4304
    ldx #$0000                  ; 65536 bytes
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
    stz $2102
    stz $2103
    ldx #$0408
    stx $4300
    ldx #$0220
    stx $4305
    lda #$01
    sta $420B
    ; the picture: mode 1; BG1 64 x 64 tilemap at word $0000, its tiles from word $1000; objects 16 x 16 and
    ; 32 x 32 (the census: the two sizes that build all six of the PC Engine's shapes), at word $4000
    lda #$01
    sta $2105
    lda #$03
    sta $2107
    lda #$01
    sta $210B
    lda #$61                    ; OBSEL: size 3 (16 x 16 and 32 x 32), names at T2 (word $2000), second T3 (objsprites.s)
    sta $2101
    stz $212C
    stz $2133
    lda #$80
    sta IR+VInidisp
    jsr SprHdma                 ; OBSEL's HDMA (channel 7; raster.s's HDMAEN writes keep it on)
    lda #$80
    sta $420C
    ; the sound before the game: the SPC700 driver uploaded through its IPL (about 1.9 s, the display off), the
    ; mailbox emptied, the MSU-1 looked for, the voices' file at the start of the MSU-1's data file
    lda #^SPC_IMAGE
    ldx #.loword(SPC_IMAGE)
    ldy #$0000
    jsr SpcUpload
    jsr SoundInit
    lda #$00
    ldx #$0000
    ldy #$0000
    jsr VoiceInit
    stz NmiDone
.ifdef DIAG
    rep #$20
    .a16
    lda #$0000
    sta f:$7F2000               ; sndscpu.s's log: empty
    sep #$20
    .a8
.endif
    stz $2200                   ; the SA-1 runs
    lda #$01
    sta $420D                   ; MEMSEL: FastROM (the vertical blank's code runs from $C0)
    lda #$81
    sta $4200                   ; NMI, the V counter's interrupt and the pad's auto-read on
    cli                         ; the line interrupt taken (the reset left interrupts masked)
Main:
    wai                         ; the sound once a frame, after the vertical blank (Nmi sets NmiDone)
    lda NmiDone
    beq Main
    stz NmiDone
    jsr SoundService
    bra Main
NmiDone:
    .byte 0
NmiSeq0:
    .byte 0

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
    pha                         ; the data bank $00: the PPU's registers and this code's variables (its copy in
    plb                         ; work RAM; the code itself runs in bank $C0)
    lda $4210
    lda #$61                    ; OBSEL from the top: T2 and T3 (the HDMA switches the lower band's table)
    sta $2101
    rep #$20
    .a16
    inc IR+NmiCount
    sep #$20
    .a8
.ifdef DIAG
    ldy #0
    jsr VMark                   ; diagnosis: the line at each step of the vertical blank (NmiLines)
    ldy #16
    jsr VMark                   ; (twice: VMark's own cost)
.endif
    ; (the finished sprite table is shown after the background's work: SprShow)
.ifdef DIAG
    ldy #2
    jsr VMark                   ; diagnosis: the line here
.endif
    lda IR+FrameReady
    beq @regs
    stz IR+FrameReady
    lda IR+VCgDirty
    beq :+
    jsr MoveBgPalettes
:
.ifdef DIAG
    ldy #24
    jsr VMark                   ; diagnosis: the line here
.endif
    jsr MoveMap
.ifdef DIAG
    ldy #14
    jsr VMark                   ; diagnosis: the line here
.endif
    jsr RasterVblank            ; RASTER: the finished frame's HDMA tables latched (raster.s)
@regs:
.ifdef DIAG
    ldy #4
    jsr VMark                   ; diagnosis: the line here
.endif
    lda IR+VInidisp
    sta $2100
    lda IR+VTm
    sta $212C
    lda IR+VBg1H
    sta $210D
    lda IR+VBg1H+1
    sta $210D
    lda IR+VBg1V
    sta $210E
    lda IR+VBg1V+1
    sta $210E
.ifdef DIAG
    ldy #6
    jsr VMark                   ; diagnosis: the line here
.endif
@pad:                           ; the pad, then the SA-1's next frame: its background buffers are moved; the sprites'
    lda $4212                   ; are four (SprShow) and the rings it fills it shares by their heads and tails
    and #$01
    bne @pad
    ldx $4218
    stx IR+PadNow
    lda IR+SaReady
    beq :+
    lda #$80
    sta $2200                   ; the SA-1's frame interrupt
:   jsr SprShow                 ; the finished sprite table whole: OAM, colours, its upload list, OBSEL (or not yet)
    jsr SprRing                 ; the build's loads (and a table's left in the held ring), as the time left allows
.ifdef DIAG
    ldy #10
    jsr VMark                   ; diagnosis: the line here
.endif
    jsr MoveUploads
.ifdef DIAG
    ldy #12
    jsr VMark                   ; diagnosis: the line here
.endif

    lda #$01
    sta NmiDone
    rep #$30
    .a16
    .i16
    pld
    plb
    ply
    plx
    pla
    rti

; The background palettes the SA-1 changed (VCgDirty, bit p palette p): each run of consecutive changed palettes one
; DMA from CgBuf (32 bytes a palette) into CGRAM 16p on (ANALYSIS-STAGE0.md 3.13). A (8-bit) VCgDirty on entry.
MoveBgPalettes:
    .a8
    .i16
    stz IR+VCgDirty
    sta SprT                    ; the bits left (palette Y's bit next)
    ldx #$2200                  ; one register: $2122
    stx $4300
    lda #^CgBuf
    sta $4304
    ldy #$0000                  ; the palette
@p:
    cpy #$0008
    beq @done
    lsr SprT
    bcs @run
    iny
    bra @p
@run:
    tya                         ; the run's first palette: CGRAM 16p, CgBuf + 32p
    asl a
    asl a
    asl a
    asl a
    sta $2121
    rep #$20
    .a16
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #.loword(CgBuf)
    sta $4302
    lda #$0020
    sta SprT+2                  ; its bytes
    sep #$20
    .a8
    iny
@more:
    cpy #$0008
    beq @go
    lsr SprT
    bcc @gon                    ; palette Y unchanged: the run ends (its bit taken)
    rep #$20
    .a16
    lda SprT+2
    clc
    adc #$0020
    sta SprT+2
    sep #$20
    .a8
    iny
    bra @more
@gon:
    iny
@go:
    rep #$20
    .a16
    lda SprT+2
    sta $4305
    sep #$20
    .a8
    lda #$01
    sta $420B
    bra @p
@done:
    rts

; BG1's tilemap: the S-CPU moves the changed part either by groups of four rows (VMapDirty, 16 bits: each group two
; 256-byte blocks, its left screen's and its right's, from MapBuf in the SNES's layout; at most six a vertical
; blank) or by columns (VMapCols, 64 bits: each column 2 x 64 bytes from MapCol with VRAM stepping 32 words; at most
; sixteen a vertical blank), whichever moves fewer bytes: a scroll across changes columns, a scroll down rows. Every
; change is marked in both, so when one set is done the other is cleared with it.
MoveMap:
    .a8
    .i16
    rep #$20                    ; no marks (the map changes in 0.1% of stage 0's frames: ANALYSIS-STAGE0.md): nothing
    .a16
    lda IR+VMapCols
    ora IR+VMapCols+2
    ora IR+VMapCols+4
    ora IR+VMapCols+6
    ora IR+VMapDirty
    sep #$20
    .a8
    bne :+
    rts
:   ldx #$0000                  ; the marks counted: columns x 128 bytes against groups x 512
    stx MapCnt
    ldy #$0000
:   lda IR+VMapCols,y
    jsr Pop8
    iny
    cpy #$0008
    bne :-
    lda MapCnt
    sta MapColN
    stz MapCnt
    lda IR+VMapDirty
    jsr Pop8
    lda IR+VMapDirty+1
    jsr Pop8
    lda MapColN
    ora MapCnt
    bne :+
    rts
:   lda MapCnt
    asl a
    asl a                       ; 4 x groups
    cmp MapColN
    bcs :+
    jmp MoveRows                ; fewer bytes by rows
:
    ; by columns
    lda #16
    sta MapBudget
    ldx #$0000
@c:
    rep #$20
    .a16
    txa
    lsr a
    lsr a
    lsr a
    tay                         ; the column's byte
    txa
    and #$0007
    sta MapWord                 ; its bit
    sep #$20
    .a8
    phx
    ldx MapWord
    lda f:Bit8S,x
    plx
    and IR+VMapCols,y
    beq @cnext
    lda MapBudget
    beq @cout
    dec MapBudget
    phx
    ldx MapWord
    lda f:Bit8S,x
    plx
    eor #$FF
    and IR+VMapCols,y
    sta IR+VMapCols,y
    jsr MoveMapColumn
@cnext:
    inx
    cpx #64
    bne @c
@cout:
    rep #$20
    .a16
    lda IR+VMapCols
    ora IR+VMapCols+2
    ora IR+VMapCols+4
    ora IR+VMapCols+6
    bne :+
    stz IR+VMapDirty            ; every change moved
:   sep #$20
    .a8
    rts

; column X (0-63): its 64 entries, the top 32 into the screen's top, the bottom 32 into the screen below, VRAM
; stepping a row (32 words) a word. X kept.
MoveMapColumn:
    .a8
    .i16
    lda #$81
    sta $2115
    lda #$01
    sta $4300
    lda #$18
    sta $4301
    lda #^MapCol
    sta $4304
    rep #$20
    .a16
    txa
    and #$001F
    sta MapWord
    txa
    and #$0020
    beq :+
    lda #$0400                  ; the right screens
    ora MapWord
    sta MapWord
:   lda MapWord
    sta $2116
    txa
    xba
    lsr a                       ; 128 x column
    clc
    adc #.loword(MapCol)
    sta $4302
    lda #64
    sta $4305
    sep #$20
    .a8
    lda #$01
    sta $420B
    rep #$20
    .a16
    lda MapWord
    ora #$0800                  ; the screen below
    sta $2116
    lda #64                     ; the source has moved on by 64
    sta $4305
    sep #$20
    .a8
    lda #$01
    sta $420B
    rts

; A: count its bits into MapCnt. X kept.
Pop8:
    .a8
    phx
    pha
    xba                         ; B 0: TAX with 16-bit X takes B as X's high byte
    lda #$00
    xba
    and #$0F
    tax
    lda f:Nib,x
    clc
    adc MapCnt
    sta MapCnt
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda f:Nib,x
    clc
    adc MapCnt
    sta MapCnt
    plx
    rts
MoveRows:
    .a8
    .i16
    rep #$20
    .a16
    lda IR+VMapDirty
    sta MapBits
    lda #6
    sta MapBudget
    ldx #$0000
@g:
    lsr MapBits
    bcc @next
    lda MapBudget
    beq @out
    dec MapBudget
    txa
    and #$0007
    xba
    lsr a                       ; x 128 words: four rows of 32
    cpx #8
    bcc :+
    ora #$0800                  ; the lower two screens
:   sta MapWord
    jsr MoveMapBlock
    lda MapWord
    ora #$0400                  ; the right screen
    sta MapWord
    jsr MoveMapBlock
    lda f:Bit16,x               ; the group moved
    eor #$FFFF
    and IR+VMapDirty
    sta IR+VMapDirty
@next:
    inx
    cpx #16
    bne @g
@out:
    lda IR+VMapDirty
    bne :+
    stz IR+VMapCols             ; every change moved
    stz IR+VMapCols+2
    stz IR+VMapCols+4
    stz IR+VMapCols+6
:   sep #$20
    .a8
    rts

MoveMapBlock:
    .a16
    lda MapWord
    sta $2116
    asl a
    clc
    adc #.loword(MapBuf)
    sta $4302
    sep #$20
    .a8
    lda #$80
    sta $2115
    lda #^MapBuf
    sta $4304
    lda #$01
    sta $4300
    lda #$18
    sta $4301
    rep #$20
    .a16
    lda #$0100
    sta $4305
    sep #$20
    .a8
    lda #$01
    sta $420B
    rep #$20
    .a16
    rts

; The sprites' part of the vertical blank (objsprites.s's hand-over). A table finished since the last one shown
; (SprSeq): its OAM (544 bytes) and, when they changed, its sprite colours (CGRAM $80 on); OBSEL by HDMA (channel 7:
; T2 and T3 from the top, the lower band's table from line SPR_CUT). The input-driven objects' pieces come through
; the ring (SprRing), held until their table is shown.
SPR_CUT  = 120                  ; sprgen.py CUT: the lower band's first line
SPR_RING_END = 250              ; the last line a cell load may start on while background uploads wait (MoveUploads
                                ; after it, to line 254)
SPR_RING_LAST = 259             ; with none waiting: the line is looked at every second load, so a pair may start
                                ; until line 259 and ends before line 262 (0), where the PPU begins the frame
                                ; (ANALYSIS-STAGE0.md 3.1: a load ~0.74 line tightened; checked by the ring's end line)
SprSeqS  = $3000 + $02D0        ; objsprites.s's I-RAM, as the S-CPU sees it
SprShownS = $3000 + $02D1
RingTailS = $3000 + $02D2
RingHeadS = $3000 + $02D4
CellRingS = $420400
Ring2TailS = $3000 + $02DA      ; the dynamic pieces' ring (objsprites.s CellRing2): moved first each vertical blank
Ring2HeadS = $3000 + $02DC
LIST0S   = $42A000              ; objsprites.s LIST0: the tables' upload lists, LIST_SZ each (four)
OAMBS    = $40E000              ; objsprites.s OAMB: four OAM buffers ($220)
CGBS     = $40E900              ; objsprites.s CGB: four sprite colour buffers ($100)
LIST_SZ  = $1800
CellRing2S = $425000
HandOverS = $421400
SprCountS = $421480

; The tables the SA-1 finished (up to three not yet shown; four buffers by sequence AND 3), shown whole or not at
; all (ANALYSIS-STAGE0.md 3.16): the newest whose list, with the lists of the older ones not shown, its OAM (the
; entries it and the table shown before use, then the high table) and its changed palettes (all it gives when a table
; was skipped) end by line 262 (from the latched line and dot; in forced blank always). Not even the oldest: the shown
; table stays (counted, SprCount+32); the second vertical blank running, the oldest's list is moved as far as the
; time allows and its rest first in the next (a counted fault, SprCount+38: never a table waiting for ever).
SHOW_FIX8 = 250                 ; the routine's own clocks / 8 beyond the DMAs (latch, set-ups, the channels)
SprShow:
    .a8
    .i16
    rep #$20
    .a16
    lda SprTailN                ; a list's rest from the vertical blank before: first
    beq :+
    jsr SprBudget
    jsr ChainResume
    sep #$20
    .a8
    rts
:   sep #$20
    .a8
    lda SprSeqS
    sec
    sbc SprShownS
    bne :+
    rts
:   sta SprK                    ; the tables not shown (1-3)
    jsr SprBudget               ; SprLeft: clocks / 8 to line 262 ($FFFF forced blank)
    ; the newest that fits with the older ones' lists
@try:
    lda SprShownS
    clc
    adc SprK
    sta SprTo                   ; the candidate
    jsr SprCost                 ; SprT: its cost with the older lists
    rep #$20
    .a16
    lda SprT
    cmp SprLeft
    sep #$20
    .a8
    bcc @show
    beq @show
    dec SprK
    bne @try
    rep #$20                    ; not even the oldest
    .a16
    lda f:SprCountS+32
    inc a
    sta f:SprCountS+32
    sep #$20
    .a8
    lda SprSkip
    bne :+
    inc SprSkip
    rts
:   lda #$01                    ; the second time: the oldest shown, its list moved as far as the time allows
    sta SprK
    lda SprShownS
    inc a
    sta SprTo
    rep #$20
    .a16
    lda f:SprCountS+38
    inc a
    sta f:SprCountS+38
    sep #$20
    .a8
    lda #$01
    sta SprPart
@show:
    stz SprSkip
    ; the lists of the tables from the one after the shown to SprTo, in order
    lda SprShownS
@lists:
    inc a
    sta SprI
    jsr SprBuf                  ; X: its hand-over, SprLb its list
    ldx SprLb
    rep #$20
    .a16
    lda f:LIST0S & $FF0000 + 0,x
    beq :+
    jsr ChainRun
:   sep #$20
    .a8
    lda SprI
    cmp SprTo
    bne @lists
    stz SprPart
    ; SprTo's OAM, colours, OBSEL, game frame
    lda SprTo
    jsr SprBuf
    stx SprHo
    rep #$20
    .a16
    lda f:HandOverS+4,x
    cmp SprNPrev
    bcs :+
    lda SprNPrev
:   sta SprM
    lda SprB
    and #$0003
    asl a
    tax
    lda f:BufOam,x
    sta SprT                    ; its OAM
    ldx #$0400                  ; one register: $2104
    stx $4300
    sep #$20
    .a8
    lda #^OAMBS
    sta $4304
    rep #$20
    .a16
    lda SprM
    beq :+
    stz $2102
    lda SprT
    sta $4302
    lda SprM
    asl a
    asl a
    sta $4305
    sep #$20
    .a8
    lda #$01
    sta $420B
    rep #$20
    .a16
:   lda #$0100                  ; the high table: OAM bytes 512-543
    sta $2102
    lda SprT
    clc
    adc #512
    sta $4302
    lda #32
    sta $4305
    sep #$20
    .a8
    lda #$01
    sta $420B
    ldx SprHo                   ; its palettes: the changed ones, or all it gives when a table was skipped
    lda SprK
    cmp #$01
    bne :+
    lda f:HandOverS+1,x
    bra :++
:   lda f:HandOverS+6,x
:   jsr SprPalettes
    ldx SprHo
    lda f:HandOverS+2,x         ; the lower band's OBSEL
    sta ObselTab+3
    lda f:HandOverS+3,x         ; its game frame (low byte)
    sta SprGS
    rep #$20
    .a16
    lda f:HandOverS+4,x
    sta SprNPrev
    sep #$20
    .a8
    lda SprTo
    sta SprShownS
    lda IR+VInidisp             ; the proof: with the display on, everything ended by line 262
    bmi @out
    lda SprTailN
    ora SprTailN+1
    bne @out                    ; (a valve's split: counted above)
    lda $213F
    lda $2137
    lda $213D
    xba
    lda $213D
    and #$01
    xba
    rep #$20
    .a16
    cmp #225
    bcs @in
    lda f:SprCountS+34
    inc a
    sta f:SprCountS+34
@in:
    sep #$20
    .a8
@out:
    rts

; A (8-bit): a table's sequence -> SprB its buffer (AND 3), X its hand-over (32 x buffer), SprLb its list. 8-bit A.
SprBuf:
    .a8
    and #$03
    sta SprB
    rep #$20
    .a16
    and #$0003
    asl a
    tax
    lda f:BufList,x
    sta SprLb
    lda f:BufHand,x
    tax
    sep #$20
    .a8
    rts

BufList:                        ; each buffer's list (LIST0S + $1800 x buffer), hand-over (32 x), OAM ($220 x)
    .word .loword(LIST0S), .loword(LIST0S) + $1800, .loword(LIST0S) + $3000, .loword(LIST0S) + $4800
BufHand:
    .word 0, 32, 64, 96
BufOam:
    .word .loword(OAMBS), .loword(OAMBS) + $220, .loword(OAMBS) + $440, .loword(OAMBS) + $660

; SprLeft: clocks / 8 from now to line 262; $FFFF in forced blank, 0 outside the vertical blank. Any width in; 8-bit A
; out.
SprBudget:
    sep #$20
    .a8
    lda IR+VInidisp
    bpl :+
    rep #$20
    .a16
    lda #$FFFF
    sta SprLeft
    sep #$20
    .a8
    rts
:   lda $213F
    lda $2137
    lda $213C
    xba
    lda $213C
    and #$01
    xba
    rep #$20
    .a16
    lsr a
    sta SprH                    ; H / 2: clocks / 8 into the line
    sep #$20
    .a8
    lda $213D
    xba
    lda $213D
    and #$01
    xba
    rep #$20
    .a16
    sec
    sbc #225
    bcc @none
    cmp #37
    bcs @none
    asl a
    tax
    lda f:ShowBudget,x
    sec
    sbc SprH
    bcs :+
@none:
    lda #$0000
:   sta SprLeft
    sep #$20
    .a8
    rts

; SprT: the cost (clocks / 8) of showing SprTo: the lists of the tables after the shown one to it, its OAM (4 M + 32
; bytes, two starts), its palettes (33 a palette, 44 a run at most four: all it gives when tables are skipped), the
; set-ups. 8-bit A.
SprCost:
    .a8
    lda SprShownS
    rep #$20
    .a16
    stz SprT
    sep #$20
    .a8
@l:
    inc a
    pha
    jsr SprBuf
    ldx SprLb
    rep #$20
    .a16
    lda f:LIST0S & $FF0000 + 4,x
    clc
    adc SprT
    sta SprT
    sep #$20
    .a8
    pla
    cmp SprTo
    bne @l
    jsr SprBuf                  ; SprTo's hand-over
    rep #$20
    .a16
    lda f:HandOverS+4,x
    cmp SprNPrev
    bcs :+
    lda SprNPrev
:   asl a
    asl a
    clc
    adc #32
    sta SprT+2
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc SprT+2                  ; bytes x 33 / 32 (8.25 a byte)
    adc #88 + SHOW_FIX8 + 176
    adc SprT
    sta SprT
    sep #$20
    .a8
    lda f:HandOverS+6,x         ; 33 a palette (the given ones: a bound)
    ldy #$0000
:   lsr a
    bcc :+
    iny
:   bne :--
    rep #$20
    .a16
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc SprT
    sta SprT
    sep #$20
    .a8
    rts

; A (8-bit): the SNES palettes to send from SprB's buffer, a bit each; a DMA a run of them. 8-bit A.
SprPalettes:
    .a8
    sta SprT
    beq @done
    ldx #$2200                  ; one register: $2122
    stx $4300
    lda #^CGBS
    sta $4304
    ldy #$0000
@p:
    cpy #$0008
    beq @done
    lsr SprT
    bcs @run
    iny
    bra @p
@run:
    tya
    asl a
    asl a
    asl a
    asl a
    ora #$80
    sta $2121                   ; CGRAM $80 + 16 p
    rep #$20
    .a16
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    sta SprT+2
    lda SprB
    and #$00FF
    xba
    clc
    adc SprT+2
    adc #.loword(CGBS)
    sta $4302
    lda #$0020
    sta SprT+2
    sep #$20
    .a8
    iny
@m:
    cpy #$0008
    beq @go
    lsr SprT
    bcc @gn
    rep #$20
    .a16
    lda SprT+2
    clc
    adc #$0020
    sta SprT+2
    sep #$20
    .a8
    iny
    bra @m
@gn:
    iny
@go:
    rep #$20
    .a16
    lda SprT+2
    sta $4305
    sep #$20
    .a8
    lda #$01
    sta $420B
    bra @p
@done:
    rts

; the list at SprLb (bank $42), A its starts (16-bit): two pairs, channels 0 and 2 the VRAM words ($2116, two
; registers), 1 and 3 the staged halves ($2118); per start the two runs' sizes. With
; SprPart (the valve) the starts go only while the list's cumulative cost fits SprLeft, the rest kept for the next
; vertical blank (ChainResume). 16-bit A on entry; 16-bit on exit.
ChainRun:
    .a16
    sta SprTailN                ; the starts left
    ldx SprLb
    txa
    clc
    adc #$01A0
    sta SprTailW0               ; the first pair's VRAM words
    clc
    adc #$0080
    sta SprTailW1               ; the second's
    lda f:LIST0S & $FF0000 + 8,x
    sta SprTailD0               ; the first pair's halves
    lda f:LIST0S & $FF0000 + 10,x
    sta SprTailD1               ; the second's
    txa
    clc
    adc #$0020
    sta SprTailE                ; the first start
    stz SprTailC                ; the cost of the starts moved
    stz SprTailP
    lda f:LIST0S & $FF0000 + 2,x
    sta SprTailM                ; the last start's channels
ChainGo:
    .a16
    lda #$0080
    sep #$20
    .a8
    sta $2115                   ; VRAM: a word step after the high byte
    rep #$20
    .a16
    phd
    pea $4300
    pld
    lda #$1601                  ; mode 1, $2116
    sta z:$00
    sta z:$20
    lda #$1801                  ; mode 1, $2118
    sta z:$10
    sta z:$30
    sep #$20
    .a8
    lda #^LIST0S
    sta z:$04
    sta z:$14
    sta z:$24
    sta z:$34
    rep #$20
    .a16
    lda SprTailW0
    sta z:$02
    lda SprTailW1
    sta z:$22
    lda SprTailD0
    sta z:$12
    lda SprTailD1
    sta z:$32
    ldx SprTailE
    lda SprPart
    and #$00FF
    bne @s
    ldy SprTailN                ; the plain form: every start (the time checked before)
@f:
    lda #$0002
    sta z:$05
    sta z:$25
    lda f:LIST0S & $FF0000 + 2,x
    sta z:$15
    lda f:LIST0S & $FF0000 + 4,x
    sta z:$35
    dey
    beq @flast
    sep #$20
    .a8
    lda #$0F
    sta $420B
    rep #$21
    .a16
    txa
    adc #6
    tax
    bra @f
@flast:
    stz SprTailN
    lda SprTailM
    sep #$20
    .a8
    sta $420B
    rep #$20
    .a16
    pld
    rts
@s:
    lda f:LIST0S & $FF0000 + 0,x ; the valve: this start only if its cumulative cost still fits
    sec
    sbc SprTailC
    cmp SprLeft
    bcs @stop
    lda #$0002
    sta z:$05
    sta z:$25
    lda f:LIST0S & $FF0000 + 2,x
    sta z:$15
    lda f:LIST0S & $FF0000 + 4,x
    sta z:$35
    lda f:LIST0S & $FF0000 + 0,x
    sta SprTailP                ; the cost through this start
    dec SprTailN
    beq @last
    sep #$20
    .a8
    lda #$0F
    sta $420B
    rep #$21
    .a16
    txa
    adc #6
    tax
    bra @s
@last:
    lda SprTailM
    sep #$20
    .a8
    sta $420B
    rep #$20
    .a16
    pld
    rts
@stop:
    stx SprTailE                ; the rest: where the channels stand
    lda SprTailP
    sta SprTailC                ; its costs from the last start moved
    lda z:$02
    sta SprTailW0
    lda z:$22
    sta SprTailW1
    lda z:$12
    sta SprTailD0
    lda z:$32
    sta SprTailD1
    pld
    rts

; a list's rest (the valve): its starts while the time allows; done, the valve's table is complete. 16-bit A.
ChainResume:
    .a16
    lda #$0001
    sta SprPart
    lda SprTailE                ; (the cost so far: the start before's cumulative)
    jsr ChainGo
    stz SprPart
    rts

ShowBudget:                     ; clocks / 8 from line 225 + v's start to line 262 (v 0-36)
.repeat 37, v
    .word ((37 - v) * 1364) / 8
.endrepeat

; OBSEL's HDMA for the frame shown (channel 7; RasterVblank adds it to HDMAEN)
SprHdma:
    .a8
    .i16
    stz $4370                   ; one register, A to B, direct
    lda #$01
    sta $4371                   ; $2101
    ldx #.loword(ObselTab)
    stx $4372
    stz $4374
    rts

; The rings' cell loads (64 bytes each, channel 0), the dynamic pieces' ring first (each entry held until its table
; is shown), then the build's (ANALYSIS-STAGE0.md 3.3-3.5: the tight form). The loads this vertical blank allows are
; worked out once: in forced blank any; else those that end by line 262 (250 while a background upload waits) at
; RING_COST clocks each after RING_SETUP, from the line and dot latched once (the multiplier, then the divider). The
; entries' index is kept in X, the heads written back once. With loads left: the vertical blank counted (SprCount+0),
; the most left kept (+2), the room (+20/+22), the late ones (SprLate).
RING_COST  = 1280               ; master clocks from one load's start to the next at most (the held ring's: 1,276
                                ; measured, ANALYSIS-STAGE0.md 3.6; covers the last load's DMA, 652 at most)
RING_SETUP = 3200               ; from the latch to the first load's start at most (2,772) + the switch from the held
                                ; ring to the build's beyond a load (378)
SprRing:
    .a8
    .i16
    lda #$80
    sta $2115
    phd
    pea $4300                   ; D: channel 0's registers ($4300-$4306)
    pld
    ldx #$1801                  ; A to B, two registers: $2118/9
    stx z:$00
    ldy #$FFFF                  ; forced blank: no limit
    lda IR+VInidisp
    bpl :+
    jmp @have
:   lda $213F                   ; the counters' latch flip-flops reset
    lda $2137                   ; H and V latched
    lda $213C
    xba
    lda $213C
    and #$01
    xba
    rep #$20
    .a16
    sta SprH                    ; H (dots)
    sep #$20
    .a8
    lda $213D
    xba
    lda $213D
    and #$01
    xba
    rep #$20
    .a16
    cmp #225
    bcc @none                   ; not in the vertical blank
    sta SprV
    sep #$20
    .a8
    lda IR+VUpHead              ; the end: line 262, or 250 while a background upload waits
    cmp IR+VUpTail
    rep #$20
    .a16
    beq :+
    lda #250
    bra :++
:   lda #262
:   sec
    sbc SprV                    ; lines left
    bcc @none
    beq @none
    sta SprT
    sep #$20
    .a8
    sta $4202                   ; lines x 85 (x 341 = x 256 + x 85: a line is 341 dots, 1,364 clocks)
    lda #85
    sta $4203
    nop
    nop
    nop
    nop
    rep #$20
    .a16
    lda SprT
    xba
    clc
    adc $4216
    sec
    sbc SprH                    ; dots left
    bcc @none
    lsr a                       ; clocks / 8
    sec
    sbc #RING_SETUP / 8
    bcc @none
    sta $4204
    sep #$20
    .a8
    lda #RING_COST / 8
    sta $4206
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    rep #$20
    .a16
    lda $4214                   ; loads allowed
    tay
    bra @have
@none:
    .a16
    ldy #$0000
@have:
    rep #$20
    .a16
    sty SprN0
    ; the dynamic pieces' ring: X from its head to its tail (as offsets), Y the loads left
    lda Ring2TailS
    and #$00FF
    asl a
    asl a
    asl a
    sta SprXe
    lda Ring2HeadS
    and #$00FF
    asl a
    asl a
    asl a
    tax
    stx SprX0
@n2:
    cpx SprXe
    beq @w2
    cpy #$0000
    beq @w2
    sep #$20
    .a8
    lda IR+VInidisp             ; held ($80 + its table's sequence): not before that table is on the picture
    bmi @g2
    lda f:CellRing2S+7,x
    bpl @g2
    sec
    sbc SprShownS
    and #$7F
    beq @g2
    cmp #$40
    bcs @g2
    rep #$20
    .a16
    bra @w2                     ; its table not shown yet: on to the build's ring
@g2:
    rep #$20
    .a16
    lda f:CellRing2S,x
    sta z:$02                   ; source
    lda f:CellRing2S+2,x
    sta z:$04                   ; bank (and $4305, set next)
    lda #64
    sta z:$05
    lda f:CellRing2S+4,x
    sta $2116                   ; VRAM word
    sep #$20
    .a8
    lda #$01
    sta $420B
    rep #$20
    .a16
    txa
    clc
    adc #8
    and #$07F8
    tax
    dey
    bra @n2
@w2:
    txa                         ; the head moved on by the loads made
    sec
    sbc SprX0
    and #$07F8
    lsr a
    lsr a
    lsr a
    clc
    adc Ring2HeadS
    sta Ring2HeadS
    ; the build's ring
    lda RingTailS
    and #$00FF
    asl a
    asl a
    asl a
    sta SprXe
    lda RingHeadS
    and #$00FF
    asl a
    asl a
    asl a
    tax
    stx SprX0
@n1:
    cpx SprXe
    beq @w1
    cpy #$0000
    beq @w1
    lda f:CellRingS,x
    sta z:$02
    lda f:CellRingS+2,x
    sta z:$04
    lda #64
    sta z:$05
    lda f:CellRingS+4,x
    sta $2116
    sep #$20
    .a8
    lda #$01
    sta $420B
    rep #$20
    .a16
    txa
    clc
    adc #8
    and #$07F8
    tax
    dey
    bra @n1
@w1:
    txa
    sec
    sbc SprX0
    and #$07F8
    lsr a
    lsr a
    lsr a
    clc
    adc RingHeadS
    sta RingHeadS
    pld
    tya                         ; the loads made: the room's counters when the time ran out
    eor #$FFFF
    sec
    adc SprN0
    sta SprMv
    cpy #$0000
    bne @done                   ; time left: every entry that could go went
    lda RingHeadS
    cmp RingTailS
    bne @over
    lda Ring2HeadS
    cmp Ring2TailS
    beq @done
@over:
    lda SprMv                   ; the room: halves moved when the time ran out (fewest +20, most +22)
    cmp f:SprCountS+22
    bcc :+
    sta f:SprCountS+22
:   lda f:SprCountS+20
    beq :+
    cmp SprMv
    bcc :++
:   lda SprMv
    sta f:SprCountS+20
:   jsr SprLate
    lda RingTailS
    sec
    sbc RingHeadS
    and #$00FF
    cmp f:SprCountS+2
    bcc :+
    sta f:SprCountS+2
:   lda f:SprCountS
    inc a
    sta f:SprCountS
@done:
    sep #$20
    .a8
    rts

; The cells left in the rings due by the table shown (their due game frame's low byte at or before SprGS): late.
; Counted: the vertical blank (+16), the cells (+18), the most at once (+24). A 16-bit.
SprLate:
    .a16
    stz SprT
    lda RingHeadS
@l:
    cmp RingTailS
    beq @l2s
    pha
    and #$00FF
    asl a
    asl a
    asl a
    tax
    sep #$20
    .a8
    lda f:CellRingS+3,x
    sec
    sbc SprGS
    beq :+
    bpl @nl
:   rep #$20
    .a16
    inc SprT
@nl:
    rep #$20
    .a16
    pla
    inc a
    bra @l
@l2s:
    lda Ring2HeadS
@l2:
    cmp Ring2TailS
    beq @done
    pha
    and #$00FF
    asl a
    asl a
    asl a
    tax
    sep #$20
    .a8
    lda f:CellRing2S+3,x
    sec
    sbc SprGS
    beq :+
    bpl @nl2
:   rep #$20
    .a16
    inc SprT
    lda f:SprCountS+30          ; the dynamic ring's share (+30)
    inc a
    sta f:SprCountS+30
@nl2:
    rep #$20
    .a16
    pla
    inc a
    bra @l2
@done:
    lda SprT
    beq @out
    clc
    adc f:SprCountS+18
    sta f:SprCountS+18
    lda f:SprCountS+16
    inc a
    sta f:SprCountS+16
    lda SprT
    cmp f:SprCountS+24
    bcc @out
    sta f:SprCountS+24
@out:
    rts

SprB:   .byte 0
SprGS:  .byte 0
SprMv:  .word 0
SprN0:  .word 0
SprX0:  .word 0
SprXe:  .word 0
SprH:   .word 0
SprR:   .word 0
SprHo:  .word 0
SprLb:  .word 0
SprM:   .word 0
SprNPrev: .word 128
SprSkip: .byte 0
SprK:   .byte 0
SprTo:  .byte 0
SprI:   .byte 0
SprPart: .word 0
SprLeft: .word 0
SprTailN: .word 0
SprTailE: .word 0
SprTailC: .word 0
SprTailP: .word 0
SprTailM: .word 0
SprTailW0: .word 0
SprTailW1: .word 0
SprTailD0: .word 0
SprTailD1: .word 0
SprT:   .word 0, 0
SprV:   .word 0
SprW:   .word 0
ObselTab:
    .byte SPR_CUT, $61, $01, $62, $00

; The tile uploads the SA-1 queued (native.inc VUpQueue), in their order, 1 KB at a time (about six lines of DMA)
; while the time allows: in the vertical blank (lines 225-253) with the display on; with it forced blank, until
; line 200 of the next frame. What is left goes at the next vertical blank.
MoveUploads:
    .a8
    .i16
@next:
    lda IR+VUpHead
    cmp IR+VUpTail
    bne :+
    rts
:   jsr VLine
    cmp #225
    bcs @inblank
    lda IR+VInidisp             ; before line 225: only in forced blank, and before line 200
    bmi :+
    rts
:
    rep #$20
    .a16
    lda VNow
    cmp #200
    sep #$20
    .a8
    bcc @move
    rts
@inblank:
    lda IR+VInidisp
    bmi @move
    rep #$20
    .a16
    lda VNow
    cmp #254
    sep #$20
    .a8
    bcc @move
    rts
@move:
    rep #$20
    .a16
    lda IR+VUpHead
    and #$00FF
    asl a
    asl a
    asl a
    tax
    lda IR+VUpQueue+5,x
    cmp #$0400
    bcc :+
    lda #$0400
:   sta UpChunk
    sta $4305
    lda IR+VUpQueue+3,x
    sta $2116
    lda IR+VUpQueue,x
    sta $4302
    sep #$20
    .a8
    lda IR+VUpQueue+2,x
    sta $4304
    lda #$80
    sta $2115
    lda #$01
    sta $4300
    lda #$18
    sta $4301
    lda #$01
    sta $420B
    rep #$21
    .a16
    lda IR+VUpQueue,x           ; the entry moved on by the chunk
    adc UpChunk
    sta IR+VUpQueue,x
    lda UpChunk
    lsr a
    clc
    adc IR+VUpQueue+3,x
    sta IR+VUpQueue+3,x
    lda IR+VUpQueue+5,x
    sec
    sbc UpChunk
    sta IR+VUpQueue+5,x
    sep #$20
    .a8
    beq :+
    jmp @next
:   lda IR+VUpHead              ; the entry done
    inc a
    and #VUpSize-1
    sta IR+VUpHead
    jmp @next

; the V counter (A 16-bit on exit is in VNow; A 8-bit its low byte, the flags from comparing nothing)
VLine:
    .a8
    lda $213F                   ; the counters' latch flip-flops reset
    lda $2137                   ; H and V latched
    lda $213D
    sta VNow
    lda $213D
    and #$01
    sta VNow+1
    rep #$20
    .a16
    lda VNow
    sep #$20
    .a8
    xba
    beq :+                      ; V below 256: the low byte, else 255 (past every line compared)
    lda #$FF
    rts
:   lda VNow
    rts

; Y: a step (0, 2, ...): the V counter into NmiLines, 16 vertical blanks of eight steps (diagnosis: snesbox wram).
VMark:
    .a8
    .i16
    jsr VLine
    rep #$20
    .a16
    sep #$20
    .a8
    lda $213C                   ; and H (latched with V)
    sta HNow
    lda $213C
    and #$01
    sta HNow+1
    rep #$20
    .a16
    lda IR+NmiCount
    and #$000F
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta VMarkAt
    tya
    clc
    adc VMarkAt
    tax
    lda VNow
    sta f:NmiLines,x
    lda HNow
    and #$01FF
    sta f:NmiLines+32,x
    sep #$20
    .a8
    rts
VMarkAt:
    .word 0
HNow:
    .word 0
NmiLines = $7F0000              ; 16 x 64 bytes: V by step (16), then H by step (32 on)

UpChunk:
    .word 0
VNow:
    .word 0

Bit16:
    .word $0001, $0002, $0004, $0008, $0010, $0020, $0040, $0080
    .word $0100, $0200, $0400, $0800, $1000, $2000, $4000, $8000

MapBits:
    .word 0
MapBudget:
    .word 0
MapCnt:
    .word 0
MapColN:
    .word 0
Nib:
    .byte 0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4
Bit8S:
    .byte $01, $02, $04, $08, $10, $20, $40, $80
MapWord:
    .word 0
Zero:
    .byte 0

.segment "VECTORS"
    .word 0, 0                  ; $FFE0
    .word .loword(Sa1Brk)       ; $FFE4 COP (the SA-1's: diagnosis)
    .word .loword(Sa1Brk)       ; $FFE6 BRK
    .word 0                     ; $FFE8
    .word .loword(NmiRom)       ; $FFEA NMI
    .word 0                     ; $FFEC
    .word .loword(IrqRom)       ; $FFEE IRQ
    .word 0, 0, 0, 0            ; $FFF0
    .word .loword(CopRom)       ; $FFF8
    .word 0                     ; $FFFA
    .word .loword(Reset)        ; $FFFC RESET
    .word .loword(Sa1Brk)       ; $FFFE (emulation IRQ and BRK: the S-CPU runs native)
