; flagtest.s -- a test cart for the native SoundCommand's C and V (sa1/soundcall.s, run here on the S-CPU:
; the same 65816 code). It plays a schedule tools/snes/sound/test/flagcheck.py makes (flagsched.inc):
; sound commands through SndCommand, pause on and off, a tick each frame through SndFrameTick, and logs
; each command's C (bit 0) and V (bit 1) at $7F:0000 on. flagcheck.py compares the log with the flags the
; decomp's own SoundCommand returns for the same schedule (ref/psgref).

.p816
.smart

.include "mailbox.inc"
.import SpcUpload, SoundInit, SoundService, VoiceInit
.import SndCommand, SndFrameTick, SndAdpcmLoad, SndModelInit
.import __SPCIMG_LOAD__, __VOICES_LOAD__
.export SndTables

LOG = $7F0000

.segment "TESTBSS"
Frame:  .res 2
Sched:  .res 2
Nmi:    .res 1
Pause:  .res 1
LogAt:  .res 2

.segment "CODE"
.a8
.i16
Reset:
    sei
    clc
    xce
    rep #$38
    ldx #$1FFF
    txs
    lda #$0000
    tcd
    sep #$20
    pha
    plb
    lda #$80
    sta $2100
    stz $4200
    ldx #0
:   stz $0200,x                 ; the model, the mailbox and the test's work RAM
    inx
    cpx #$0300
    bne :-
    lda #^__SPCIMG_LOAD__
    ldx #.loword(__SPCIMG_LOAD__)
    ldy #$8000
    jsr SpcUpload
    jsr SoundInit
    lda #^__VOICES_LOAD__
    ldx #.loword(__VOICES_LOAD__)
    ldy #$8000
    jsr VoiceInit
    jsr SndModelInit
    lda #$0A                    ; stage 1's image for Richter, first set
    jsr SndAdpcmLoad
    rep #$20
    stz Frame
    stz Sched
    stz LogAt
    sep #$20
    stz Pause
    lda #$80
    sta $4200
@frame:
    stz Nmi
:   lda Nmi
    beq :-
    jsr Run
    lda Pause
    jsr SndFrameTick
    jsr SoundService
    rep #$20
    inc Frame
    sep #$20
    bra @frame

; Run: this frame's entries: kind 0 a command (its C and V logged), 1 the pause bit.
Run:
    ldx Sched
@more:
    rep #$20
    lda f:FLAGSCHED,x
    cmp Frame
    sep #$20
    bne @done
    lda f:FLAGSCHED+2,x
    bne @pause
    lda f:FLAGSCHED+3,x
    phx
    jsr SndCommand
    php
    sep #$20
    pla
    and #$41                    ; V, C
    bit #$40
    beq :+
    ora #$02
:   and #$03
    ldx LogAt
    sta f:LOG,x
    lda $0241                   ; and the model after it (SND_MODEL $0280: on, commands, priorities, lefts)
    sta f:LOG+1,x
    lda $0242
    sta f:LOG+2,x
    lda $0243
    sta f:LOG+3,x
    lda $0244
    sta f:LOG+4,x
    lda $0245
    sta f:LOG+5,x
    lda $0248
    sta f:LOG+6,x
    lda $024A
    sta f:LOG+7,x
    rep #$20
    txa
    clc
    adc #8
    tax
    sep #$20
    stx LogAt
    plx
    jmp @next
@pause:
    lda f:FLAGSCHED+3,x
    sta Pause
@next:
    inx
    inx
    inx
    inx
    stx Sched
    jmp @more
@done:
    rts

NmiHandler:
    php
    sep #$20
    pha
    lda #1
    sta f:Nmi
    lda f:$004210
    pla
    plp
    rti

IrqHandler:
    rti

FLAGSCHED:
    .include "flagsched.inc"
    .word $FFFF

.segment "HEADER"
    .byte "RONDO SOUND FLAGS    "
    .byte $20, $00, $08, $00, $00, $33, $00
    .word $FFFF, $0000
.segment "VECTORS"
    .word 0, 0, 0, 0, 0, .loword(NmiHandler), 0, .loword(IrqHandler)
    .word 0, 0, 0, 0, 0, 0, .loword(Reset), 0

.segment "SPCIMG"
    .incbin "spc.img", 0, $8000
.segment "SPCIMG2"
    .incbin "spc.img", $8000
.segment "VOICES"
    .incbin "voices-test.bin", 0, $8000
.segment "VOICES2"
    .incbin "voices-test.bin", $8000, $8000
.segment "VOICES3"
    .incbin "voices-test.bin", $10000, $8000
.segment "VOICES4"
    .incbin "voices-test.bin", $18000
.segment "SNDTAB"
SndTables:
    .incbin "soundcall.bin"
