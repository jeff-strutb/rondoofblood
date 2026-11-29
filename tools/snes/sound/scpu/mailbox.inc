; mailbox.inc -- the sound mailbox: how the SA-1's game asks for sound, music and CD audio, and what the
; S-CPU, which alone reaches the SPC700's ports and the MSU-1, tells it back. docs/rondo/snes/SOUND.md,
; "The mailbox", is the full description; this file is the interface both sides assemble with.
;
; One ring of two-byte requests, in the order the game made them (a sound command, a frame tick and a CD
; play keep their order). The SA-1 writes an entry at MbHead and then moves MbHead on; the S-CPU reads
; from MbTail up to MbHead once a frame (SoundService) and moves MbTail on. Each side writes only its own
; index. Full (MbHead + 1 = MbTail), the SA-1 waits: the S-CPU empties it every frame.
;
; Where it lives: SND_MBOX, 192 bytes both processors reach. The default is $00:3700-$37BF of the SA-1's
; I-RAM (on both buses), with the SA-1's sound model (sa1/soundcall.s) after it at $37C0; the runtime's
; owner places them (define SND_MBOX before including this file to move it). The test carts, which have
; no SA-1, put them in work RAM.

.ifndef SND_MBOX
SND_MBOX = $003700
.endif

MbHead      = SND_MBOX + $00    ; SA-1 writes: the next entry it fills (0-15)
MbTail      = SND_MBOX + $01    ; S-CPU writes: the next entry it reads (0-15)
MbStatus    = SND_MBOX + $02    ; S-CPU writes, each frame: see MBS_ below
MbVoice     = SND_MBOX + $03    ; S-CPU writes: the last ADPCM voice command the sound driver passed on
MbDataOwner = SND_MBOX + $04    ; the MSU-1 data port's user (MBD_ below): see SOUND.md, "MSU-1"
MbCdTrack   = SND_MBOX + $05    ; S-CPU writes: the CD track (game numbering) playing, $FF none
MbAudioFrames = SND_MBOX + $06  ; S-CPU writes: 16-bit, frames since the MSU-1 track started (for a scene's sync)
MbVoiceMiss = SND_MBOX + $08    ; S-CPU writes: the last voice command it had no clip for
MbRing      = SND_MBOX + $40    ; 64 entries of 2 bytes: kind, value (a frame's burst of commands fits)
MB_ENTRIES  = 64

; Kinds. Each names the original call it stands for.
MB_SOUND    = $00   ; SoundCommand: value the command (SoundStopAll: $FF, the same stop)
MB_TICK     = $01   ; SoundFrameTick: value bit 0 the game's zPaused bit 0
MB_CDONCE   = $02   ; CdPlayOnce: value the game's track (CdTrackTable index)
MB_CDREPEAT = $03   ; CdPlayRepeat, CdPlayAgain: value the track
MB_CDSEEK   = $04   ; CdSearchTrack: value the track; the MSU-1 opens it so its play starts at once
MB_CDFADE   = $05   ; cd_fade: value the fade ($00 off, $08 6.0 s, $0C 2.5 s; bit 1 the voice's, else the CD's)
MB_CDSTOP   = $06   ; cd_pause: the CD's audio stops
MB_VOICE    = $10   ; AdpcmLoad: value the image | the second set << 6 (zStage & $7F >= $0C) | zCharacter bit 0 << 7;
                    ; posted at every call, "already there" too. The voices themselves come as MB_SOUND $62 up.
MB_STREAM   = $11   ; AdpcmPlayFromDisc (a scene's voice line): value its record (0-6); MSU-1 track 100 + it
MB_VOICESTOP = $12  ; ad_stop: a voice line playing stops
MB_STREAMSEEK = $13 ; a scene's voice line opened ahead (no original call: the scene engine's port posts it
                    ; at the scene's load, so the line starts on its frame; SOUND.md, "Cutscene voices")

; MbStatus bits
MBS_MSU     = $01   ; an MSU-1 is there
MBS_CD      = $02   ; the MSU-1's audio is playing (a CD track or a voice line)
MBS_SPC     = $04   ; the sound driver is running
MBS_FADING  = $08   ; a fade is going

; MbDataOwner
MBD_NONE    = $00
MBD_VIDEO   = $01   ; the scene engine streams pictures from the MSU-1 data port
