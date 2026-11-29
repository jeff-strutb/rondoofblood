; sound.s -- the S-CPU's side of the sound: the SPC700 driver's upload, the mailbox, the MSU-1.
;
; The S-CPU alone reaches the SPC700's ports ($2140-$2143) and the MSU-1 ($2000-$2007). The SA-1's game
; leaves its requests in the mailbox (mailbox.inc); SoundService, once a frame, passes the sound commands
; and frame ticks to the SPC700 driver and does the CD audio on the MSU-1. docs/rondo/snes/SOUND.md.
;
;   SpcUpload     A:X the image's 24-bit address (A the bank, X the address; 16-bit X), Y the address a
;                 bank's data starts at ($8000 LoROM, $0000 for 64 KB banks). The driver's image
;                 (build/snes/sound/spc.img) goes in through the SPC700's IPL and starts. Display off or
;                 not, it takes about a second; interrupts may stay on.
;   SoundInit     after SpcUpload: the mailbox emptied, the MSU-1 looked for.
;   SoundService  once a frame, with the frame's other work: the mailbox drained.
;
; All three: DB $00 (the S-CPU's registers and the mailbox in bank $00), any M and X on entry, kept.

.p816
.smart

.include "mailbox.inc"

.export SpcUpload, SoundInit, SoundService

APUIO0 = $2140
APUIO1 = $2141
APUIO2 = $2142
APUIO3 = $2143
MSU_STATUS = $2000
MSU_ID = $2002
MSU_TRACK = $2004
MSU_VOLUME = $2006
MSU_CONTROL = $2007
STREAM_TRACK = 100              ; a voice line's MSU-1 track: 100 + its record
CD_VOLUME = 128                 ; the CD's level: SOUND.md, "Levels"
SPC_WAIT = 4000                 ; tries before the SPC700 is given up on for one item (about 20 ms)

.segment "SNDBSS"
SpcCount:   .res 1              ; the count of items sent to the driver
SpcOk:      .res 1              ; the driver answered at its start
MsuOk:      .res 1
SrcBank:    .res 1
SrcStart:   .res 2
Left:       .res 2
Index:      .res 1
FadeVol:    .res 2              ; 8.8: the MSU-1's volume while a fade runs
FadeBy:     .res 2              ; 8.8 a frame
CdTrack:    .res 1              ; the game's track open on the MSU-1, $FF none
CdPlaying:  .res 1
AudioFrames: .res 2
StatusNow:  .res 1
FadeArg:    .res 1

.segment "SOUNDCODE"

; ------------------------------------------------------------------------------------------- upload
; NextByte: A the image's next byte; the source moves on, into the next bank past its end.
.a8
.i16
NextByte:
    phb
    lda SrcBank
    pha
    plb
    lda a:$0000,x
    plb
    inx
    bne :+
    pha
    inc SrcBank
    ldx SrcStart
    pla
:   rts

SpcUpload:
    php
    sep #$20
    rep #$10
    sta SrcBank
    sty SrcStart
    stz SpcOk
    ; the IPL's ready: $AA $BB
:   lda APUIO0
    cmp #$AA
    bne :-
:   lda APUIO1
    cmp #$BB
    bne :-
    lda #$CC                    ; the first block's kick
    sta Index
@block:
    jsr NextByte                ; the block's address and length
    sta APUIO2
    jsr NextByte
    sta APUIO3
    jsr NextByte
    sta Left
    jsr NextByte
    sta Left+1
    phx
    ldx Left
    beq @start                  ; length 0: the end, and the address to start at
    plx
    lda #1
    sta APUIO1
    lda Index
    sta APUIO0
:   cmp APUIO0
    bne :-
    stz Index
@byte:
    jsr NextByte
    sta APUIO1
    lda Index
    sta APUIO0
:   cmp APUIO0
    bne :-
    inc Index
    rep #$20
    dec Left
    sep #$20                    ; (Z still the count's)
    bne @byte
    lda Index                   ; the next block's kick: the last index plus two, never 0
    inc a
    bne :+
    inc a
:   sta Index
    bra @block
@start:
    plx
    stz APUIO1                  ; 0: jump to the address in ports 2 and 3
    lda Index
    sta APUIO0
:   cmp APUIO0
    bne :-
    ldx #0                      ; the driver's ready mark
:   lda APUIO3
    cmp #$A5
    beq :+
    dex
    bne :-
    bra @done
:   lda #1
    sta SpcOk
    stz SpcCount
@done:
    plp
    rts

; ------------------------------------------------------------------------------------------- init
SoundInit:
    php
    sep #$20
    rep #$10
    lda #0
    sta f:MbHead
    sta f:MbTail
    sta f:MbVoice
    sta f:MbDataOwner
    lda #$FF
    sta f:MbCdTrack
    sta CdTrack
    stz CdPlaying
    stz FadeBy
    stz FadeBy+1
    stz MsuOk
    lda MSU_ID                  ; "S-MSU1"
    cmp #'S'
    bne :+
    lda MSU_ID+1
    cmp #'-'
    bne :+
    lda MSU_ID+2
    cmp #'M'
    bne :+
    lda #1
    sta MsuOk
    stz MSU_CONTROL
:   jsr Status
    plp
    rts

; ------------------------------------------------------------------------------------------- service
SoundService:
    php
    sep #$20
    rep #$10
    jsr FadeFrame
@next:
    lda f:MbTail
    cmp f:MbHead
    beq @done
    rep #$20
    and #$000F
    asl a
    tax
    sep #$20
    lda f:MbRing,x              ; kind
    xba
    lda f:MbRing+1,x            ; value
    xba
    cmp #MB_SOUND
    bne :+
    xba
    jsr SpcCommand
    bra @taken
:   cmp #MB_TICK
    bne :+
    xba
    jsr SpcTick
    bra @taken
:   xba
    jsr CdRequest               ; A the value, B the kind
@taken:
    lda f:MbTail
    inc a
    and #MB_ENTRIES - 1
    sta f:MbTail
    bra @next
@done:
    jsr Status
    plp
    rts

; Status: MbStatus, and the frames the MSU-1's audio has played.
Status:
    lda CdPlaying
    beq @flags
    lda MSU_STATUS              ; a track played once ends by itself
    and #$10
    bne :+
    stz CdPlaying
    bra @flags
:   rep #$20
    inc AudioFrames
    lda AudioFrames
    sta f:MbAudioFrames
    sep #$20
@flags:
    stz StatusNow
    lda MsuOk
    beq :+
    lda #MBS_MSU
    tsb StatusNow
:   lda CdPlaying
    beq :+
    lda #MBS_CD
    tsb StatusNow
:   lda SpcOk
    beq :+
    lda #MBS_SPC
    tsb StatusNow
:   ldx FadeBy
    beq :+
    lda #MBS_FADING
    tsb StatusNow
:   lda StatusNow
    sta f:MbStatus
    rts

; ------------------------------------------------------------------------------------------- SPC700
; SpcSend: A the command, X the flags. Waits for the driver to take it. A the driver's answer.
SpcSend:
    sta APUIO1
    txa
    sta APUIO2
    lda SpcCount
    inc a
    bne :+
    inc a
:   sta SpcCount
    sta APUIO0
    ldx #SPC_WAIT
:   cmp APUIO0
    beq :+
    dex
    bne :-
    stz SpcOk                   ; no answer: the driver is not running
    lda #0
    rts
:   lda APUIO1
    rts

; SpcCommand: A a sound command. An ADPCM voice the driver passes back is kept for the voice side.
SpcCommand:
    ldx SpcOk
    beq :+
    pha
    ldx #0
    jsr SpcSend
    cmp #1
    bne :++
    pla
    sta f:MbVoice               ; the voice side (pending: SOUND.md) takes it from here
:   rts
:   pla
    rts

; SpcTick: A the pause bit.
SpcTick:
    ldx SpcOk
    beq :+
    and #$01
    ora #$80
    tax
    lda #0
    jsr SpcSend
:   rts

; ------------------------------------------------------------------------------------------- MSU-1
; CdRequest: A the value, B the kind.
CdRequest:
    ldx MsuOk
    bne :+
    rts
:   xba
    cmp #MB_CDSEEK
    bne :+
    xba
    jmp CdOpen
:   cmp #MB_CDONCE
    bne :+
    xba
    jsr CdOpen
    lda #$01
    jmp CdPlay
:   cmp #MB_CDREPEAT
    bne :+
    xba
    jsr CdOpen
    lda #$03
    jmp CdPlay
:   cmp #MB_CDFADE
    bne :+
    xba
    jmp CdFade
:   cmp #MB_CDSTOP
    beq @stop
    cmp #MB_STREAMSEEK
    bne :+
    xba
    jmp StreamOpen
:   cmp #MB_STREAM
    bne @notstream
    xba
    jsr StreamOpen
    lda #$01
    jsr CdPlay
    lda CdPlaying
    beq @played
    lda #2
    sta CdPlaying               ; 2: a voice line plays
@played:
    rts
@notstream:
    cmp #MB_VOICESTOP
    bne :+
    lda CdPlaying
    cmp #2
    bne :+
@stop:
    stz MSU_CONTROL
    stz CdPlaying
:   rts                         ; MB_VOICE: pending (SOUND.md)

; StreamOpen: A a voice line's record (AdpcmStreamRecords). Its MSU-1 track, 100 on, opened.
StreamOpen:
    clc
    adc #STREAM_TRACK
    sta MSU_TRACK
    stz MSU_TRACK+1
    lda #$FF
    sta CdTrack                 ; a CD track is opened again after it
    sta f:MbCdTrack
    jmp WaitOpen

; CdOpen: A the game's track. Its MSU-1 track (the game's number plus one) opened, unless it is already.
CdOpen:
    cmp CdTrack
    beq @open
    sta CdTrack
    sta f:MbCdTrack
    inc a
    sta MSU_TRACK
    stz MSU_TRACK+1             ; the write of the high byte opens it
    jmp WaitOpen
@open:
    rts

; WaitOpen: while the MSU-1 opens the track (audio busy, bit 6), with a limit.
WaitOpen:
    ldx #0
:   bit MSU_STATUS
    bvc :+
    dex
    bne :-
:   rts

; CdPlay: A the MSU-1 control: $01 once, $03 repeating. Full volume, no fade (the BIOS's play is
; followed by cd_fade(0) in the game's own play routine).
CdPlay:
    pha
    lda MSU_STATUS
    and #$08                    ; no such track
    bne @none
    lda #CD_VOLUME
    sta MSU_VOLUME
    stz FadeBy
    stz FadeBy+1
    pla
    sta MSU_CONTROL
    lda #1
    sta CdPlaying
    rep #$20
    stz AudioFrames
    sep #$20
    rts
@none:
    pla
    stz CdPlaying
    rts

; CdFade: A the cd_fade value. Bit 3 on: down to silence, linearly, over 6.0 s or (bit 2) 2.5 s, as the
; CD unit's fader does; off: back to full volume. Bit 1 (the voice's fade) is the voice side's.
CdFade:
    sta FadeArg                 ; bit 1: the voice line's fade, else the CD's: the MSU-1's audio, if it
    and #$02                    ; is the one playing
    beq :+
    lda #2
:   bne :+
    lda #1
:   cmp CdPlaying
    bne @done
    lda FadeArg
    bit #$08
    bne @start
    stz FadeBy
    stz FadeBy+1
    lda #CD_VOLUME
    sta MSU_VOLUME
@done:
    rts
@start:
    ldx #CD_VOLUME * 256 / 360  ; 6.0 s at 60 frames
    bit #$04
    beq :+
    ldx #CD_VOLUME * 256 / 150  ; 2.5 s
:   stx FadeBy
    ldx #CD_VOLUME * 256
    stx FadeVol
    rts

; FadeFrame: a frame of the fade.
FadeFrame:
    ldx FadeBy
    beq @done
    rep #$20
    lda FadeVol
    sec
    sbc FadeBy
    bcs :+
    lda #0
    stz FadeBy
:   sta FadeVol
    sep #$20
    xba
    sta MSU_VOLUME
@done:
    rts
