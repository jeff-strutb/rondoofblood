; The game's mode loop: asm/rondo/system/game_mode.s converted for the SA-1 (the routines Stage 0 runs, and
; NextSubMode, which SetGameMode runs on into). The modes Stage 0 never runs are pending (their names are the
; dispatch table's), and so are ModeStageCleared and StageClearedNext (Stage 0 runs them once, a call an interrupt
; cut into: no case of it is recorded); so are the loads, the save and the sound the modes call. Conventions:
; snes/game/player_input.s's head; snes/game/huc.inc.
;
; The mode, stage and character bytes are in snes/game/map.d/batch5.map (absolute addresses, bank $00).
; The backup file's RAM image (the original's SaveBuffer, $7D00-$7D8F: three slots of $30 bytes) is not base RAM
; and not in the map; the one place a converted instruction reads it (ModeStageDone's last test of the bonus
; stage's flag, an instruction no recorded call runs) reads it at the port's own address below, which is at the end
; of the range of batch5.map and is not written by any routine here.

.p816
.include "state.inc"
.include "huc.inc"

.export FrameModeDispatch, ModeStageDone, ModeStage, StageClearBit
.export NextGameMode, SetGameMode, NextSubMode
.export ModeBoot, ModeLogo, ModeAttract, ModeAttractPlay, ModeStageLoad, StageEnterNext, ModeStageLoadScreens
.export ModeStageLoadContinue, ModeStageCleared, StageClearedNext, ModeDead, ModeBackToTitle, SaveProgress, SaveScore
.export ModeGameOverWait, ModeScreen, ModeEnding, ResetScoreCounters, FadeAndStopSound, StopSound
.import LoadSceneScript, AdpcmLoad
.import VecResetGameState, VecSoundStopAll, StageVec8000_050D, SaveSlotOffsets

; SaveBuffer and SaveScoreTotal are in state.inc: the backup file's RAM image is outside base RAM (snes/game/map.d/outside.map),
; in BW-RAM bank $42, reached with a long address.

.segment "CODE"
.a8
.i8

; @original FrameModeDispatch 69:5105
; WHAT IT DOES: Runs this frame's game mode.
; HOW: Counts zFrameTick, then jumps through GameModeHandlers (the disc's table at $510E, checked by
; gamedata.py) by zGameMode.
; Entry: nothing. Exit: as the handler leaves them; it is entered with A and X twice the mode, N and Z from it,
; C the mode's bit 7.
FrameModeDispatch:
    .a8
    .i8
    inc <zFrameTick
    lda zGameMode
    asl a
    tax
    jmp (GameModeHandlers,x)

GameModeHandlers:
    .addr ModeBoot, ModeLogo, ModeAttract, ModeAttractPlay, ModeStageLoad, ModeStage, ModeStageCleared
    .addr ModeDead, ModeGameOverWait, ModeScreen, ModeEnding

; @original ModeStageDone 69:5229
; WHAT IT DOES: The stage's overlay finished with a positive answer: goes on a mode, except on the bonus stage,
; which marks it and, unless the save slot's flag is set, loads the ending's scenes and goes to mode 9.
; HOW: Compares zStage; StageClearBit in StagesVisited; the save's flag at SaveScoreTotal + 6.
; Entry: from ModeStage. Exit: as what ran last.
ModeStageDone:
    .a8
    .i8
    lda zStage
    cmp #$8A
    beq @at0
@at2:
    jmp NextGameMode
@at0:
    jsr StageClearBit
    ora StagesVisited,x
    sta StagesVisited,x
    CALL VecResetGameState
    CALL VecSoundStopAll
    lda zSaveSlot
    bmi @at1
    CALL SaveProgress
    ldy zSaveSlot
    ldx SaveSlotOffsets,y
    lda f:SaveScoreTotal+6,x
    beq @at1
    jmp @at2
@at1:
    lda #$FF
    sta zCharacterLoaded
    lda #$5C
    CALL LoadSceneScript
    lda #$5D
    CALL LoadSceneScript
    lda #$09
    jmp SetGameMode

; @original ModeStage 69:5265
; WHAT IT DOES: Mode 5: a stage's frame. A negative answer goes to mode 7, a positive one to ModeStageDone. At
; zero, bits of zModeEvents ask for a boss's ADPCM and scene, a screen's scenes, or the stage's clear with the
; score saved.
; HOW: The overlay's first entry (the stage's frame, pending); bits 0, 1 and 2 of zModeEvents, each cleared as it
; is taken; A and the flags are kept across the tests that end in the RTS (BBR_KEEP, BBS_KEEP; the macros'
; own labels end a cheap local label's scope, so this routine's labels are named).
; Entry: nothing. Exit: as what ran last.
ModeStage:
    .a8
    .i8
    CALL StageVec8000_050D
    lda zModeDone
    bmi ModeStage_at0
    beq ModeStage_running
    jmp ModeStageDone
ModeStage_running:
    BBR_KEEP 0, zModeEvents, ModeStage_at1
    lda #$01
    trb zModeEvents
    lda #$22
    clc
    adc zCharacter
    CALL AdpcmLoad
    lda #$5E
    JUMP LoadSceneScript
ModeStage_at1:
    BBS_KEEP 1, zModeEvents, ModeStage_at2
    BBS_KEEP 2, zModeEvents, ModeStage_at3
    rts
ModeStage_at0:
    lda #$07
    jmp SetGameMode
ModeStage_at2:
    lda #$02
    trb zModeEvents
    CALL VecResetGameState
    lda #$FF
    sta zMusicWanted
    sta zCharacterLoaded
    lda zStage
    cmp #$04
    beq ModeStage_at4
    cmp #$07
    beq ModeStage_at5
    cmp #$09
    beq ModeStage_at6
    lda #$0E
    CALL LoadSceneScript
    lda #$0F
    CALL LoadSceneScript
    bra ModeStage_at7
ModeStage_at6:
    lda #$0C
    CALL LoadSceneScript
    lda #$0D
    CALL LoadSceneScript
    bra ModeStage_at7
ModeStage_at5:
    lda #$0A
    CALL LoadSceneScript
    lda #$0B
    CALL LoadSceneScript
    bra ModeStage_at7
ModeStage_at4:
    lda #$02
    CALL LoadSceneScript
    lda #$03
    CALL LoadSceneScript
ModeStage_at7:
    lda #$09
    jmp SetGameMode
ModeStage_at3:
    lda #$04
    trb zModeEvents
    jsr StageClearBit
    ora StagesVisited,x
    sta StagesVisited,x
    lda zSaveSlot
    bmi ModeStage_at8
    CALL SaveScore
ModeStage_at8:
    lda zCharacter
    asl a
    adc #$58
    CALL LoadSceneScript
    lda zCharacter
    asl a
    adc #$59
    CALL LoadSceneScript
    lda #$09
    jmp SetGameMode

; @original StageClearBit 69:5325
; WHAT IT DOES: Finds zStage's bit in the visited tables: the byte in X, the bit in A.
; HOW: Bits 2-4 of the stage give the byte, five further on for the second character; bits 0-1 the bit; a stage
; with bit 7 set takes the high nibble.
; Entry: nothing. Exit: A the bit, X the byte, Y zStage, N and Z from Y, or from the bit with bit 7 set; C and V
; clear, the add and the shifts never carrying. Clobbers zTemp00.
StageClearBit:
    .a8
    .i8
    lda #$00                    ; the original's CLA; the LDX sets the flags
    ldx zCharacter
    beq @at0
    lda #$05
@at0:
    sta <zTemp00
    lda zStage
    lsr a
    lsr a
    and #$07
    clc
    adc <zTemp00
    tax
    lda zStage
    and #$03
    tay
    lda #$01
@at2:
    dey
    bmi @at1
    asl a
    bra @at2
@at1:
    ldy zStage
    bpl @at3
    asl a
    asl a
    asl a
    asl a
@at3:
    rts

; @original NextGameMode 69:54B7
; WHAT IT DOES: Goes on to the next game mode.
; HOW: zGameMode plus one, into SetGameMode.
; Entry: nothing. Exit: A 0, N and Z from the new mode. X, Y, C and V kept.
NextGameMode:
    .a8
    .i8
    lda zGameMode
    inc a

; @original SetGameMode 69:54BA
; WHAT IT DOES: Sets the game mode, with its done flag and its sub-mode cleared.
; HOW: Writes zGameMode, clears zModeDone, then zGameSubMode and zSubStep.
; Entry: A mode. Exit: A 0. N, Z, C, V, X and Y kept.
SetGameMode:
    .a8
    .i8
    sta zGameMode
    stz zModeDone
    CLA_KEEP
    bra NextSubMode_at0

; @original NextSubMode 69:54C1
; WHAT IT DOES: Goes on to the next sub-mode. Nothing in the kernel reaches it; overlays may.
; HOW: zGameSubMode plus one, with zSubStep cleared.
; Entry: nothing. Exit: A the sub-mode, N and Z from it. X, Y, C, V kept.
NextSubMode:
    .a8
    .i8
    lda zGameSubMode
    inc a
NextSubMode_at0:
    sta zGameSubMode
    stz <zSubStep
    rts

; ---- The rest of asm/rondo/system/game_mode.s (every mode the file lacked, the save, the stock reset, the sound stop). ----
; The mode handlers keep the original's labels (_atN), which cross routines. Hardware: the card's screen size and
; fade, the vertical blank wait, the backup file, the scenes' loads, the ADPCM and the overlay's bank mapping
; (TAM, left out: the overlay called is a routine of the port, snes/game/hw/game_mode.txt).

; @disc bytes AttractStages 69:51B1 5

; @original ModeBoot 69:5124
; WHAT IT DOES: Mode 0: the boot overlay's frame, then the display off, the screen size set and on to the title; a
; negative zModeDone goes on to the title's sub-mode 3.
; HOW: Overlay frame, WaitVblankDisplayOff, the card's ex_scrsiz, SetGameMode.
; Entry: nothing. Exit, the overlay not done: as it leaves them, with A zModeDone, N and Z from it. Exit: A zModeDone,
; or 3 if it was negative; N and Z from A; X zModeDone; Y and C as ex_scrsiz leaves them; V as the overlay left it.
ModeBoot:
    .a8
    .i8
    CALL OverlayEntry0
    lda zModeDone
    bne ModeBoot_at0
    rts
ModeBoot_at0:
    CALL WaitVblankDisplayOff
    lda #$04
    sta zDisplayDelay
    lda #$05
    CALL BiosExScrSiz
    stz zStage
    lda #$FF
    sta zCharacterLoaded
    stz zCharacter
    ldx zModeDone
    lda #$02
    jsr SetGameMode
    txa
    bpl ModeBoot_at1
    lda #$03
    sta zGameSubMode
ModeBoot_at1:
    rts

; @original ModeLogo 69:514F
; WHAT IT DOES: Mode 1: the overlay's frame, then the stage's load.
; HOW: Overlay frame at its second entry; zField80 cleared; SetGameMode.
; Entry: nothing. Exit: as the overlay leaves them, A zModeDone and N, Z from it; done, A 0.
ModeLogo:
    .a8
    .i8
    CALL OverlayEntry1
    lda zModeDone
    bne ModeLogo_at0
    rts
ModeLogo_at0:
    stz zField80
    lda #$04
    jmp SetGameMode

; @original ModeAttract 69:515E
; WHAT IT DOES: Mode 2: the title's frame. The overlay's answer picks what comes next: zero runs the overlay's other
; entry; positive restarts the attract's load; negative starts the next demo stage, or on the first pass loads the
; title's scenes.
; HOW: The overlay at $8006, then zAttractStep; the five demo stages are AttractStages.
; Entry: nothing. Exit: as what ran last.
ModeAttract:
    .a8
    .i8
    CALL OverlayEntry2
    lda zModeDone
    bmi ModeAttract_at0
    bne ModeAttract_at1
    JUMP OverlayEntry3
ModeAttract_at1:
    lda #$01
    jmp SetGameMode
ModeAttract_at0:
    lda zAttractStep
    beq ModeAttract_at2
    jsr ResetScoreCounters
    stz zCharacter
    lda #$05
    CALL LoadSceneScript
    ldy zAttractStep
    lda AttractStages,y
    sta zStage
    CALL StageEnter
    inc zAttractStep
    lda zAttractStep
    cmp #$05
    bne ModeAttract_at3
    stz zAttractStep
ModeAttract_at3:
    inc zGameRunning
    jmp NextGameMode
ModeAttract_at2:
    inc zAttractStep
    stz zMusicWanted
    CALL VecResetGameState
    lda #$07
    CALL LoadSceneScript
    lda #$08
    CALL LoadSceneScript
    lda #$09
    CALL LoadSceneScript
    CALL AdpcmLoadFixed
    jmp NextGameMode

; @original ModeAttractPlay 69:51B6
; WHAT IT DOES: Mode 3: a demo's title frames; Run or the overlay's end stops the demo, fades the CD and goes to mode 8.
; HOW: The card's joypad byte, the overlay's frame, a sound fade, the card's cd_fade.
; Entry: nothing. Exit: as what ran last.
ModeAttractPlay:
    .a8
    .i8
    lda BiosJoyTrigger
    and #$08
    bne ModeAttractPlay_at0
    CALL OverlayEntry0
    lda zModeDone
    bne ModeAttractPlay_at0
    rts
ModeAttractPlay_at0:
    stz zGameRunning
    lda #$FE
    CALL VecSoundCommand
    lda #$0C
    CALL BiosCdFade
    lda #$40
    sta zWaitTimer
    CALL VecResetGameState
    lda #$08
    jmp SetGameMode

; @original ModeStageLoad 69:51DD
; WHAT IT DOES: Mode 4: the menu overlay's frame, then what zModeEvents asks for: the name entry, a new game from the
; menu, or the first stage.
; HOW: The overlay's fifth entry, then bits 3 and 4 of zModeEvents (A and the flags kept across the tests).
; Entry: nothing. Exit: as what ran last.
ModeStageLoad:
    .a8
    .i8
    CALL OverlayTerrainLookup
    lda zModeDone
    bne ModeStageLoad_at0
    rts
ModeStageLoad_at0:
    BBS_KEEP 3, zModeEvents, ModeStageLoadScreens
    BBS_KEEP 4, zModeEvents, ModeStageLoadContinue
    lda #$05
    CALL LoadSceneScript

; @original StageEnterNext 69:51F0
; WHAT IT DOES: Enters the stage in zStage with a clean score count and goes on a mode.
; HOW: StageEnter, ResetScoreCounters, NextGameMode.
; Entry: nothing. Exit: as NextGameMode.
StageEnterNext:
    .a8
    .i8
    CALL StageEnter
    jsr ResetScoreCounters
    jmp NextGameMode

; @original ModeStageLoadScreens 69:51F9
; WHAT IT DOES: The path of ModeStageLoad for bit 3 of zModeEvents: loads the screens' scenes and goes to mode 10.
; HOW: Clears the bit and the wanted ADPCM, ResetGameState, three scenes, the fixed ADPCM.
; Entry: from ModeStageLoad. Exit: A 0, N 0, Z 0, from SetGameMode's mode; the rest as AdpcmLoadFixed leaves them.
ModeStageLoadScreens:
    .a8
    .i8
    lda #$08
    trb zModeEvents
    stz zMusicWanted
    CALL VecResetGameState
    lda #$07
    CALL LoadSceneScript
    lda #$08
    CALL LoadSceneScript
    lda #$09
    CALL LoadSceneScript
    CALL AdpcmLoadFixed
    lda #$0A
    jmp SetGameMode

; @original ModeStageLoadContinue 69:5217
; WHAT IT DOES: The path of ModeStageLoad for bit 4 of zModeEvents: enters the stage and goes to the intro mode.
; HOW: ResetScoreCounters, a scene, StageEnter, zGameRunning counted, SetGameMode.
; Entry: from ModeStageLoad. Exit: A 0, N 0, Z 0; the rest as StageEnter leaves them.
ModeStageLoadContinue:
    .a8
    .i8
    jsr ResetScoreCounters
    lda #$05
    CALL LoadSceneScript
    CALL StageEnter
    inc zGameRunning
    lda #$03
    jmp SetGameMode

; @original ModeStageCleared 69:52FE
; WHAT IT DOES: Mode 6: marks the stage visited and runs into StageClearedNext.
; HOW: StageClearBit into StagesVisited.
; Entry: nothing. Exit: as StageClearedNext.
ModeStageCleared:
    .a8
    .i8
    jsr StageClearBit
    ora StagesVisited,x
    sta StagesVisited,x

; @original StageClearedNext 69:5306
; WHAT IT DOES: Enters the next stage, marks it and saves, and goes to the stage mode; if there is no next stage,
; back to the title's mode 0.
; HOW: StageEnter; zStage zero is the end. StageClearBit into StagesReached.
; Entry: nothing. Exit: A 0; N and Z from mode 5, or from zStage zero; the rest as what ran last.
StageClearedNext:
    .a8
    .i8
    CALL StageEnter
    lda zStage
    beq StageClearedNext_at0
    jsr StageClearBit
    ora StagesReached,x
    sta StagesReached,x
    lda zSaveSlot
    bmi StageClearedNext_at1
    jsr SaveProgress
StageClearedNext_at1:
    lda #$05
    jmp SetGameMode
StageClearedNext_at0:
    CLA_KEEP                    ; the original's CLA: A 0, the flags kept
    jmp SetGameMode

; @original ModeDead 69:534E
; WHAT IT DOES: Mode 7: the continue screen's frame. Then counts a continue used, in BCD up to 999, saves, and goes back
; into the stage, or at the last continue to the title. A stage with bit 7 set restarts from zStageRequested.
; HOW: The continues in Continues (low byte BCD, the carry into the high byte by INC, as the original: the two bytes are not one BCD word, so the count stays byte arithmetic); the cap 999 is one word store; ContinueChoice picks what follows. The original maps the overlay's bank first (TAM): bank mapping, left to the overlay call.
; Entry: nothing. Exit: as what ran last.
ModeDead:
    .a8
    .i8
    CALL OverlayEntry0
    lda zModeDone
    bne ModeDead_at0
    rts
ModeDead_at0:
    sed
    lda Continues
    clc
    adc #$01
    sta Continues
    cld
    bcc ModeDead_at1
    inc Continues+1
ModeDead_at1:
    lda Continues+1
    cmp #$0A
    bne ModeDead_at2
    rep #$20
    .a16
    lda #$0999
    sta Continues               ; the cap, one word
    sep #$20
    .a8
ModeDead_at2:
    lda zSaveSlot
    bmi ModeDead_at3
    jsr SaveScore
ModeDead_at3:
    lda ContinueChoice
    beq ModeDead_at4
    dec a
    beq ModeDead_at5
    lda zCharacter
    eor #$01
    sta zCharacter
ModeDead_at4:
    lda zStage
    bpl ModeDead_at6
    lda zStageRequested
    and #$7F
ModeDead_at6:
    ora #$40
    sta zStage
    jsr ResetScoreCounters
    lda zStage
    cmp #$43
    bne ModeDead_at7
    lda #$42
    sta zStage
ModeDead_at7:
    lda #$04
    jsr SetGameMode
    jmp StageEnterNext
ModeDead_at5:
    CALL VecResetGameState

; @original ModeBackToTitle 69:53B7
; WHAT IT DOES: Goes back to the title: forgets what is loaded, loads the menu's scenes and ADPCM, and sets mode 0.
; HOW: Two scenes, an ADPCM, SetGameMode.
; Entry: nothing. Exit: A 0; the rest as AdpcmLoad leaves them.
ModeBackToTitle:
    .a8
    .i8
    lda #$FF
    sta zMusicWanted
    sta zCharacterLoaded
    lda #$00
    sta zStage
    lda #$04
    CALL LoadSceneScript
    lda #$06
    CALL LoadSceneScript
    lda #$24
    CALL AdpcmLoad
    CLA_KEEP                    ; the original's CLA: A 0, the flags as AdpcmLoad left them
    jmp SetGameMode

; @original SaveProgress 69:53D7
; WHAT IT DOES: Writes the character's progress to the save slot in zSaveSlot.
; HOW: Reads the backup file to RAM, copies into the slot, writes it back. The file's image is in BW-RAM bank $42
; (SaveBuffer, long addressing).
; Entry: nothing. Exit: as BackupWrite, entered with X past the slot's stage bytes, Y $14, A the last byte copied, Z and C set.
SaveProgress:
    .a8
    .i8
    CALL VecBackupRead
    ldy zSaveSlot
    ldx SaveSlotOffsets,y
    bra SaveScore_at0

; @original SaveScore 69:53E1
; WHAT IT DOES: As SaveProgress, and first adds the stage's score to the slot's total, in BCD, stopping at 999999.
; HOW: A 24-bit BCD add from zScoreAddLo-Hi: the 16-bit decimal add of the score to add to the total's low word (its carry into the third byte), the cap $999999 and the continues saved as words.
; Entry: nothing. Exit: as SaveProgress.
SaveScore:
    .a8
    .i8
    CALL VecBackupRead
    ldy zSaveSlot
    ldx SaveSlotOffsets,y
    sed
    rep #$20
    .a16
    lda <zScoreAddLo
    clc
    adc f:SaveScoreTotal,x
    sta f:SaveScoreTotal,x
    sep #$20
    .a8
    lda #$00
    adc f:SaveScoreTotal+2,x
    sta f:SaveScoreTotal+2,x
    bcc SaveScore_at1
    rep #$20
    .a16
    lda #$9999
    sta f:SaveScoreTotal,x
    sep #$20
    .a8
    lda #$99
    sta f:SaveScoreTotal+2,x
SaveScore_at1:
    cld
SaveScore_at0:
    lda ProgressCharacter
    sta f:SaveBuffer,x
    rep #$20
    .a16
    lda Continues
    sta f:SaveContinues,x       ; the continues, one word
    sep #$20
    .a8
    ldy #$00
SaveScore_at2:
    lda StagesReached,y
    sta f:SaveBuffer+1,x
    inx
    iny
    cpy #$14
    bne SaveScore_at2
    JUMP VecBackupWrite

; @original ModeGameOverWait 69:5432
; WHAT IT DOES: Mode 8: waits out zWaitTimer, stops the sound, and goes back to the title; with bit 4 of zModeEvents, to
; the stage's load from the start.
; HOW: Counts down; SoundStopAll; ModeBackToTitle.
; Entry: nothing. Exit: on waiting, A kept, N and Z from the count; else as what ran last.
ModeGameOverWait:
    .a8
    .i8
    dec zWaitTimer
    beq ModeGameOverWait_at0
    rts
ModeGameOverWait_at0:
    CALL VecSoundStopAll
    BBS_KEEP 4, zModeEvents, ModeGameOverWait_at1
ModeGameOverWait_at2:
    jmp ModeBackToTitle
ModeGameOverWait_at1:
    lda #$10
    trb zModeEvents
    jsr ModeBackToTitle
    stz zCharacter
    stz zField80
    lda #$04
    jmp SetGameMode

; @original ModeScreen 69:544E
; WHAT IT DOES: Mode 9: a screen's frame between stages, then what follows it: back to the title from stage $10; from the
; bonus stage the save's flag and the next stage; otherwise the stage's load again with the player's stock restored.
; HOW: Overlay frame, then zStage.
; Entry: nothing. Exit: as what ran last.
ModeScreen:
    .a8
    .i8
    CALL OverlayEntry0
    lda zModeDone
    bne ModeScreen_at0
    rts
ModeScreen_at0:
    CALL VecResetGameState
    lda #$05
    CALL LoadSceneScript
    lda zStage
    cmp #$10
    bne :+
    jmp ModeGameOverWait_at2
:   cmp #$8A
    beq ModeScreen_at1
    CALL StageLoad
    stz zField99
    lda #$05
    sta zField95
    lda #$03
    sta zField8A
    lda #$01
    sta zField8E
    lda zFieldA3
    sta zField83
    lda #$05
    jsr SetGameMode
    rts
ModeScreen_at1:
    lda zSaveSlot
    bmi ModeScreen_at2
    CALL VecBackupRead
    ldy zSaveSlot
    ldx SaveSlotOffsets,y
    lda #$01
    sta f:SaveScoreTotal+6,x
    CALL VecBackupWrite
ModeScreen_at2:
    jmp StageClearedNext

; @original ModeEnding 69:549A
; WHAT IT DOES: Mode 10: the ending's frame, then the stage in zStage.
; HOW: Overlay frame, ResetGameState, a scene, StageEnter, ResetScoreCounters, SetGameMode.
; Entry: nothing. Exit: as what ran last.
ModeEnding:
    .a8
    .i8
    CALL OverlayEntry0
    lda zModeDone
    bne ModeEnding_at0
    rts
ModeEnding_at0:
    stz zGameRunning
    CALL VecResetGameState
    lda #$05
    CALL LoadSceneScript
    CALL StageEnter
    jsr ResetScoreCounters
    lda #$05
    jmp SetGameMode

; @original ResetScoreCounters 69:54C9
; WHAT IT DOES: Starts a run's score and stock: score zero, the stock three.
; HOW: Clears the score to add (one word), the score (a word and a byte), and zField93.
; Entry: nothing. Exit: A 3, N and Z from it. X, Y, C, V kept.
ResetScoreCounters:
    .a8
    .i8
    rep #$20
    .a16
    stz <zScoreAddLo
    stz <zScore0
    sep #$20
    .a8
    stz zScore2
    lda #$03
    sta zStock
    stz zField93
    rts

; @original FadeAndStopSound 69:5587
; WHAT IT DOES: Fades the CD out, unless zField8E says a stage's track goes on, and stops the sound.
; HOW: Bits 3 and 4 of zField8E; the card's cd_fade; SoundCommand.
; Entry: nothing. Exit: as SoundCommand.
FadeAndStopSound:
    .a8
    .i8
    lda zField8E
    and #$18
    bne StopSound
    lda #$0C
    CALL BiosCdFade

; @original StopSound 69:5592
; WHAT IT DOES: Tells the sound driver to stop.
; HOW: Command $FF.
; Entry: nothing. Exit: as SoundCommand.
StopSound:
    .a8
    .i8
    lda #$FF
    JUMP VecSoundCommand
