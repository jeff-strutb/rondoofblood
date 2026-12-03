; The original's sound calls, as the converted game code calls them: each posts a request in the ring the S-CPU's
; snes/sound/spc/apu.s takes (apu.inc), instead of driving the PC Engine's sound driver and ADPCM unit. This is the
; SA-1's side. Nothing here waits: a full ring loses the request and counts it (SB_DROPPED).
;
; Conventions (as snes/game/huc.inc and the converted routines): 8-bit A, X and Y on entry and exit; every access to the
; shared block is long, so the data bank and the direct page do not matter there (the game's own variables, zStage and
; the like, are read as the converted routines read them: state.inc's addresses, data bank 0). The original's calls
; kept X and Y and left A and the flags to the driver's path; here A, X and Y are all kept, C and V are the caller's, and N
; and Z are A's (the original's wrapper left them from its restored bank, which no caller is known to read).
;
; ENTRY POINTS (the original's, with the PC Engine bank:address; "run" is the address in the disassembly)
;   SoundCommand      A command. 0043:393 (69:4393). The command to the driver: $01-$54 an effect, $55-$61 a
;                     piece of PSG music, $62-$E9 an in-game voice, $FC-$FF the controls ($FF stop all, $FE fade, $FD
;                     and $FC the balance table).
;   VecSoundCommand   0043:01B (69:401B), the kernel's vector: a jump to SoundCommand.
;   SoundStopAll      0043:33F (69:433F). Command $FF. The original's exit flags: N and Z from X.
;   VecSoundStopAll   0043:01E (69:401E).
;   SoundFrameTick    0043:366 (69:4366). The frame interrupt's tick of the driver. Nothing here: the SPC700 ticks itself
;                     from its timer at the PC Engine's frame rate. A return.
;   AdpcmLoad         A the ADPCM image, 0048:643 (6A:6E43). Loads the stage's voices: the sample set of the voices that
;                     image (with the stage's and character's second-set bit) can play. Nothing if it is the one
;                     already loaded (zMusicWanted, as the original). Exit as the original: A kept and Z, C set if
;                     already; else A 0, N and Z as that, C set.
;   VecAdpcmLoad      0043:090 (69:4090).
;   AdpcmLoadFixed    0048:69D (6A:6E9D). The same for the fixed image the menus and the stage-load screens use.
;   BiosAdStop        the System Card's ad_stop, $E042: stops the in-game voice (and, through MSU-1's BiosAdStopLine, a
;                     streamed speech line). Exit A 0.
;   BiosAdStat        the System Card's ad_stat, $E045: A nonzero while a voice plays or a request for one is not yet
;                     taken, or a speech line plays (BiosAdStatLine); X the same; N and Z from A.
; and two that the original has no call for:
;   SoundLoadSet      A the set's number within the voices' context (0 is the one AdpcmLoad loaded): loads another set
;                     of the same stage's voices, for a section whose clips were not in the first.
;   SoundSetVolume    A the main volume of the sound driver (the S-DSP's MVOL, 97 at the start).

.p816
.include "state.inc"
.include "apu.inc"

.export SoundCommand, VecSoundCommand, SoundStopAll, VecSoundStopAll, SoundFrameTick
.export AdpcmLoad, VecAdpcmLoad, AdpcmLoadFixed, BiosAdStop, BiosAdStat, SoundLoadSet, SoundSetVolume

.import BiosAdStopLine, BiosAdStatLine
.importzp SpcFixedImage

.segment "CODE"
.a8
.i8

; WHAT IT DOES: Puts one request in the ring, or counts it lost if the ring is full.
; HOW: the entry is written whole, then the head moves, then the post counter, so the S-CPU never sees half an entry
; and never counts one it cannot find.
; Entry: A the value, X the kind (apu.inc's SK_*). Exit: A, X and Y kept, flags kept.
SndPost:
.a8
.i8
    php
    sep #$30
.a8
.i8
    sta f:SND_BLOCK+SB_TMPV
    phx
    phy
    txa
    sta f:SND_BLOCK+SB_TMPK
    lda f:SND_BLOCK+SB_HEAD
    tax
    inc a
    inc a
    and #SND_RING_MASK
    cmp f:SND_BLOCK+SB_TAIL
    beq @full
    pha                         ; the new head
    lda f:SND_BLOCK+SB_TMPK
    sta f:SND_RING,x
    lda f:SND_BLOCK+SB_TMPV
    sta f:SND_RING+1,x
    pla
    sta f:SND_BLOCK+SB_HEAD
    lda f:SND_BLOCK+SB_POSTED
    inc a
    sta f:SND_BLOCK+SB_POSTED
    bra @out
@full:
    lda f:SND_BLOCK+SB_DROPPED
    inc a
    sta f:SND_BLOCK+SB_DROPPED
@out:
    ply
    plx
    lda f:SND_BLOCK+SB_TMPV
    plp
    rts

; @original SoundCommand 0043:393 (69:4393)
; WHAT IT DOES: Gives the sound driver a command.
; HOW: SndPost with the command kind.
; Entry: A command. Exit: A, X, Y kept; N and Z from A; C and V as the caller's.
SoundCommand:
.a8
.i8
    phx
    ldx #SK_CMD
    jsr SndPost
    plx
    ora #$00
    rts

; @original VecSoundCommand 0043:01B (69:401B)
; WHAT IT DOES: Goes to SoundCommand. Entry, exit: as SoundCommand.
VecSoundCommand:
.a8
.i8
    jmp SoundCommand

; @original SoundStopAll 0043:33F (69:433F)
; WHAT IT DOES: Stops every sound channel: command $FF.
; Entry: nothing. Exit: A, X, Y kept; N and Z from X; C and V as the caller's.
SoundStopAll:
.a8
.i8
    pha
    phx
    lda #$FF
    ldx #SK_CMD
    jsr SndPost
    plx
    pla
    inx                         ; N and Z from X, X kept
    dex
    rts

; @original VecSoundStopAll 0043:01E (69:401E)
; WHAT IT DOES: Goes to SoundStopAll.
VecSoundStopAll:
.a8
.i8
    jmp SoundStopAll

; @original SoundFrameTick 0043:366 (69:4366)
; WHAT IT DOES: Nothing. The original ran its driver's frame from the frame interrupt; the SPC700's driver runs its own
; from timer 2, at the PC Engine's frame rate. The game's pause bit (zPaused bit 0) reaches it through the S-CPU, which
; reads it each frame (apu.s).
; Entry: nothing. Exit: everything kept.
SoundFrameTick:
.a8
.i8
    rts

; WHAT IT DOES: Posts the voices' context for the image the S-CPU is to load: the key is the image, bit 6 if the stage is
; $0C or later (the second set of voices, SoundStartVoice's test), bit 7 for the second character (zCharacter bit 0).
; Entry: A the image. Exit: A the key, X and Y kept, flags changed.
PostVoiceSet:
.a8
.i8
    and #$3F
    pha
    lda zStage
    and #$7F
    cmp #$0C
    bcc @low
    lda 1,s
    ora #$40
    sta 1,s
@low:
    lda zCharacter
    and #$01
    beq @first
    lda 1,s
    ora #$80
    sta 1,s
@first:
    pla
    phx
    ldx #SK_VOICE_SET
    jsr SndPost
    plx
    rts

; @original AdpcmLoad 0048:643 (6A:6E43)
; WHAT IT DOES: Loads the stage's ADPCM image, unless it is the one loaded: here, posts the voices' context.
; HOW: zMusicWanted as the original's record of the image; PostVoiceSet.
; Entry: A the image. Exit: already loaded: A kept, N 0, Z 1, C 1 (the original's compare); else A 0, N 0, Z 1, C 1.
; X and Y kept.
AdpcmLoad:
.a8
.i8
    cmp zMusicWanted
    beq @same
    sta zMusicWanted
    jsr PostVoiceSet
    lda #$00
    sec
@same:
    rts

; @original VecAdpcmLoad 0043:090 (69:4090)
; WHAT IT DOES: Goes to AdpcmLoad.
VecAdpcmLoad:
.a8
.i8
    jmp AdpcmLoad

; @original AdpcmLoadFixed 0048:69D (6A:6E9D)
; WHAT IT DOES: Loads the fixed image: the $20 sectors from $20 past disc address $10AB. Here its voices' context is
; posted for the image spc_voices.py found at that place (SpcFixedImage).
; Entry: nothing. Exit: A 0, N 0, Z 1, C 1; X and Y kept.
AdpcmLoadFixed:
.a8
.i8
    lda #<SpcFixedImage
    jsr PostVoiceSet
    lda #$00
    sec
    rts

; @original BiosAdStop $E042 (the System Card's ad_stop)
; WHAT IT DOES: Stops the in-game voice, and a streamed speech line if one plays.
; Entry: nothing. Exit: A 0, N 0, Z 1; X, Y, C and V kept.
BiosAdStop:
.a8
.i8
    phx
    ldx #SK_VOICE_STOP
    lda #$00
    jsr SndPost
    plx
    jsr BiosAdStopLine
    lda #$00
    rts

; @original BiosAdStat $E045 (the System Card's ad_stat)
; WHAT IT DOES: Says whether ADPCM is playing: the in-game voice (playing, or a request for one posted and not yet
; finished with) or a streamed speech line.
; HOW: the S-CPU's busy byte, and its done counter against the post counter; BiosAdStatLine for the line.
; Entry: nothing. Exit: A nonzero when playing, X the same, N and Z from A; Y and V kept, C changed.
BiosAdStat:
.a8
.i8
    lda f:SND_BLOCK+SB_BUSY
    pha
    lda f:SND_BLOCK+SB_POSTED
    cmp f:SND_BLOCK+SB_DONE
    beq @settled
    pla
    lda #$01
    pha
@settled:
    jsr BiosAdStatLine
    ora 1,s
    plx                         ; (the byte pushed; X is the call's exit register, so it is not kept)
    tax
    ora #$00
    rts

; WHAT IT DOES: Asks for another sample set of the voices loaded.
; Entry: A the set number. Exit: A, X, Y kept.
SoundLoadSet:
.a8
.i8
    phx
    ldx #SK_LOAD_SET
    jsr SndPost
    plx
    rts

; WHAT IT DOES: Sets the sound driver's main volume.
; Entry: A the S-DSP's MVOL. Exit: A, X, Y kept.
SoundSetVolume:
.a8
.i8
    phx
    ldx #SK_MVOL
    jsr SndPost
    plx
    rts
