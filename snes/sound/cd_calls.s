; The original's CD music and streamed-speech calls, as the converted game code calls them: each posts the
; player's commands (snes/sound/msu.s) instead of driving the System Card. This is the SA-1's side. The S-CPU
; takes the commands in its frame housekeeping; nothing here waits.
;
; Conventions (as snes/game/huc.inc and the converted routines): 8-bit A, X and Y on entry and exit; the direct
; page is not used (every access is long, so the data bank and direct page do not matter); X and Y are kept (the
; original's CdPlay* push them too); A is 0 on exit unless noted, as the original's returns after cd_fade. Flags
; are not the original's: none of the callers below reads them (the loops that test the BIOS's answer, `tax / bne`,
; need only A, and these always answer 0).
;
; ENTRY POINTS
;   MsuPost            A command, X a, Y b: puts one command (msu.inc) in the queue. X and Y kept, A kept.
;   CdPlayOnce         A game CD track 0-19: play it once.            (0048:743)
;   CdPlayRepeat       A game CD track: play it, repeating.           (0048:74D)
;   CdPlayAgain        play the last track asked for, repeating.      (0048:74B)  Track: MsuLast.
;   CdSearchTrack      A game CD track, $FF none: open it so its play starts at once.   (0048:79E)
;   PlayCdTrack        play game track MSU_PC_TRACK_OLD_CARD (17) repeating: the old-card screen's music.  (0023:457)
;   AdpcmPlayFromDisc  A speech stream 0-6: play it once.             (0048:6EB)
;   BiosCdFade         A the card's cd_fade type: 0 full volume; $0C fade the CD in 2.5 s; $08 in 6.0 s; $0E and
;                      $0A the same for the ADPCM (a speech stream). Any other type does nothing.
;   BiosCdPause        stop the music (cd_pause; there it is a stop: the next cd_play starts at the span's start).
;   CdDriveRelease     the same entry: what a disc read did to CD audio. Call it where a converted load stands in
;                      for a cd_read, an AdpcmLoad or AdpcmLoadFixed that could find music playing.
;   BiosCdStat         A 0: the drive is idle (the loops that wait on it end at once).
;   BiosAdStopLine     stop, if a speech stream is the track selected. (The in-game voice half of ad_stop is the
;                      sound driver's, not the MSU-1's.)
;   BiosAdStatLine     A 1 if a speech stream is playing, else 0 (the status as of the S-CPU's last service).
;
; WHAT THE ORIGINAL DID, AND WHAT EACH CALL IS HERE
; The disc's CD audio plays by the card's cd_play ($E012, BiosCdPlay), from a six-byte record of a start and an
; end (CdTrackTable, $7250), in mode $41 (repeat) or $42 (once); CdPlayRepeat always follows it with cd_fade 0.
; The streamed speech plays by ad_cplay ($E03F) at rate $0E from AdpcmStreamRecords ($720D). The drive does one
; thing at a time, so a speech stream, a CD track and any disc read cut each other off; one MSU-1 audio stream
; does the same. The game never reads the CD's place.
;   Game routines (bank:address of the @routine; run address in the disassembly):
;     CdPlayOnce 0048:743, CdPlayRepeat 0048:74D, CdPlayAgain 0048:74B   all CD music. Callers: the stage's start
;         (StageStart 024D, CdPlayAgain after StageLoad's CdSearchTrack, or the boss's CdPlayRepeat), the scenes'
;         and the ending's script command (CdPlayOnce), the title and file menu (CdPlayRepeat $0E; MusicSelectStep
;         00DF:68B plays the chosen music once), stage objects that change the music (CdPlayRepeat $03 etc.).
;         Vectors VecCdPlayOnce 0043:0E4, VecCdPlayRepeat 0043:0E1, VecCdPlayAgain 0043:07B.
;     CdSearchTrack 0048:79E   seeks a track so its play starts at once; called by StageLoad 0048:57C for the stage's
;         track (StageTrack $7115 / StageTrackSecret $7126, $FF none).
;     PlayCdTrack 0023:457     the System Card 1.00 screen (OldCardMain 0023:000) plays game track 17 repeating.
;     AdpcmPlayFromDisc 0048:6EB, vector VecAdpcmPlayFromDisc 0043:0F0   the scenes' PlayAdpcm command (scenes
;         $02, $0C, $0E, $58, $5A, $5C, the attract and ending scripts). Waits for the drive, cutting CD music off
;         (cd_stat / cd_pause), then plays the stream once. Here: the stream's track plays at full volume.
;     FadeAndStopSound 0045:587 (vector VecFadeAndStopSound 0043:084)   cd_fade $0C unless zField8E bit 3 or 4 is
;         set, then sound command $FF (the SPC700's). Callers: Richter and Maria's death. Here the game side
;         calls BiosCdFade with $0C, then the sound driver's stop.
;     StageFadeTimer 024D:178 (copies 152D:06F, 03CD:168)   the stage-end countdown: cd_fade $0C when the count hits
;         zero by the first decrement, cd_fade 0 otherwise or at its end, unless zField8E bit 3 or 4 is set.
;     AdpcmLoad 0048:643, AdpcmLoadFixed 0048:69D   load the in-game voices' ADPCM bank; the drive wait is cd_stat
;         then cd_pause until it answers 0: that cut CD music off, at a stage's or the title's load. Here:
;         CdDriveRelease where the converted load would have found music playing.
;     EnterStageState 024E:02B (copies 152D:5A9, 03CD:7E0, 026D:7F2)   cd_pause when zStage is negative.
;     StagePauseCdThenStock 024D:7F3 (copies 152D:571, 03CD:7A8, 026D:7BA)   cd_pause when Richter dies.
;     MusicSelectStep 00DF:68B   cd_pause when the file menu changes the music, then a CdPlayOnce.
;   cd_fade ($E02D) callers, type $0C (2.5 s) unless noted: ModeAttractPlay 0045:1B6, AttractWaitStart 00C1:742,
;     FileMenuLeaveStep 00E0:31D, ContinueDeadFade152D 152E:77E, StageFadeTimer and its copies, FadeAndStopSound,
;     the doors and exits ExitByDoor0EBA 0EBA:7D5, ExitByDoor161F 161F:675, DoorWithSecret0EBB 0EBB:098,
;     StruckDoor12D0 12D0:501, StageDoorTouched 0250:1EF (copies 0270:211, 0320:493), GateWaitPlayer3CD 03D0:1E0,
;     StepScrollThenMoveOrFadeOut 025A:7DE, FlyInAndAnnounce025B 025B:36F, FadeOutWhenDoorHit051B 051D:421,
;     FadeCdAtListEnd07DB 07DB:2A2, WaitPlayerYThenFade0BFF 0BFF:621, and the SubStepPickupStart
;     routines, twelve of them (05CA:6D3, 072A:707, 088D:00E, 09EC:554, 0B4B:15E, 0CAA:71F, 0E0A:4E3,
;     0F6A:60F, 10CA:766, 13FA:729, 16CA:73F, 18DA:747: a pickup that starts script slot 5 or 8). Type 0: CdPlayRepeat, PlayCdTrack,
;     StageFadeTimer. Types $08, $0A and $0E are never used.
;   The in-game voices (SoundStartVoice 0053:3F0, SoundCheckPause 0053:4D4, SoundDriverTick 0053:521, KernelAdpcmPlay
;     0046:4CE, the stage 0A9C object routines) call ad_play, ad_stop and ad_stat for ADPCM voices: the SPC700's
;     (BRR), not the MSU-1's, and not mapped here.
;
; Numbering (msu.inc; the same numbers as tools/snes/sound/msu_tracks.py makes): game CD track t is MSU-1 track
; 1 + t (1-20); speech stream n is MSU-1 track 100 + n (100-106). The tracks loop to the start where repeated.

.p816
.include "msu.inc"

.export MsuPost
.export CdPlayOnce, CdPlayRepeat, CdPlayAgain, CdSearchTrack, PlayCdTrack, AdpcmPlayFromDisc
.export BiosCdFade, BiosCdPause, CdDriveRelease, BiosCdStat, BiosAdStopLine, BiosAdStatLine

.segment "CODE"
.a8
.i8

; WHAT IT DOES: Puts one command in the queue, or counts it lost if the ring is full.
; HOW: the entry is written whole, then the head moves, so the S-CPU never sees half an entry.
; Entry: A command, X a, Y b. Exit: A, X and Y kept; flags changed.
MsuPost:
.a8
.i8
    pha
    phx
    phy                         ; 1,s b; 2,s a; 3,s command
    lda f:MsuHead
    tax
    clc
    adc #$04
    and #MSU_RING_MASK
    cmp f:MsuTail
    beq @full
    pha                         ; the new head; the others move down: 2,s b; 3,s a; 4,s command
    lda 4,s
    sta f:MsuRing,x
    lda 3,s
    sta f:MsuRing+1,x
    lda 2,s
    sta f:MsuRing+2,x
    lda #$00
    sta f:MsuRing+3,x
    pla
    sta f:MsuHead
    bra @out
@full:
    lda f:MsuDropped
    inc a
    sta f:MsuDropped
@out:
    ply
    plx
    pla
    rts

; @original CdPlayAgain 6A:6F4B
; WHAT IT DOES: Plays the last track again, repeating.
; Entry: nothing. Exit: as CdPlayRepeat.
CdPlayAgain:
.a8
.i8
    lda f:MsuLast

; @original CdPlayRepeat 6A:6F4D
; WHAT IT DOES: Plays a CD track, repeating, at full volume (the original's cd_play $41, then cd_fade 0).
; Entry: A game track. A track of 20 or more, which the original would read the table past, is ignored.
; Exit: A 0, X and Y kept.
CdPlayRepeat:
    phx
    ldx #MC_PLAY_REPEAT
    bra CdPlayGo

; @original CdPlayOnce 6A:6F43
; WHAT IT DOES: Plays a CD track once, at full volume.
; Entry: A game track. Exit: as CdPlayRepeat.
CdPlayOnce:
.a8
.i8
    phx
    ldx #MC_PLAY_ONCE
CdPlayGo:
    phy
    cmp #MSU_GAME_TRACKS
    bcs @out
    sta f:MsuLast
    clc
    adc #MSU_TRACK_BASE
    pha
    txa                         ; the command
    plx                         ; the MSU-1 track, low
    ldy #$00
    jsr MsuPost
    lda #MC_VOLUME              ; cd_fade 0
    ldx #MSU_FULL
    ldy #$00
    jsr MsuPost
@out:
    lda #$00
    ply
    plx
    rts

; @original PlayCdTrack 80:4457
; WHAT IT DOES: The old-card screen's music: its record (073709 090061) is game track 17's span; repeating.
; Entry: nothing. Exit: as CdPlayRepeat.
PlayCdTrack:
.a8
.i8
    lda #MSU_PC_TRACK_OLD_CARD
    jmp CdPlayRepeat

; @original CdSearchTrack 6A:6F9E
; WHAT IT DOES: Opens a CD track so that its play starts at once. $FF does nothing and keeps the last track.
; Entry: A game track. Exit, $FF: A kept, Z 1, C 1 (the compare). Exit: A 0, X and Y kept.
CdSearchTrack:
.a8
.i8
    cmp #$FF
    beq @none
    phx
    phy
    cmp #MSU_GAME_TRACKS
    bcs @out
    sta f:MsuLast
    clc
    adc #MSU_TRACK_BASE
    tax
    lda #MC_OPEN
    ldy #$00
    jsr MsuPost
@out:
    lda #$00
    ply
    plx
@none:
    rts

; @original AdpcmPlayFromDisc 6A:6EEB
; WHAT IT DOES: Plays a cutscene's speech stream once, at full volume, cutting off whatever the MSU-1 plays.
; Entry: A stream 0-6 (AdpcmStreamRecords); a larger one is ignored. Exit: A 0, X and Y kept.
AdpcmPlayFromDisc:
.a8
.i8
    phx
    phy
    cmp #MSU_SPEECH_STREAMS
    bcs @out
    clc
    adc #MSU_SPEECH_BASE
    tax
    lda #MC_PLAY_ONCE
    ldy #$00
    jsr MsuPost
    lda #MC_VOLUME              ; the CD's fade must not leave the speech silent
    ldx #MSU_FULL
    ldy #$00
    jsr MsuPost
@out:
    lda #$00
    ply
    plx
    rts

; The System Card's cd_fade ($E02D).
; WHAT IT DOES: Type 0 puts the volume back to full; $0C and $08 fade the music to silence in 2.5 and 6.0 seconds;
; $0E and $0A the same for a speech stream. The track goes on playing at volume 0, as the CD did.
; Entry: A the type. Exit: A 0, X and Y kept.
BiosCdFade:
.a8
.i8
    phx
    phy
    pha                         ; the type, 1,s
    cmp #$00
    beq @full
    and #$08
    beq @out                    ; a type the game does not use
    lda 1,s
    and #$04
    beq @slow
    ldx #<MSU_FADE_FAST
    ldy #>MSU_FADE_FAST
    bra @which
@slow:
    ldx #<MSU_FADE_SLOW
    ldy #>MSU_FADE_SLOW
@which:
    lda 1,s
    and #$02
    beq @music
    lda #MC_FADE_LINE
    bra @post
@music:
    lda #MC_FADE_MUSIC
    bra @post
@full:
    lda #MC_VOLUME
    ldx #MSU_FULL
    ldy #$00
@post:
    jsr MsuPost
@out:
    pla
    lda #$00
    ply
    plx
    rts

; The System Card's cd_pause ($E018): a stop.
; Entry: nothing. Exit: A 0 (the answer the callers' loops wait for), X and Y kept.
BiosCdPause:
CdDriveRelease:
    phx
    phy
    lda #MC_STOP
    ldx #$00
    ldy #$00
    jsr MsuPost
    lda #$00
    ply
    plx
    rts

; The System Card's cd_stat ($E01B): the drive is never busy here.
; Entry: A the card's argument. Exit: A 0.
BiosCdStat:
.a8
.i8
    lda #$00
    rts

; The speech half of ad_stop ($E042).
; Entry: nothing. Exit: A 0, X and Y kept.
BiosAdStopLine:
.a8
.i8
    phx
    phy
    lda #MC_STOP_LINE
    ldx #$00
    ldy #$00
    jsr MsuPost
    lda #$00
    ply
    plx
    rts

; The speech half of ad_stat ($E045): whether a speech stream plays, as the S-CPU last saw it.
; Entry: nothing. Exit: A 1 or 0, X and Y kept.
BiosAdStatLine:
.a8
.i8
    lda f:MsuStatus
    and #MSU_STATUS_PLAYING
    beq @no
    lda f:MsuTrack+1
    bne @yes
    lda f:MsuTrack
    cmp #MSU_SPEECH_BASE
    bcc @no
@yes:
    lda #$01
    rts
@no:
    lda #$00
    rts
