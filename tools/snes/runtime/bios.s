; bios.s -- the System Card calls the translated game makes (Bios_XXXX for the jump table entry at $XXXX),
; done on the SNES. Each is entered by JSL and keeps or sets the registers and flags its card routine's
; header (syscard/asm) gives, as far as the game reads them. What the prototype does not carry (CD audio,
; ADPCM, the backup memory) answers as an idle drive, a silent ADPCM and an empty backup memory would.

.p816
.smart -
.a8
.i8
.include "iram.inc"

.import ProfEnd, ReadPce, WritePce, Lookup, CopySectors, RingPut, Trap
.export Bios_E009, Bios_E012, Bios_E015, Bios_E018, Bios_E01B, Bios_E02D, Bios_E033, Bios_E03C
.export Bios_E03F, Bios_E042, Bios_E045, Bios_E048, Bios_E04B, Bios_E04E, Bios_E051, Bios_E054
.export Bios_E05A, Bios_E05D, Bios_E063, Bios_E069, Bios_E06C, Bios_E06F, Bios_E0A2, Bios_E0BD

ZP          = $402000           ; the game's zero page, long
AL = ZP+$F8
AH = ZP+$F9
BL = ZP+$FA
BH = ZP+$FB
CL = ZP+$FC
CH = ZP+$FD
DL = ZP+$FE
DH = ZP+$FF
PADNOW      = $402228           ; CardPadNow (5 bytes), CardPadPressed $222D, CardPadBefore $2232
PADPRESSED  = $40222D
PADBEFORE   = $402232
SATADDR     = $402214           ; BiosScreenLo/Hi: the sprite table's VRAM address

S_Y = 1
S_X = 2
S_A = 3
S_P = 7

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

; the caller's A = v, N and Z from it, C set
.macro RESULT v
    lda #v
    sta S_A,s
    lda S_P,s
    and #$7D
.if v = 0
    ora #$03
.else
    ora #$01
.endif
.if v & $80
    ora #$80
.endif
    sta S_P,s
.endmacro

.segment "SA1CODE"

; cd_read: _CL _CH _DL the sector; _DH where: 1 _AL sectors to logical _BX; 2-6 _AL sectors through the MPR
; _DH names, from bank _BL on (four sectors a bank). Others are not carried (a trap).
Bios_E009:
    ENTER
    lda f:DH
    cmp #$01
    bne :+
    jmp @logical
:   cmp #$02
    bcs :+
    jmp @bad
:   cmp #$07
    bcc :+
    jmp @bad
:
    ; through an MPR: each sector to bank _BL + i/4 at (i%4)*2048
    lda f:DL
    sta a:Tmp
    lda f:CH
    sta a:Tmp+1
    lda f:BL
    sta a:Tmp2+1
@bank:
    lda f:AL
    bne :+
    jmp @done
:
    cmp #4
    bcc @part
    lda #4
@part:
    sta a:Tmp2
    lda f:AL
    sec
    sbc a:Tmp2
    sta f:AL
    lda #$00
    jsr CopySectors
    inc a:Tmp2+1
    bra @bank
@logical:
    lda f:DL
    sta a:BlkSrc
    lda f:CH
    sta a:BlkSrc+1
    lda f:BL
    sta a:BlkDst
    lda f:BH
    sta a:BlkDst+1
@sector:
    lda f:AL
    bne :+
    jmp @done
:   dec a
    sta f:AL
    ; the destination within one window: one MVN; else a byte at a time
    rep #$20
    .a16
    lda a:BlkDst
    and #$1FFF
    cmp #$1801
    sep #$20
    .a8
    bcs @bytes
    rep #$20
    .a16
    lda a:BlkDst
    sta a:Tmp
    sep #$20
    .a8
    jsr ResolveDst
    rep #$20
    .a16
    lda a:BlkSrc
    sta a:Tmp
    sep #$20
    .a8
    jsr CopyOne
    bra @nextsector
@bytes:                         ; the sector runs over a window's end: a byte at a time through WritePce
    rep #$30
    .a16
    .i16
    lda a:BlkSrc
    and #$001F
    xba
    asl
    asl
    asl
    sta a:Ptr                   ; the sector's ROM address
    lda a:BlkSrc
    lsr
    lsr
    lsr
    lsr
    lsr
    sep #$20
    .a8
    clc
    adc #$D0
    sta a:Ptr+2
    ldy #$0000
@byte:
    rep #$20
    .a16
    tya
    clc
    adc a:BlkDst
    sta a:Tmp
    sep #$20
    .a8
    lda [dpPtr],y
    phy
    sep #$10
    .i8
    jsr WritePce
    rep #$10
    .i16
    ply
    iny
    cpy #$0800
    bne @byte
    sep #$10
    .i8
    jmp @nextsector
@nextsector:
    rep #$21
    .a16
    inc a:BlkSrc
    lda a:BlkDst
    adc #$0800
    sta a:BlkDst
    sep #$20
    .a8
    jmp @sector
@done:
    RESULT 0
    LEAVE
@bad:
    lda #$13
    jmp Trap

; Ea = the home of logical Tmp (Resolve, without the I/O case)
ResolveDst:
    lda a:Tmp+1
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda a:MmuBank,x
    sta a:Ea+2
    lda a:Tmp+1
    and #$1F
    ora a:MmuHi,x
    sta a:Ea+1
    lda a:Tmp
    sta a:Ea
    rts

; one sector, Tmp, to Ea (by the same MVN stub as the boot's reads); a destination outside BW-RAM and
; the ROM homes is a trap ($14), with the logical destination in TrapWhere
CopyOne:
    lda a:Ea+2
    cmp #$40
    bcs :+
    lda a:BlkDst
    sta a:TrapWhere
    lda a:BlkDst+1
    sta a:TrapWhere+1
    lda a:Ea+2
    sta a:TrapWhere+2
    lda #$14
    jmp Trap
:
    rep #$30
    .a16
    .i16
    lda a:Tmp
    and #$001F
    xba
    asl
    asl
    asl
    tax
    lda a:Tmp
    lsr
    lsr
    lsr
    lsr
    lsr
    sep #$20
    .a8
    clc
    adc #$D0
    sta a:MvnStub+2
    lda a:Ea+2
    sta a:MvnStub+1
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

; cd_play, cd_search, cd_pause, cd_fade, ad_trans, ad_play, ad_cplay, ad_stop, bm_format, bm_delete,
; ex_scrmod: done at once, A 0, Z and C set
Bios_E012:
Bios_E015:
Bios_E018:
Bios_E02D:
Bios_E033:
Bios_E03C:
Bios_E03F:
Bios_E042:
Bios_E048:
Bios_E054:
Bios_E06F:
    ENTER
    RESULT 0
    LEAVE

; cd_stat: the drive not busy
Bios_E01B:
    ENTER
    RESULT 0
    LEAVE

; ad_stat: not busy (X 0), not playing (A 0)
Bios_E045:
    ENTER
    lda #0
    sta S_X,s
    RESULT 0
    LEAVE

; bm_free: _CX free bytes (an empty 2 KB backup memory less its header), A 0
Bios_E04B:
    ENTER
    lda #$F0
    sta f:CL
    lda #$07
    sta f:CH
    RESULT 0
    LEAVE

; bm_read: no such file (A 1)
Bios_E04E:
    ENTER
    RESULT 1
    LEAVE

; bm_write: written (A 0); the prototype keeps no backup memory
Bios_E051:
    ENTER
    RESULT 0
    LEAVE

; ex_getver: X 3, Y 0 (3.00), N and Z from Y
Bios_E05A:
    ENTER
    lda #3
    sta S_X,s
    lda #0
    sta S_Y,s
    lda S_P,s
    and #$7D
    ora #$02
    sta S_P,s
    LEAVE

; ex_setvec: A which (1 the VDC's interrupt), X and Y the address: its translated address, by the bank
; mapped at it now, kept for the frame interrupt. Flags as they were, A and Y kept.
Bios_E05D:
    ENTER
    lda S_X,s
    sta a:Tmp
    lda S_Y,s
    sta a:Tmp+1
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda a:Mpr,x
    jsr Lookup
    bcs @none
    lda S_A,s
    dec a
    cmp #3
    bcs @none
    sta a:Tmp2
    asl a
    adc a:Tmp2
    tax
    lda a:JmpTarget
    sta a:IrqVec,x
    lda a:JmpTarget+1
    sta a:IrqVec+1,x
    lda a:JmpTarget+2
    sta a:IrqVec+2,x
@none:
    LEAVE

; ex_joysns: pad 1 from the SNES pad, in the card's bytes: now (active high: I, II, select, run, up, right,
; down, left from bit 0), before, newly pressed. Exit: Y 5, Z 1, N 0, C 1.
Bios_E063:
    ENTER
    lda f:PADNOW
    sta f:PADBEFORE
    lda #0
    sta a:Tmp
    lda a:PadNow+1              ; B Y select start up down left right
    bit #$80
    beq :+
    lda a:Tmp
    ora #$01                    ; B: I
    sta a:Tmp
:   lda a:PadNow+1
    bit #$40
    beq :+
    lda a:Tmp
    ora #$02                    ; Y: II
    sta a:Tmp
:   lda a:PadNow+1
    bit #$20
    beq :+
    lda a:Tmp
    ora #$04                    ; select
    sta a:Tmp
:   lda a:PadNow+1
    bit #$10
    beq :+
    lda a:Tmp
    ora #$08                    ; start: run
    sta a:Tmp
:   lda a:PadNow+1
    bit #$08
    beq :+
    lda a:Tmp
    ora #$10                    ; up
    sta a:Tmp
:   lda a:PadNow+1
    bit #$01
    beq :+
    lda a:Tmp
    ora #$20                    ; right
    sta a:Tmp
:   lda a:PadNow+1
    bit #$04
    beq :+
    lda a:Tmp
    ora #$40                    ; down
    sta a:Tmp
:   lda a:PadNow+1
    bit #$02
    beq :+
    lda a:Tmp
    ora #$80                    ; left
    sta a:Tmp
:   lda a:Tmp
    sta f:PADNOW
    lda f:PADBEFORE
    eor #$FF
    and a:Tmp
    sta f:PADPRESSED
    lda #5
    sta S_Y,s
    lda S_P,s
    and #$7D
    ora #$03
    sta S_P,s
    LEAVE

; ex_scrsiz: the map size A (0-7) into MWR bits 4-6
Bios_E069:
    ENTER
    lda S_A,s
    and #$07
    asl a
    asl a
    asl a
    asl a
    sta a:Tmp
    lda a:VdcReg+2*9
    and #$8F
    ora a:Tmp
    jsr SetMwr
    LEAVE

; ex_dotmod: A's bits outside the map size into MWR
Bios_E06C:
    ENTER
    lda S_A,s
    and #$8F
    sta a:Tmp
    lda a:VdcReg+2*9
    and #$70
    ora a:Tmp
    jsr SetMwr
    LEAVE

SetMwr:
    sta a:VdcReg+2*9
    sta a:EvBuf+2
    lda a:VdcReg+2*9+1
    sta a:EvBuf+3
    lda #$09
    sta a:EvBuf+1
    lda #$01
    sta a:EvBuf
    lda #4
    sta a:EvLen
    jmp RingPut

; ex_satclr: the 256 words of the sprite table at BiosScreenLo/Hi cleared
Bios_E0A2:
    ENTER
    lda f:SATADDR
    sta a:Tmp
    lda f:SATADDR+1
    sta a:Tmp+1
    ldx #0
@w:
    stz a:EvBuf
    lda a:Tmp
    sta a:EvBuf+1
    lda a:Tmp+1
    sta a:EvBuf+2
    stz a:EvBuf+3
    stz a:EvBuf+4
    lda #5
    sta a:EvLen
    phx
    jsr RingPut
    plx
    rep #$20
    .a16
    inc a:Tmp
    sep #$20
    .a8
    inx
    bne @w
    LEAVE

; ma_mul8u: _CX = _AL * _BL
Bios_E0BD:
    ENTER
    lda f:AL
    sta a:Tmp
    stz a:Tmp+1
    lda f:BL
    sta a:Tmp2
    rep #$20
    .a16
    stz a:Ea
    ldx #8
@m:
    lsr a:Tmp2
    bcc :+
    lda a:Ea
    clc
    adc a:Tmp
    sta a:Ea
:   asl a:Tmp
    dex
    bne @m
    sep #$20
    .a8
    lda a:Ea
    sta f:CL
    lda a:Ea+1
    sta f:CH
    LEAVE
