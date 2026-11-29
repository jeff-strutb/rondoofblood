; snd.s -- the game's sound, CD audio and ADPCM calls, native, on the SA-1: they post requests in SNES terms to the
; sound mailbox (tools/snes/sound/scpu/mailbox.inc), which the S-CPU drains once a frame (sndscpu.s: the SPC700
; driver, the MSU-1). docs/rondo/snes/SOUND.md is the design (sections 3 and 10); the model that returns
; SoundCommand's C and V (whether the driver took the command, as game code in other stages reads it) is
; tools/snes/sound/sa1/soundcall.s, assembled here into its own bank (SNDBANK, layout.py) with its tables
; (build/snes/sound/soundcall.bin) and the build's sound tables (sndgame.bin: the MSU-1 track of each of the game's
; tracks and voice lines).
;
; Where things are: the mailbox at BW-RAM $40:0700 (192 bytes) and the model's state at $40:07C0 (64), which the
; translated game reaches with its data bank $40 and the S-CPU long; zStage in the game's zero page (I-RAM, D 0).
; No PC Engine call shape is kept: what the translated game read of the original calls' returns
; (tools/snes/sound/callreaders.py) is read only by the routines hand-ported in sndgame.s.

.p816
.smart -

SND_MBOX   = $0700              ; (bank $40: the game's data bank)
SND_MODEL  = $07C0
SND_ZSTAGE = $81                ; zStage (ram.inc), in the zero page
SG_TRACKS = 0                   ; sndgame.bin (tools/snes/sound/sndgame.py): the game's tracks' MSU-1 tracks
SG_LINES  = 20                  ; the voice lines' MSU-1 tracks

.include "native.inc"
.include "ram.inc"

.export Native_SoundFrameTick, Native_SoundCommand, Native_SoundStopAll, Native_AdpcmLoad
.export Native_CdSearchTrack, Native_CdPlayOnce, Native_CdPlayRepeat, Native_CdPlayAgain, Native_AdpcmPlayFromDisc
.export NativeMusicFade, NativeMusicFull, NativeMusicStop, NativeSndInit, SndGame

.segment "GAME"
.a8
.i8

; SoundFrameTick (0043:366), from the frame interrupt (frame.s): busy, nothing; else the tick posted between setting
; and clearing zSoundBusy (game state: SoundCommand reads it). X, Y kept.
.a8
.i8
Native_SoundFrameTick:
    lda z:zSoundBusy
    bne @busy
    lda #$80
    sta z:zSoundBusy
    lda z:zPaused
    jsl SndFrameTickFar
    stz z:zSoundBusy
@busy:
    rts

; SoundCommand (0043:393): A the command. Dropped while zSoundBusy bit 7 is set (N and V from it, Z from A AND it,
; as its BIT leaves them); else posted, C and V the model's (the driver took it or not). A, X and Y kept.
.a8
.i8
Native_SoundCommand:
    bit z:zSoundBusy
    bmi @out
    pha
    lda #$80
    sta z:zSoundBusy
    pla
    jsl SndCommandFar           ; C and V the original's driver's
    stz z:zSoundBusy            ; (A and the flags kept)
@out:
    rts

; SoundStopAll (0043:33F): posted. A, X and Y kept.
.a8
.i8
Native_SoundStopAll:
    jsl SndStopAllFar
    rts

; AdpcmLoad (0048:643): A the ADPCM image. The game's zMusicWanted; the in-game voices' context posted at every call
; ("already there" too: the set goes with zStage, and whether the image is new decides whether the voice playing
; stops: soundcall.s SndAdpcmLoad) from the image, the second set (zStage AND $7F from $0C) and zCharacter bit 0.
; A, X and Y kept.
.a8
.i8
Native_AdpcmLoad:
    pha
    sta f:NativeScratch
    lda z:zStage
    and #$7F
    cmp #$0C
    lda f:NativeScratch
    and #$3F
    bcc :+
    ora #$40
:   sta f:NativeScratch
    lda z:zCharacter
    lsr a
    lda f:NativeScratch
    bcc :+
    ora #$80
:   jsl SndAdpcmLoadFar
    pla
    sta z:zMusicWanted
    rts

; CD audio (disc_load.s): the game's track (0-19) is MSU-1 track SndGame[track] (the build's table); zCdTrack keeps
; the MSU-1 track asked for, for CdPlayAgain. CdSearchTrack (0048:79E): $FF nothing; else the track opened ahead.
; CdPlayOnce, CdPlayRepeat: A the game's track, played once or repeating. CdPlayAgain: zCdTrack again, repeating.
; X and Y kept.
.a8
.i8
Native_CdSearchTrack:
    cmp #$FF
    beq @out
    phy
    jsr MsuTrack
    sta z:zCdTrack
    ldy #MB_MSU_OPEN
    jsl SndPostFar
    ply
@out:
    rts
.a8
.i8
Native_CdPlayOnce:
    phy
    jsr MsuTrack
    sta z:zCdTrack
    ldy #MB_MSU_PLAY
    jsl SndPostFar
    ply
    rts
.a8
.i8
Native_CdPlayRepeat:
    phy
    jsr MsuTrack
    bra CdLoop
.a8
.i8
Native_CdPlayAgain:
    phy
    lda z:zCdTrack
CdLoop:
    sta z:zCdTrack
    ldy #MB_MSU_LOOP
    jsl SndPostFar
    ply
    rts

; MsuTrack: A the game's track: A its MSU-1 track. X kept.
MsuTrack:
    phx
    tax
    lda f:SndGame+SG_TRACKS,x
    plx
    rts

; AdpcmPlayFromDisc (0048:6EB): A the voice line's record (0-6): its MSU-1 track (SndGame), played once. X, Y kept.
.a8
.i8
Native_AdpcmPlayFromDisc:
    phx
    phy
    tax
    lda f:SndGame+SG_LINES,x
    ldy #MB_LINE_PLAY
    jsl SndPostFar
    ply
    plx
    rts

; NativeMusicFade: A a fade's length in frames / 2: the music fades to silence (the card's cd_fade with bit 3 and
; not bit 1: the CD's). NativeMusicFull: the fade off, the music at full volume (cd_fade 0). NativeMusicStop: the
; music stops (the card's cd_pause). A, X and Y kept.
.a8
.i8
NativeMusicFade:
    phy
    ldy #MB_MSU_FADE
    jsl SndPostFar
    ply
    rts
.a8
.i8
NativeMusicFull:
    phy
    ldy #MB_MSU_FULL
    jsl SndPostFar
    ply
    rts
.a8
.i8
NativeMusicStop:
    phy
    ldy #MB_MSU_STOP
    jsl SndPostFar
    ply
    rts

; At the SA-1's boot (sa1.s): the model's state, empty (SoundDrvInit).
NativeSndInit:
    jsl SndModelInitFar
    rts

.segment "SNDBANK"
; (SndTables, soundcall.bin, is sndtab.s's: soundcall.s imports it)
SndGame:
    .incbin "sndgame.bin"

; the far entries (the game calls from its own bank); the data bank stays the game's $40
.a8
.i8
SndCommandFar:
    jsr SndCommand
    rtl
SndFrameTickFar:
    jsr SndFrameTick
    rtl
SndStopAllFar:
    jsr SndStopAll
    rtl
SndAdpcmLoadFar:
    jsr SndAdpcmLoad
    rtl
SndModelInitFar:
    jsr SndModelInit
    rtl
; A the value, Y the kind: an entry posted. Every register and flag kept.
SndPostFar:
    php
    sep #$20
    rep #$10
    phx
    phy
    pha
    tya
    xba                         ; B the kind
    lda 1,s                     ; A the value
    jsr Post
    pla
    ply
    plx
    plp
    rtl

.include "soundcall.s"
