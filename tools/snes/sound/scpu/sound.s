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
;   SoundService  once a frame, with the frame's other work: the mailbox drained, the voice fed.
;   VoiceInit     A:X the voices' file (build/snes/sound/voices.bin, voices.py) in ROM, Y as for
;                 SpcUpload. Without it the in-game voices play nothing. Assembled with VOX_MSU, the file is
;                 in the MSU-1's data file instead, A:X its offset there (A bits 16-23), read through the data
;                 port ($2000-$2003 a seek, $2001 the bytes); Y unused. No MSU-1: no voices.
;
; All three: DB $00 (the S-CPU's registers and the mailbox in bank $00), any M and X on entry, kept.

.p816
.smart

.include "mailbox.inc"

.export SpcUpload, SoundInit, SoundService, VoiceInit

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
; the in-game voice (SoundStartVoice's state, and the stream)
VoxBank:    .res 1              ; the voices' file: its bank, the address it starts at
VoxStart:   .res 2
VoxOk:      .res 1
VoxCtx:     .res 1              ; the context of the image loaded ($FF none)
VoxImage:   .res 1              ; the $10 value less its set bit, $FF none
VoxSet:     .res 1              ; its set bit
VoicePri:   .res 1              ; SoundVoicePriority
VoiceFlags: .res 1              ; SoundVoiceFlags: bit 7 the second set, bit 0 waiting
VoiceCmd:   .res 1              ; SoundVoiceIndex's command
VoicePlay:  .res 2              ; frames the voice still plays: ad_stat's "playing"
VoiceLeft:  .res 2              ; stream bytes still to send
VoiceSent:  .res 2              ; sent since the key-on
VoiceBudget: .res 3             ; 8.8: what the S-DSP has taken since the key-on
VoicePer:   .res 2              ; 8.8 bytes a frame
VoiceEndDue: .res 1             ; the stream's end still to be marked
VPos:       .res 3              ; the stream's place: a file offset
VTmp:       .res 3
VCount:     .res 2
RdBank:     .res 1              ; NextVox's place in ROM
RdAddr:     .res 2
StBank:     .res 1              ; the stream's place in ROM (VOX_MSU: StAddr, StBank its file offset's bits 0-15,
StAddr:     .res 2              ; 16-23)
Paused:     .res 1
FlCount:    .res 1              ; FAST_LOAD: the handshake count
FlAddr:     .res 2
FlTrip:     .res 2
FlRem:      .res 1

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

.ifdef FAST_LOAD
; FAST_LOAD: the IPL brings only the loader (build/snes/sound/loader.bin, spc/loader.asm) to $1C00 and starts it; the
; image's blocks then go three bytes a handshake (ports 1-3, port 0 a count), the loader storing them, and the end
; mark's address is where it jumps (the driver's Start). Same entry and exit as the IPL's way below.
LOADER_AT = $1C00
FLP = $F0                       ; 3 (direct page): the image's bank, read with Y
.macro FLB                      ; A: the image's next byte (Y on; past its bank's end, the next bank)
    lda [FLP],y
    iny
    bne :+
    inc FLP+2
:
.endmacro
SpcUpload:
    php
    sep #$20
    rep #$10
    sta SrcBank
    sty SrcStart
    stz SpcOk
:   lda APUIO0                  ; the IPL's ready: $AA $BB
    cmp #$AA
    bne :-
:   lda APUIO1
    cmp #$BB
    bne :-
    lda #<LOADER_AT             ; one block: the loader
    sta APUIO2
    lda #>LOADER_AT
    sta APUIO3
    lda #1
    sta APUIO1
    lda #$CC
    sta APUIO0
:   cmp APUIO0
    bne :-
    phx
    ldx #$0000
    stz Index
@lb:
    lda f:LoaderBin,x
    sta APUIO1
    lda Index
    sta APUIO0
:   cmp APUIO0
    bne :-
    inc Index
    inx
    cpx #LoaderEnd - LoaderBin
    bne @lb
    plx
    lda #<LOADER_AT             ; its start: port 1 0, the address, the count on by two (never 0)
    sta APUIO2
    lda #>LOADER_AT
    sta APUIO3
    stz APUIO1
    lda Index
    inc a
    bne :+
    inc a
:   sta APUIO0
    sta FlCount
:   cmp APUIO0
    bne :-
:   lda APUIO3                  ; the loader running
    cmp #$5A
    bne :-
    stz FLP                     ; the image read through a long pointer (FLP: its bank's start) and Y (64 KB banks:
    stz FLP+1                   ; SrcStart 0); the display is off and the NMI not yet on, so the direct page is free
    lda SrcBank
    sta FLP+2
    txy
@block:
    FLB                ; the block's address and length
    sta FlAddr
    FLB
    sta FlAddr+1
    FLB
    sta Left
    FLB
    sta Left+1
    rep #$20
    lda Left
    sep #$20
    bne :+
    jmp @run                    ; length 0: the address to start at
:   lda #1                      ; (1, address)
    sta APUIO1
    lda FlAddr
    sta APUIO2
    lda FlAddr+1
    sta APUIO3
    jsr FlHand
    rep #$20                    ; the length as triplets and the bytes left over
    stz FlTrip
    lda Left
:   cmp #3
    bcc :+
    sbc #3
    inc FlTrip
    bra :-
:   sep #$20
    sta FlRem
    lda FlTrip
    sta APUIO1
    lda FlTrip+1
    sta APUIO2
    lda FlRem
    sta APUIO3
    jsr FlHand
    rep #$20
    lda FlTrip
    sep #$20
    beq @tail
@trip:
    FLB
    sta APUIO1
    FLB
    sta APUIO2
    FLB
    sta APUIO3
    jsr FlHand
    rep #$20
    dec FlTrip
    sep #$20                    ; (Z still the count's)
    bne @trip
@tail:
    lda FlRem
    bne :+
    jmp @block
:   FLB
    sta APUIO1
    lda FlRem
    cmp #2
    bne :+
    FLB
    sta APUIO2
:   jsr FlHand
    jmp @block
@run:
    stz APUIO1                  ; (0, the address): the loader jumps there
    lda FlAddr
    sta APUIO2
    lda FlAddr+1
    sta APUIO3
    jsr FlHand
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

; FlHand: ports 1-3 written: the count on, and waited for until the loader echoes it. a8 i16.
FlHand:
    lda FlCount
    inc a
    sta FlCount
    sta APUIO0
:   cmp APUIO0
    bne :-
    rts

LoaderBin:
    .incbin "loader.bin"
LoaderEnd:
.else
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
.endif

; ------------------------------------------------------------------------------------------- init
SoundInit:
    php
    sep #$20
    rep #$10
.ifdef SND_LOG
    lda #0
    sta f:$7F9FFE               ; the timing's pairs: none yet
    sta f:$7F9FFF
.endif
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
    stz VoxOk                   ; (VoiceInit, after this, turns the voices on)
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
.ifdef SND_LOG
    jsr TimeIn                  ; diagnosis: the line SoundService starts on (SND_LOG: WRAM $7F:A000 on)
.endif
    jsr FadeFrame
    jsr VoiceFeed
@next:
    lda f:MbTail
    cmp f:MbHead
    beq @done
    rep #$20
    and #$003F
    asl a
    tax
    sep #$20
    lda f:MbRing,x              ; kind
    xba
    lda f:MbRing+1,x            ; value
.ifdef SND_LOG
    jsr LogEntry                ; diagnosis: every entry, in order (SND_LOG: WRAM $7F2000 on, a word count first)
.endif
    xba
    cmp #MB_SOUND
    bne :+
    xba
    jsr SpcCommand
    bra @taken
:   cmp #MB_TICK
    bne :+
    xba
    pha
    jsr SpcTick
    pla
    jsr VoiceTick
    bra @taken
:   cmp #MB_VOICE
    bne :+
    xba
    jsr VoiceImage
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
.ifdef SND_LOG
    jsr TimeOut                 ; and the line it ends on
.endif
    plp
    rts

.ifdef SND_LOG
; TimeIn, TimeOut (a8 i16): the V counter at SoundService's start and end, a pair of words a frame at $7F:A000 on
; (the count of pairs at $7F:9FFE, up to 4,096). A, B and X are not kept.
TimeV:
    lda $2137                   ; the H and V counters latched
    lda $213F                   ; the counters' read toggles reset
    lda $213D
    xba
    lda $213D
    and #$01
    xba
    rep #$20
    tay
    lda f:$7F9FFE
    cmp #4096
    bcs :+
    asl a
    asl a
    tax
    tya
    rts
:   ldx #$FFFF
    tya
    rts
TimeIn:
    phy
    jsr TimeV
    cpx #$FFFF
    beq :+
    sta f:$7FA000,x
:   sep #$20
    ply
    rts
TimeOut:
    phy
    jsr TimeV
    cpx #$FFFF
    beq :+
    sta f:$7FA002,x
    lda f:$7F9FFE
    inc a
    sta f:$7F9FFE
:   sep #$20
    ply
    rts

; LogEntry: A the value, B the kind (a8 i16): appended to the log at $7F:2002 (count at $7F:2000). A, B, X kept.
LogEntry:
    phx
    pha
    xba
    pha
    xba
    rep #$20
    lda f:$7F2000
    cmp #$6FFF
    bcs :+
    tax
    inc a
    inc a
    sta f:$7F2000
    sep #$20
    lda 1,s
    sta f:$7F2002,x             ; the kind
    lda 2,s
    sta f:$7F2003,x             ; the value
:   sep #$20
    pla
    xba
    pla
    plx
    rts
.endif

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
    lda SpcCount                ; 1-127: bit 7 marks the voice's stream (SpcData)
    inc a
    and #$7F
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
    pha
    lda SpcOk
    bne :+
    pla
    rts
:   pla
    pha
    ldx #0
    jsr SpcSend
    cmp #1
    bne :+
    pla
    sta f:MbVoice
    jmp VoiceStart              ; SoundStartVoice, here
:   pla
    rts

; SpcTick: A the pause bit.
SpcTick:
    pha
    lda SpcOk
    bne :+
    pla
    rts
:   pla
    and #$01
    ora #$80
    tax
    lda #0
    jmp SpcSend

; ------------------------------------------------------------------------------------------- the voice
; The in-game ADPCM voices: the sound commands $62 up, which the driver passes back after its own checks.
; SoundStartVoice's priorities and waiting are kept here as the original keeps them against the ADPCM
; unit; "playing" (ad_stat) is the clip's frames still to play. The clip's BRR (voices.py) is streamed into
; the driver's ring on S-DSP voice 6: a prefill of four frames before the key-on, then each frame what the
; S-DSP took. All routines: a8, i16.

; SpcData: A, B and VTmp+2 three stream bytes, in that order.
SpcData:
    sta APUIO1
    xba
    sta APUIO2
    lda VTmp+2
    sta APUIO3
    lda SpcCount
    inc a
    and #$7F
    bne :+
    inc a
:   sta SpcCount
    ora #$80
    sta APUIO0
    ldx #SPC_WAIT
:   cmp APUIO0
    beq :+
    dex
    bne :-
    stz SpcOk
:   rts

.ifdef VOX_MSU
; VoxAt: the MSU-1's data port to VPos, an offset into the voices' file (the file at VoxBank:VoxStart in the MSU-1's
; data file): seeks, and waits while the port is busy (the data's busy bit, 7). RdAddr, RdBank the place (for Stream).
MSU_SEEK = $2000
MSU_DATA = $2001
VoxAt:
    rep #$20
    lda VPos
    clc
    adc VoxStart
    sta RdAddr
    sta f:MSU_SEEK
    sep #$20
    lda VPos+2
    adc VoxBank
    sta RdBank
    sta f:MSU_SEEK+2
    lda #$00
    sta f:MSU_SEEK+3            ; the seek starts at this write
:   lda f:MSU_STATUS
    bmi :-
    rts

; NextVox: A the data port's next byte (the port moves on by itself).
NextVox:
    lda f:MSU_DATA
    rts
.else
; VoxAt: VPos, an offset into the voices' file, to its place in ROM (RdBank, RdAddr).
VoxAt:
    rep #$20
    lda VoxStart
    bne @lorom
    lda VPos                    ; 64 KB banks
    sta RdAddr
    sep #$20
    lda VPos+2
    clc
    adc VoxBank
    sta RdBank
    rts
@lorom:
    .a16
    lda VPos                    ; 32 KB banks at $8000
    ora #$8000
    sta RdAddr
    lda VPos+1                  ; offset bits 8-23, then down 7: the bank's number
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    .a8
    clc
    adc VoxBank
    sta RdBank
    rts

; NextVox: A the byte at RdBank:RdAddr; the place moves on, into the next bank at its end.
NextVox:
    phb
    lda RdBank
    pha
    plb
    ldx RdAddr
    lda a:$0000,x
    plb
    inx
    bne :+
    inc RdBank
    ldx VoxStart
:   stx RdAddr
    rts

.endif

; VoiceInit: A the file's bank, X its address (a bank's start), Y the address banks start at.
VoiceInit:
    php
    sep #$20
    rep #$10
    sta VoxBank
    sty VoxStart
    lda #$FF
    sta VoxCtx
    sta VoxImage
    stz VoicePri
    stz VoiceFlags
    stz VoiceEndDue
    stz Paused
    rep #$20
    stz VoicePlay
    stz VoiceLeft
    sep #$20
    lda #1
.ifdef VOX_MSU
    and MsuOk                   ; the data file is the MSU-1's
.endif
    sta VoxOk
    plp
    rts

; VoiceImage: A the MB_VOICE value: AdpcmLoad's image | the second set << 6 | the character << 7.
VoiceImage:
    pha
    lda VoxOk
    bne :+
    pla
    rts
:   pla
    pha
    and #$40
    sta VoxSet
    pla
    pha
    and #$BF
    cmp VoxImage
    beq :+                      ; "already there": AdpcmLoad stops nothing
    sta VoxImage
    jsr VoiceStop               ; AdpcmLoad stops the unit before it loads
:   pla
    rep #$20                    ; its context: the file's byte 16 + the value
    and #$00FF
    clc
    adc #16
    sta VPos
    sep #$20
    stz VPos+2
    jsr VoxAt
    jsr NextVox
    sta VoxCtx
    rts

; VoiceStop: ad_stop: the voice off, its stream dropped.
VoiceStop:
    rep #$20
    lda VoicePlay
    ora VoiceLeft
    sep #$20
    beq :+
    lda #0
    ldx #$04
    jsr SpcSend
:   rep #$20
    stz VoicePlay
    stz VoiceLeft
    sep #$20
    stz VoiceEndDue
    rts

; EntryAt: VPos at the command's entry in the context's table: 272 + context x 408 + (command - $62) x 3.
EntryAt:
    rep #$20
    lda VoxCtx
    and #$00FF
    sta VCount
    asl a
    asl a
    asl a                       ; x8
    sta VPos
    asl a                       ; x16
    clc
    adc VPos                    ; x24
    sta VPos
    lda VCount
    xba                         ; x256
    clc
    adc VPos
    sta VPos
    lda VCount
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a                       ; x128
    clc
    adc VPos
    sta VPos                    ; x408
    lda VoiceCmd
    and #$00FF
    sec
    sbc #$0062
    sta VCount
    asl a
    clc
    adc VCount
    clc
    adc VPos
    clc
    adc #272
    sta VPos
    sep #$20
    lda #0
    adc #0
    sta VPos+2
    rts

; VoiceStart: A a voice command (SoundStartVoice).
VoiceStart:
    sta VoiceCmd
    lda VoxOk
    bne :+
    rts
:
    rep #$20
    lda VoicePlay
    sep #$20
    bne :+
    lda VoiceFlags              ; nothing playing, nothing waiting: no priority
    and #$01
    bne :+
    stz VoicePri
:   lda VoxSet                  ; the set: the second from $72 on stages $0C up
    beq @set1
    lda VoiceCmd
    cmp #$72
    bcc @set1
    lda VoiceFlags
    ora #$80
    bra @set2
@set1:
    lda VoiceFlags
    and #$7F
@set2:
    sta VoiceFlags
    lda VoxCtx
    cmp #$FF
    beq @miss
    lda VoiceCmd
    cmp #$EA
    bcs @miss
    jsr EntryAt
    jsr VoxAt
    jsr NextVox
    sta VTmp
    jsr NextVox
    sta VTmp+1
    jsr NextVox                 ; the voice's priority
    cmp VoicePri
    bcs @take
    lda VoiceFlags              ; lower than what plays: dropped, unless the flags are not 0
    bne :+
    rts
:   lda VoicePri
@take:
    sta VoicePri
    jsr VoiceStop               ; ad_stop; ad_stat then says it is not playing
    jmp PlayClip
@miss:
    lda VoiceCmd
    sta f:MbVoiceMiss
    rts

; PlayClip: VTmp the clip (KernelAdpcmPlay): its stream started, the voice keyed on after the prefill.
PlayClip:
    rep #$20
    lda VTmp
    cmp #$FFFF
    sep #$20
    bne :+
    lda VoiceCmd                ; no clip for it in this context: nothing plays (SOUND.md)
    sta f:MbVoiceMiss
    stz VoiceFlags
    rts
:   rep #$20                    ; the directory's offset, at the file's byte 5
    lda #5
    sta VPos
    sep #$20
    stz VPos+2
    jsr VoxAt
    jsr NextVox
    sta VPos
    jsr NextVox
    sta VPos+1
    jsr NextVox
    sta VPos+2
    rep #$20                    ; + clip x 11
    lda VTmp
    asl a
    sta VCount                  ; x2
    asl a
    asl a                       ; x8
    clc
    adc VCount                  ; x10
    clc
    adc VTmp                    ; x11
    clc
    adc VPos
    sta VPos
    sep #$20
    lda VPos+2
    adc #0
    sta VPos+2
    jsr VoxAt
    jsr NextVox                 ; the clip's BRR: its offset
    sta VTmp
    jsr NextVox
    sta VTmp+1
    jsr NextVox
    sta VTmp+2
    jsr NextVox                 ; its length
    sta VoiceLeft
    jsr NextVox
    sta VoiceLeft+1
    jsr NextVox                 ; the pitch
    pha
    jsr NextVox
    pha
    jsr NextVox                 ; bytes a frame (8.8)
    sta VoicePer
    jsr NextVox
    sta VoicePer+1
    jsr NextVox                 ; frames it plays
    sta VoicePlay
    jsr NextVox
    sta VoicePlay+1
    pla
    sta APUIO3                  ; the pitch: high in port 3, low in port 1
    pla
    ldx #$40
    jsr SpcSend                 ; start
    lda VTmp
    sta VPos
    lda VTmp+1
    sta VPos+1
    lda VTmp+2
    sta VPos+2
    jsr VoxAt
    lda RdBank
    sta StBank
    ldx RdAddr
    stx StAddr
    lda #1
    sta VoiceEndDue
    rep #$20                    ; the prefill: four frames
    lda VoicePer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta VCount
    inc VCount
    sep #$20
    jsr Stream
    lda #0
    ldx #$10
    jsr SpcSend                 ; key on
    stz VoiceFlags              ; played
    rep #$20
    stz VoiceSent
    stz VoiceBudget
    sep #$20
    stz VoiceBudget+2
    rts

; Stream: VCount the bytes to send at most (16-bit), in threes from the stream's place (StBank,
; StAddr) while the clip has any left; its end marked when they run out.
Stream:
.ifdef VOX_MSU
    ldx StAddr                  ; the port to the stream's place (another user of the port may have moved it)
    stx RdAddr
    lda StBank
    sta RdBank
    rep #$20
    txa
    sta f:MSU_SEEK
    sep #$20
    lda StBank
    sta f:MSU_SEEK+2
    lda #$00
    sta f:MSU_SEEK+3
:   lda f:MSU_STATUS
    bmi :-
.else
    lda StBank
    sta RdBank
    ldx StAddr
    stx RdAddr
.endif
@more:
    rep #$20
    lda VoiceLeft
    beq @end
    lda VCount
    beq @done
    bmi @done
    sec
    sbc #3
    sta VCount
    lda VoiceLeft
    sec
    sbc #3
    sta VoiceLeft
    lda VoiceSent
    clc
    adc #3
    sta VoiceSent
    sep #$20
    jsr NextVox
    pha
    jsr NextVox
    pha
    jsr NextVox
    sta VTmp+2
    pla
    xba
    pla
    jsr SpcData
.ifdef VOX_MSU
    rep #$20                    ; the place three bytes on
    lda StAddr
    clc
    adc #3
    sta StAddr
    sep #$20
    lda StBank
    adc #0
    sta StBank
.else
    lda RdBank
    sta StBank
    ldx RdAddr
    stx StAddr
.endif
    bra @more
@end:
    sep #$20
    lda VoiceEndDue
    beq :+
    stz VoiceEndDue
    lda #0
    ldx #$08
    jsr SpcSend                 ; the last block ends the sample
:   rts
@done:
    sep #$20
    rts

; VoiceFeed: once a frame: what the S-DSP took this frame, sent on.
VoiceFeed:
    lda VoxOk
    beq @done
    rep #$20
    lda VoiceLeft
    sep #$20
    bne :+
    lda VoiceEndDue
    beq @done
:   rep #$20
    lda VoiceBudget
    clc
    adc VoicePer
    sta VoiceBudget
    sep #$20
    lda VoiceBudget+2
    adc #0
    sta VoiceBudget+2
    rep #$20
    lda VoiceBudget+1           ; whole bytes the S-DSP has taken
    sec
    sbc VoiceSent
    bcc @none
    beq @none
    sta VCount
    sep #$20
    jsr Stream
@none:
    sep #$20
@done:
    rts

; VoiceTick: A the pause bit, at each tick (SoundDriverTick's ADPCM part).
VoiceTick:
    sta Paused
    lda VoxOk
    beq @done
    rep #$20
    lda VoicePlay
    beq :+
    dec VoicePlay
:   sep #$20
    lda Paused
    beq :+
    jmp VoiceStop               ; paused: ADPCM stopped
:   rep #$20
    lda VoicePlay
    sep #$20
    bne @done
    lda VoiceFlags              ; free, and a voice waiting: played (natively none ever waits)
    and #$01
    beq @done
    jsr EntryAt
    jsr VoxAt
    jsr NextVox
    sta VTmp
    jsr NextVox
    sta VTmp+1
    jmp PlayClip
@done:
    rts

; ------------------------------------------------------------------------------------------- MSU-1
; CdRequest: A the value, B the kind.
CdRequest:
    pha
    lda MsuOk
    bne :+
    pla
    rts
:   pla
    xba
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
