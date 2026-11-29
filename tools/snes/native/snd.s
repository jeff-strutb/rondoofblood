; snd.s -- the game's sound, CD audio and ADPCM calls, native, on the SA-1: they post to the sound mailbox
; (tools/snes/sound/scpu/mailbox.inc), which the S-CPU drains once a frame (sndscpu.s: the SPC700 driver, the
; MSU-1), and leave the RAM and registers the original's calls leave. docs/rondo/snes/SOUND.md is the design;
; the model that returns SoundCommand's C and V is tools/snes/sound/sa1/soundcall.s, assembled here into its own
; bank (SNDBANK, layout.py) with its tables (build/snes/sound/soundcall.bin).
;
; Where things are: the mailbox at BW-RAM $40:0700 (192 bytes) and the model's state at $40:07C0 (64), which the
; translated game reaches with its data bank $40 and the S-CPU long; zStage in the game's zero page (I-RAM, D 0).
; SndMpr (I-RAM $03A8): MPR4 at the call, given before each call to SoundCommand and SoundStopAll by the caller's
; translated copy (native.py snd_mprs), which the original's wrapper returns in A.

.p816
.smart -

SND_MBOX   = $0700              ; (bank $40: the game's data bank)
SND_MODEL  = $07C0
SND_ZSTAGE = $81                ; zStage (ram.inc), in the zero page

.include "native.inc"
.include "ram.inc"

SndMpr  = $0003A8               ; MPR4 at the call (native.py snd_mprs)

.export Native_SoundFrameTick, Native_SoundCommand, Native_SoundStopAll, Native_AdpcmLoad
.export Native_CdSearchTrack, Native_CdPlayOnce, Native_CdPlayRepeat, Native_CdPlayAgain
.export Bios_E018, Bios_E02D, NativeSndInit

.segment "GAME"
.a8
.i8

; SoundFrameTick (0043:366), from the frame interrupt (frame.s): busy returns with A zSoundBusy; else the tick
; posted between setting and clearing zSoundBusy. Exit: A the bank put back into MPR4 ($6C, the frame overlay's
; in the frame interrupt), N and Z from it; X, Y, C and V kept.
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
    lda #$6C
@busy:
    rts

; SoundCommand (0043:393): A the command. Dropped while zSoundBusy bit 7 is set (A kept, N and V from it, Z from
; A AND it, as BIT leaves them); else posted, the model's C and V, A the caller's MPR4 (SndMpr), N and Z from it;
; X and Y kept. zSoundBusy set and cleared around it, as the original's.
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
    stz z:zSoundBusy
    lda f:SndMpr                ; (C and V kept)
@out:
    rts

; SoundStopAll (0043:33F): posted. Exit: A the caller's MPR4, X and Y kept, N and Z from X (its last PLX); C and V
; as on entry (the model's stop gives none: SOUND.md).
.a8
.i8
Native_SoundStopAll:
    jsl SndStopAllFar
    lda f:SndMpr
    phx
    plx
    rts

; AdpcmLoad (0048:643): A the sound. Posted at every call ("already there" too: the S-CPU's voice side keeps the
; image, MB_VOICE: the sound | the second set << 6 (zStage AND $7F from $0C) | zCharacter bit 0 << 7). Already
; loaded (zMusicWanted): A kept, N 0, Z 1, C 1. Else zMusicWanted, zTemp00-01 at its record (AdpcmRecords + 4 x
; the sound), BiosAdpcmBusy 0; exit A 0, N 0, Z 1, C 1. Not written: the card's argument bytes (zBiosDl, zBiosCh,
; zBiosCl, zBiosAl, zBiosDh, zBiosBh, zBiosBl) and X, Y and V as its transfer leaves them, as LoadSceneScript leaves
; the card's (PLAN 5.1.2); the CD's pause before the load is not made (the voices play over the MSU-1's music:
; SOUND.md, ruling 1).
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
    cmp z:zMusicWanted
    beq @out
    sta z:zMusicWanted
    asl a
    asl a
    clc
    adc #<AdpcmRecords
    sta z:zTemp00
    lda #$00
    adc #>AdpcmRecords
    sta z:zTemp01
    stz a:BiosAdpcmBusy
    lda #$00
    sec
@out:
    rts

; CD audio (disc_load.s), the track and play mode the game keeps (zCdTrack, zCdPlayMode) and the request posted.
; CdSearchTrack (0048:79E): $FF does nothing (A kept, N 0, Z 1, C 1). Else posted (MB_CDSEEK); A 0, X and Y kept,
; N and Z from X.
.a8
.i8
Native_CdSearchTrack:
    cmp #$FF
    beq @out
    sta z:zCdTrack
    ldy #MB_CDSEEK
    jsl SndPostFar
    lda #$00
    cpx #$00
@out:
    rts

; CdPlayOnce (mode $42, MB_CDONCE), CdPlayRepeat ($41, MB_CDREPEAT), CdPlayAgain (zCdTrack, repeating). Exit: A 0
; (the fade's), X and Y kept.
.a8
.i8
Native_CdPlayOnce:
    pha
    lda #$42
    bra NativeCdPlay
.a8
.i8
Native_CdPlayAgain:
    lda z:zCdTrack
.a8
.i8
Native_CdPlayRepeat:
    pha
    lda #$41
.a8
.i8
NativeCdPlay:
    sta z:zCdPlayMode
    pla
    sta z:zCdTrack
    phy
    ldy #MB_CDREPEAT
    pha
    lda z:zCdPlayMode
    cmp #$42
    bne :+
    ldy #MB_CDONCE
:   pla
    jsl SndPostFar
    ply
    lda #$00
    rts

; cd_pause (E018): MB_CDSTOP. cd_fade (E02D): A the fade, MB_CDFADE. Exit A 0 (the card's: done at once).
.a8
.i8
Bios_E018:
    phy
    ldy #MB_CDSTOP
    jsl SndPostFar
    ply
    lda #$00
    rts
.a8
.i8
Bios_E02D:
    phy
    ldy #MB_CDFADE
    jsl SndPostFar
    ply
    lda #$00
    rts

; At the SA-1's boot (sa1.s): the model's state, empty (SoundDrvInit).
NativeSndInit:
    jsl SndModelInitFar
    rts

.segment "SNDBANK"
; (SndTables, soundcall.bin, is sndtab.s's: soundcall.s imports it)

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
