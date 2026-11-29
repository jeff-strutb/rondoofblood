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
CD_VOLUME = 128                 ; the CD's level: SOUND.md, "Levels"
SPC_QUICK = 600                 ; tries a send waits for the driver's answer (about 3 ms, 5 us a try): an idle driver
                                ; takes an item within ~100 us, and nine ticks in ten end within 2.4 ms (SOUND.md 11);
                                ; a driver busier (a music's start, a long tick) answers later, and the item waits in
                                ; flight while the S-CPU goes on
SPC_FRAME = 1600                ; tries in all a frame (about 8 ms): past them, what is left waits for the next frame
SPC_DEAD = 60                   ; frames an item may stay unanswered before the driver is given up (1 s; the longest
                                ; tick measured is 25 ms)
Q_ENTRIES = 64                  ; the queue of items to the driver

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
; the items to the driver, in order (port 1, port 2, port 3 each), and the one in flight
QHead:      .res 1
QTail:      .res 1
Q:          .res Q_ENTRIES * 3
QP3:        .res 1              ; port 3 of the next item put (the voice's start: its pitch's high byte)
QTmp:       .res 2
QTmp1:      .res 1
QTmp2:      .res 1
Inflight:   .res 1              ; an item sent and not answered yet
LastSent:   .res 1              ; its port 0 (the count, bit 7 for the stream's bytes)
InflightFrames: .res 1
FrameTries: .res 2              ; tries left this frame (SPC_FRAME at SoundService's start)
PrefillDue: .res 2              ; the voice's prefill still to send before its key-on
KonDue:     .res 1              ; the key-on to send after the prefill
Keyed:      .res 1              ; keyed on: the stream follows what the S-DSP takes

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
    sta f:$7F2000               ; the mailbox's log: empty
    sta f:$7F2001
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
    stz QHead
    stz QTail
    stz QP3
    stz Inflight
    stz InflightFrames
    stz PrefillDue
    stz PrefillDue+1
    stz KonDue
    stz Keyed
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
    ldx #SPC_FRAME
    stx FrameTries
    lda Inflight                ; an item unanswered for a second: the driver is not running
    beq :+
    inc InflightFrames
    lda InflightFrames
    cmp #SPC_DEAD
    bcc :+
    stz SpcOk
:   jsr FadeFrame
    jsr VoiceBudgetFrame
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
    ldx #$00
    jsr QPut                    ; a command
    bra @taken
:   cmp #MB_TICK
    bne :+
    xba
    pha
    and #$01
    ora #$80
    tax
    lda #$00
    jsr QPut                    ; a tick
    pla
    jsr VoiceTick
    bra @taken
:   cmp #MB_VOICE_PLAY
    bne :+
    xba
    sta f:MbVoice
    jsr VoiceStart              ; SoundStartVoice
    bra @taken
:   cmp #MB_VOICE_SET
    bne :+
    xba
    jsr VoiceSet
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
    jsr SpcFrame                ; to the driver what it takes now; the rest waits for the next frame
    jsr Status
.ifdef SND_LOG
    jsr TimeOut                 ; and the line it ends on
.endif
    plp
    rts

.ifdef SND_LOG
; TimeIn, TimeOut (a8 i16): the V counter at SoundService's start and end, a pair of words a frame at $7F:A000 on
; (the count of pairs at $7F:9FFE, up to 4,096). With SND_VBLANKS (the address of a byte the S-CPU's NMI counts
; up), the vertical blanks each run saw, a byte a run at $7F:E000. A, B and X are not kept.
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
.ifdef SND_VBLANKS
    sep #$20
    lda f:SND_VBLANKS           ; the S-CPU's vertical blanks so far (its NMI counts them)
    sta f:$7F9FFD
.endif
:   sep #$20
    ply
    rts
TimeOut:
    phy
    jsr TimeV
    cpx #$FFFF
    beq :+
    sta f:$7FA002,x
.ifdef SND_VBLANKS
    sep #$20                    ; the vertical blanks during this run, a byte a run at $7F:E000 on
    lda f:SND_VBLANKS
    sec
    sbc f:$7F9FFD
    phx
    pha
    rep #$20
    txa
    lsr a
    lsr a
    tax
    sep #$20
    pla
    sta f:$7FE000,x
    plx
    rep #$20
.endif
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
; The link to the driver. Items (a command, a tick, the voice's start, key-on, end and stop) are put in a queue in
; order and sent while the driver answers at once; an item it does not answer within SPC_QUICK stays in flight,
; and nothing more is sent until it is answered, at a later look (this frame's, or the next's). The voice's stream
; goes only when the queue is empty. Nothing here waits for a busy driver.

; QPut: A port 1, X port 2 (its low byte), QP3 port 3: an item at the queue's end (full, dropped: the driver has
; not taken 63 items, so it is not running). QP3 back to 0.
QPut:
    sta QTmp1
    txa
    sta QTmp2
    lda QHead
    inc a
    and #Q_ENTRIES - 1
    cmp QTail
    beq @full
    rep #$20
    lda QHead
    and #$00FF
    sta QTmp
    asl a
    adc QTmp                    ; x 3 (C clear: the shift of a value under 64)
    tax
    sep #$20
    lda QTmp1
    sta Q,x
    lda QTmp2
    sta Q+1,x
    lda QP3
    sta Q+2,x
    lda QHead
    inc a
    and #Q_ENTRIES - 1
    sta QHead
@full:
    stz QP3
    rts

; Answered: C clear when nothing is in flight (the item in flight answered, now or before, waited for within the
; frame's tries left); C set while it is not.
Answered:
    lda Inflight
    beq @yes
    lda LastSent
    ldx FrameTries
    beq @no
:   cmp APUIO0
    beq @took
    dex
    bne :-
@no:
    stx FrameTries
    sec
    rts
@took:
    stx FrameTries
    stz Inflight
    stz InflightFrames
@yes:
    clc
    rts

; Go: A 0, or $80 for the stream's bytes; ports 1-3 written. The item sent (port 0 the count, moved on) and its
; answer waited for, up to SPC_QUICK tries and the frame's tries left. C clear answered; C set in flight. Y kept.
Go:
    sta QTmp1
    lda SpcCount                ; 1-127: bit 7 marks the voice's stream
    inc a
    and #$7F
    bne :+
    inc a
:   sta SpcCount
    ora QTmp1
    sta LastSent
    sta APUIO0
    phy
    ldy #SPC_QUICK
    ldx FrameTries
    beq @late
:   cmp APUIO0
    beq @took
    dex
    beq @late
    dey
    bne :-
@late:
    stx FrameTries
    ply
    lda #1
    sta Inflight
    stz InflightFrames
    sec
    rts
@took:
    stx FrameTries
    ply
    clc
    rts

; Pump: the queue's items sent while the driver takes them. C clear: the link is free (the queue empty, nothing in
; flight); C set: an item is in flight. With no driver, the queue is dropped.
Pump:
    lda SpcOk
    bne :+
    stz QHead
    stz QTail
    stz Inflight
    clc
    rts
:   jsr Answered
    bcs @busy
@next:
    lda QTail
    cmp QHead
    beq @free
    rep #$20
    and #$00FF
    sta QTmp
    asl a
    adc QTmp
    tax
    sep #$20
    lda Q+2,x
    sta APUIO3
    lda Q,x
    sta APUIO1
    lda Q+1,x
    sta APUIO2
    lda QTail
    inc a
    and #Q_ENTRIES - 1
    sta QTail
    lda #$00
    jsr Go
    bcc @next
@busy:
    sec
    rts
@free:
    clc
    rts

; SpcFrame: the frame's sending: the queue; then, the link free, the voice's prefill and its key-on, or its stream.
SpcFrame:
    jsr Pump
    bcs @out
    lda VoxOk
    beq @out
    rep #$20
    lda PrefillDue
    beq @prefilled
    sta VCount
    sep #$20
    jsr Stream                  ; C set: stopped in flight
    php
    rep #$20
    lda VCount
    bpl :+
    lda #0
:   sta PrefillDue
    sep #$20
    plp
    bcs @out
    rep #$20
    lda VoiceLeft               ; all sent (a clip shorter than the prefill): no more to wait for
    sep #$20
    bne :+
    rep #$20
    stz PrefillDue
:   rep #$20
    lda PrefillDue
@prefilled:
    sep #$20
    bne @out
    lda KonDue
    beq @feed
    stz KonDue                  ; the prefill in: the key-on
    lda #1
    sta Keyed
    rep #$20
    stz VoiceSent
    stz VoiceBudget
    sep #$20
    stz VoiceBudget+2
    lda #$00
    ldx #$10
    jsr QPut
    jsr Pump
    bra @out
@feed:
    jsr VoiceFeed
@out:
    sep #$20
    rts

; ------------------------------------------------------------------------------------------- the voice
; The in-game ADPCM voices: the sound commands $62 up, which the driver passes back after its own checks.
; SoundStartVoice's priorities and waiting are kept here as the original keeps them against the ADPCM
; unit; "playing" (ad_stat) is the clip's frames still to play. The clip's BRR (voices.py) is streamed into
; the driver's ring on S-DSP voice 6: a prefill of four frames before the key-on, then each frame what the
; S-DSP took. All routines: a8, i16.

; SpcData: A, B and VTmp+2 three stream bytes, in that order, sent (the link free). C set: in flight.
SpcData:
    sta APUIO1
    xba
    sta APUIO2
    lda VTmp+2
    sta APUIO3
    lda #$80
    jmp Go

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

; VoiceSet: A the MB_VOICE_SET value: the voices' context (bits 0-5), the second set (bit 6), a new image (bit 7:
; the voice playing stops, as the original's load stops the unit).
VoiceSet:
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
    bit #$80
    beq :+
    pha
    jsr VoiceStop
    pla
:   and #$3F
    cmp #$3F
    bne :+
    lda #$FF                    ; no context: the voices play nothing (MbVoiceMiss)
:   sta VoxCtx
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
    jsr QPut                    ; stop
:   rep #$20
    stz VoicePlay
    stz VoiceLeft
    stz PrefillDue
    sep #$20
    stz VoiceEndDue
    stz KonDue
    stz Keyed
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
    sta QP3                     ; the pitch: high in port 3, low in port 1
    pla
    ldx #$40
    jsr QPut                    ; start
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
    rep #$20                    ; the prefill: four frames, sent when the link is free (SpcFrame), then the key-on
    lda VoicePer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    sta PrefillDue
    sep #$20
    lda #1
    sta KonDue
    stz Keyed
    stz VoiceFlags              ; played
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
    php                         ; C set: in flight (the bytes are sent: the place moves on)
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
    plp
    bcs @busy
    bra @more
@end:
    sep #$20
    lda VoiceEndDue
    beq :+
    stz VoiceEndDue
    lda #0
    ldx #$08
    jsr QPut                    ; the last block ends the sample
    jsr Pump
    rts
:   clc
    rts
@done:
    sep #$20
    clc
    rts
@busy:
    sep #$20
    sec
    rts

; VoiceBudgetFrame: once a frame, keyed on: what the S-DSP takes in a frame, added to what it has taken.
VoiceBudgetFrame:
    lda VoxOk
    beq @done
    lda Keyed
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
@done:
    rts

; VoiceFeed: the link free, keyed on: what the S-DSP has taken and was not yet sent, sent on (a frame the link was
; busy, the next frame sends both).
VoiceFeed:
    lda Keyed
    beq @done
    rep #$20
    lda VoiceLeft
    sep #$20
    bne :+
    lda VoiceEndDue
    beq @done
:   rep #$20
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
    cmp #MB_MSU_OPEN
    bne :+
    xba
    jmp MsuOpen
:   cmp #MB_MSU_PLAY
    bne :+
    xba
    jsr MsuOpen
    lda #$01
    jmp MsuPlay
:   cmp #MB_MSU_LOOP
    bne :+
    xba
    jsr MsuOpen
    lda #$03
    jmp MsuPlay
:   cmp #MB_MSU_FADE
    bne :+
    xba
    ldy #1
    jmp MsuFade
:   cmp #MB_LINE_FADE
    bne :+
    xba
    ldy #2
    jmp MsuFade
:   cmp #MB_MSU_FULL
    bne :+
    lda CdPlaying
    cmp #1
    bne @played
    stz FadeBy
    stz FadeBy+1
    lda #CD_VOLUME
    sta MSU_VOLUME
    rts
:   cmp #MB_MSU_STOP
    bne :+
    lda CdPlaying
    cmp #1
    beq @stop
    rts
:   cmp #MB_LINE_OPEN
    bne :+
    xba
    jmp LineOpen
:   cmp #MB_LINE_PLAY
    bne @notline
    xba
    jsr LineOpen
    lda #$01
    jsr MsuPlay
    lda CdPlaying
    beq @played
    lda #2
    sta CdPlaying               ; 2: a voice line plays
@played:
    rts
@notline:
    cmp #MB_VOICE_STOP
    bne :+
    jsr VoiceStop
    lda CdPlaying
    cmp #2
    bne :+
@stop:
    stz MSU_CONTROL
    stz CdPlaying
:   rts

; LineOpen: A a voice line's MSU-1 track, opened (a music track is opened again after it).
LineOpen:
    sta MSU_TRACK
    stz MSU_TRACK+1
    lda #$FF
    sta CdTrack
    sta f:MbCdTrack
    jmp WaitOpen

; MsuOpen: A an MSU-1 track, opened unless it is already.
MsuOpen:
    cmp CdTrack
    beq @open
    sta CdTrack
    sta f:MbCdTrack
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

; MsuPlay: A the MSU-1 control: $01 once, $03 repeating. Full volume, no fade.
MsuPlay:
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

; MsuFade: A the fade's length in frames / 2 (1-255), Y what it fades (1 the music, 2 a voice line): if that is
; what plays, the volume falls linearly to silence over the frames (FadeBy = CD_VOLUME x 256 / frames, by the
; S-CPU's divider: CD_VOLUME x 128 / A).
MsuFade:
    sta FadeArg
    tya
    cmp CdPlaying
    bne @done
    lda FadeArg
    beq @done
    rep #$20
    lda #CD_VOLUME * 128
    sta $4204                   ; WRDIVL/H
    sep #$20
    lda FadeArg
    sta $4206                   ; WRDIVB: the quotient 16 cycles on
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda $4214                   ; RDDIVL/H
    sta FadeBy
    lda #CD_VOLUME * 256
    sta FadeVol
    sep #$20
@done:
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
