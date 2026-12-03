; asm/rondo/system/stage_programs_census.s converted for the SA-1: the 026D programs. These programs are loaded by no scene (codemap.unloaded_programs),
; so nothing reaches them yet; they are converted with the rest of the listing. The tables each routine reads are the disc's bytes of the
; program's own four sectors, written here as data (the build's @disc cannot read sectors no scene loads), their pointers made native.
; Conventions: snes/game/CONVENTIONS.md; snes/game/player_input.s head; snes/game/huc.inc; snes/game/slot.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export StageVecTileRead026D, StageVecClearStageBitRows026D, StageVecTerrainLookup026D, StageVecTerrainLookupAlt026D
.export StageStart026D, StageStartMusic026D, StageStartPlain026D, StagePlayerFrame026D
.export StagePlayerFrameB026D, StageCameraStep026D, StageScrollSpeedsOff026D, ResetStageVariables026D
.export StagePauseToggle026D, StageSubStepPlay026D, StageSubStepDeath026D, StageChooseClearKind026D
.export StageSubStepFadeOut026D, StageSubStepFadeOutLate026D, StageSubStepTally026D, StageSubModeDeath026D
.export StageDeathPhase026D, StageForcedWalk026D, StageForcedWalkB026D, StageFallRight026D
.export StageFallPose026D, StageFallRightLand026D, StageFallRightDone026D, StageFallLeft026D
.export StageFallLeftLand026D, StageFallStepNext026D, StageFallLeftDone026D, StageSubModeCleared026D
.export StageRestartInPlace026D, StageShowStartFrame026D, StageClearedWalkOut026D, StageClearedWaitObjects026D
.export StageWalkOutScroll026D, StageClearedWaitScroll026D, StageClearedWalkBack026D, StageClearedWalkOn026D
.export StageClearedBossWalk026D, StageBossScrollToDoor026D, StageBossWaitDoor026D, StageBossWalkOut026D
.export StageSectionNext026D, StageClearedWalkOutB026D, StageStopAndStep026D, StageClearedScrollOn026D
.export StageClearedWalkOff026D, StageClearedEnding026D, StagePlayerToCentre026D, StageDeathByStep026D
.export StageDeathLeapStart026D, StageDeathFall026D, StagePauseCdThenStock026D, EnterStageState026D
.export StageSubModeOpening026E, ExpandStageVramRuns026E, StartStageLists026E, StepScrollAndRunObjects026E
.export StageScriptByWave026E, SetHealthBarAddress026E, RunStageGaugeB026E, RunStageGaugeFromFrameB026E
.export GaugeTimerCheckB026E, GaugeStepB026E, GaugeStepUpB026E, SetGaugeAddressB026E
.export BossGaugeFlash026E, BossFlashMaskCell026E, SetStageTileVramAddress026E, StagePausedMapKeys026E
.export StagePausedStep026E, StepStageSequence026E, SpawnStageObjectsRows34026E, StepStageEnding026E
.export StepStageEndingFade026F, MaskStageRowCopy026F, MaskStageRow026F, BlendStageStockRows026F
.export BlendStageScoreAddRows026F, BlendStageScoreRows026F, BlendStageRowChanges026F, BlendStageRowPair026F
.export ExpandStageLists026F, ClearStageBitRowsFour026F, SpawnStageObject026F, StageMapDebug026F
.export FillMarkedTiles026F, HitTestAllObjects026F, HitTestObject026F, HitStoreHandler026F
.export StageHitReportTop026F, TerrainLookup026F, TerrainLookupAlt026F, TileStepC026F
.export TileRowA026F, TileRowB026F, TileHalfStepA026F, TileHalfStepB026F
.export TileStepD026F, TileRowC026F, TileRowD026F, TileStepTwice026F
.export TileRowOffset026F, TileStepOffset026F, TileRowE026F, StageGateByState026F
.export StageGateShow026F, StageDoorTouched026F, StageGateRise026F, StageGateFall026F

.segment "CODE"
.a8
.i8

; The original's block move from KernelZeros (TAI): `len` bytes from `dest` cleared; A, X, Y and every flag kept.
.macro ZERO_BLOCK dest, len
.local zl
    php
    phx
    rep #$10
    .i16
    ldx #.loword(len-1)
zl: stz dest,x
    dex
    bpl zl
    sep #$10
    .i8
    plx
    plp
.endmacro

.macro ZERO_BLOCK_F dest, len
.local zl
    php
    pha
    phx
    rep #$10
    .i16
    lda #$00
    ldx #.loword(len-1)
zl: sta f:dest,x
    dex
    bpl zl
    sep #$10
    .i8
    plx
    pla
    plp
.endmacro

; @entry ProgramRts8224_26D 6B:8224
; a RTS of the program (a sub-step's handler that does nothing)
ProgramRts8224_26D:
    .a8
    .i8
    rts

; @entry ProgramRts8225_26D 6B:8225
; a RTS of the program (a sub-step's handler that does nothing)
ProgramRts8225_26D:
    .a8
    .i8
    rts

; @original StageVecTileRead026D 6B:8006
; WHAT IT DOES: The program's entry at $8006: goes to TerrainTileRead026F. The programs at 064D, 122D, 1A2D, 1B8D and 1CED hold the same table. Nothing found calls it.
; HOW: One jump, no frame of its own.
; Entry, exit: as TerrainTileRead026F.
StageVecTileRead026D:
    .a8
    .i8
    JUMP TerrainTileRead026F

; @original StageVecClearStageBitRows026D 6B:8009
; WHAT IT DOES: The program's entry at $8009: goes to ClearStageBitRowsFour026F. The programs at 064D, 122D, 1A2D, 1B8D and 1CED hold the same table. Nothing found calls it.
; HOW: One jump, no frame of its own.
; Entry, exit: as ClearStageBitRowsFour026F.
StageVecClearStageBitRows026D:
    .a8
    .i8
    jmp ClearStageBitRowsFour026F

; @original StageVecTerrainLookup026D 6B:800C
; WHAT IT DOES: The program's entry at $800C: goes to TerrainLookup026F. The programs at 064D, 122D, 1A2D, 1B8D and 1CED hold the same table. Nothing found calls it.
; HOW: One jump, no frame of its own.
; Entry, exit: as TerrainLookup026F.
StageVecTerrainLookup026D:
    .a8
    .i8
    jmp TerrainLookup026F

; @original StageVecTerrainLookupAlt026D 6B:800F
; WHAT IT DOES: The program's entry at $800F: goes to TerrainLookupAlt026F. The programs at 064D, 122D, 1A2D, 1B8D and 1CED hold the same table. Nothing found calls it.
; HOW: One jump, no frame of its own.
; Entry, exit: as TerrainLookupAlt026F.
StageVecTerrainLookupAlt026D:
    .a8
    .i8
    jmp TerrainLookupAlt026F

; @original StageStart026D 6B:802D
; WHAT IT DOES: A stage's start in the program at 026D: the game state wiped, its lists, VRAM runs, set-up, objects and player; the section by the route from the table at $9C42; then the music by stage.
; HOW: As the C.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageStart026D:
    .a8
    .i8
    CALL VecResetGameState
    jsr StartStageLists026E
    jsr ExpandStageVramRuns026E
    CALL InitStage026E
    CALL MapOverlayBanks5And6At
    CALL PlayerProgramStart
    CALL SpawnStageObjectsRows01026E
    jsr SpawnStageObjectsRows34026E
    CALL SetUpStageObjects026E
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda SectionOrder026D,y
    sta <zField86
    jsr ResetStageVariables026D
    BBR_KEEP 0, <zField8E, StageStartPlain026D
    lda <zStage
    bmi StageStartMusic026D
    cmp #$0C
    beq StageStartMusic026D
    JUMP VecCdPlayAgain

; @original StageStartMusic026D 6B:8066
; WHAT IT DOES: A stage's start music: unless A is $80, the sound stopped, zFadeSound set to $4F and sound $4F sent. When A is $80 the branch goes to the RTS at $8088.
; HOW: CMP, BEQ to the RTS at $8088, JSR, a store and a JMP.
; Entry: A the stage.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageStartMusic026D:
    .a8
    .i8
    cmp #$80
    beq *+32    ; the RTS at $8088
    CALL VecStopSound
    lda #$4F
    sta <zFadeSound
    JUMP VecSoundCommand

; @original StageStartPlain026D 6B:8074
; WHAT IT DOES: The end of a stage's start with zField8E's bit 0 clear: stage $0C its music first; then sub-mode 5, the player's forced pad count one less and the start pose set.
; HOW: As the C.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageStartPlain026D:
    .a8
    .i8
    lda <zStage
    cmp #$0C
    bne StageStartPlain026D_at0
    jsr StageStartMusic026D
StageStartPlain026D_at0:
    lda #$05
    sta <zGameSubMode
    dec OBJ_PAD_FORCE_FRAMES
    lda #$01
    sta PlayerStartPose
    rts

; @original StagePlayerFrame026D 6B:8094
; WHAT IT DOES: Maps banks 5 and 6 and goes to the entry at $A000 there.
; HOW: A JSR and a JMP.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StagePlayerFrame026D:
    .a8
    .i8
    CALL MapOverlayBanks5And6At
    JUMP PlayerProgramFrame

; @original StagePlayerFrameB026D 6B:809A
; WHAT IT DOES: Maps banks 5 and 6 and goes to the entry at $A009 there.
; HOW: A JSR and a JMP.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StagePlayerFrameB026D:
    .a8
    .i8
    CALL MapOverlayBanks5And6At
    JUMP PlayerProgramObjects

; @original StageCameraStep026D 6B:80A8
; WHAT IT DOES: The camera's frame with the overlay's bank 7 mapped (as StageCameraStep, 024D:0BF). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same
; bytes.
; HOW: MapOverlayBank7's bytes at $80A0, then the tail JMP to CameraStep.
; Entry: X and Y the caller's. Exit: as CameraStep, entered with A the bank, N, Z, C and V from the map's add.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageCameraStep026D:
    .a8
    .i8
    CALL MapOverlayBank7
    JUMP CameraStep

; @original StageScrollSpeedsOff026D 6B:80AE
; WHAT IT DOES: Stops the layers' scroll: maps the overlay's bank 7 and runs its ClearScrollSpeeds (as StageScrollSpeedsOff, 024D:0C5). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same
; bytes.
; HOW: MapOverlayBank7's bytes at $80A0, then the tail JMP to ClearScrollSpeeds.
; Entry: X and Y the caller's. Exit: as ClearScrollSpeeds leaves them, entered with A the bank and N, Z, C and V from the map's add.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageScrollSpeedsOff026D:
    .a8
    .i8
    CALL MapOverlayBank7
    JUMP ClearScrollSpeeds

; @original ResetStageVariables026D 6B:80B4
; WHAT IT DOES: While the game runs, clears the random bytes, zWaveCounter, zFrameTick and $207C-$207D, and points $207E at $D541.
; HOW: reset_stage_variables (player_stage_start.c), the body of 024D:0CB, with this program's pointer.
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $D5 and N set. X, Y, C, V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ResetStageVariables026D:
    .a8
    .i8
    lda <zGameRunning
    beq ResetStageVariables026D_at0
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad026D
    sta zScriptPtrBank
    lda #<DemoPad026D
    sta <zScriptPtr
    lda #>DemoPad026D
    sta <zScriptPtrHi
ResetStageVariables026D_at0:
    rts

; @original StagePauseToggle026D 6B:818B
; WHAT IT DOES: Pauses the stage when RUN is pressed, unless the fade is running, the display is still off, or
; zPaused's bit 1 holds the pause (as StagePauseToggle, 024D:1A2). Programs 064D, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: zFadeActive XOR 1 must not be zero; BiosJoyTrigger's bit 3; zDisplayDelay zero; BBS1 of zPaused (a read);
; StagePauseSet's bytes at $8E96.
; Entry: nothing. Exit: A the last value loaded or computed, N and Z from it; or as StagePauseSet. X, Y, C and V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StagePauseToggle026D:
    .a8
    .i8
    lda <zFadeActive
    eor #$01
    beq StagePauseToggle026D_at0
    lda BiosJoyTrigger
    and #$08
    beq StagePauseToggle026D_at0
    lda <zDisplayDelay
    bne StagePauseToggle026D_at0
    BBS_KEEP 1, <zPaused, StagePauseToggle026D_at0
    CALL StagePauseSet
StagePauseToggle026D_at0:
    rts

; @original StageSubStepPlay026D 6B:81A3
; WHAT IT DOES: StageSubStepPlay's code in the program at 026D, calling this program's routines.
; HOW: StageSubStepPlay's code with this program's routines and table. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: as StageSubStepPlay.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSubStepPlay026D:
    .a8
    .i8
    CALL StageDemoPadStep
    CALL StageFadeTimer
    jsr StagePauseToggle026D
    BBR_KEEP 0, <zPaused, StageSubStepPlay026D_run
    jmp StagePausedStep026E
StageSubStepPlay026D_run:
    inc <zWaveCounter
    rep #$20
    .a16
    lda PlayerSlowTimer         ; the slow timer's word: zero?
    sep #$20
    .a8
    beq StageSubStepPlay026D_at0
    dec PlayerSlowTimer
    bne StageSubStepPlay026D_at1
    dec PlayerSlowTimer+1
    bne StageSubStepPlay026D_at1
    lda #$09
    ldx #$07
    CALL VecStartScriptSlotKind1
StageSubStepPlay026D_at1:
    rep #$20
    .a16
    stz ScrollStepX
    stz ScrollStepY
    sep #$20
    .a8
    TST_KEEP $01, PlayerSlowTimer+0
    bne StageSubStepPlay026D_at2
StageSubStepPlay026D_at0:
    jsr StagePlayerFrame026D
    lda <zSubStep
    bne StageSubStepPlay026D_next
    CALL VecPlayerAndCameraFrame
StageSubStepPlay026D_at2:
    lda <zField8E
    bpl StageSubStepPlay026D_at3
    jsr StagePlayerToCentre026D
    bra StageSubStepPlay026D_at4
StageSubStepPlay026D_at3:
    jsr StageCameraStep026D
    TST_KEEP $01, PlayerSlowTimer+0
    bne StageSubStepPlay026D_at4
    jsr StagePlayerFrameB026D
StageSubStepPlay026D_at4:
    jsr StepScrollAndRunObjects026E
    jsr HitTestAllObjects026F
    CALL StepStageFrame026E
    CALL MapOverlayBanks5And6At
    CALL PlayerProgramMoveAndPush
StageSubStepPlay026D_next:
    lda <zSubStep
    stz <zSubStep
    asl a
    tax
    jmp (StagePlayHandlers026D,x)

; @original StageSubStepDeath026D 6B:8226
; WHAT IT DOES: Sub-step for the player's death: sub-mode 2 with zField80 and zField89 cleared, the scroll stopped, the forced
; presses and the fall's step cleared; when the time-slowing mode is set it is cleared and the fade starts again from
; 2 (as StageSubStepDeath, 024D:23D). Programs 031D, 043D, 064D,
; 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: Stores; StageScrollSpeedsOff026D; TimeSlowMode; the tail JMP to StageFadeTimer's bytes at $8161.
; Entry: X and Y the caller's. Exit: A TimeSlowMode (0), N and Z from it, the rest as StageScrollSpeedsOff026D left
; them; else as StageFadeTimer.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSubStepDeath026D:
    .a8
    .i8
    lda #$02
    sta <zGameSubMode
    stz <zField80
    stz <zField89
    jsr StageScrollSpeedsOff026D
    stz PadForcedPress
    stz PadForcedPressB
    stz <zFallStep
    lda TimeSlowMode
    bne StageSubStepDeath026D_at0
    rts
StageSubStepDeath026D_at0:
    stz TimeSlowMode
    lda #$02
    sta <zFadeCount
    JUMP StageFadeTimer

; @original StageChooseClearKind026D 6B:8249
; WHAT IT DOES: Chooses how the cleared stage plays out (zClearKind) from zField8C: 0 gives 2, negative 4; else 1 for 1, 2, 7 to
; $0A, $0D and $0E, and 3 for 3 to 6, $0B, $0C and $0F up; then sub-mode 3 with the scroll stopped and the forced
; presses and time-slowing cleared (as StageChooseClearKind, 024D:260). Programs 031D, 043D, 064D,
; 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: CMP chain on zField8C read once; StageScrollSpeedsOff026D.
; Entry: nothing. Exit: as StageScrollSpeedsOff026D and the stores leave them; A, N and Z as that left them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageChooseClearKind026D:
    .a8
    .i8
    lda <zField8C
    beq StageChooseClearKind026D_at0
    bmi StageChooseClearKind026D_at1
    ldx #$01
    stx HitAttackFlags
    cmp #$03
    bcc StageChooseClearKind026D_at2
    cmp #$07
    bcc StageChooseClearKind026D_at3
    cmp #$0B
    beq StageChooseClearKind026D_at3
    cmp #$0C
    beq StageChooseClearKind026D_at3
    cmp #$0F
    bcs StageChooseClearKind026D_at3
StageChooseClearKind026D_at2:
    lda #$01
    bra StageChooseClearKind026D_at4
StageChooseClearKind026D_at3:
    lda #$03
    bra StageChooseClearKind026D_at4
StageChooseClearKind026D_at1:
    lda #$04
    bra StageChooseClearKind026D_at4
StageChooseClearKind026D_at0:
    lda #$02
StageChooseClearKind026D_at4:
    sta <zClearKind
    lda #$03
    sta <zGameSubMode
    stz <zField85
    jsr StageScrollSpeedsOff026D
    stz PadForcedPress
    stz PadForcedPressB
    stz TimeSlowMode
    rts

; @original StageSubStepFadeOut026D 6B:828B
; WHAT IT DOES: Sub-step to the fade: sub-mode 4 from its first step, zField89 cleared, the scroll stopped (as StageSubStepFadeOut, 024D:2A2). Programs 031D, 043D, 064D,
; 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: Stores, then the tail JMP to StageScrollSpeedsOff026D.
; Entry: X and Y the caller's. Exit: as StageScrollSpeedsOff026D.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSubStepFadeOut026D:
    .a8
    .i8
    lda #$04
    sta <zGameSubMode
    stz <zField80
    stz <zField89
    jmp StageScrollSpeedsOff026D

; @original StageSubStepFadeOutLate026D 6B:8296
; WHAT IT DOES: Sub-step to the fade at its step 5: sub-mode 4, zField80 5, zField89 cleared, the scroll stopped (as StageSubStepFadeOutLate, 024D:2AD). Programs 031D, 043D, 064D,
; 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: Stores, then the tail JMP to StageScrollSpeedsOff026D.
; Entry: X and Y the caller's. Exit: as StageScrollSpeedsOff026D.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSubStepFadeOutLate026D:
    .a8
    .i8
    lda #$04
    sta <zGameSubMode
    lda #$05
    sta <zField80
    stz <zField89
    jmp StageScrollSpeedsOff026D

; @original StageSubStepTally026D 6B:82A3
; WHAT IT DOES: Sub-step to the tally: sub-mode 6 with zField80 and zField89 cleared, the scroll stopped, the forced presses and
; the fall's step cleared, the player's work bytes F cleared and E $40; when the time-slowing mode is set it is cleared
; and the fade starts again from 2 (as StageSubStepTally, 024D:2BA). Programs 031D, 043D, 064D,
; 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: Stores; StageScrollSpeedsOff026D; TimeSlowMode; the tail JMP to StageFadeTimer's bytes at $8161.
; Entry: X and Y the caller's. Exit: A TimeSlowMode (0), N and Z from it, the rest as StageScrollSpeedsOff026D left
; them; else as StageFadeTimer.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSubStepTally026D:
    .a8
    .i8
    lda #$06
    sta <zGameSubMode
    stz <zField80
    stz <zField89
    jsr StageScrollSpeedsOff026D
    stz PadForcedPress
    stz PadForcedPressB
    stz <zFallStep
    stz OBJ_TALLY_STEP
    lda #$40
    sta OBJ_TALLY_WAIT
    lda TimeSlowMode
    bne StageSubStepTally026D_at0
    rts
StageSubStepTally026D_at0:
    stz TimeSlowMode
    lda #$02
    sta <zFadeCount
    JUMP StageFadeTimer

; @original StageSubModeDeath026D 6B:82CE
; WHAT IT DOES: The death sub-mode: sound $FF, the death's phase, and once the sub-mode is 1 again the stage's objects set up afresh.
; HOW: As the C.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSubModeDeath026D:
    .a8
    .i8
    lda #$FF
    CALL VecSoundCommand
    jsr StageDeathPhase026D
    lda <zGameSubMode
    cmp #$01
    beq StageSubModeDeath026D_at0
    rts
StageSubModeDeath026D_at0:
    CALL MapOverlayBanks5And6At
    CALL PlayerProgramClearObjects
    JUMP SetUpStageObjects026E

; @original StageDeathPhase026D 6B:82E6
; WHAT IT DOES: Goes to the death's phase by zField87 through this program's table at $82ED.
; HOW: LDA, ASL, TAX, a jump through the table.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageDeathPhase026D:
    .a8
    .i8
    lda <zField87
    asl a
    tax
    jmp (StageDeathPhases026D,x)

; @original StageForcedWalk026D 6B:82F5
; WHAT IT DOES: A sub-mode 3 start: the stage set up (InitStage026E), sub-mode 1, and the player walked by a forced pad away from
; the side he faces: $18 frames when zField8C is set (it is cleared). As StageForcedWalk, 024D:31D. Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: JSR InitStage026E; zGameSubMode 1; OBJ_PAD_FORCE_FRAMES; facing XOR 1 picks the pad from ForcedWalkPads026D.
; Entry: nothing. Exit: A the pad, N and Z from it, X the table index; Y, C and V as InitStage026E left them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageForcedWalk026D:
    .a8
    .i8
    CALL InitStage026E
    lda #$01
    sta <zGameSubMode
    lda <zField8C
    beq StageForcedWalk026D_at0
    stz <zField8C
    lda #$18
    sta OBJ_PAD_FORCE_FRAMES
StageForcedWalk026D_at0:
    lda OBJ_FACING_LEFT
    eor #$01
    and #$01
    tax
    lda ForcedWalkPads026D,x
    sta OBJ_PAD_FORCED
    rts

; @original StageForcedWalkB026D 6B:8318
; WHAT IT DOES: A sub-mode 3 start: the stage set up (InitStage026E), sub-mode 1, and the player walked by a forced pad away from
; the side he faces: $18 frames when zField8C is set (it is cleared). As StageForcedWalk, 024D:31D. These bytes are 026D:2F5's at
; $8318; their C is filed again because the JSR's return address is its own. Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: JSR InitStage026E; zGameSubMode 1; OBJ_PAD_FORCE_FRAMES; facing XOR 1 picks the pad from ForcedWalkPads026D.
; Entry: nothing. Exit: A the pad, N and Z from it, X the table index; Y, C and V as InitStage026E left them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageForcedWalkB026D:
    .a8
    .i8
    CALL InitStage026E
    lda #$01
    sta <zGameSubMode
    lda <zField8C
    beq StageForcedWalkB026D_at0
    stz <zField8C
    lda #$18
    sta OBJ_PAD_FORCE_FRAMES
StageForcedWalkB026D_at0:
    lda OBJ_FACING_LEFT
    eor #$01
    and #$01
    tax
    lda ForcedWalkPads026D,x
    sta OBJ_PAD_FORCED
    rts

; @original StageFallRight026D 6B:8339
; WHAT IT DOES: The fall to the right, a step a frame: the first sets the player's speed $0140 and runs into
; StageFallPose026D; the second StageFallRightLand026D; the third StageFallRightDone026D (as StageFallRight,
; 024D:361). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: zFallStep decremented twice with BEQs. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: as the step taken.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageFallRight026D:
    .a8
    .i8
    lda <zFallStep
    dec a
    beq StageFallRightLand026D
    dec a
    beq StageFallRightDone026D
    rep #$20
    .a16
    lda #$0140
    sta OBJ_VX
    sep #$20
    .a8

; @original StageFallPose026D 6B:834B
; WHAT IT DOES: The fall's first step: the player's animation 0 set and its sound, then the step counted on (as StageFallPose,
; 024D:373). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: MapOverlayBanks5And6's bytes at $8089, $A018 with A 0, $A012, BRA to the INC of zFallStep.
; Entry: nothing. Exit: N and Z from the new step; the rest as $A012 left them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageFallPose026D:
    .a8
    .i8
    CALL MapOverlayBanks5And6
    lda #$00
    CALL PlayerProgramSetAnimation
    CALL PlayerProgramAnimationSound
    bra StageFallRightLand026D_at0

; @original StageFallRightLand026D 6B:8358
; WHAT IT DOES: The fall to the right's middle step: the player idle, his animation sound, and until his X passes $10 on a
; screen past the first the step counts on; else his landing (as StageFallRightLand, 024D:380). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: MapOverlayBanks5And6's bytes at $8089, $A01B, $A012; OBJ_X_HI and OBJ_X_LO; the tail JMP to $A01E with X 0, or
; INC zFallStep.
; Entry: nothing. Exit: counting: N and Z from the new step; else as $A01E.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageFallRightLand026D:
    .a8
    .i8
    CALL MapOverlayBanks5And6
    CALL PlayerProgramAnimationTick
    CALL PlayerProgramAnimationSound
    lda OBJ_X+1
    beq StageFallRightLand026D_at1
    lda OBJ_X
    cmp #$10
    bcs StageFallRightLand026D_at0
StageFallRightLand026D_at1:
    CLX_KEEP
    JUMP PlayerProgramApplyVelocity
StageFallRightLand026D_at0:
    inc <zFallStep
    rts

; @original StageFallRightDone026D 6B:8374
; WHAT IT DOES: The last step of the fall to the right: the stage set up again and the player walked on by pad $20 (as
; StageFallRightDone, 024D:39C). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: JSR InitStage026E; sub-mode 1, zField8C cleared; $20 frames of pad $20.
; Entry: nothing. Exit: A $20, N and Z from it; X, Y, C and V as InitStage026E left them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageFallRightDone026D:
    .a8
    .i8
    CALL InitStage026E
    lda #$01
    sta <zGameSubMode
    stz <zField8C
    lda #$20
    sta OBJ_PAD_FORCE_FRAMES
    lda #$20
    sta OBJ_PAD_FORCED
    rts

; @original StageFallLeft026D 6B:8388
; WHAT IT DOES: The fall to the left: the second step StageFallLeftLand026D, the third StageFallLeftDone026D; the first, with
; the object in slot $50 of kind $30, counts the step on twice, else sets the player's speed -$0140, poses him
; (StageFallPose026D) and runs into StageFallLeftLand026D (as StageFallLeft, 024D:3B0). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: zFallStep decremented twice; OBJ_KIND of slot $50; BSR and BRA to StageFallStepNext's bytes; JSR
; StageFallPose026D. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: as the step taken.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageFallLeft026D:
    .a8
    .i8
    lda <zFallStep
    dec a
    beq StageFallLeftLand026D
    dec a
    beq StageFallLeftDone026D
    lda OBJ_KIND+80
    cmp #$30
    bne StageFallLeft026D_at0
    jsr StageFallStepNext026D
    bra StageFallStepNext026D
StageFallLeft026D_at0:
    rep #$20
    .a16
    lda #$FEC0
    sta OBJ_VX
    sep #$20
    .a8
    jsr StageFallPose026D

; @original StageFallLeftLand026D 6B:83A8
; WHAT IT DOES: The fall to the left's middle step: the player idle, his animation sound, and while his X is below $F0 on a
; screen past the first the step counts on; else his landing (as StageFallLeftLand, 024D:3D0). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: MapOverlayBanks5And6's bytes at $8089, $A01B, $A012; OBJ_X_HI and OBJ_X_LO; the tail JMP to $A01E with X 0, or
; StageFallStepNext's bytes at $83C1.
; Entry: nothing. Exit: counting: N and Z from the new step; else as $A01E.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageFallLeftLand026D:
    .a8
    .i8
    CALL MapOverlayBanks5And6
    CALL PlayerProgramAnimationTick
    CALL PlayerProgramAnimationSound
    lda OBJ_X+1
    beq StageFallLeftLand026D_at0
    lda OBJ_X
    cmp #$F0
    bcc StageFallStepNext026D
StageFallLeftLand026D_at0:
    CLX_KEEP
    JUMP PlayerProgramApplyVelocity

; @original StageFallStepNext026D 6B:83C1
; WHAT IT DOES: Counts the fall's step on: StageFallStepNext's bytes (024D:3E9) in the 026D programs, where
; StageFallLeftLand026D branches to it. Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: StageFallStepNext.
; Entry: nothing. Exit: N and Z from the new step. A, X, Y, C and V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageFallStepNext026D:
    .a8
    .i8
    inc <zFallStep
    rts

; @original StageFallLeftDone026D 6B:83C4
; WHAT IT DOES: The last step of the fall to the left: the stage set up again and the player walked on by pad $80 (as
; StageFallLeftDone, 024D:3EC). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: JSR InitStage026E; sub-mode 1, zField8C cleared; $20 frames of pad $80.
; Entry: nothing. Exit: A $80, N and Z from it; X, Y, C and V as InitStage026E left them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageFallLeftDone026D:
    .a8
    .i8
    CALL InitStage026E
    lda #$01
    sta <zGameSubMode
    stz <zField8C
    lda #$20
    sta OBJ_PAD_FORCE_FRAMES
    lda #$80
    sta OBJ_PAD_FORCED
    rts

; @original StageSubModeCleared026D 6B:83D8
; WHAT IT DOES: The cleared sub-mode: zWaveCounter counted, then the way zClearKind names through this program's table at $83E1.
; HOW: INC, LDA, ASL, TAX, a jump through the table.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSubModeCleared026D:
    .a8
    .i8
    inc <zWaveCounter
    lda <zClearKind
    asl a
    tax
    jmp (StageClearKinds026D,x)

; @original StageRestartInPlace026D 6B:83EB
; WHAT IT DOES: Sets the stage up anew in place: the screen cleared, its lists, VRAM runs, set-up, objects and the player's start,
; then sub-mode 1 with zField86 from zField83 (as StageRestartInPlace, 024D:413). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes, their calls going to the routines
; each loads at the same addresses.
; HOW: ClearScreenState, StartStageLists026E, ExpandStageVramRuns026E, InitStage026E, SpawnStageObjectsRows01026E,
; zField8A 2, MapOverlayBanks5And6's bytes, $A003, SetUpStageObjects026E.
; Entry: nothing. Exit: A zField83, N and Z from it; X, Y, C and V as SetUpStageObjects026E left them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageRestartInPlace026D:
    .a8
    .i8
    CALL VecClearScreenState
    jsr StartStageLists026E
    jsr ExpandStageVramRuns026E
    CALL InitStage026E
    CALL SpawnStageObjectsRows01026E
    lda #$02
    sta <zField8A
    CALL MapOverlayBanks5And6
    CALL PlayerProgramStart
    CALL SetUpStageObjects026E
    stz <zFadeActive
    stz <zPaused
    lda #$01
    sta <zGameSubMode
    lda <zField83
    sta <zField86
    rts

; @original StageShowStartFrame026D 6B:8420
; WHAT IT DOES: The player's frame by character set, then his animation sound (as StageShowStartFrame, 024D:448). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: MapOverlayBanks5And6's bytes; OBJ_FRAME of slot 0 from StartFrameByCharacter026D; the tail JMP to $A012.
; Entry: nothing. Exit: as $A012, entered with X zCharacter, A the frame, N and Z from it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageShowStartFrame026D:
    .a8
    .i8
    CALL MapOverlayBanks5And6
    ldx <zCharacter
    lda StartFrameByCharacter026D,x
    sta OBJ_FRAME
    JUMP PlayerProgramAnimationSound

; @original StageClearedWalkOut026D 6B:8430
; WHAT IT DOES: Runs the scroll step and the stage frame, then goes to the step zField85 names in the table at $843D.
; HOW: Two JSRs; LDA, ASL, TAX, a jump through the table.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageClearedWalkOut026D:
    .a8
    .i8
    CALL StageScrollStep026E
    CALL StepStageFrame026E
    lda <zField85
    asl a
    tax
    jmp (StageClearedSteps026D,x)

; @original StageClearedWaitObjects026D 6B:8447
; WHAT IT DOES: The cleared stage's wait for its objects in this program.
; HOW: StageClearedWaitObjects3CD's code with this program's calls and bytes.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageClearedWaitObjects026D:
    .a8
    .i8
    jsr StageShowStartFrame026D
    jsr StagePlayerFrameB026D
    jsr StageCameraStep026D
    jsr StepScrollAndRunObjects026E
    ldx #$50
StageClearedWaitObjects026D_at0:
    lda OBJ_KIND,x
    bmi StageClearedWaitObjects026D_at1
    bne *+78    ; the RTS at $84A8, StageClearedWaitScroll026D's
StageClearedWaitObjects026D_at1:
    dex
    bne StageClearedWaitObjects026D_at0
    stz HitAttackFlags
    inc <zField85
    rts

; @original StageWalkOutScroll026D 6B:8465
; WHAT IT DOES: A frame of walking the player out of a cleared room: the scroll stepped by the route's direction, the player
; moved with it, the camera and objects run; at the route's stop the scroll halts and the next step comes (as
; StageWalkOutScroll, 024D:48D). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: (zField8C - 1) AND 1 picks the route; WalkScrollStepByRoute026D into entry 0's X step, WalkPlayerStepByRoute026D
; added to the player's X; StageCameraStep026D and StepScrollAndRunObjects026E; the X compared with
; WalkStopXByRoute026D. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: walking: A the player's X, N, Z and C from the compare, Y the route; stopped: N and Z from
; zField85's INC.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageWalkOutScroll026D:
    .a8
    .i8
    lda <zField8C
    dec a
    and #$01
    tay
    lda WalkScrollStepByRoute026D,y
    rep #$20
    .a16
    and #$00FF
    xba
    sta ScrollStepX             ; the step: the table byte as the high byte, low byte 0
    sep #$20
    .a8
    stz ScrollXFrac
    lda OBJ_X
    clc
    adc WalkPlayerStepByRoute026D,y
    sta OBJ_X
    jsr StageCameraStep026D
    jsr StepScrollAndRunObjects026E
    lda <zField8C
    dec a
    and #$01
    tay
    lda OBJ_X
    cmp WalkStopXByRoute026D,y
    beq StageWalkOutScroll026D_at0
    rts
StageWalkOutScroll026D_at0:
    jsr StageScrollSpeedsOff026D
    stz ScrollStepX+1
    inc <zField85
    rts

; @original StageClearedWaitScroll026D 6B:849F
; WHAT IT DOES: A cleared stage's step: the scroll and the objects run, and once zField8C's bit 7 is set the next step comes (as
; StageClearedWaitScroll, 024D:4C7). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: StepScrollAndRunObjects026E; zField8C negative counts zField85 on.
; Entry: X the caller's. Exit: A zField8C, N and Z from it or from zField85's INC; X, Y, C and V as the objects left
; them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageClearedWaitScroll026D:
    .a8
    .i8
    jsr StepScrollAndRunObjects026E
    lda <zField8C
    bpl StageClearedWaitScroll026D_at0
    inc <zField85
StageClearedWaitScroll026D_at0:
    rts

; @original StageClearedWalkBack026D 6B:84A9
; WHAT IT DOES: The player walks back until he reaches the side's end, then the walk's bytes are cleared, the start mode 2 is set, the player bank's $A003 runs and the step counted.
; HOW: As the C.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageClearedWalkBack026D:
    .a8
    .i8
    jsr StepScrollAndRunObjects026E
    lda #$E0
    sta OBJ_TALLY_WAIT
    lda <zField8C
    dec a
    and #$01
    tay
    lda ClearedWalkTimers026D,y
    sta OBJ_WORK_F
    jsr StagePlayerFrame026D
    lda <zField8C
    dec a
    and #$01
    tay
    lda OBJ_X
    sec
    sbc ClearedWalkSides026D,y
    sta OBJ_X
    cmp ClearedWalkEnds026D,y
    beq StageClearedWalkBack026D_at0
    rts
StageClearedWalkBack026D_at0:
    RMB_KEEP 7, <zField8C
    stz OBJ_TALLY_WAIT
    stz OBJ_WORK_F
    lda #$02
    sta <zField8A
    CALL PlayerProgramStart
    jsr StageShowStartFrame026D
    inc <zField85
    rts

; @original StageClearedWalkOn026D 6B:84EB
; WHAT IT DOES: The walk into the next screen: the player and the scroll move until ScrollXLo is 0; then the next section (below zField8C 7, by the program's own table at $8634's routine) or the next one counted, the sound or the ADPCM for it, the screen cleared and loaded and the stage's objects set up; back to sub-mode 1.
; HOW: As the C. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageClearedWalkOn026D:
    .a8
    .i8
    lda <zField8C
    dec a
    and #$01
    tay
    lda ClearedWalkPushes026D,y
    rep #$20
    .a16
    and #$00FF
    xba
    sta ScrollStepX             ; the step: the table byte as the high byte, low byte 0
    sep #$20
    .a8
    lda OBJ_X
    clc
    adc ClearedWalkSides026D,y
    sta OBJ_X
    jsr StageCameraStep026D
    jsr StepScrollAndRunObjects026E
    lda ScrollX
    beq StageClearedWalkOn026D_at0
    rts
StageClearedWalkOn026D_at0:
    lda <zField8C
    cmp #$07
    bcs StageClearedWalkOn026D_at1
    jsr StageSectionNext026D
    sta <zField86
    bra StageClearedWalkOn026D_at5
StageClearedWalkOn026D_at1:
    inc <zField83
    lda <zStage
    cmp #$83
    beq StageClearedWalkOn026D_at5
    cmp #$0C
    beq StageClearedWalkOn026D_at2
    SMB_KEEP 4, <zField8E
    lda #$FF
    CALL VecSoundCommand
    bra StageClearedWalkOn026D_at5
StageClearedWalkOn026D_at2:
    lda <zField92
    cmp #$04
    beq StageClearedWalkOn026D_at4
    lda #$1C
    clc
    adc <zCharacter
    CALL VecAdpcmLoad
StageClearedWalkOn026D_at4:
    lda #$50
    CALL VecSoundCommand
StageClearedWalkOn026D_at5:
    SMB_KEEP 1, <zField8E
    lda <zField8C
    cmp #$07
    bcs StageClearedWalkOn026D_at6
    jsr StartStageLists026E
StageClearedWalkOn026D_at6:
    jsr ExpandStageVramRuns026E
    ZERO_BLOCK ScrollXFrac, $0030
    ZERO_BLOCK ScrollColumnBlocks, $0088
    lda <zField8E
    pha
    CALL LoadStageEntry026E
    pla
    sta <zField8E
    lda <zRasterEffect
    cmp #$0E
    beq StageClearedWalkOn026D_at7
    cmp #$0F
    bne StageClearedWalkOn026D_at8
StageClearedWalkOn026D_at7:
    CALL StartStageLists
    bra StageClearedWalkOn026D_at10
StageClearedWalkOn026D_at8:
    lda CameraMode
    cmp #$0D
    beq StageClearedWalkOn026D_at9
    cmp #$11
    bne StageClearedWalkOn026D_at10
StageClearedWalkOn026D_at9:
    CALL MapOverlayBank7
    CALL StageOverlayWindow_8EC
    CALL LoadStageEntry026E
StageClearedWalkOn026D_at10:
    RMB_KEEP 1, <zField8E
    lda <zField8C
    cmp #$09
    bcs StageClearedWalkOn026D_at11
    cmp #$07
    bcs StageClearedWalkOn026D_at12
StageClearedWalkOn026D_at11:
    CALL SetUpStageObjects026E
StageClearedWalkOn026D_at12:
    stz <zField8C
    stz <zPaused
    lda #$01
    sta <zGameSubMode
    rts

; @original StageClearedBossWalk026D 6B:85A5
; WHAT IT DOES: Runs the stage frame and the fade timer, then goes to the step zField85 names in the table at $85B2.
; HOW: Two JSRs; LDA, ASL, TAX, a jump through the table.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageClearedBossWalk026D:
    .a8
    .i8
    CALL StepStageFrame026E
    CALL StageFadeTimer
    lda <zField85
    asl a
    tax
    jmp (StageBossSteps026D,x)

; @original StageBossScrollToDoor026D 6B:85B8
; WHAT IT DOES: Scrolls to the boss's door a pixel a frame; at screen 4 the scroll stops, sound $82, the step counted.
; HOW: As the C. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageBossScrollToDoor026D:
    .a8
    .i8
    jsr StageShowStartFrame026D
    jsr StagePlayerFrameB026D
    rep #$20
    .a16
    lda #$0100
    sta ScrollStepX
    sep #$20
    .a8
    dec OBJ_X
    jsr StageCameraStep026D
    jsr StepScrollAndRunObjects026E
    lda ScrollX+1
    cmp #$04
    beq StageBossScrollToDoor026D_at0
    rts
StageBossScrollToDoor026D_at0:
    jsr StageScrollSpeedsOff026D
    stz ScrollStepX+1
    stz ScrollStepX+4
    lda #$82
    CALL VecSoundCommand
    inc <zField85
    rts

; @original StageBossWaitDoor026D 6B:85E8
; WHAT IT DOES: The wait at the boss's door in this program: its own two calls and bytes.
; HOW: StageBossWaitDoor3CD's code with this program's calls and bytes.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageBossWaitDoor026D:
    .a8
    .i8
    jsr StagePlayerFrameB026D
    jsr StepScrollAndRunObjects026E
    lda OBJ_STATE+34
    cmp #$04
    bne StageBossWaitDoor026D_at0
    lda OBJ_WORK_H+34
    bne StageBossWaitDoor026D_at0
    lda #$20
    sta OBJ_WORK_F
    inc <zField85
StageBossWaitDoor026D_at0:
    rts

; @original StageBossWalkOut026D 6B:8602
; WHAT IT DOES: The player walks out of the boss's room; at X $F0 the walk's bytes cleared, the route's next section and the start frame reset (boss_walk_end_026d, $861E).
; HOW: As the C.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageBossWalkOut026D:
    .a8
    .i8
    lda #$B8
    sta OBJ_TALLY_WAIT
    jsr StagePlayerFrame026D
    CALL VecPlayerAndCameraFrame
    CALL PlayerProgramObjects
    jsr StageCameraStep026D
    jsr StepScrollAndRunObjects026E
    lda OBJ_X
    cmp #$F0
    beq StageBossWalkOut026D_at0
    rts
StageBossWalkOut026D_at0:
    lda #$02
    sta <zDisplayDelay
    stz OBJ_TALLY_WAIT
    stz HitAttackFlags
    stz OBJ_WORK_F
    jsr StageSectionNext026D
    stz <zClearKind
    stz OBJ_FRAME
    rts

; @original StageSectionNext026D 6B:8634
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83 set from this program's section order by it.
; HOW: As StageSectionNext (024D:66A), with this program's table.
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSectionNext026D:
    .a8
    .i8
    inc <zField82
    lda <zField82
    tay
    lda SectionOrder026D,y
    sta <zField83
    rts

; @original StageClearedWalkOutB026D 6B:863F
; WHAT IT DOES: Runs the scroll step and the stage frame, then goes to the step zField85 names in the table at $864C.
; HOW: Two JSRs; LDA, ASL, TAX, a jump through the table.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageClearedWalkOutB026D:
    .a8
    .i8
    CALL StageScrollStep026E
    CALL StepStageFrame026E
    lda <zField85
    asl a
    tax
    jmp (StageClearedStepsB026D,x)

; @original StageStopAndStep026D 6B:8656
; WHAT IT DOES: The scroll stopped, a frame of the objects, the next step (as StageStopAndStep, 024D:68C). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: StageScrollSpeedsOff026D and StepScrollAndRunObjects026E, INC zField85.
; Entry: nothing. Exit: N and Z from zField85's INC; the rest as the objects left them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageStopAndStep026D:
    .a8
    .i8
    jsr StageScrollSpeedsOff026D
    jsr StepScrollAndRunObjects026E
    inc <zField85
    rts

; @original StageClearedScrollOn026D 6B:865F
; WHAT IT DOES: A cleared stage's step: the scroll and the objects run, zField8C's bit 7 is cleared and the next step comes (as
; StageClearedScrollOn, 024D:695). Programs 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D and 1CED hold the same bytes.
; HOW: StepScrollAndRunObjects026E; RMB7 of zField8C; INC zField85.
; Entry: X the caller's. Exit: N and Z from zField85's INC; A, X, Y, C and V as the objects left them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageClearedScrollOn026D:
    .a8
    .i8
    jsr StepScrollAndRunObjects026E
    RMB_KEEP 7, <zField8C
    inc <zField85
    rts

; @original StageClearedWalkOff026D 6B:8667
; WHAT IT DOES: The walk off: the player walks on until X reaches the side's end; then zModeDone counted, or the sub-mode's own turns: from zField8C $0F the death's way, with $0B or $0C a list started and the walk out's end.
; HOW: As the C.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageClearedWalkOff026D:
    .a8
    .i8
    jsr StepScrollAndRunObjects026E
    lda <zField8C
    dec a
    and #$01
    tay
    lda ClearedWalkTimers026D,y
    sta OBJ_WORK_F
    sta OBJ_TALLY_WAIT
    jsr StagePlayerFrame026D
    lda <zField8C
    dec a
    and #$01
    tay
    lda ClearedWalkPushes026D,y
    clc
    adc OBJ_X
    sta OBJ_X
    bne StageClearedWalkOff026D_at0
    lda ClearedWalkPushes026D,y
    clc
    adc OBJ_X+1
    sta OBJ_X+1
StageClearedWalkOff026D_at0:
    lda <zField8C
    dec a
    and #$01
    tay
    lda OBJ_X
    cmp ClearedWalkOffEnds026D,y
    bne StageClearedWalkOff026D_at2
    lda <zField8C
    cmp #$0F
    bcs StageClearedWalkOff026D_at3
    cmp #$0B
    beq StageClearedWalkOff026D_at4
    cmp #$0C
    beq StageClearedWalkOff026D_at4
    inc <zModeDone
StageClearedWalkOff026D_at2:
    rts
StageClearedWalkOff026D_at3:
    dec a
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zField83
    lda <zField8C
    dec a
    and #$01
    ora #$02
    sta <zField87
    jmp StageSubStepDeath026D
StageClearedWalkOff026D_at4:
    lda #$66
    ldx #$05
    CALL VecStartListChannelKind2
    jmp StageBossWalkOut026D_at0

; @original StageClearedEnding026D 6B:86D4
; WHAT IT DOES: The ending of a cleared stage: sound $FF, the player bank's $A015, then on while zField8C's low bits are not 0 zModeDone counted; else the walk out's end.
; HOW: As the C.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageClearedEnding026D:
    .a8
    .i8
    lda #$FF
    CALL VecSoundCommand
    CALL MapOverlayBanks5And6At
    CALL PlayerProgramClearObjects
    lda <zField8C
    and #$7F
    bne StageClearedEnding026D_at0
    stz <zField8C
    jmp StageBossWalkOut026D_at0
StageClearedEnding026D_at0:
    sta <zField8C
    inc <zModeDone
    lda #$02
    sta <zDisplayDelay
    stz OBJ_FRAME
    rts

; @original StagePlayerToCentre026D 6B:86F6
; WHAT IT DOES: StagePlayerToCentre's code in the program at 026D, calling its own routines.
; HOW: StagePlayerToCentre's code at this address. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: as StagePlayerToCentre.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StagePlayerToCentre026D:
    .a8
    .i8
    lda OBJ_SUBSTATE
    bne StagePlayerToCentre026D_at0
    lda OBJ_STATE
    cmp #$02
    bcc StagePlayerToCentre026D_at1
StagePlayerToCentre026D_at0:
    lda #$80
    sta OBJ_PAD_FORCE_FRAMES
    stz OBJ_PAD_FORCED
    jsr StagePlayerFrameB026D
    rts
StagePlayerToCentre026D_at1:
    lda #$80
    sta OBJ_PAD_FORCE_FRAMES
    stz OBJ_PAD_FORCED
    lda #$01
    sta PlayerStartPose
    jsr StagePlayerFrameB026D
    lda OBJ_X
    clc
    adc #$02
    and #$FC
    cmp #$80
    beq StagePlayerToCentre026D_at2
    lda OBJ_X
    bmi StagePlayerToCentre026D_at3
    rep #$20
    .a16
    lda #$FC00
    sta ScrollStepX
    sep #$20
    .a8
    lda OBJ_X
    clc
    adc #$04
    sta OBJ_X
    bra StagePlayerToCentre026D_at4
StagePlayerToCentre026D_at3:
    rep #$20
    .a16
    lda #$0400
    sta ScrollStepX
    sep #$20
    .a8
    lda OBJ_X
    clc
    adc #$FC
    sta OBJ_X
StagePlayerToCentre026D_at4:
    jsr StageCameraStep026D
    lda OBJ_X
    clc
    adc #$02
    and #$F8
    cmp #$80
    bne StagePlayerToCentre026D_end
StagePlayerToCentre026D_at2:
    RMB_KEEP 7, <zField8E
    stz OBJ_PAD_FORCE_FRAMES
    stz PlayerStartPose
StagePlayerToCentre026D_end:
    rts

; @original StageDeathByStep026D 6B:876B
; WHAT IT DOES: The death sub-mode: zWaveCounter counted, the stage frame; until step 3 the camera and scroll run with TimeSlowMode 3; then banks 5 and 6 and the step zField80 names through this program's table at $878E.
; HOW: As the C.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageDeathByStep026D:
    .a8
    .i8
    inc <zWaveCounter
    CALL StepStageFrame026E
    lda <zField80
    cmp #$03
    beq StageDeathByStep026D_at0
    lda #$03
    sta TimeSlowMode
    jsr StageCameraStep026D
    jsr StepScrollAndRunObjects026E
    stz TimeSlowMode
StageDeathByStep026D_at0:
    CALL MapOverlayBanks5And6At
    lda <zField80
    asl a
    tax
    jmp (StageDeathSteps026D,x)

; @original StageDeathLeapStart026D 6B:879C
; WHAT IT DOES: StageDeathLeapStart3CD's code in the program at 026D.
; HOW: StageDeathLeapStart3CD's code at this address.
; Entry: as StageDeathLeapStart3CD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageDeathLeapStart026D:
    .a8
    .i8
    CALL PlayerProgramDeathLeap
    CALL PlayerProgramAnimationSound
    inc <zField80
    rts

; @original StageDeathFall026D 6B:87A5
; WHAT IT DOES: Runs the bank's entry at $A00F, calls $A012 if the player's frame changed, and counts zField80 while zField89 is not 0.
; HOW: As the C; the count is in StageDeathLeapStart026D.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageDeathFall026D:
    .a8
    .i8
    lda OBJ_FRAME
    pha
    CALL PlayerProgramDeathObjects
    pla
    cmp OBJ_FRAME
    beq StageDeathFall026D_at0
    CALL PlayerProgramAnimationSound
StageDeathFall026D_at0:
    lda <zField89
    bne *-21
    rts

; @original StagePauseCdThenStock026D 6B:87BA
; WHAT IT DOES: StagePauseCdThenStock's code in the program at 026D.
; HOW: StagePauseCdThenStock's code at this address.
; Entry: as StagePauseCdThenStock.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StagePauseCdThenStock026D:
    .a8
    .i8
    CALL BiosCdPause
    tax
    bne StagePauseCdThenStock026D
    lda <zStock
    bne *+16    ; this program's StageStockTake at $87D2
    lda #$80
    sta <zModeDone
    rts

; @original EnterStageState026D 6B:87F2
; WHAT IT DOES: EnterStageState's code in the program at 026D.
; HOW: EnterStageState's code at this address.
; Entry: as EnterStageState.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
EnterStageState026D:
    .a8
    .i8
    lda <zField86
    sta <zField83
    stz <zField8A
    stz <zField8F
    RMB_KEEP 2, <zField8E
    lda <zStage
    bpl EnterStageState026D_at0
EnterStageState026D_at1:
    CALL BiosCdPause
    tax
    bne EnterStageState026D_at1
    SMB_KEEP 3, <zField8E
EnterStageState026D_at0:
    lda <zGameRunning
    beq EnterStageState026D_at2
    inc <zModeDone
    rts
EnterStageState026D_at2:
    stz <zRasterEffect
    lda #$02
    sta <zDisplayDelay
    stz <zGameSubMode
    rts

; @original StageSubModeOpening026E 6B:8818
; WHAT IT DOES: Sub-mode 5, the opening, in the program at 026D: the wave counter, the stage frame, the player's frame, camera, scroll and objects and the ending's step; once zField8E's bit 0 is set TimeSlowMode and the start pose are cleared and the stage goes into play with one frame of forced pad.
; HOW: As the C.
; Entry: nothing. Exit: A 1, N and Z from it when the stage goes into play; else as the ending's step left them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSubModeOpening026E:
    .a8
    .i8
    inc <zWaveCounter
    CALL StepStageFrame026E
    jsr StagePlayerFrame026D
    CALL VecPlayerAndCameraFrame
    jsr StageCameraStep026D
    jsr StepScrollAndRunObjects026E
    jsr StepStageEnding026E
    BBR_KEEP 0, <zField8E, StageSubModeOpening026E_at0
    stz TimeSlowMode
    lda #$01
    sta <zGameSubMode
    sta OBJ_PAD_FORCE_FRAMES
    stz PlayerStartPose
StageSubModeOpening026E_at0:
    rts

; @original ExpandStageVramRuns026E 6B:883D
; WHAT IT DOES: Clears the stage's VRAM copy buffer and fills the runs of the current section's list, from this program's table of lists at $9C52.
; HOW: expand_vram_runs (stage_vram_runs.c), the body of 024E:082, with this program's table. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list position, N 0, Z 1, C 1. Clobbers zTemp00-02.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageVramRuns026E:
    .a8
    .i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    rep #$20
    .a16
    lda StageVramRunTable026E,y
    sta <zTemp00                ; the list's pointer, one word
    sep #$20
    .a8
    ldy #$00
ExpandStageVramRuns026E_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRuns026E_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRuns026E_at0
    rts
ExpandStageVramRuns026E_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRuns026E_at1
    bra ExpandStageVramRuns026E_at2

; @original StartStageLists026E 6B:886C
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage lists, and the section's script for the character in script slot 7.
; HOW: As StartStageLists (024E:0B1), with this program's tables, ExpandStageLists026F, script slot 7 (the loaded routine: 6) and its return addresses.
; Entry: nothing. Exit: as StartScriptSlotKind1, X 7; C and V from the script index's add. Y as the list expansion left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StartStageLists026E:
    .a8
    .i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListNumbers026E,x
    CALL VecStartListChannel0Kind2
    jsr ExpandStageLists026F
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptNumbers026E,x
    ldx #$07
    JUMP VecStartScriptSlotKind1

; @original StepScrollAndRunObjects026E 6B:8A05
; WHAT IT DOES: Steps the stage scroll, maps the banks eight and nine above zRamBaseBank at $A000 and $C000, and goes on into the overlay at $A000.
; HOW: A JSR to the scroll step at $89EC (the one loaded there: the nine programs hold these bytes), an add, two TAM, and a JMP to $A000.
; Entry: X as the scroll step takes it. Exit: as the code at $A000, entered with A the second bank, N and Z from it, C and V from the add.
; Nothing the game does loads these programs (codemap.unloaded_programs), so nothing is known to reach it.
StepScrollAndRunObjects026E:
    .a8
    .i8
    CALL StageScrollStep026E
    lda #$08
    CALL MapStageBankPair    ; the original: CLC, ADC zRamBaseBank, TAM #$20, INC A, TAM #$40 (the banks 8 and 9 above the RAM base at $A000, $C000)
    JUMP RunObjects    ; the original: JMP $A000, the object code

; @original StageScriptByWave026E 6B:8BD8
; WHAT IT DOES: Starts the stage's script in slot 1 that the wave counter names, when it is not the one already shown (as
; StageScriptByWave, 024E:422). Programs 031E, 043E, 064E, 10DE, 122E, 1A2E, 1B8E and 1CEE hold the same bytes.
; HOW: The counter's low three bits, masked with RichterItemReady, index WaveScripts026E; when the one found differs from
; OBJ_WORK_E+86's second byte, it goes there and StartScriptSlotKind4 starts it in slot 1.
; Entry: nothing. Exit: unchanged script: A the script, X the table index, Z 1, C 1; else as StartScriptSlotKind4 with
; X 1, C as the compare left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageScriptByWave026E:
    .a8
    .i8
    lda <zWaveCounter
    and #$07
    and RichterItemReady
    tax
    lda WaveScripts026E,x
    cmp OBJ_WORK_E+86+1
    beq StageScriptByWave026E_at0
    sta OBJ_WORK_E+86+1
    ldx #$01
    JUMP VecStartScriptSlotKind4
StageScriptByWave026E_at0:
    rts

; @original SetHealthBarAddress026E 6B:8BF9
; WHAT IT DOES: While zField99 is not 0, sets the VRAM address of the bar at the cell $5E less it counts.
; HOW: As SetHealthBarAddress (024E:443), calling the setter loaded at its JSR's address (several programs hold these bytes).
; Entry: nothing. Exit, zField99 0: A 0, Z set. Else: A 2, X and Y the address, C and V from the last add.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
SetHealthBarAddress026E:
    .a8
    .i8
    lda <zField99
    beq SetHealthBarAddress026E_at0
    lda #$5E
    sec
    sbc <zField99
    pha
    and #$0F
    sta <zTemp00
    pla
    and #$F0
    stz <zTemp01
    asl a
    rol <zTemp01
    asl a
    rol <zTemp01
    asl a
    rol <zTemp01
    clc
    adc <zTemp00
    tax
    lda <zTemp01
    adc #$65
    tay
    CALL SetVramAddresses026F
SetHealthBarAddress026E_at0:
    rts

; @original RunStageGaugeB026E 6B:8C22
; WHAT IT DOES: The gauge object's frame, as RunStageGaugeB (024E:46C) with this program's spawn (SpawnStageObject026F).
; Programs 064E, 122E, 1A2E, 1B8E and 1CEE hold the same bytes.
; HOW: SpawnStageObject026F for row 2, the gauge value cleared, running into RunStageGaugeFromFrameB026E.
; Entry: nothing. Exit: as the step the timer check took.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
RunStageGaugeB026E:
    .a8
    .i8
    ldx #$02
    jsr SpawnStageObject026F
    stz BossGaugeShown

; @original RunStageGaugeFromFrameB026E 6B:8C2A
; WHAT IT DOES: The gauge's frame where StepStageFrame026E enters it (as RunStageGaugeFromFrameB, 024E:474):
; without the object's frame, RunStageGaugeB026E; else its X low byte one down unless it is $D8, and the timer
; check (GaugeTimerCheckB026E). Programs 064E, 122E, 1A2E, 1B8E and 1CEE hold the same bytes.
; HOW: A test of the frame, a compare and a DEC, running into GaugeTimerCheckB026E.
; Entry: nothing. Exit: as the step the timer check took.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
RunStageGaugeFromFrameB026E:
    .a8
    .i8
    lda OBJ_FRAME+85
    beq RunStageGaugeB026E
    lda OBJ_X+170
    cmp #$D8
    beq GaugeTimerCheckB026E
    dec OBJ_X+170

; @original GaugeTimerCheckB026E 6B:8C39
; WHAT IT DOES: While the life timer of slot 85 is zero, the gauge steps (GaugeStepB026E); else the boss gauge's flash
; at $8CDB (as GaugeTimerCheckB, 024E:483). Programs 064E, 122E, 1A2E, 1B8E and 1CEE hold the same bytes.
; HOW: LDA and the two jumps.
; Entry: nothing. Exit: as the step or the flash taken.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
GaugeTimerCheckB026E:
    .a8
    .i8
    lda BossGaugeEnding
    beq GaugeStepB026E
    jmp BossGaugeFlash026E

; @original GaugeStepB026E 6B:8C41
; WHAT IT DOES: Moves the gauge one step towards its target, as GaugeStep with this program's VRAM routines (024E:48B). Programs 064E, 122E, 1A2E, 1B8E and 1CEE hold the same bytes.
; HOW: As GaugeStepB, the VRAM routines at $933B, $9350 and $935F.
; Entry: nothing. Exit: as GaugeStep.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
GaugeStepB026E:
    .a8
    .i8
    lda OBJ_HEALTH+16
    bmi GaugeStepB026E_at0
    cmp BossGaugeShown
    beq GaugeStepUpB026E_at0
    bcs GaugeStepUpB026E
    jsr SetGaugeAddressB026E
    ldx #$0F
    ldy #$FF
    CALL AndVramData
    dec BossGaugeShown
    rts
GaugeStepB026E_at0:
    pha
    stz OBJ_HEALTH+16
    jsr GaugeTimerCheckB026E
    pla
    sta OBJ_HEALTH+16
    ldy BossGaugeShown
    bne GaugeStepUpB026E_at0
    sta BossGaugeEnding
    rts

; @original GaugeStepUpB026E 6B:8C6D
; WHAT IT DOES: Grows the gauge one, as GaugeStepUp with this program's VRAM routines (024E:4B7). Programs 064E, 122E, 1A2E, 1B8E and 1CEE hold the same bytes.
; HOW: As GaugeStepUpB, the VRAM routines at $933B, $9350 and $935F.
; Entry: nothing. Exit: as GaugeStepUp.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
GaugeStepUpB026E:
    .a8
    .i8
    inc BossGaugeShown
    jsr SetGaugeAddressB026E
    ldx #$F0
    ldy #$00
    CALL OrVramData
GaugeStepUpB026E_at0:
    rts

; @original SetGaugeAddressB026E 6B:8C7A
; WHAT IT DOES: Points the VDC at the gauge's cell for its value, as SetGaugeAddress with this program's VRAM routine (024E:4C4). Programs 064E, 122E, 1A2E, 1B8E and 1CEE hold the same bytes.
; HOW: As SetGaugeAddressB, the VRAM routines at $933B, $9350 and $935F.
; Entry: nothing. Exit: as SetGaugeAddress.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
SetGaugeAddressB026E:
    .a8
    .i8
    lda BossGaugeShown
    beq GaugeStepUpB026E_at0
    stz <zTemp08
    stz <zTemp09
    cmp #$3F
    bcc SetGaugeAddressB026E_at0
    lda #$C0
    sta <zTemp08
    inc <zTemp09
SetGaugeAddressB026E_at0:
    lda #$5E
    sec
    sbc BossGaugeShown
    pha
    and #$0F
    clc
    adc #$40
    sta <zTemp00
    pla
    and #$F0
    stz <zTemp01
    asl a
    rol <zTemp01
    asl a
    rol <zTemp01
    asl a
    rol <zTemp01
    clc
    adc <zTemp00
    sta <zTemp00
    lda <zTemp01
    adc #$7D
    sta <zTemp01
    lda <zTemp08
    clc
    adc <zTemp00
    tax
    lda <zTemp09
    adc <zTemp01
    tay
    CALL SetVramAddresses026F
SetGaugeAddressB026E_ret:
    rts

; @original BossGaugeFlash026E 6B:8CDB
; WHAT IT DOES: A frame of the boss gauge's flash: masks four cells, counts the flash's step, makes the object in slot 85 fall
; faster and move, and at the bottom hides it and clears bit 2 of zField8E (as BossGaugeFlash, 024E:525). These are
; 024E:525's instructions $4A lower, every operand into the code moved alike; their return addresses are their own. Programs 031E, 043E, 064E, 10DE, 122E, 1A2E,
; 1B8E and 1CEE hold the same bytes, their call at $8CEC going to their own routine there.
; HOW: BossFlashAddresses026E by zTemp01 (from the wave count's bit 0, two at a time below 8), the routine at $8D1A; 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; OBJ_VY of slot 85 plus $0C; ApplyVelocity.
; Entry: nothing. Exit: A the object's Y high, N and Z from it (RMB sets none); X 85.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
BossGaugeFlash026E:
    .a8
    .i8
    lda <zWaveCounter
    and #$01
    sta <zTemp01
BossGaugeFlash026E_at0:
    lda <zTemp01
    asl a
    tax
    ldy BossFlashAddresses026E+1,x
    lda BossFlashAddresses026E,x
    tax
    jsr BossFlashMaskCell026E
    inc <zTemp01
    inc <zTemp01
    lda <zTemp01
    cmp #$08
    bcc BossGaugeFlash026E_at0
    inc BossFlashStep
    rep #$20
    .a16
    lda OBJ_VY+170
    clc
    adc #$000C
    sta OBJ_VY+170              ; the Y speed plus $0C: one word add
    sep #$20
    .a8
    ldx #$55
    CALL VecApplyVelocity
    lda OBJ_Y+171
    beq SetGaugeAddressB026E_ret
    stz OBJ_FRAME+85
    RMB_KEEP 2, <zField8E
    rts

; @original BossFlashMaskCell026E 6B:8D1A
; WHAT IT DOES: Masks one cell of VRAM, $40 words, with random bits and a pattern by the flash's step (as BossFlashMaskCell,
; 024E:564). Programs 064E, 122E, 1A2E, 1B8E and 1CEE hold the same bytes.
; HOW: The VRAM address from X and Y (SetVramAddresses026F); for each word, BossFlashMasks026E by the step's low three bits OR a
; random byte OR zRandom2 OR zRandom1 is both masks of AndVramData, X kept on the stack.
; Entry: X and Y the address. Exit: X 0, N 0, Z 1; A, Y, C and V as the last AndVramData left them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
BossFlashMaskCell026E:
    .a8
    .i8
    CALL SetVramAddresses026F
    ldx #$40
BossFlashMaskCell026E_at0:
    lda BossFlashStep
    and #$07
    tay
    CALL VecNextRandom
    ora <zRandom2
    ora <zRandom1
    ora BossFlashMasks026E,y
    phx
    tax
    tay
    CALL AndVramData
    plx
    dex
    bne BossFlashMaskCell026E_at0
    rts

; @original SetStageTileVramAddress026E 6B:8E3D
; WHAT IT DOES: Sets the VRAM address of the tile pair zTemp04 names, from this program's table of addresses.
; HOW: As SetStageTileVramAddress (024E:687): zTemp04 less bit 0 indexes the table; a tail JMP to the setter loaded at that address (several programs hold these bytes).
; Entry: zTemp04. Exit: A 2, N and Z from it, X the address low, Y the high.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
SetStageTileVramAddress026E:
    .a8
    .i8
    lda <zTemp04
    and #$FE
    tax
    lda StageTileVramAddress026E,x
    ldy StageTileVramAddress026E+1,x
    tax
    JUMP SetVramAddresses026F

; @original StagePausedMapKeys026E 6B:8E64
; WHAT IT DOES: The pause screen's debug keys: Select with Run draws the map's debug marks. Programs 064E, 122E, 1A2E, 1B8E and 1CEE hold the same bytes.
; HOW: Bits 7 and 2 of BiosJoyTrigger together: a jump to StageMapDebug026F; else RTS.
; Entry: nothing. Exit, no press: A the two bits, N, Z and C from comparing with $84. Else as StageMapDebug026F.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StagePausedMapKeys026E:
    .a8
    .i8
    lda BiosJoyTrigger
    and #$84
    cmp #$84
    bne StagePausedMapKeys026E_at0
    jmp StageMapDebug026F
StagePausedMapKeys026E_at0:
    rts

; @original StagePausedStep026E 6B:8EAC
; WHAT IT DOES: The paused game's frame, as StagePausedStep (024E:6EA): until the pause screen is up (zPaused bit 1) StagePausedMapKeys026E, then the sequence. Programs 064E, 122E, 1A2E, 1B8E and 1CEE hold the same bytes.
; HOW: BBR1 of zPaused to StagePausedMapKeys026E at $8E64; else on into StepStageSequence026E.
; Entry: X and Y the caller's. Exit: as StagePausedMapKeys026E or StepStageSequence026E leaves them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StagePausedStep026E:
    .a8
    .i8
    BBR_KEEP 1, <zPaused, StagePausedMapKeys026E

; @original StepStageSequence026E 6B:8EAF
; WHAT IT DOES: Steps the stage's opening sequence one count (as StepStageSequence, 024E:6ED), with this program's
; tables, blends and list channel 4 for 2. Programs 064E, 122E, 1A2E, 1B8E and 1CEE hold the same bytes.
; HOW: As StepStageSequence: the count is StageVar350F; the tables of scripts, frames and lists are at $8F26, $8F33,
; $8F40 and $8F4D, a byte each, by half the count; the list starts on channel 4.
; Entry: X and Y as the blends take them. Exit: as the last step left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StepStageSequence026E:
    .a8
    .i8
    lda OBJ_FALL_DRIFT_DELAY+86+1
    sta <zTemp00
    cmp #$1A
    bne StepStageSequence026E_at0
    RMB_KEEP 1, <zPaused
    stz OBJ_FALL_DRIFT_DELAY+86+1
    lda OBJ_PAD_FORCED+86+1
    eor #$01
    sta OBJ_PAD_FORCED+86+1
    beq StepStageSequence026E_at1
    RMB_KEEP 0, <zPaused
StepStageSequence026E_at1:
    rts
StepStageSequence026E_at0:
    inc OBJ_FALL_DRIFT_DELAY+86+1
    BBS_KEEP 0, <zTemp00, StepStageSequence026E_at2
    lsr <zTemp00
    ldx <zTemp00
    lda StepStageSequence026EValues,x
    ldx #$02
    CALL VecStartScriptSlotKind4
    ldx <zTemp00
    lda StepStageSequence026ETables,x
    ldx #$0B
    CALL VecStartScriptSlotKind4
    ldx <zTemp00
    lda StepStageSequence026ETables2,x
    sta OBJ_FRAME+87
    ldx <zTemp00
    lda StepStageSequence026EValues2,x
    beq StepStageSequence026E_at1
    bmi StepStageSequence026E_at3
    ldx #$04
    JUMP VecStartListChannelKind2
StepStageSequence026E_at3:
    lda #$64
    clc
    adc OBJ_PAD_FORCED+86+1
    ldx #$04
    JUMP VecStartListChannelKind2
StepStageSequence026E_at2:
    lda <zTemp00
    cmp #$11
    bne StepStageSequence026E_at1
    lda OBJ_PAD_FORCED+86+1
    bne StepStageSequence026E_at4
    lda #$01
    sta StageBlendOn+1
    CALL ClearStageStateBytes
    jmp BlendStageScoreRows026F
StepStageSequence026E_at4:
    stz StageBlendOn+1
    jsr BlendStageStockRows026F
    jmp BlendStageScoreAddRows026F

; @original SpawnStageObjectsRows34026E 6B:8F5A
; WHAT IT DOES: Unless zField8E bit 0 is set, spawns rows 3 and 4 and sets up the two anchor objects and the player byte.
; HOW: SpawnSecondPairBody (stage_spawn.c), the body of 024E:798, spawning with the row spawn loaded at its JSR's address (several programs hold these bytes), with this copy's return addresses.
; Entry: nothing. Exit when it spawned: A 2, X 4, Y the second slot, N and Z from A; else as entered.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
SpawnStageObjectsRows34026E:
    .a8
    .i8
    BBR_KEEP 0, <zField8E, SpawnStageObjectsRows34026E_at0
    rts
SpawnStageObjectsRows34026E_at0:
    ldx #$03
    jsr SpawnStageObject026F
    inx
    jsr SpawnStageObject026F
    dec OBJ_X+169
    dec OBJ_Y+171
    lda #$04
    sta OBJ_VX+169
    sta OBJ_VY+171
    lda #$20
    sta OBJ_WORK_E+84
    sta OBJ_WORK_E+85
    lda #$02
    sta TimeSlowMode
    stz OBJ_WORK_G+84
    rts

; @original StepStageEnding026E 6B:8F86
; WHAT IT DOES: StepStageEnding's code in the program at 026D, but for no stage $10 test, with this program's tables and fade.
; HOW: StepStageEnding's code at this address. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: as StepStageEnding. Exit: as the last step left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StepStageEnding026E:
    .a8
    .i8
    lda OBJ_STATE_BEFORE_HIT+84
    bne StepStageEnding026E_at0
    lda <zStage
    beq StepStageEnding026E_at1
    cmp #$0C
    beq StepStageEnding026E_at1
    CALL VecCdPlayAgain
StepStageEnding026E_at1:
    inc OBJ_STATE_BEFORE_HIT+84
StepStageEnding026E_at0:
    dec OBJ_FLING_WAIT+85
    bne StepStageEnding026E_at2
    inc OBJ_DISSOLVE_CLOCK_D+85
    ldy OBJ_DISSOLVE_CLOCK_D+85
    cpy #$07
    bne StepStageEnding026E_at3
    stz OBJ_FRAME+85
    SMB_KEEP 0, <zField8E
    rts
StepStageEnding026E_at3:
    lda StageEndingSpeeds026E,y
    rep #$20
    .a16
    and #$00FF
    xba
    lsr a
    sta OBJ_VY+170              ; the speed halved into the Y speed's high byte, a bit shifted into the low byte: one word
    sep #$20
    .a8
    lda StageEndingTimers026E,y
    sta OBJ_FLING_WAIT+85
StepStageEnding026E_at2:
    lda OBJ_DISSOLVE_CLOCK_D+85
    cmp #$06
    bne StepStageEnding026E_at4
    lda OBJ_FLING_WAIT+85
    cmp #$1F
    bne StepStageEnding026E_at5
    stz OBJ_FRAME+84
StepStageEnding026E_at5:
    sta OBJ_CHILD_ORDER+84
StepStageEnding026E_at4:
    ldx #$55
    CALL VecApplyVelocityY
    dec OBJ_FLING_WAIT+84
    bne StepStageEnding026E_at6
    inc OBJ_DISSOLVE_CLOCK_D+84
    ldy OBJ_DISSOLVE_CLOCK_D+84
    lda StageEndingSpeeds026E,y
    rep #$20
    .a16
    and #$00FF
    xba
    lsr a
    sta OBJ_VX+168              ; the speed halved into the X speed's high byte, a bit shifted into the low byte: one word
    sep #$20
    .a8
    lda StageEndingTimers026E,y
    sta OBJ_FLING_WAIT+84
StepStageEnding026E_at6:
    ldx #$54
    CALL VecApplyVelocityX
    lda OBJ_DISSOLVE_CLOCK_D+84
    cmp #$06
    beq StepStageEnding026E_at7
    rts
StepStageEnding026E_at7:
    lda OBJ_CHILD_ORDER+84
    bra StepStageEndingFade026F

; @original StepStageEndingFade026F 6B:9024
; WHAT IT DOES: StepStageEndingFade's code in the program at 026D, with its rows at $9014 and its own mask routine.
; HOW: StepStageEndingFade's code at this address. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: A the pick. Exit: as the last column left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StepStageEndingFade026F:
    .a8
    .i8
    sta <SpritesLeft
    cmp #$20
    bcc StepStageEndingFade026F_at11
    and #$1F
    lsr a
    bcc StepStageEndingFade026F_at12
    clc
    adc #$10
StepStageEndingFade026F_at12:
    adc #$20
StepStageEndingFade026F_at11:
    pha
    and #$0F
    sta <zTemp10
    lda #$10
    sec
    sbc <zTemp10
    sta <SpritesLeft
    pla
    lsr a
    lsr a
    and #$0C
    tax
    rep #$20
    .a16
    lda StageEndingFadeRows026E,x
    sta <zTemp10                ; the row's address
    lda StageEndingFadeRows026E+2,x
    sta <zTemp12                ; its count (zTemp12) and step (zProduct0)
    sep #$20
    .a8
StepStageEndingFade026F_at14:
    CALL VecNextRandom
    CALL MaskVramRowsRandom026F
    rep #$20
    .a16
    lda <zProduct0
    and #$00FF
    clc
    adc <zTemp10
    sta <zTemp10                ; the row's address plus the step: one word add
    sep #$20
    .a8
    dec <zTemp12
    bne StepStageEndingFade026F_at14
    rts

; @original MaskStageRowCopy026F 6B:90D1
; WHAT IT DOES: Masks one row of the stage's mask buffer from the cells two on: each of the row's eight cells ANDed with the mask in zTemp00.
; HOW: As MaskStageRowCopy (024F:113), with this program's offset table.
; Entry: X the row's base offset, zTemp00 the mask, Y kept for the caller. Exit: A the last cell written, N and Z from X, C and V from the last offset add. X and Y kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
MaskStageRowCopy026F:
    .a8
    .i8
    stx <zTemp08
    phx
    phy
    ldx #$07
MaskStageRowCopy026F_at0:
    lda StageMaskOffsets026F,x
    clc
    adc <zTemp08
    tay
    lda StageMaskBuffer+2,y
    and <zTemp00
    sta StageMaskBuffer,y
    dex
    bpl MaskStageRowCopy026F_at0
    ply
    plx
    rts

; @original MaskStageRow026F 6B:90EC
; WHAT IT DOES: Masks one row of the stage's mask buffer from the cells in place: each of the row's eight cells ANDed with the mask in zTemp00.
; HOW: As MaskStageRow (024F:12E), with this program's offset table.
; Entry: X the row's base offset, zTemp00 the mask, Y kept for the caller. Exit: A the last cell written, N and Z from X, C and V from the last offset add. X and Y kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
MaskStageRow026F:
    .a8
    .i8
    stx <zTemp08
    phx
    phy
    ldx #$07
MaskStageRow026F_at0:
    lda StageMaskOffsets026F,x
    clc
    adc <zTemp08
    tay
    lda StageMaskBuffer,y
    and <zTemp00
    sta StageMaskBuffer,y
    dex
    bpl MaskStageRow026F_at0
    ply
    plx
    rts

; @original BlendStageStockRows026F 6B:910F
; WHAT IT DOES: Shows the player's stock on the stage's tile rows when it changed (as BlendStageStockRows, 024F:151). Programs 064F, 122F, 1A2F, 1B8F and 1CEF hold the same bytes.
; HOW: SaveAndMapStageBanks' bytes, BlendStageRowPair026F, a tail jump into RestoreStageBanks' bytes.
; Entry: X and Y the caller's. Exit: as BlendStageStockRows.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
BlendStageStockRows026F:
    .a8
    .i8
    CALL SaveAndMapStageBanks
    lda StageBlendOn+1
    beq BlendStageStockRows026F_at0
    lda StageShownStock
    cmp <zStock
    beq BlendStageStockRows026F_at1
    lda <zGameSubMode
    cmp #$01
    bne BlendStageStockRows026F_at1
    SMB_KEEP 1, <zPaused
    lda #$C0
    sta StageSequenceDelay
    JUMP RestoreStageBanks
BlendStageStockRows026F_at0:
    phx
    stz StageBlendOn
    lda <zStock
    sta StageShownStock
    CLX_KEEP
    jsr BlendStageRowPair026F
    plx
BlendStageStockRows026F_at1:
    JUMP RestoreStageBanks

; @original BlendStageScoreAddRows026F 6B:913F
; WHAT IT DOES: Shows the score being added on the stage's tile rows while the blend is off (as BlendStageScoreAddRows,
; 024F:181). Programs 064F, 122F, 1A2F, 1B8F and 1CEF hold the same bytes.
; HOW: SaveAndMapStageBanks' bytes, BlendStageRowPair026F twice, a tail jump into RestoreStageBanks' bytes.
; Entry: X and Y the caller's. Exit: as BlendStageScoreAddRows.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
BlendStageScoreAddRows026F:
    .a8
    .i8
    CALL SaveAndMapStageBanks
    lda StageBlendOn+1
    bne BlendStageStockRows026F_at1
    phx
    stz StageBlendOn
    lda <zScoreAddLo
    ldx #$03
    jsr BlendStageRowPair026F
    lda <zScoreAddHi
    ldx #$05
    jsr BlendStageRowPair026F
    plx
    JUMP RestoreStageBanks

; @original BlendStageScoreRows026F 6B:916A
; WHAT IT DOES: Shows the score on the stage's tile rows, a row of changes a step, when it changed (as BlendStageScoreRows,
; 024F:1AC). Programs 064F, 122F, 1A2F, 1B8F and 1CEF hold the same bytes.
; HOW: SaveAndMapStageBanks' bytes, BlendStageRowChanges026F for the score's three bytes, a tail jump into
; RestoreStageBanks' bytes.
; Entry: X the caller's. Exit: as BlendStageScoreRows.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
BlendStageScoreRows026F:
    .a8
    .i8
    CALL SaveAndMapStageBanks
    lda StageBlendOn+1
    bne :+
    jmp BlendStageScoreRows026F_at0
:
    sta StageBlendOn
    lda StageBlendStep
    bne BlendStageScoreRows026F_at1
    lda <zGameSubMode
    cmp #$06
    beq BlendStageScoreRows026F_at2
    BBR_KEEP 1, <zPaused, BlendStageScoreRows026F_at3
BlendStageScoreRows026F_at2:
    lda #$05
    sta StageBlendStep
BlendStageScoreRows026F_at3:
    lda OBJ_WORK_D+86
    cmp <zScore0
    bne BlendStageScoreRows026F_at1
    lda OBJ_WORK_E+86
    cmp <zScore1
    bne BlendStageScoreRows026F_at1
    lda OBJ_WORK_F+86
    cmp <zScore2
    beq BlendStageScoreRows026F_at0
    inc StageBlendStep
    lda <zScore0
    sta OBJ_WORK_J+86
    lda <zScore1
    sta OBJ_WORK_K+86
    lda <zScore2
    sta OBJ_WORK_L+86
BlendStageScoreRows026F_at1:
    phx
    lda OBJ_WORK_D+86
    sta <zBiosAl
    lda <zScore0
    ldx #$01
    jsr BlendStageRowChanges026F
    lda OBJ_WORK_E+86
    sta <zBiosAl
    lda <zScore1
    ldx #$03
    jsr BlendStageRowChanges026F
    lda OBJ_WORK_F+86
    sta <zBiosAl
    lda <zScore2
    ldx #$05
    jsr BlendStageRowChanges026F
    plx
    inc StageBlendStep
    lda StageBlendStep
    cmp #$06
    bne BlendStageScoreRows026F_at0
    stz StageBlendStep
    lda <zScore0
    sta OBJ_WORK_D+86
    lda <zScore1
    sta OBJ_WORK_E+86
    lda <zScore2
    sta OBJ_WORK_F+86
BlendStageScoreRows026F_at0:
    JUMP RestoreStageBanks

; @original BlendStageRowChanges026F 6B:91F4
; WHAT IT DOES: Blends the rows a byte changed: for each nibble of the old byte (zBiosAl) that differs from the new (A), the old
; nibble's row is blended in at the step X or the step after (as BlendStageRowChanges, 024F:236). Programs 064F, 122F, 1A2F, 1B8F and 1CEF hold the same bytes.
; HOW: The low nibbles compared, BlendStageTileRows026E called when they differ; then the high nibbles one step on.
; Entry: A the new byte, zBiosAl the old, X the step. Exit: as BlendStageRowChanges.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
BlendStageRowChanges026F:
    .a8
    .i8
    phx
    sta <zBiosBl
    lda <zBiosAl
    and #$0F
    sta <zBiosAh
    lda <zBiosBl
    and #$0F
    cmp <zBiosAh
    beq BlendStageRowChanges026F_at0
    ldy <zBiosAh
    CALL BlendStageTileRows026E
BlendStageRowChanges026F_at0:
    lda <zBiosAl
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zBiosAh
    lda <zBiosBl
    lsr a
    lsr a
    lsr a
    lsr a
    plx
    inx
    cmp <zBiosAh
    beq BlendStageRowChanges026F_at1
    ldy <zBiosAh
    CALL BlendStageTileRows026E
BlendStageRowChanges026F_at1:
    rts

; @original BlendStageRowPair026F 6B:9224
; WHAT IT DOES: Blends the two rows a byte names: its low nibble's row at the step X, its high nibble's row at the step after
; (as BlendStageRowPair, 024F:266). Programs 064F, 122F, 1A2F, 1B8F and 1CEF hold the same bytes.
; HOW: BlendStageTileRows026E for the low nibble, called, then the same for the high nibble with the step one on, a
; tail jump.
; Entry: A the byte, X the step, Y the second row of the first blend. Exit: as BlendStageTileRows026E.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
BlendStageRowPair026F:
    .a8
    .i8
    phx
    pha
    and #$0F
    CALL BlendStageTileRows026E
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    plx
    inx
    JUMP BlendStageTileRows026E

; @original ExpandStageLists026F 6B:9235
; WHAT IT DOES: Builds the stage's list buffer ($7D00, $300 bytes) from the current section's record, from this program's table of records at $9C4A.
; HOW: expand_stage_lists (stage_lists.c), the body of 024F:277, with this program's table. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place; Y the last index used; X 0 if a run was stored, else kept. Clobbers zTemp00-04.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageLists026F:
    .a8
    .i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    rep #$20
    .a16
    lda StageListTable026F,y
    sta <zTemp00                ; the list's pointer, one word
    sep #$20
    .a8
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ClearStageBitRowsFour026F 6B:9297
; WHAT IT DOES: Clears the stage's bit in four rows of VRAM words, four times over (as ClearStageBitRowsFour, 024F:2D9). Programs 064F, 122F, 1A2F, 1B8F and 1CEF hold the same bytes.
; HOW: Three BSRs to ClearStageBitRows026F and the fall into it.
; Entry: as ClearStageBitRows026F. Exit: as the last ClearStageBitRows026F.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ClearStageBitRowsFour026F:
    .a8
    .i8
    CALL ClearStageBitRows026F
    CALL ClearStageBitRows026F
    CALL ClearStageBitRows026F
    JUMP ClearStageBitRows026F    ; the original runs on into ClearStageBitRows (a video routine, not converted)

; @original SpawnStageObject026F 6B:936E
; WHAT IT DOES: Puts a new object in the slot a row of this program's spawn tables names, with the row's frame, sprite set and X and Y low bytes.
; HOW: As SpawnStageObject (024F:3B0), with this program's tables and return address. The position's low bytes are set alone (byte stores, the slot doubled in Y).
; Entry: X the row. Exit: A the Y low byte, N and Z from it, Y the slot. X kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
SpawnStageObject026F:
    .a8
    .i8
    lda StageSpawnSlot026F,x
    tay
    CALL VecClearObjectInY
    lda StageSpawnFrame026F,x
    sta OBJ_FRAME,y
    lda StageSpawnKind026F,x
    sta OBJ_SPRITE_SET,y
    phy
    tya
    asl a
    tay
    lda StageSpawnXLo026F,x
    sta OBJ_X,y                 ; the low bytes alone (byte data)
    lda StageSpawnYLo026F,x
    sta OBJ_Y,y
    ply
    rts

; @original StageMapDebug026F 6B:93B6
; WHAT IT DOES: The map's debug marks, from the pause screen, as StageMapDebug3CD (03CF:48B). Programs 064F, 122F, 1A2F, 1B8F and 1CEF hold the same bytes.
; HOW: Three tests of SaveBuffer's pages and calls of FillMarkedTiles026F.
; Entry: nothing. Exit: as the last test or call left them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageMapDebug026F:
    .a8
    .i8
    lda SaveBuffer+1
    bmi StageMapDebug026F_at0
    ldy #$10
    lda #$7D
    ldx #$10
    jsr FillMarkedTiles026F
StageMapDebug026F_at0:
    lda SaveBuffer+2
    bmi StageMapDebug026F_at1
    ldy #$00
    lda #$7E
    ldx #$20
    jsr FillMarkedTiles026F
StageMapDebug026F_at1:
    lda SaveBuffer+3
    bmi StageMapDebug026F_at2
    ldy #$00
    lda #$7F
    ldx #$30
    jsr FillMarkedTiles026F
StageMapDebug026F_at2:
    rts

; @original FillMarkedTiles026F 6B:93DF
; WHAT IT DOES: For each non-zero byte of a 256-byte table from index Y on, fills one 16-word VRAM tile with $55AA: the
; tile at address X*$100 + index*16.
; HOW: The table's address (A its high byte) in zTemp00-01. For a marked index: the write address selected, the address
; set (the index shifted four times through zTemp03, X ORed into the high byte), the data register selected, sixteen
; words by ST1 and ST2.
; Entry: A the table's page, X the VRAM address high bits, Y the first index. Exit: Y 0, N 0, Z 1. If any tile was
; filled: X 0, C 0; else X and C kept. A 2 if index $FF was filled, else 0. V kept. Clobbers zTemp00-03.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
FillMarkedTiles026F:
    .a8
    .i8
    stz <zTemp00
    sta <zTemp01
    stx <zTemp02
FillMarkedTiles026F_at0:
    lda (<zTemp00),y
    beq FillMarkedTiles026F_at2
    stz <zTemp03
    tya
    asl a
    rol <zTemp03
    asl a
    rol <zTemp03
    asl a
    rol <zTemp03
    asl a
    rol <zTemp03
    CALL FillMarkedTileVdc026F    ; the original: VecSelectVramWriteAddress, A and zTemp03 | zTemp02 to the chip, VecSelectVramData, 16 words by ST1/ST2
FillMarkedTiles026F_at2:
    iny
    bne FillMarkedTiles026F_at0
    rts

; @original HitTestAllObjects026F 6B:9415
; WHAT IT DOES: One frame of hit testing in the stage programs (as HitTestAllObjects, 024F:3F8): places the first
; sixteen hitboxes and tests the objects from $57 down to $10, clearing the hit-taken byte of each whose timer is
; running and counting that timer down. Programs 064F, 122F, 1A2F, 1B8F and 1CEF hold the same bytes.
; HOW: A JSR to ComputeHitboxPositions' bytes at $9430, then HitTestObject026F for each object.
; Entry: X kept on the stack. Exit: as the last object left it; X kept, C 0.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
HitTestAllObjects026F:
    .a8
    .i8
    phx
    CALL ComputeHitboxPositions
    ldx #$57
HitTestAllObjects026F_at1:
    jsr HitTestObject026F
    lda OBJ_INVULN_TIMER,x
    beq HitTestAllObjects026F_at0
    stz OBJ_HIT_TAKEN,x
    dec OBJ_INVULN_TIMER,x
HitTestAllObjects026F_at0:
    dex
    cpx #$10
    bcs HitTestAllObjects026F_at1
    plx
    rts

; @original HitTestObject026F 6B:9483
; WHAT IT DOES: The stage programs' hit test (as HitTestObject, 024F:466): the object X's hitbox against the other
; side's slots and, on the first overlap, the handler its kind names in this program's table at $9542. Programs 064F,
; 122F, 1A2F, 1B8F and 1CEF hold the same bytes.
; HOW: HitTestObject's code with this program's table. 16-bit: the hit box offsets are sign extended to 16 bits and added to the object's X and Y as word adds (the slot doubled in X); the handler's address is one word copy; with no handler for the kind it returns through the original's return.
; Entry: X the object. Exit: with no hit A the last value, Y $FF, N set; with one, as the handler.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
HitTestObject026F:
    .a8
    .i8
    stz OBJ_HIT_TAKEN,x
    lda OBJ_HITBOX_ON,x
    bne HitTestObject026F_at0
    jmp HitTestObject026F_at1
HitTestObject026F_at0:
    lda OBJ_HITBOX_HALF_W,x
    ora OBJ_HITBOX_HALF_H,x
    bne HitTestObject026F_at2
    jmp HitTestObject026F_at1
HitTestObject026F_at2:
    lda OBJ_HITBOX_DX,x
    sta <zTemp01
    lda OBJ_FACING_LEFT,x
    beq HitTestObject026F_at3
    lda <zTemp01
    eor #$FF
    inc a
    sta <zTemp01
HitTestObject026F_at3:
    lda <zTemp01
    phx
    pha
    txa
    asl a
    tax
    pla
    rep #$20
    .a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080                  ; the hit box's X offset, sign extended to 16 bits
    clc
    adc OBJ_X,x                 ; plus the object's X: one word add
    sep #$20
    .a8
    sta WorkByteA               ; its low byte
    plx
    xba                         ; A the sum's high byte, N and Z from it
    beq :+
    jmp HitTestObject026F_at1
:
    lda OBJ_HITBOX_DY,x
    phx
    pha
    txa
    asl a
    tax
    pla
    rep #$20
    .a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080                  ; the hit box's Y offset, sign extended to 16 bits
    clc
    adc OBJ_Y,x                 ; plus the object's Y: one word add
    sep #$20
    .a8
    sta WorkByteB
    plx
    xba                         ; A the sum's high byte, N and Z from it
    bne HitTestObject026F_at1
    lda OBJ_HITBOX_ON,x
    bpl HitTestObject026F_at6
    CLY_KEEP
    bra HitTestObject026F_at7
HitTestObject026F_at6:
    ldy #$0F
HitTestObject026F_at7:
    lda OBJ_HITBOX_ON,y
    beq HitTestObject026F_at8
    lda HitboxHi,y
    bne HitTestObject026F_at8
    lda OBJ_HITBOX_HALF_W,x
    clc
    adc OBJ_HITBOX_HALF_W,y
    sta StreamStepLo
    lda OBJ_HITBOX_HALF_H,x
    clc
    adc OBJ_HITBOX_HALF_H,y
    sta StreamStepHi
    lda WorkByteA
    sec
    sbc HitboxXLo,y
    bcs HitTestObject026F_at9
    eor #$FF
    inc a
HitTestObject026F_at9:
    cmp StreamStepLo
    bcs HitTestObject026F_at8
    lda WorkByteB
    sec
    sbc HitboxYLo,y
    bcs HitTestObject026F_at10
    eor #$FF
    inc a
HitTestObject026F_at10:
    cmp StreamStepHi
    bcc HitTestObject026F_at11
HitTestObject026F_at8:
    dey
    bpl HitTestObject026F_at7
HitTestObject026F_at1:
    rts
HitTestObject026F_at11:
    txa
    sta OBJ_WORK_O,y
    sty <zHitSlot
    lda OBJ_WORK_N,y
    beq HitStoreHandler026F_at0
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda HitHandlers026F,y
    sta <zTemp00                ; the handler's address, one word
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, as the original
    ldy <zHitSlot
    jmp (zTemp00)

; @original HitStoreHandler026F 6B:9560
; WHAT IT DOES: The hit store handler of the stage programs (as HitStoreHandler, 024F:543): the hit slot's value into
; the object's hit-taken byte; when the first object's hit-taken byte is empty and the byte at $2745 is 0, the first
; object's hit-taken byte and health take the object's two stored bytes. Programs 064F, 122F, 1A2F, 1B8F and 1CEF
; hold the same bytes, and 031F, 043F and 10DF at $97E2.
; HOW: HitStoreHandler's code with a test of $2745 before the two copies.
; Entry: X the object, Y the hit slot. Exit: A the last byte loaded, N and Z from it. X, Y, C and V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
HitStoreHandler026F:
    .a8
    .i8
    lda OBJ_WORK_N,y
    sta OBJ_HIT_TAKEN,x
    lda OBJ_HIT_TAKEN
    bne HitStoreHandler026F_at0
    lda HitStoreGate
    bne HitStoreHandler026F_at0
    lda OBJ_WORK_C,x
    sta OBJ_HIT_TAKEN
    lda OBJ_WORK_B,x
    sta OBJ_HEALTH
HitStoreHandler026F_at0:
    rts

; @original StageHitReportTop026F 6B:95B5
; WHAT IT DOES: As StageHitReportTop (024F:593), but side 2 gives the attack power 6.
; HOW: StageHitReportTop's code with the power 6; both branches go to the report at $958A, which holds HitReportHandler's bytes.
; Entry: as StageHitReportTop.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageHitReportTop026F:
    .a8
    .i8
    lda OBJ_PACE,x
    and #$80
    rol a
    rol a
    and #$01
    inc a
    sta OBJ_ATTACK_SIDE,y
    cmp #$02
    bne *-58    ; the report at $958A
    lda #$06
    sta OBJ_ATTACK_POWER,y
    bra *-65    ; the report at $958A

; @original TerrainLookup026F 6B:95CD
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object (as TerrainLookupB, 024F:5AB), from
; this program's probe table at $D2BB.
; HOW: TerrainLookupB's code with this program's table, reading with the read at $96A1. 16-bit: the probe's X and Y offsets (words in the table, read through the pointer) are added to the object's X and Y as word adds (the slot doubled in X, X pushed and pulled); the end mark is the X offset's high byte $80.
; Entry: A probe, X object. Exit: as TerrainLookupB.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookup026F:
    .a8
    .i8
    asl a
    tay
    rep #$20
    .a16
    lda ProbeTable026F,y
    sta <zTemp0C
    sep #$20
    .a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookup026F_at1:
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda (<zTemp0C),y            ; the probe's X offset, one word
    sta <zTemp00
    and #$FF00
    cmp #$8000                  ; the end mark: high byte $80
    sep #$20
    .a8
    beq TerrainLookup026F_at0
    rep #$20
    .a16
    lda <zTemp00
    clc
    adc OBJ_X,x
    sta <zTemp00                ; the probe's X: the offset plus the object's X, one word add
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02                ; the probe's Y, one word add
    iny
    iny
    sep #$20
    .a8
    plx
    phy
    CALL TerrainTileRead026F
TerrainLookup026F_at2:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp TerrainLookup026F_at1
:
    rts
TerrainLookup026F_at0:
    plx
    iny
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    CLA_KEEP
    bra TerrainLookup026F_at2

; @original TerrainLookupAlt026F 6B:962D
; WHAT IT DOES: TerrainLookup026F, then a second look at each column that found floor (as TerrainLookupAltB, 024F:60B).
; HOW: TerrainLookupAltB's code with this program's table. 16-bit: the probe's offsets added to the object's X and Y as word adds; the $FFF8 lift of the Y stays the original's two byte adds into zTemp02.
; Entry and exit: as TerrainLookup026F.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookupAlt026F:
    .a8
    .i8
    pha
    jsr TerrainLookup026F
    pla
    asl a
    tay
    rep #$20
    .a16
    lda ProbeTable026F,y
    sta <zTemp0C
    sep #$20
    .a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookupAlt026F_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bpl :+
    jmp TerrainLookupAlt026F_at0
:
    bne :+
    jmp TerrainLookupAlt026F_at0
:
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00                ; the probe's X: the offset plus the object's X, one word add
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02                ; the probe's Y, one word add
    iny
    iny
    sep #$20
    .a8
    plx
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL TerrainTileRead026F
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAlt026F_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAlt026F_at1:
    ply
TerrainLookupAlt026F_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp TerrainLookupAlt026F_at2
:
    rts
TerrainLookupAlt026F_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAlt026F_at3

; @original TileStepC026F 6B:9774
; WHAT IT DOES: A slope tile: moves the point's row by the table at $980F on its column (as TileStepC, 050F:752).
; HOW: TileStepC's code with this program's table.
; Entry and exit: as TileStepC.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileStepC026F:
    .a8
    .i8
    ldy <zTemp00
    lda TileStepsC026F,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileRowA026F 6B:9781
; WHAT IT DOES: A slope tile: the point's new row from the eight by eight table at $9817 on its row and column (as TileRowA, 050F:75F).
; HOW: TileRowA's code with this program's table.
; Entry and exit: as TileRowA.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileRowA026F:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowsA026F,y
    sta <zTemp02
    lda #$81
    rts

; @original TileRowB026F 6B:9792
; WHAT IT DOES: As TileRowB (050F:770), with the table at $9857.
; HOW: TileRowB's code with this program's table.
; Entry and exit: as TileRowB.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileRowB026F:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowsB026F,y
    sta <zTemp02
    lda #$81
    rts

; @original TileHalfStepA026F 6B:97A3
; WHAT IT DOES: The tiles $87-$8A: a step from the pairs at $97FF that differs between the tile's halves (as TileHalfStepA, 050F:781).
; HOW: TileHalfStepA's code with this program's table.
; Entry and exit: as TileHalfStepA.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileHalfStepA026F:
    .a8
    .i8
    sec
    sbc #$83
    asl a
    tay
    BBR_KEEP 2, <zTemp00, TileHalfStepA026F_at0
    iny
TileHalfStepA026F_at0:
    lda TileHalfStepsA026F,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileHalfStepB026F 6B:97B7
; WHAT IT DOES: The tiles $8C-$8F: a step from the pairs at $9807 that differs between the tile's halves (as TileHalfStepB, 050F:795).
; HOW: TileHalfStepB's code with this program's table.
; Entry and exit: as TileHalfStepB.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileHalfStepB026F:
    .a8
    .i8
    sec
    sbc #$8C
    asl a
    tay
    BBS_KEEP 2, <zTemp00, TileHalfStepB026F_at0
    iny
TileHalfStepB026F_at0:
    lda TileHalfStepsB026F,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileStepD026F 6B:97D0
; WHAT IT DOES: As TileStepD (050F:7AE), with the table at $9897.
; HOW: TileStepD's code with this program's table.
; Entry and exit: as TileStepD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileStepD026F:
    .a8
    .i8
    ldy <zTemp00
    lda TileStepsD026F,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileRowC026F 6B:97DD
; WHAT IT DOES: As TileRowC (050F:7BB), with the table at $989F.
; HOW: TileRowC's code with this program's table.
; Entry and exit: as TileRowC.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileRowC026F:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowsC026F,y
    sta <zTemp02
    lda #$81
    rts

; @original TileRowD026F 6B:97EE
; WHAT IT DOES: As TileRowD (050F:7CC), with the table at $98DF.
; HOW: TileRowD's code with this program's table.
; Entry and exit: as TileRowD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileRowD026F:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowsD026F,y
    sta <zTemp02
    lda #$81
    rts

; @original TileStepTwice026F 6B:991F
; WHAT IT DOES: As TileStepTwice (0510:0FD), with this program's tables.
; HOW: TileStepTwice's code, entering TileStepOffset026F past its LDY.
; Entry: as TileStepTwice.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileStepTwice026F:
    .a8
    .i8
    ldy <zTemp00
    lda TileRowOffsets026F,y
    inc a
    tay
    bra TileStepOffset026F_at0

; @original TileRowOffset026F 6B:9928
; WHAT IT DOES: As TileRowOffset (0510:106), with this program's tables.
; HOW: TileRowOffset's code, entering TileRowE026F at its TAY.
; Entry: as TileRowOffset.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileRowOffset026F:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    ldy <zTemp00
    clc
    adc TileRowOffsets026F,y
    inc a
    bra TileRowE026F_at0

; @original TileStepOffset026F 6B:9936
; WHAT IT DOES: As TileStepOffset (0510:114), with this program's tables.
; HOW: TileStepOffset's code, storing through TileRowE026F's end.
; Entry: as TileStepOffset.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileStepOffset026F:
    .a8
    .i8
    ldy <zTemp00
TileStepOffset026F_at0:
    lda <zTemp02
    clc
    adc TileRowOffsets026F,y
    inc a
    bra TileRowE026F_at1

; @original TileRowE026F 6B:9941
; WHAT IT DOES: As TileRowE (0510:11F), with this program's tables.
; HOW: TileRowE's code with this program's table.
; Entry: as TileRowE.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileRowE026F:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
TileRowE026F_at0:
    tay
    lda TileRowsE026F,y
TileRowE026F_at1:
    sta <zTemp02
    lda #$81
    rts

; @original StageGateByState026F 6B:99DD
; WHAT IT DOES: StageGateByState (0250:1BB) in this program.
; HOW: The same code with its own table of handlers at $99EF. The programs at 064F and 122F hold the same bytes. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry, exit: as StageGateByState.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageGateByState026F:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda StageGateHandlers026F,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original StageGateShow026F 6B:99FD
; WHAT IT DOES: StageGateShow (0250:1DB) in this program.
; HOW: The same code with its own frames at $9A0D and its own return address. The programs at 064F and 122F hold the same bytes.
; Entry, exit: as StageGateShow.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageGateShow026F:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda StageGateFrames026F,y
    sta OBJ_FRAME,x
; @entry Entry9A0C_26D 6B:9A0C
Entry9A0C_26D:
    .a8
    .i8
    rts

; @original StageDoorTouched026F 6B:9A11
; WHAT IT DOES: StageDoorTouched (0250:1EF) in this program.
; HOW: The same code with its own return address. The programs at 064F and 122F hold the same bytes.
; Entry, exit: as StageDoorTouched.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageDoorTouched026F:
    .a8
    .i8
    lda StageDoorHeld
    eor #$01
    and PlayerDoorReady
    beq StageDoorTouched026F_at2
    lda OBJ_HIT_TAKEN,x
    beq StageDoorTouched026F_at2
    cmp #$03
    bcs StageDoorTouched026F_at2
    lda OBJ_START_ARG,x
    and #$0F
    inc a
    sta <zField8C
    lda CameraMode
    cmp #$01
    beq StageDoorTouched026F_at0
    cmp #$18
    bne StageDoorTouched026F_at1
StageDoorTouched026F_at0:
    stz CameraMode
StageDoorTouched026F_at1:
    lda #$03
    sta <zSubStep
    inc OBJ_STATE,x
    stz OBJ_GATE_STEP,x
    lda #$04
    sta OBJ_GATE_WAIT,x
    lda OBJ_START_ARG,x
    and #$F0
    beq StageDoorTouched026F_at3
    stz <zRasterEffect
    stz CameraMode
    cmp #$F0
    beq StageDoorTouched026F_at2
    lsr a
    lsr a
    lsr a
    lsr a
    ora #$80
    phx
    ldx #$06
    CALL VecStartListChannelKind2
    plx
StageDoorTouched026F_at2:
    rts
StageDoorTouched026F_at3:
    lda OBJ_START_ARG,x
    cmp #$02
    bcc StageDoorTouched026F_at2
    cmp #$06
    bcs StageDoorTouched026F_at2
    lda #$0C
    JUMP BiosCdFade

; @original StageGateRise026F 6B:9A81
; WHAT IT DOES: StageGateRise (0250:25F) in this program.
; HOW: The same code with its own frames at $9A0D, return address and sound $66. The programs at 064F and 122F hold the same bytes.
; Entry, exit: as StageGateRise.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageGateRise026F:
    .a8
    .i8
    dec OBJ_GATE_WAIT,x
    bne StageGateRise026F_at1
    inc OBJ_GATE_STEP,x
    lda OBJ_GATE_STEP,x
    cmp #$04
    bne StageGateRise026F_at0
    inc OBJ_STATE,x
    lda <zField8C
    ora #$80
    sta <zField8C
    lda #$66
    JUMP VecSoundCommand
StageGateRise026F_at0:
    lda #$04
    sta OBJ_GATE_WAIT,x
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda StageGateFrames026F,y
    clc
    adc OBJ_GATE_STEP,x
    sta OBJ_FRAME,x
    clc
    adc StageGateLists026F,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
StageGateRise026F_at1:
    rts

; @original StageGateFall026F 6B:9AE6
; WHAT IT DOES: StageGateFall (0250:2C4) in this program.
; HOW: The same code with its own frames at $9A0D, return address and sound $66. The programs at 064F and 122F hold the same bytes.
; Entry, exit: as StageGateFall.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageGateFall026F:
    .a8
    .i8
    dec OBJ_GATE_WAIT,x
    bne StageGateFall026F_at1
    dec OBJ_GATE_STEP,x
    bpl StageGateFall026F_at0
    inc OBJ_STATE,x
    lda #$66
    JUMP VecSoundCommand
StageGateFall026F_at0:
    lda #$04
    sta OBJ_GATE_WAIT,x
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda StageGateFrames026F,y
    clc
    adc OBJ_GATE_STEP,x
    sta OBJ_FRAME,x
    clc
    adc StageGateLists026F,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
StageGateFall026F_at1:
    rts

; ---- the tables ----
; the disc's bytes at $8216 of the program at 026D: the play sub-step's next sub-steps by zSubStep
StagePlayHandlers026D:
    .addr ProgramRts8224_26D
    .addr ProgramRts8225_26D
    .addr StageSubStepDeath026D
    .addr StageChooseClearKind026D
    .addr StageSubStepFadeOut026D
    .addr StageSubStepFadeOutLate026D
    .addr StageSubStepTally026D
; the disc's bytes at $82ED of the program at 026D: its table of the death's phases
StageDeathPhases026D:
    .addr StageForcedWalk026D
    .addr StageForcedWalkB026D
    .addr StageFallRight026D
    .addr StageFallLeft026D
; the disc's bytes at $8316 of the program at 026D: the forced pad by the side the player faces, $80 then $20, in the 026D programs
ForcedWalkPads026D:
    .byte $80, $20
; the disc's bytes at $83E1 of the program at 026D: this program's table of the cleared ways
StageClearKinds026D:
    .addr StageRestartInPlace026D
    .addr StageClearedWalkOut026D
    .addr StageClearedBossWalk026D
    .addr StageClearedWalkOutB026D
    .addr StageClearedEnding026D
; the disc's bytes at $8414 of the program at 026D: the walk's scroll push by side
ClearedWalkPushes026D:
WalkScrollStepByRoute026D:
    .byte $01, $FF
; the disc's bytes at $8416 of the program at 026D: the walk's step by side
ClearedWalkSides026D:
WalkPlayerStepByRoute026D:
    .byte $FF, $01
; the disc's bytes at $8418 of the program at 026D: the player's X low a walk-out stops at by route
WalkStopXByRoute026D:
    .byte $70, $90
; the disc's bytes at $841A of the program at 026D: where the walk back ends, by side
ClearedWalkEnds026D:
    .byte $B0, $50
; the disc's bytes at $841C of the program at 026D: the walk back's OBJ_WORK_F, by side
ClearedWalkTimers026D:
    .byte $20, $80
; the disc's bytes at $841E of the program at 026D: where the walk off ends, by side
ClearedWalkOffEnds026D:
    .byte $40, $C0
; the disc's bytes at $842E of the program at 026D: the player's frame at a start by zCharacter, in the 026D programs
StartFrameByCharacter026D:
    .byte $47, $01
; the disc's bytes at $843D of the program at 026D: its tables of the cleared stage's steps
StageClearedSteps026D:
    .addr StageClearedWaitObjects026D
    .addr StageWalkOutScroll026D
    .addr StageClearedWaitScroll026D
    .addr StageClearedWalkBack026D
    .addr StageClearedWalkOn026D
; the disc's bytes at $85B2 of the program at 026D: 
StageBossSteps026D:
    .addr StageBossScrollToDoor026D
    .addr StageBossWaitDoor026D
    .addr StageBossWalkOut026D
; the disc's bytes at $864C of the program at 026D: 
StageClearedStepsB026D:
    .addr StageClearedWaitObjects026D
    .addr StageStopAndStep026D
    .addr StageClearedWaitScroll026D
    .addr StageClearedScrollOn026D
    .addr StageClearedWalkOff026D
; the disc's bytes at $878E of the program at 026D: this program's table of the death's steps
StageDeathSteps026D:
    .addr StageDeathLeapStart026D
    .addr StageDeathFall026D
    .addr StagePauseCdThenStock026D
    .addr 0 ; $87EA: no routine of the listing begins there
    .addr EnterStageState026D
    .addr 0 ; $87C9: no routine of the listing begins there
    .addr 0 ; $87E0: no routine of the listing begins there
; the disc's bytes at $8BF1 of the program at 026D: the eight script numbers by wave, in the 026D programs
WaveScripts026E:
    .byte $13, $14, $15, $16, $17, $16, $15, $14
; the disc's bytes at $8CC3 of the program at 026D: the boss gauge flash's VRAM cells, a word each, in the 026D programs
BossFlashAddresses026E:
    .byte $00, $7E, $40, $7E, $80, $7E, $C0, $7E, $00, $7F, $40, $7F, $80, $7F, $C0, $7F
; the disc's bytes at $8CD3 of the program at 026D: the boss gauge flash's mask patterns by its step's low three bits, in the 026D programs
BossFlashMasks026E:
    .byte $7E, $18, $00, $00, $7E, $3C, $00, $00
; the disc's bytes at $8E4C of the program at 026D: VRAM addresses of the stage's tile pairs, a word each
StageTileVramAddress026E:
    .byte $48, $64, $08, $64, $48, $60, $08, $60, $46, $65, $06, $65, $02, $02, $02, $02
; the disc's bytes at $8F26 of the program at 026D: table StepStageSequence026E reads
StepStageSequence026EValues:
    .byte $09, $0A, $0B, $0C, $0D, $0D, $0D, $06, $06, $07, $08, $09, $09
; the disc's bytes at $8F33 of the program at 026D: table StepStageSequence026E reads
StepStageSequence026ETables:
    .byte $12, $12, $12, $12, $12, $12, $12, $0E, $0E, $0F, $10, $11, $12
; the disc's bytes at $8F40 of the program at 026D: table StepStageSequence026E reads
StepStageSequence026ETables2:
    .byte $01, $01, $01, $01, $01, $02, $02, $02, $01, $01, $01, $01, $01
; the disc's bytes at $8F4D of the program at 026D: table StepStageSequence026E reads
StepStageSequence026EValues2:
    .byte $00, $00, $00, $00, $00, $61, $62, $63, $80, $00, $00, $00, $00
; the disc's bytes at $9007 of the program at 026D: a step's speed by step, from 1
StageEndingSpeeds026E:
    .byte $1C, $04, $03, $02, $01, $00
; the disc's bytes at $900D of the program at 026D: a step's timer by step, from 1
StageEndingTimers026E:
    .byte $00, $10, $10, $10, $10, $20, $3F
; the disc's bytes at $9014 of the program at 026D: four bytes a row: the VRAM address, the columns, the address step
StageEndingFadeRows026E:
    .byte $00, $6C, $05, $40, $40, $6D, $01, $40, $80, $6D, $05, $80, $C0, $6D, $05, $80
    .byte $85, $17, $C9, $20, $90, $0A, $29, $1F, $4A, $90, $03, $18, $69, $10, $69, $20
; the disc's bytes at $9107 of the program at 026D: the eight offsets of the mask buffer's cells one step touches
StageMaskOffsets026F:
    .byte $00, $01, $20, $21, $40, $41, $60, $61
; the disc's bytes at $92E5 of the program at 026D: the low byte of the stage's bit in the cleared word, by stage index, in the 026D programs
StageClearBitLo026F:
    .byte $7F, $BF, $DF, $EF, $F7, $FB, $FD, $FE
; the disc's bytes at $92ED of the program at 026D: and its high byte
StageClearBitHi026F:
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
; the disc's bytes at $938E of the program at 026D: by spawn row
StageSpawnSlot026F:
    .byte $57, $56, $55, $54, $55, $53, $54, $55
; the disc's bytes at $9396 of the program at 026D: by spawn row
StageSpawnFrame026F:
    .byte $01, $00, $15, $04, $03, $00, $16, $17
; the disc's bytes at $939E of the program at 026D: by spawn row
StageSpawnKind026F:
    .byte $05, $03, $05, $05, $05, $05, $05, $05
; the disc's bytes at $93A6 of the program at 026D: by spawn row
StageSpawnXLo026F:
    .byte $08, $1C, $FF, $70, $58, $80, $80, $80
; the disc's bytes at $93AE of the program at 026D: by spawn row
StageSpawnYLo026F:
    .byte $10, $24, $10, $60, $80, $60, $60, $60
; the disc's bytes at $9542 of the program at 026D: the hit handler of each kind from 1, a word each
HitHandlers026F:
    .addr HitStoreHandler026F
    .addr HitStoreHandler026F
    .addr HitStoreHandler026F
    .addr HitStoreHandler026F
    .addr NEAR_HitReportHandler
    .addr NEAR_StageHitReportLow
    .addr 0 ; $95A2: no routine of the listing begins there
    .addr StageHitReportTop026F
    .addr NEAR_StageHitReportHigh
    .addr NEAR_HitReportHandler
    .addr NEAR_HitReportHandler
    .addr 0 ; $95A2: no routine of the listing begins there
    .addr NEAR_HitReportHandler
    .addr NEAR_HitReportHandler
    .addr NEAR_HitReportHandler
; the disc's bytes at $973C of the program at 026D: the handlers for attributes $80-$9B, a word each
TileHandlers026F:
    .addr TileStepC026F
    .addr TileRowA026F
    .addr TileRowB026F
    .addr TileStepD026F
    .addr TileRowC026F
    .addr TileRowD026F
    .addr 0 ; $97CB: no routine of the listing begins there
    .addr TileHalfStepA026F
    .addr TileHalfStepA026F
    .addr TileHalfStepA026F
    .addr TileHalfStepA026F
    .addr 0 ; $97CB: no routine of the listing begins there
    .addr TileHalfStepB026F
    .addr TileHalfStepB026F
    .addr TileHalfStepB026F
    .addr TileHalfStepB026F
    .addr TileRowE026F
    .addr TileStepOffset026F
    .addr TileRowOffset026F
    .addr TileStepTwice026F
    .addr 0 ; $9992: no routine of the listing begins there
    .addr 0 ; $9997: no routine of the listing begins there
    .addr 0 ; $99A1: no routine of the listing begins there
    .addr 0 ; $99AB: no routine of the listing begins there
    .addr 0 ; $99B5: no routine of the listing begins there
    .addr 0 ; $99BF: no routine of the listing begins there
    .addr 0 ; $99C9: no routine of the listing begins there
    .addr 0 ; $99D3: no routine of the listing begins there
; the disc's bytes at $97FF of the program at 026D: the tile's table in this program
TileHalfStepsA026F:
    .byte $00, $FF, $FE, $FD, $FC, $FB, $FA, $F9
; the disc's bytes at $9807 of the program at 026D: the tile's table in this program
TileHalfStepsB026F:
    .byte $F9, $FA, $FB, $FC, $FD, $FE, $FF, $00
; the disc's bytes at $980F of the program at 026D: the tile's table in this program
TileStepsC026F:
    .byte $00, $00, $01, $01, $02, $02, $03, $03
; the disc's bytes at $9817 of the program at 026D: the tile's table in this program
TileRowsA026F:
    .byte $F8, $F8, $F9, $F9, $FA, $FA, $FB, $FB, $F9, $F9, $FA, $FA, $FB, $FB, $FC, $FC
    .byte $FA, $FA, $FB, $FB, $FC, $FC, $FD, $FD, $FB, $FB, $FC, $FC, $FD, $FD, $FE, $FE
    .byte $FC, $FC, $FD, $FD, $FE, $FE, $FF, $FF, $FD, $FD, $FE, $FE, $FF, $FF, $00, $00
    .byte $FE, $FE, $FF, $FF, $00, $00, $01, $01, $FF, $FF, $00, $00, $01, $01, $02, $02
; the disc's bytes at $9857 of the program at 026D: the tile's table in this program
TileRowsB026F:
    .byte $FC, $FC, $FD, $FD, $FE, $FE, $FF, $FF, $FD, $FD, $FE, $FE, $FF, $FF, $00, $00
    .byte $FE, $FE, $FF, $FF, $00, $00, $01, $01, $FF, $FF, $00, $00, $01, $01, $02, $02
    .byte $00, $00, $01, $01, $02, $02, $03, $03, $01, $01, $02, $02, $03, $03, $04, $04
    .byte $02, $02, $03, $03, $04, $04, $05, $05, $03, $03, $04, $04, $05, $05, $06, $06
; the disc's bytes at $9897 of the program at 026D: the tile's table in this program
TileStepsD026F:
    .byte $03, $03, $02, $02, $01, $01, $00, $00
; the disc's bytes at $989F of the program at 026D: the tile's table in this program
TileRowsC026F:
    .byte $FB, $FB, $FA, $FA, $F9, $F9, $F8, $F8, $FC, $FC, $FB, $FB, $FA, $FA, $F9, $F9
    .byte $FD, $FD, $FC, $FC, $FB, $FB, $FA, $FA, $FE, $FE, $FD, $FD, $FC, $FC, $FB, $FB
    .byte $FF, $FF, $FE, $FE, $FD, $FD, $FC, $FC, $00, $00, $FF, $FF, $FE, $FE, $FD, $FD
    .byte $01, $01, $00, $00, $FF, $FF, $FE, $FE, $02, $02, $01, $01, $00, $00, $FF, $FF
; the disc's bytes at $98DF of the program at 026D: the tile's table in this program
TileRowsD026F:
    .byte $FF, $FF, $FE, $FE, $FD, $FD, $FC, $FC, $00, $00, $FF, $FF, $FE, $FE, $FD, $FD
    .byte $01, $01, $00, $00, $FF, $FF, $FE, $FE, $02, $02, $01, $01, $00, $00, $FF, $FF
    .byte $03, $03, $02, $02, $01, $01, $00, $00, $04, $04, $03, $03, $02, $02, $01, $01
    .byte $05, $05, $04, $04, $03, $03, $02, $02, $06, $06, $05, $05, $04, $04, $03, $03
; the disc's bytes at $9952 of the program at 026D: this program's new rows by row and column
TileRowsE026F:
    .byte $FF, $FE, $FD, $FC, $FB, $FA, $F9, $F8, $00, $FF, $FE, $FD, $FC, $FB, $FA, $F9
    .byte $01, $00, $FF, $FE, $FD, $FC, $FB, $FA, $02, $01, $00, $FF, $FE, $FD, $FC, $FB
    .byte $03, $02, $01, $00, $FF, $FE, $FD, $FC, $04, $03, $02, $01, $00, $FF, $FE, $FD
    .byte $05, $04, $03, $02, $01, $00, $FF, $FE
; the disc's bytes at $998A of the program at 026D: this program's offsets by column
TileRowOffsets026F:
    .byte $06, $05, $04, $03, $02, $01, $00, $FF
; the disc's bytes at $99EF of the program at 026D: a handler per state
StageGateHandlers026F:
    .addr StageGateShow026F
    .addr StageDoorTouched026F
    .addr 0 ; $9A77: no routine of the listing begins there
    .addr StageGateRise026F
    .addr 0 ; $9ABF: no routine of the listing begins there
    .addr StageGateFall026F
    .addr Entry9A0C_26D
; the disc's bytes at $9A0D of the program at 026D: a gate's first frame by side
StageGateFrames026F:
    .byte $05, $09
; the disc's bytes at $9A0F of the program at 026D: added to a gate's frame to give its list by side
StageGateLists026F:
    .byte $61, $5D
; the disc's bytes at $9C34 of the program at 026D: the list channel's list by section
StageListNumbers026E:
    .byte $80, $81, $82, $00, $00, $00, $00, $00
; the disc's bytes at $9C3C of the program at 026D: the script by section and character
StageScriptNumbers026E:
    .byte $80, $83, $81, $84, $82, $85
; the disc's bytes at $9C42 of the program at 026D: the section record by the step through the stage
SectionOrder026D:
    .byte $00, $01, $02, $00, $00, $00, $00, $00
; the disc's bytes at $9C4A of the program at 026D: the program's list record of each section, a word per section
StageListTable026F:
    .addr StageListData26D+$0
    .addr StageListData26D+$0
    .addr StageListData26D+$0
    .addr StageListData26D+$0
; the disc's bytes at $9C52 of the program at 026D: the program's run list of each section, a word per section
StageVramRunTable026E:
    .addr StageRunData26D+$0
    .addr StageRunData26D+$C
    .addr StageRunData26D+$1E
    .addr StageRunData26D+$0
; the disc's bytes $9B19-$9C33 of the program at 026D (the lists the section tables above point to)
StageListData26D:
    .byte $FF, $00, $FF, $FF, $FF, $FF, $FF, $FF, $00, $13, $7D, $07, $08, $00, $1D, $7D
    .byte $01, $05, $02, $04, $50, $03, $10, $01, $FF, $62, $9B, $85, $9B, $62, $9B, $85
    .byte $9B, $62, $9B, $85, $9B, $62, $9B, $85, $9B, $A8, $9B, $CB, $9B, $A8, $9B, $CB
    .byte $9B, $A8, $9B, $CB, $9B, $A8, $9B, $CB, $9B, $EE, $9B, $11, $9C, $EE, $9B, $11
    .byte $9C, $EE, $9B, $11, $9C, $EE, $9B, $11, $9C, $83, $5A, $83, $8C, $83, $4E, $83
    .byte $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83
    .byte $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $BE, $00, $83, $5A, $83, $8C
    .byte $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65
    .byte $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $E6, $00, $83
    .byte $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83
    .byte $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82
    .byte $BE, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5
    .byte $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56
    .byte $83, $85, $82, $E6, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81
    .byte $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83
    .byte $62, $83, $56, $83, $85, $82, $BE, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67
    .byte $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E
    .byte $83, $89, $83, $62, $83, $56, $83, $85, $82, $E6, $00
; the disc's bytes $9C5A-$9D59 of the program at 026D (the lists the section tables above point to)
StageRunData26D:
    .byte $00, $01, $02, $03, $04, $05, $06, $85, $10, $01, $02, $FF, $00, $08, $09, $0A
    .byte $8B, $10, $07, $0C, $0D, $0E, $13, $94, $20, $0F, $10, $11, $12, $FF, $01, $13
    .byte $13, $14, $15, $16, $97, $11, $13, $13, $14, $15, $16, $97, $21, $13, $13, $14
    .byte $15, $16, $97, $31, $13, $13, $14, $15, $FF, $A5, $9C, $B3, $9C, $C1, $9C, $CF
    .byte $9C, $DD, $9C, $EB, $9C, $F9, $9C, $07, $9D, $15, $9D, $00, $00, $00, $00, $12
    .byte $08, $00, $03, $00, $00, $20, $B2, $15, $00, $00, $01, $00, $00, $00, $08, $00
    .byte $00, $01, $01, $20, $AA, $00, $00, $02, $01, $00, $00, $13, $08, $02, $06, $01
    .byte $01, $20, $9A, $0F, $00, $00, $00, $00, $00, $00, $08, $00, $03, $00, $00, $6F
    .byte $CA, $00, $01, $00, $01, $00, $00, $00, $08, $00, $00, $01, $01, $8F, $0A, $00
    .byte $00, $03, $01, $00, $00, $00, $08, $03, $03, $01, $01, $50, $0A, $00, $01, $02
    .byte $00, $F0, $00, $00, $08, $00, $03, $00, $00, $80, $CA, $00, $00, $00, $02, $F0
    .byte $00, $00, $08, $00, $01, $02, $02, $80, $0A, $00, $FF, $02, $01, $D0, $00, $00
    .byte $08, $01, $03, $01, $01, $80, $0A, $00, $01, $AA, $B4, $00, $01, $2C, $B5, $00
    .byte $01, $10, $B8, $00, $01, $86, $B5, $00, $00, $2C, $B5, $00, $00, $BC, $B6, $00
    .byte $00, $86, $B5, $00, $00, $AC, $B7, $00, $00, $BC, $B6, $00, $00, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF


; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; ProbeTable026F (probe lists of the program at sector 026D)
; @disc load raw 027D 71 12
; @disc bytes ProbeTable026F 71:D2BB 32
