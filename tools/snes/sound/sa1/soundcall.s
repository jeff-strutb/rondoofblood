; soundcall.s -- the game's sound calls, native, for the SA-1: they post to the mailbox and return what the
; original returns, C and V included, from the same logic and state (docs/rondo/snes/SOUND.md, "C and V
; after SoundCommand"; tools/snes/sound/flagmodel.py is the same model, checked against the decomp).
;
;   SndCommand    SoundCommand: A the command. Exit: C and V as the original's driver leaves them (whether it
;                 took the command, as the game reads it); X, Y and A kept.
;   SndFrameTick  SoundFrameTick: A zPaused. Posts the tick; the model's tick.
;   SndStopAll    SoundStopAll. Posts $FF; the model's stop.
;   SndAdpcmLoad  AdpcmLoad: A the image | the second set << 6 | the character << 7 (the game's state). Posts
;                 MB_VOICE_SET: the context (from the model's table), the set, and whether the image is new.
;   SndModelInit  at boot (SoundDrvInit).
; Any M and X on entry, kept. DB must reach SND_MBOX, SND_MODEL and SND_ZSTAGE (bank $00 or $40 for
; BW-RAM, as the runtime has them); the tables are read long.

.p816
.smart

.include "mailbox.inc"

.ifndef SND_MODEL
SND_MODEL = $0037C0             ; 64 bytes of the SA-1's I-RAM, after the mailbox (the runtime places it)
.endif
.ifndef SND_ZSTAGE
SND_ZSTAGE = $002081            ; the game's zStage, where the runtime keeps game RAM
.endif

.import SndTables               ; build/snes/sound/soundcall.bin (flagmodel.py tables), in one bank
.export SndCommand, SndFrameTick, SndStopAll, SndAdpcmLoad, SndModelInit

T_EPRI  = 0                     ; the tables' parts
T_EDUR  = 85
T_M60   = 425
T_V1PRI = 427
T_V2PRI = 563
T_CTXOF = 597                   ; 256: the context of a $10 value ($FF none)
T_COUNT = 853
T_FRAMES = 855                  ; contexts x 136 words

MCmdIn  = SND_MODEL + 0         ; SoundCommandIn
MOn     = SND_MODEL + 1         ; zSoundChannelsOn (bits 0, 6, 7 are kept)
MCmd6   = SND_MODEL + 2         ; SoundChannelCommand 6, 7
MCmd7   = SND_MODEL + 3
MPri6   = SND_MODEL + 4         ; SoundChannelPriority 6, 7
MPri7   = SND_MODEL + 5
MLeft0  = SND_MODEL + 6         ; 16-bit each: ticks to the channel's end ($FFFF never)
MLeft6  = SND_MODEL + 8
MLeft7  = SND_MODEL + 10
MFading = SND_MODEL + 12        ; SoundFading, SoundFadeStep
MFadeStep = SND_MODEL + 13
MPaused = SND_MODEL + 14        ; SoundPaused
MVPri   = SND_MODEL + 15        ; SoundVoicePriority, SoundVoiceFlags
MVFlags = SND_MODEL + 16
MVLeft  = SND_MODEL + 17        ; 16-bit: frames ADPCM still plays
MCtx    = SND_MODEL + 19        ; the context of the image loaded ($FF none)
MImage  = SND_MODEL + 20        ; the $10 value less its set bit ($FF none)
MC      = SND_MODEL + 21        ; the flags worked out: C, V
MV      = SND_MODEL + 22
MCh     = SND_MODEL + 23        ; work
MTmp    = SND_MODEL + 24        ; 2
MArg    = SND_MODEL + 26

; Post: B the kind, A the value: an entry at MbHead (waiting while the ring is full). a8 i16.
.a8
.i16
Post:
    pha
    xba
    pha
:   lda MbHead
    inc a
    and #MB_ENTRIES - 1
    cmp MbTail
    beq :-                      ; full: the S-CPU empties it each frame
    rep #$20
    lda MbHead
    and #$003F
    asl a
    tax
    sep #$20
    pla
    sta MbRing,x
    pla
    sta MbRing+1,x
    lda MbHead
    inc a
    and #MB_ENTRIES - 1
    sta MbHead
    rts

SndModelInit:
    php
    sep #$20
    rep #$10
    phx
    ldx #0
:   stz SND_MODEL,x
    inx
    cpx #24
    bne :-
    lda #$FF
    sta MCtx
    sta MImage
    plx
    plp
    rts

; ------------------------------------------------------------------------------------------- the calls
SndCommand:
    php
    sep #$20
    rep #$10
    phx
    phy
    pha
    sta MArg
    lda #MB_SOUND
    xba
    lda MArg
    jsr Post
    lda MArg
    jsr Command
    pla
    ply
    plx
    plp
    ; C and V as worked out; everything else as it came
    php
    sep #$20
    pha
    lda MC
    beq :+
    lda 2,s                     ; the pushed P: C on
    ora #$01
    bra :++
:   lda 2,s
    and #$FE
:   sta 2,s
    lda MV
    beq :+
    lda 2,s
    ora #$40
    bra :++
:   lda 2,s
    and #$BF
:   sta 2,s
    pla
    plp
    rts

SndStopAll:
    php
    sep #$20
    rep #$10
    phx
    phy
    pha
    lda #MB_SOUND
    xba
    lda #$FF
    jsr Post
    jsr StopAll
    pla
    ply
    plx
    plp
    rts

SndFrameTick:
    php
    sep #$20
    rep #$10
    phx
    phy
    pha
    and #$01
    sta MArg
    lda #MB_TICK
    xba
    lda MArg
    jsr Post
    jsr Tick
    pla
    ply
    plx
    plp
    rts

SndAdpcmLoad:
    php
    sep #$20
    rep #$10
    phx
    phy
    pha
    sta MArg
    stz MCh                     ; bit 7: a new image (AdpcmLoad stops the unit before it loads)
    and #$BF
    cmp MImage
    beq :+
    sta MImage
    rep #$20
    stz MVLeft
    sep #$20
    lda #$80
    sta MCh
:   rep #$20
    lda MArg
    and #$00FF
    tax
    sep #$20
    lda f:SndTables+T_CTXOF,x
    sta MCtx
    and #$3F                    ; the context ($3F none: the contexts are fewer than 63, voices.py)
    ora MCh
    sta MCh
    lda MArg
    and #$40                    ; the second set
    ora MCh
    pha
    lda #MB_VOICE_SET
    xba
    pla
    jsr Post
    pla
    ply
    plx
    plp
    rts

; ------------------------------------------------------------------------------------------- the model
; Command: A the command (SoundDriverCommand). MC and MV set.
Command:
    sta MArg
    lda #1
    sta MC
    stz MV
    lda MArg
    cmp #$FF
    bne :+
    jmp StopAll
:   cmp #$FE
    bne :+
    lda MFading
    bne @done
    lda #1
    sta MFading
    lda #$10
    sta MFadeStep
@done:
    rts
:   cmp #$FD
    beq @done
    cmp #$FC
    beq @done
    cmp #$61
    beq @take
    lda MCmdIn                  ; nothing starts while music $60 plays on channel 0
    cmp #$60
    bne @take
    lda MOn
    and #$01
    bne @done
@take:
    lda MArg
    sta MCmdIn
    cmp #$62
    bcc :+
    lda #MB_VOICE_PLAY          ; the driver passes the voice on: the S-CPU's voice side plays it
    xba
    lda MArg
    jsr Post
    jmp Voice
:   cmp #$55
    bcc :+
    lda MOn                     ; music
    ora #$3F
    sta MOn
    stz MFading
    rep #$20
    lda #$FFFF
    sta MLeft0
    sep #$20
    lda MArg
    cmp #$60
    bne @done
    rep #$20
    lda f:SndTables+T_M60
    sta MLeft0
    sep #$20
    rts
:   jmp Effect

StopAll:
    stz MCmd6
    stz MCmd7
    stz MPri6
    stz MPri7
    stz MFading
    stz MOn
    lda #1
    sta MC
    stz MV
    rts

; Effect: MArg the effect (single below $3D, else paired).
Effect:
    rep #$20                    ; X: the effect's index
    lda MArg
    and #$00FF
    tax
    sep #$20
    lda MArg
    cmp #$3D
    bcc @single
    lda #6                      ; paired: weighed against channel 6 when it is at least 7
    sta MCh
    lda MPri6
    cmp MPri7
    bcs @chosen
    lda #7
    sta MCh
    bra @chosen
@single:
    lda #7
    sta MCh
    lda MCmd7
    beq @chosen
    lda MArg
    cmp MCmd7
    beq @chosen
    cmp MCmd6
    beq @six
    lda MPri6
    cmp MPri7
    bcs @chosen
@six:
    lda #6
    sta MCh
@chosen:
    lda f:SndTables+T_EPRI,x    ; its priority against what plays there
    sta MTmp
    lda MCh
    cmp #6
    beq :+
    lda MTmp
    cmp MPri7
    bra :++
:   lda MTmp
    cmp MPri6
:   bcs @taken
    stz MC                      ; lower: not started, C 0, V 0
    rts
@taken:
    lda MOn                     ; V: channel 6 on before
    and #$40
    beq :+
    lda #1
    sta MV
:   rep #$20                    ; X: the effect's durations (4 bytes)
    txa
    asl a
    asl a
    tax
    sep #$20
    lda MArg
    cmp #$3D
    bcc @one
    lda MTmp
    sta MPri6
    sta MPri7
    lda MOn
    ora #$C0
    sta MOn
    lda MArg
    sta MCmd6
    sta MCmd7
    rep #$20
    lda f:SndTables+T_EDUR,x
    sta MLeft6
    lda f:SndTables+T_EDUR+2,x
    sta MLeft7
    sep #$20
    rts
@one:
    lda MCh                     ; a single effect: its one duration, on the channel chosen
    cmp #6
    bne @seven
    lda MTmp
    sta MPri6
    lda MOn
    ora #$40
    sta MOn
    lda MArg
    sta MCmd6
    rep #$20
    lda f:SndTables+T_EDUR+2,x
    sta MLeft6
    sep #$20
    rts
@seven:
    lda MTmp
    sta MPri7
    lda MOn
    ora #$80
    sta MOn
    lda MArg
    sta MCmd7
    rep #$20
    lda f:SndTables+T_EDUR+2,x
    sta MLeft7
    sep #$20
    rts

; Voice: MArg a voice command (SoundStartVoice).
Voice:
    rep #$20
    lda MVLeft
    sep #$20
    bne :+
    lda MVFlags                 ; nothing plays, nothing waits: no priority
    and #$01
    bne :+
    stz MVPri
:   lda MArg                    ; the second set: $72-$93 on stages $0C up
    cmp #$72
    bcc @first
    cmp #$94
    bcs @first
    lda SND_ZSTAGE
    and #$7F
    cmp #$0C
    bcc @first
    lda MVFlags
    ora #$80
    sta MVFlags
    rep #$20
    lda MArg
    and #$00FF
    sec
    sbc #$0072
    tax
    sep #$20
    lda f:SndTables+T_V2PRI,x
    bra @pri
@first:
    lda MVFlags
    and #$7F
    sta MVFlags
    lda MArg
    cmp #$EA
    bcc :+
    lda #0                      ; past the tables (the original reads on past them; no voice is sent so)
    bra @pri
:   rep #$20
    lda MArg
    and #$00FF
    sec
    sbc #$0062
    tax
    sep #$20
    lda f:SndTables+T_V1PRI,x
@pri:
    cmp MVPri
    bcs @play
    lda MVFlags
    bne :+
    stz MC                      ; dropped: C 0
    rts
:   lda MVPri
@play:
    sta MVPri
    rep #$20                    ; ad_stop, then the play: the clip's frames
    stz MVLeft
    sep #$20
    lda MCtx
    cmp #$FF
    beq @none
    lda MArg
    cmp #$EA
    bcs @none
    rep #$20                    ; T_FRAMES + context x 272 + (command - $62) x 2
    lda MCtx
    and #$00FF
    xba                         ; x256
    sta MTmp
    lda MCtx
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    clc
    adc MTmp                    ; x272
    sta MTmp
    lda MArg
    and #$00FF
    sec
    sbc #$0062
    asl a
    clc
    adc MTmp
    tax
    lda f:SndTables+T_FRAMES,x
    sta MVLeft
    sep #$20
@none:
    stz MVFlags
    rts

; Tick: MArg the pause bit (SoundDriverTick, and the ADPCM unit's frame).
Tick:
    lda MArg
    cmp MPaused
    beq @same
    sta MPaused
    cmp #0                      ; (a store sets no flags)
    beq @goon
    rep #$20                    ; pausing: ADPCM stopped, effect $53
    stz MVLeft
    sep #$20
    lda #$53
    jsr Command
    bra @same
@goon:
    stz MCmd6                   ; going on: channels 6 and 7 let go
    stz MCmd7
    stz MPri6
    stz MPri7
    lda MOn
    and #$3F
    sta MOn
@same:
    lda MPaused
    beq @run
    rep #$20                    ; paused: ADPCM stopped; only channels 6 and 7 run
    stz MVLeft
    sep #$20
    bra @effects
@run:
    lda MFading                 ; the fade's step
    beq @music
    dec MFadeStep
    bne @music
    lda #$10
    sta MFadeStep
    inc MFading
    lda MFading
    cmp #$14
    bne @music
    stz MFading
    lda MOn
    and #$C0
    sta MOn
@music:
    lda MOn
    and #$01
    beq @effects
    rep #$20
    lda MLeft0
    cmp #$FFFF
    beq :+
    dec MLeft0
    bne :+
    sep #$20
    lda MOn
    and #$FE
    sta MOn
:   sep #$20
@effects:
    lda MOn
    and #$40
    beq @seven
    rep #$20
    lda MLeft6
    cmp #$FFFF
    beq :+
    dec MLeft6
    bne :+
    sep #$20
    lda MOn
    and #$BF
    sta MOn
    stz MCmd6
    stz MPri6
:   sep #$20
@seven:
    lda MOn
    and #$80
    beq @adpcm
    rep #$20
    lda MLeft7
    cmp #$FFFF
    beq :+
    dec MLeft7
    bne :+
    sep #$20
    lda MOn
    and #$7F
    sta MOn
    stz MCmd7
    stz MPri7
:   sep #$20
@adpcm:
    rep #$20
    lda MVLeft
    beq :+
    dec MVLeft
:   sep #$20
    rts
