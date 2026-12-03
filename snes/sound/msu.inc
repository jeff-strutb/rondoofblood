; The MSU-1 player's shared definitions: the numbering of the tracks, the command codes, and the block of
; memory the SA-1 (the game) and the S-CPU (the player) share. Read by snes/sound/msu.s (the S-CPU's side),
; snes/sound/cd_calls.s (the game's side) and tools/snes/sound/msu_tracks.py (which makes the tracks).
; Plain `NAME = value` lines only: the Python reads them.

; ---- Track numbers (the MSU-1's, the N of rondo-N.pcm) ----
MSU_GAME_TRACKS   = 20          ; the game's CD tracks 0-19 (CdTrackTable)
MSU_TRACK_BASE    = 1           ; game CD track t is MSU-1 track MSU_TRACK_BASE + t  (1-20)
MSU_SPEECH_STREAMS = 7          ; AdpcmStreamRecords 0-6: the cutscenes' streamed speech
MSU_SPEECH_BASE   = 100         ; speech stream n is MSU-1 track MSU_SPEECH_BASE + n  (100-106)
MSU_PC_TRACK_OLD_CARD = 17      ; the game track PlayCdTrack (the old-card warning's music) plays

; ---- Volume ----
MSU_FULL          = $80         ; the register value that is the original's full CD volume (0.502 of full scale; the
                                ; speech streams are scaled in msu_tracks.py to match it)
MSU_FADE_FAST     = 150         ; cd_fade type $0C: 2.5 s, in 60 Hz frames
MSU_FADE_SLOW     = 361         ; cd_fade type $08: 6.0 s

; ---- Commands: the first byte of a queue entry ----
MC_NOP            = $00
MC_PLAY_ONCE      = $01         ; a,b = MSU-1 track (low, high): select it and play it once
MC_PLAY_REPEAT    = $02         ; the same, repeating (from the track's loop point)
MC_OPEN           = $03         ; a,b = track: select it so a later play of it starts at once; no sound
MC_STOP           = $04         ; stop at once (the original's cd_pause); the next play starts from the beginning
MC_PAUSE          = $05         ; stop, keeping the place
MC_RESUME         = $06         ; carry on from the place MC_PAUSE kept
MC_FADE           = $07         ; a,b = frames (low, high): the volume falls linearly to 0 and stays there
MC_VOLUME         = $08         ; a = register value 0-255: set at once, ending any fade (cd_fade 0 is MSU_FULL)
MC_STOP_LINE      = $09         ; stop, but only if what is selected is a speech track (ad_stop on a streamed line)
MC_FADE_MUSIC     = $0A         ; as MC_FADE, only if what is selected is a game track (cd_fade types $08, $0C)
MC_FADE_LINE      = $0B         ; as MC_FADE, only if what is selected is a speech track (cd_fade types $0A, $0E)

; ---- The shared block: BW-RAM, seen by both processors at $40:xxxx ----
; BW-RAM block 0 is also what the boot record ($6000-$6020) lives in; this block is at the end of it.
.ifndef MSU_BLOCK
MSU_BLOCK         = $401F00     ; 256 bytes, zeroed by MsuInit
.endif

; written by the SA-1 (the game)
MsuHead           = MSU_BLOCK + $00     ; the ring's next free entry: 0, 4, ... $3C
MsuDropped        = MSU_BLOCK + $02     ; commands lost because the ring was full
MsuLast           = MSU_BLOCK + $08     ; the last game track asked for (the original's zCdTrack, $9C); $FF none
; written by the S-CPU (the player); the game may read them
MsuTail           = MSU_BLOCK + $01     ; the ring's next entry to take
MsuPresent        = MSU_BLOCK + $03     ; 1 when the MSU-1 answered "S-MSU1"
MsuStatus         = MSU_BLOCK + $04     ; bit 0 playing, 1 repeating, 2 the track could not be opened, 3 fading,
                                        ; 4 paused, 5 a track is being opened
MsuTrack          = MSU_BLOCK + $05     ; word: the MSU-1 track last selected
MsuVolume         = MSU_BLOCK + $07     ; the volume register's value
MsuHwStatus       = MSU_BLOCK + $09     ; $2000 as read in the last frame's service
; the player's own
MsuSelWait        = MSU_BLOCK + $10     ; 0, or the frames a track select has been waited on, counting from 1
MsuSelCtl         = MSU_BLOCK + $11     ; the control byte to write when the select is done; $FF none (MC_OPEN)
MsuSelTrack       = MSU_BLOCK + $12     ; word
MsuOpenFresh      = MSU_BLOCK + $14     ; 1: the selected track is open and has not been played
MsuCtl            = MSU_BLOCK + $15     ; the control byte last written
MsuFadeLeft       = MSU_BLOCK + $16     ; word: frames of fade to go
MsuFadeStep       = MSU_BLOCK + $18     ; word: the volume's fall a frame, 8.8
MsuVol16          = MSU_BLOCK + $1A     ; word: the volume 8.8 (high byte is the register's)
MsuPausedCtl      = MSU_BLOCK + $1C     ; the control byte MC_PAUSE interrupted
MsuBudget         = MSU_BLOCK + $1D     ; commands left to take this frame
MsuRing           = MSU_BLOCK + $40     ; 16 entries of 4 bytes: command, a, b, 0

MSU_STATUS_PLAYING = $01
MSU_STATUS_REPEAT  = $02
MSU_STATUS_ERROR   = $04
MSU_STATUS_FADING  = $08
MSU_STATUS_PAUSED  = $10
MSU_STATUS_OPENING = $20

MSU_RING_MASK     = $3F         ; 16 entries of 4 bytes
MSU_SELECT_TIMEOUT = 120        ; frames to wait for a track select before the track counts as missing
MSU_PER_FRAME     = 4           ; commands the player takes in one frame's service
