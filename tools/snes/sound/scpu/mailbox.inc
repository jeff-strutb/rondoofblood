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
MbCdTrack   = SND_MBOX + $05    ; S-CPU writes: the MSU-1 track open, $FF none
MbAudioFrames = SND_MBOX + $06  ; S-CPU writes: 16-bit, frames since the MSU-1 track started (for a scene's sync)
MbVoiceMiss = SND_MBOX + $08    ; S-CPU writes: the last voice command it had no clip for
MbRing      = SND_MBOX + $40    ; 64 entries of 2 bytes: kind, value (a frame's burst of commands fits)
MB_ENTRIES  = 64

; Kinds: what the S-CPU is asked to do, in SNES terms (SOUND.md, section 10). The MSU-1 tracks are fixed at build
; time (sndgame.py: the game's tracks and voice lines by msu.py's and adpcm.py's numbering).
MB_SOUND    = $00   ; a sound command to the SPC700's driver: value the command
MB_TICK     = $01   ; a tick of the driver: value bit 0 the game's pause bit
MB_MSU_PLAY = $02   ; value an MSU-1 track: played once, at full volume
MB_MSU_LOOP = $03   ; value an MSU-1 track: played repeating, at full volume
MB_MSU_OPEN = $04   ; value an MSU-1 track: opened ahead, so its play starts at once
MB_MSU_FADE = $05   ; value a fade's length in frames / 2: the music (a track, not a voice line) fades to silence
MB_MSU_STOP = $06   ; the music stops (a voice line playing goes on)
MB_LINE_FADE = $07  ; value frames / 2: the voice line fades to silence
MB_MSU_FULL = $08   ; the music's fade off: full volume (a voice line playing is left as it is)
MB_VOICE_SET = $10  ; value the in-game voices' context (bits 0-6: their clips in the voices file); bit 7 a new
                    ; image, which stops the voice playing. The voices themselves come as MB_SOUND $62 up.
MB_LINE_PLAY = $11  ; value an MSU-1 track: a voice line, played once
MB_VOICE_STOP = $12 ; the in-game voice and a voice line playing stop
MB_VOICE_PLAY = $14 ; value an in-game voice command ($62 up) the driver passes on (not held by music $60): played
                    ; by SoundStartVoice's priorities (the SA-1's model of the driver posts it after the MB_SOUND,
                    ; so the S-CPU needs no answer from the driver: SOUND.md 11)
MB_LINE_OPEN = $13  ; value an MSU-1 track: a voice line opened ahead (the scene engine's port posts it at the
                    ; scene's load, so the line starts on its frame; SOUND.md, "Cutscene voices")

; MbStatus bits
MBS_MSU     = $01   ; an MSU-1 is there
MBS_CD      = $02   ; the MSU-1's audio is playing (a CD track or a voice line)
MBS_SPC     = $04   ; the sound driver is running
MBS_FADING  = $08   ; a fade is going

; MbDataOwner
MBD_NONE    = $00
MBD_VIDEO   = $01   ; the scene engine streams pictures from the MSU-1 data port
