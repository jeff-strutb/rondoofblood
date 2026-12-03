; The sound driver's shared definitions: the block of memory the SA-1 (the game) and the S-CPU (the SPC700's
; keeper) share, the queue's kinds, and the driver's items. Read by snes/sound/spc/apu.s (the S-CPU's side) and
; snes/sound/spc/sound_calls.s (the game's side). The SPC700's own data is described in tools/snes/sound/spc_data.py.

; ---- The shared block: BW-RAM, seen by both processors at $40:xxxx ----
; 512 bytes before the MSU-1 player's block (snes/sound/msu.inc, $401F00). The S-CPU also sees its first page
; through the BW-RAM window at $6000 (block 0, as the boot record has it): SND_DP, its direct page there.
.ifndef SND_BLOCK
SND_BLOCK       = $401D00
.endif
.ifndef SND_DP
SND_DP          = $7D00
.endif
SND_RING        = SND_BLOCK + $100      ; 32 entries of 2 bytes, kind and value, written by the SA-1
SND_RING_MASK   = $3F

; written by the SA-1 (the game)
SB_HEAD         = $00   ; the ring's next free entry: 0, 2, ... $3E
SB_DROPPED      = $02   ; items lost because the ring was full
SB_POSTED       = $04   ; items posted, counted after the entry is in
SB_TMPV         = $08   ; the SA-1's post routine's work bytes
SB_TMPK         = $09
; written by the S-CPU
SB_TAIL         = $01   ; the ring's next entry to take
SB_READY        = $03   ; 1 once the SPC700 driver runs; 0 if it never answered
SB_DONE         = $05   ; the SB_POSTED the S-CPU had taken and finished when it last looked
SB_BUSY         = $06   ; the in-game voice plays or is about to (BiosAdStat's answer, with POSTED against DONE)
SB_CTX          = $07   ; the context of the voices loaded, $FF none
; the S-CPU's own (apu.s)
SB_COUNT        = $10   ; the count of the last item sent to the driver
SB_INFL         = $11   ; an item sent and not yet answered
SB_INFL_TYPE    = $12   ; its kind: 0 a command, 1 an in-game voice's play, 2 another
SB_INFL_CMD     = $13   ; the command
SB_QHEAD        = $14   ; the queue of items for the driver: 4 bytes each (port 1, port 2, port 3, kind)
SB_QTAIL        = $15
SB_SET          = $16   ; 2: the sample set in the driver ($FFFF none)
SB_PRI          = $18   ; SoundVoicePriority
SB_FLAGS        = $19   ; SoundVoiceFlags (bit 7 the second set)
SB_PAUSE        = $1A   ; the pause bit last given the driver
SB_VOICEQ       = $1B   ; in-game voice plays queued or in flight
SB_S2           = $1C   ; the context is a second-set one
SB_DEAD         = $1D   ; frames an item has gone unanswered
SB_TRIES        = $1E   ; 2: tries left for this frame
SB_PTR          = $20   ; 3: a long pointer into the ROM data
SB_TMP          = $24   ; 8: work (the ring's dispatch and the queue's put)
SB_V            = $2C   ; 8: work (the voice side, the blob sender)
SB_P2           = $34   ; 4: the set list pointer while a clip is sent, and the clip count
SB_SRC          = $38   ; 1: SB_PTR is an offset in spc_msu.bin (the MSU-1's data, at SpcMsuBase) and NEXTBYTE reads the MSU-1's data port; 0: SB_PTR is a ROM address
SB_Q            = $40   ; the queue: 32 entries

SB_Q_ENTRIES    = 32
SB_Q_MASK       = $7F

; ---- the kinds of the SA-1's ring ----
SK_CMD          = 0     ; value: a sound command (the original's SoundCommand)
SK_VOICE_SET    = 1     ; value: the voices' context key: image | second set << 6 | character << 7 (AdpcmLoad)
SK_LOAD_SET     = 2     ; value: the context's set to load (0 is the first, AdpcmLoad's own)
SK_VOICE_STOP   = 3     ; the in-game voice stopped (ad_stop)
SK_MVOL         = 4     ; value: the S-DSP's main volume

; ---- the driver's items (port 2; driver.asm has them in full) ----
SI_COMMAND      = $00
SI_MVOL         = $04
SI_START        = $08
SI_LOAD         = $10
SI_VOICE_STOP   = $20
SI_VOICE_PLAY   = $40   ; + the pitch's high 4 bits
SI_PAUSE        = $80   ; + the pause bit

SPC_RAM_CODE    = $0600 ; where the driver's code goes and starts
