; main.s -- the sound test cart: a plain LoROM cart, no SA-1, that uploads the native SPC700 driver and plays
; a schedule of the game's sound effects and music through the mailbox, as the SA-1's game would post
; them, and one CD track on the MSU-1. The schedule is SCHEDULE below; tools/snes/sound/check.py runs the
; same schedule through the decompilation's own driver (psgref) and compares.

.p816
.smart

.include "mailbox.inc"
.import SpcUpload, SoundInit, SoundService, VoiceInit
.import __SPCIMG_LOAD__, __VOICES_LOAD__

MB_TEST_PAUSE = $7F             ; a test-only entry: the pause bit the ticks carry

.segment "TESTBSS"
Frame:  .res 2
Sched:  .res 2
Nmi:    .res 1
PauseBit: .res 1
PushKind: .res 1
PushValue: .res 1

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
    sta $2100                   ; forced blank: no picture
    stz $4200
    ldx #0
:   stz $0300,x                 ; the mailbox and the test's work RAM
    inx
    cpx #$0100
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
    rep #$20
    stz Frame
    stz Sched
    sep #$20
    lda #$80
    sta $4200                   ; NMI on
@frame:
    stz Nmi
:   lda Nmi
    beq :-
    jsr Post                    ; the frame's requests, then its tick
    jsr SoundService
    rep #$20
    inc Frame
    sep #$20
    bra @frame

; Post: the schedule's entries for this frame, then a tick.
Post:
    ldx Sched
@more:
    rep #$20
    lda f:SCHEDULE,x
    cmp Frame
    sep #$20
    bne @tick
    lda f:SCHEDULE+2,x
    cmp #MB_TEST_PAUSE
    bne :+
    lda f:SCHEDULE+3,x          ; the test's pause bit, for the ticks that follow
    sta PauseBit
    bra :++
:   xba
    lda f:SCHEDULE+3,x
    jsr Push
:
    inx
    inx
    inx
    inx
    stx Sched
    bra @more
@tick:
    lda #MB_TICK
    xba
    lda PauseBit                ; the game's zPaused bit 0, as the test sets it
    ; fall into Push

; Push: B the kind, A the value: an entry at MbHead, as the SA-1's side does it.
Push:
    sta PushValue
    xba
    sta PushKind
    rep #$20
    lda MbHead
    and #$003F
    asl a
    tay
    sep #$20
    lda PushKind
    sta MbRing,y
    lda PushValue
    sta MbRing+1,y
    lda MbHead
    inc a
    and #MB_ENTRIES - 1
    sta MbHead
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

.ifdef COVER
.include "cover.inc"            ; every effect and piece of music (cover.py)
.else
SCHEDULE:
    .word 10
    .byte MB_MSU_LOOP, $08      ; stage 1's track (StageTrack[0] = 7: MSU-1 track 8), repeating
    .word 12
    .byte MB_VOICE_SET, $80     ; stage 1's voices for Richter (image $0A, first set: the test file's context 0), new
    .word 20
    .byte MB_SOUND, $01         ; a tone effect
    .word 120
    .byte MB_SOUND, $09         ; noise
    .word 360
    .byte MB_SOUND, $1D         ; high notes (periods under 28)
    .word 440
    .byte MB_SOUND, $3D         ; a paired effect: noise on one, a tone on the other
    .word 600
    .byte MB_SOUND, $73         ; an in-game voice over the CD track: $73, 5.8 s, streamed on voice 6
    .word 600
    .byte MB_VOICE_PLAY, $73    ; (the SA-1's model posts it: the driver passes the voice on)
    .word 960
    .byte MB_SOUND, $17
    .word 1000
    .byte MB_TEST_PAUSE, 1      ; paused in the middle of $17: the PSG silenced, effect $53
    .word 1030
    .byte MB_TEST_PAUSE, 0      ; and on again: channels 4 and 5 given back
    .word 1080
    .byte MB_SOUND, $5D         ; PSG music, six channels
    .word 1440
    .byte MB_SOUND, $FE         ; the music's fade
    .word 1620
    .byte MB_MSU_FADE, 75       ; the music faded, 2.5 s (150 frames / 2)
    .word 1780
    .byte MB_LINE_OPEN, 103     ; a scene's voice line opened ahead (record 3: MSU-1 track 103)
    .word 1820
    .byte MB_LINE_PLAY, 103     ; and started
    .word $FFFF
.endif

.segment "HEADER"
    .byte "RONDO SOUND TEST     "   ; $FFC0 title
    .byte $20                       ; LoROM
    .byte $00                       ; ROM only
    .byte $08                       ; 256 KB
    .byte $00, $00, $33, $00
    .word $FFFF, $0000
.segment "VECTORS"
    .word 0, 0, 0, 0, 0, .loword(NmiHandler), 0, .loword(IrqHandler)      ; native: -, -, COP, BRK, ABORT, NMI, -, IRQ
    .word 0, 0, 0, 0, 0, 0, .loword(Reset), 0                   ; emulation: ..., RESET, IRQ/BRK

.segment "SPCIMG"
    .incbin "spc.img", 0, $8000
.segment "SPCIMG2"
    .incbin "spc.img", $8000
; the voices for the test's image only (voices.py --only 0A:0:0), 32 KB a bank
.segment "VOICES"
    .incbin "voices-test.bin", 0, $8000
.segment "VOICES2"
    .incbin "voices-test.bin", $8000, $8000
.segment "VOICES3"
    .incbin "voices-test.bin", $10000, $8000
.segment "VOICES4"
    .incbin "voices-test.bin", $18000
