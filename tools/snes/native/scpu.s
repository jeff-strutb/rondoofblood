; scpu.s -- the S-CPU: the cart's start, and in each vertical blank the PPU's part of the frame the SA-1 drew:
; it moves the SA-1's buffers (CGRAM, OAM, the tilemap rows that changed, the tile uploads it queued) with DMA,
; sets the registers it left (native.inc), reads the pad, and gives the SA-1 its frame interrupt.
;
; The S-CPU runs from work RAM ($00:0200) so its loop does not hold the SA-1 off the ROM.

.p816
.smart -
.include "native.inc"

.import Sa1Reset, Sa1Irq, Sa1Nmi, Sa1Brk
.import RasterVblank                      ; raster.s (the raster effects' HDMA)
.import SpcUpload, SoundInit, VoiceInit, SoundService   ; sndscpu.s (the sound: SOUND.md)
.import SPC_IMAGE                         ; ncart.py (layout.py): the SPC700's RAM image (build/snes/sound/spc.img)
.import __SOUNDCODE_LOAD__, __SOUNDCODE_RUN__, __SOUNDCODE_SIZE__
.import __SCPU_LOAD__, __SCPU_RUN__, __SCPU_SIZE__

IR      = $3000                 ; I-RAM as the S-CPU sees it: IR+TrapCode etc.
SPLIT   = 160                   ; sprites.s's: window B from this picture row (the V counter's line) down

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
    lda #$62                    ; OBSEL: size 3 (16 x 16 and 32 x 32), names at word $4000
    sta $2101
    stz $212C
    stz $2133
    lda #$80
    sta IR+VInidisp
    rep #$20                    ; no cell uploads yet (sprites.s)
    .a16
    lda #$0000
    sta f:CellUpCount
    sta f:CellUpDone
    sta f:SkipCount
    sta f:LateCount
    sta f:CellWaitCount
    sep #$20
    .a8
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
    lda #SPLIT                  ; the line interrupt at the windows' switch (sprites.s SPLIT)
    sta $4209
    stz $420A
    lda #$A1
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
    lda #$62                    ; the objects' window A ($4000) from the top (the line interrupt: B)
    sta $2101
    lda IR+OamSeq               ; the last table finished before this vertical blank (CellWaitCount)
    sta NmiSeq0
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
    jsr OamPart                 ; a finished sprite table whose cells are up: its OAM and colours first
.ifdef DIAG
    ldy #0
    jsr OamLog
.endif
.ifdef DIAG
    ldy #2
    jsr VMark                   ; diagnosis: the line here
.endif
    lda IR+FrameReady
    beq @regs
    stz IR+FrameReady
    lda IR+VCgDirty
    beq :+
    stz IR+VCgDirty
    stz $2121
    ldx #$2200                  ; the background colours from the SA-1's buffer in BW-RAM (the sprites' go with
    stx $4300                   ; their table: OamPart)
    ldx #.loword(CgBuf)
    stx $4302
    lda #^CgBuf
    sta $4304
    ldx #$0100
    stx $4305
    lda #$01
    sta $420B
:   jsr MoveMap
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
    jsr MoveCells
.ifdef DIAG
    ldy #8
    jsr VMark                   ; diagnosis: the line here
.endif
    jsr OamPart                 ; or once this vertical blank's cells have gone up
    lda OamLast
    cmp #4
    bne :+
    lda NmiSeq0                 ; diagnosis: a table finished before this vertical blank, not shown: its cells not up
    sec
    sbc OamSeqShown
    beq :+
    bmi :+
    rep #$20
    .a16
    lda f:CellWaitCount
    inc a
    sta f:CellWaitCount
    sep #$20
    .a8
:
.ifdef DIAG
    ldy #1
    jsr OamLog
.endif
.ifdef DIAG
    ldy #10
    jsr VMark                   ; diagnosis: the line here
.endif
    jsr MoveUploads
.ifdef DIAG
    ldy #12
    jsr VMark                   ; diagnosis: the line here
.endif

@pad:
    lda $4212
    and #$01
    bne @pad
    ldx $4218
    stx IR+PadNow
    lda IR+SaReady
    beq :+
    lda #$80
    sta $2200                   ; the SA-1's frame interrupt
:   lda #$01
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

; BG1's tilemap: the S-CPU moves the changed part either by groups of four rows (VMapDirty, 16 bits: each group two
; 256-byte blocks, its left screen's and its right's, from MapBuf in the SNES's layout; at most six a vertical
; blank) or by columns (VMapCols, 64 bits: each column 2 x 64 bytes from MapCol with VRAM stepping 32 words; at most
; sixteen a vertical blank), whichever moves fewer bytes: a scroll across changes columns, a scroll down rows. Every
; change is marked in both, so when one set is done the other is cleared with it.
MoveMap:
    .a8
    .i16
    ldx #$0000                  ; the marks counted: columns x 128 bytes against groups x 512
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

; The sprite cells' transfers the SA-1 readied (native.inc CellUpList: source, VRAM word, bytes; sprites.s QueueCell):
; each one's registers loaded and its DMA started, in order, in the vertical blank (or forced blank) as time allows,
; the line checked once for each pair. With a sprite table waiting for its cells, room is left for its OAM.
MoveCells:
    .a8
    .i16
.ifdef DIAG
    jsr VLine                   ; diagnosis: the line the cells start at and how many go, by vertical blank (CellLog)
    pha
    rep #$20
    .a16
    lda IR+NmiCount
    and #$003F
    asl a
    tax
    sep #$20
    .a8
    pla
    sta f:CellLog,x
    lda #$00
    sta f:CellLog+1,x
    sta f:CellLog+$80,x
    sta f:CellLog+$81,x
    stx CellLogAt
.endif
    lda #$80
    sta $2115
    lda #$01
    sta $4300
    lda #$18
    sta $4301
    lda #254                    ; the last line to start a pair on: with a table waiting, room left for its OAM
    sta CellEnd
    lda IR+OamSeq
    cmp OamSeqShown
    beq @pair
    lda #OAM_LINE - 4           ; a pair takes up to about two lines
    sta CellEnd
@pair:
.ifdef DIAG
    ldx CellLogAt
    lda f:CellLog+$80,x         ; diagnosis: the pairs looked at
    inc a
    sta f:CellLog+$80,x
.endif
    rep #$20
    .a16
    lda f:CellUpDone
    cmp f:CellUpCount
    bne :+
    sep #$20
    .a8
.ifdef DIAG
    lda #1
    ldx CellLogAt
    sta f:CellLog+$81,x
.endif
    rts
:   sep #$20
    .a8
    lda IR+VInidisp             ; forced blank: any line
    bmi @go
    jsr VLine
    cmp #225
    bcs :+
.ifdef DIAG
    pha
    lda #2
    ldx CellLogAt
    sta f:CellLog+$81,x
    pla
.endif
    rts
:   cmp CellEnd
    bcc @go
.ifdef DIAG
    lda #3
    ldx CellLogAt
    sta f:CellLog+$81,x
.endif
    rts
@go:
    ldy #$0002                  ; two transfers (a cell)
@one:
    rep #$20
    .a16
    lda f:CellUpDone
    and #$007F
    asl a
    asl a
    asl a
    tax
    lda f:CellUpList,x
    sta $4302
    lda f:CellUpList+4,x
    sta $2116
    lda f:CellUpList+6,x
    sta $4305
    sep #$20
    .a8
    lda f:CellUpList+2,x
    sta $4304
    lda #$01
    sta $420B
    rep #$20
    .a16
    lda f:CellUpDone
    inc a
    sta f:CellUpDone
    sep #$20
    .a8
.ifdef DIAG
    ldx CellLogAt
    lda f:CellLog+1,x
    inc a
    sta f:CellLog+1,x
.endif
    dey
    bne @one
    jmp @pair

CellEnd:
    .word 0
CellLogAt:
    .word 0
CellLog = $7F1000               ; 64 x 2, by vertical blank: the line MoveCells starts at, the cells it moves

; The sprite table the SA-1 finished last (OamSeq), once the cell uploads it needs are done (CellUpDone at or past its
; PendMark) and while the vertical blank leaves room (or the display is forced blank): its OAM and its 256 sprite
; colours (CGRAM $80 on), from its buffer; then it is the one shown (ShownSpr, OamShownBuf). A table superseded
; before it went up is never shown; the newer one's mark covers its cells.
OAM_LINE = 256                  ; it starts before this line: 800 bytes of DMA and the setup, under five lines, so done
                                ; before line 261 ends (the PPU reads OAM again from line 0)
OamPart:
    .a8
    .i16
    lda IR+OamSeq
    cmp OamSeqShown
    bne :+
    inc OamWhy
    lda #1
    sta OamLast
    rts
:   sta OamSeqNow
    jsr VLine
    ldx IR+VInidisp-1           ; forced blank: any line
    bmi @time
    cmp #225
    bcs :+
    inc OamWhy+1
    lda #2
    sta OamLast
    rts
:   rep #$20
    .a16
    lda VNow
    cmp #OAM_LINE
    sep #$20
    .a8
    bcc @time
    inc OamWhy+2
    lda #3
    sta OamLast
    rts
@time:
    lda OamSeqNow
    and #$01
    sta OamB
    rep #$20
    .a16
    and #$00FF
    asl a
    tax
    lda f:CellUpDone
    sec
    sbc f:PendMark,x
    bpl :+
    sep #$20
    .a8
    inc OamWhy+3
    lda #4
    sta OamLast
    rts                         ; its cells not all up yet
:   .a16
    stz $2102
    lda f:OamSrc,x              ; OAM: its buffer to $2104
    sta $4302
    ldx #$0400
    stx $4300
    lda #$0220
    sta $4305
    sep #$20
    .a8
    lda #^OamBuf
    sta $4304
    lda #$01
    sta $420B
    rep #$20                    ; the sprite colours, when their version is not what CGRAM holds
    .a16
    lda OamB
    and #$00FF
    tax
    sep #$20
    .a8
    lda f:TableCgVer,x
    cmp PpuCgVer
    beq @cgsame
    sta PpuCgVer
    lda #$80                    ; CGRAM $80 on
    sta $2121
    ldx #$2200
    stx $4300
    rep #$20
    .a16
    lda OamB
    and #$00FF
    asl a
    tax
    lda f:CgSrc,x
    sta $4302
    lda #$0100
    sta $4305
    sep #$20
    .a8
    lda #^SprCg
    sta $4304
    lda #$01
    sta $420B
@cgsame:
    lda #5
    sta OamLast
    lda OamSeqNow               ; diagnosis: tables never shown (a newer one finished first), counted
    sec
    sbc OamSeqShown
    dec a
    rep #$21
    .a16
    and #$00FF
    adc f:SkipCount
    sta f:SkipCount
    sep #$20
    .a8
    lda OamSeqNow
    sta OamSeqShown
    rep #$20                    ; the table shown: its frame and buffer (the SA-1 keeps the slots it uses: sprites.s
    .a16                        ; SatOpen)
    sep #$20
    .a8
    rep #$20
    .a16
    lda OamB
    and #$00FF
    tax
    sep #$20
    .a8
    lda f:PendSpr,x
    sta IR+ShownSpr
    lda OamB
    sta IR+OamShownBuf
    rep #$20                    ; diagnosis: when it went up, by its frame
    .a16
    lda f:PendSpr,x
    and #$003F
    asl a
    tax
    lda IR+NmiCount
    sta f:$421600,x
    txa                         ; diagnosis: tables shown more than one vertical blank after they were handed over
    asl a                       ; (VTabLog: 4 bytes a table, by SprFrame AND 63)
    tax
    lda IR+NmiCount
    sec
    sbc f:$421502,x
    cmp #$0002
    bcc :+
    lda f:LateCount
    inc a
    sta f:LateCount
:   sep #$20
    .a8
    rts

OamWhy:
    .byte 0, 0, 0, 0
OamLast:
    .byte 0                     ; diagnosis: how OamPart last ended (1 nothing new, 2 not in a blank, 3 late, 4 its cells
                                ; not up, 5 shown)
OamSeqNow:
    .byte 0
OamSeqShown:
    .byte 0
OamB:
    .byte 0
PpuCgVer:
    .byte $FF                   ; the sprite colours' version CGRAM holds ($FF: none yet)
SkipCount = $7F1200             ; diagnosis (16-bit): tables never shown
CellWaitCount = $7F1204         ; (16-bit) vertical blanks ending with a table finished before them waiting for its
                                ; cells (one finished during the vertical blank is not counted)
LateCount = $7F1202             ; diagnosis (16-bit): tables shown a vertical blank or more late
OamSrc:
    .word .loword(OamBuf), .loword(OamBuf2)
CgSrc:
    .word .loword(SprCg), .loword(SprCg) + $100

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

; Y: 0 or 1: OamPart's ending, OamSeq and OamSeqShown into OamLogs (4 bytes a vertical blank, 64; diagnosis).
OamLog:
    .a8
    .i16
    rep #$20
    .a16
    lda IR+NmiCount
    and #$003F
    asl a
    asl a
    tax
    sep #$20
    .a8
    cpy #0
    bne :+
    lda IR+OamSeq
    sta f:OamLogs,x
    lda OamLast
    sta f:OamLogs+1,x
    rts
:   lda OamLast
    sta f:OamLogs+2,x
    lda OamSeqShown
    sta f:OamLogs+3,x
    rts
OamLogs = $7F1300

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
