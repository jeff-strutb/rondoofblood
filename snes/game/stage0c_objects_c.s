; Stage 0C's overlay objects (the tally, the camera's sub-steps, the tile handlers and the stage's creatures):
; asm/rondo/object/stage0c_objects_c.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md. Tables and frame lists are read
; from the disc (the @disc lines; a frame list's address goes to the callee in zTemp10-11 as this file's own address). The tally
; board's video work (TallyCell12CF, ClearVramBlocks12CF, SetVramWriteAddress12CF and TallyRevealDraw12CF, the half of TallyReveal12CF
; that draws) is the video chip's and stays CALLs (hw/stage0c_objects_c.txt). The words of the doubled slot arrays are reached as
; 16-bit words with the slot doubled in Y where the original carries across their two bytes, as single bytes where it uses one.
.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export StageVec800C_12CD, StageVec800F_12CD, StageCameraStep12CD, StageScrollSpeedsOff12CD, StageSubStepPlay12CD, StageSectionHandover12CD
.export StageDeathByStep12CD, GaugeCheckAndStep12CE, BossFlashMaskCell12CE, StageSubModeTally12CF, TallyStart12CF, TallyNext12CF
.export TallyStartStage10_12CF, TallyResetStage10_12CF, TallyBoard12CF, TallyDigits12CF, TallyReveal12CF
.export TallyPause12CF, TallyCount12CF, TallyWaitPress12CF, TallyStockBonus12CF, TallyEnd12CF, TallyWait12CF
.export TallyHealth12CF, TallyHearts12CF, TallyDigitCell12CF, SplitTens12CF
.export TileAddRowByColumnByte12D0, TileIndexRowColumn12D0, TileAddRowAtColumn12D0, TileAddRow12D0, StartSlot16KindByField92_12DA, MarkSaveThenWaitSlot16_12DB
.export StopAndClearRaster12DB, FallBurstsThenKind2A12DB, AimThenFallToState2_12DC, StartAngleByFacingArg12DD, SlowHomeAndBob12DD, WalkFaceNearToState3_12DD
.export AnimateToStep3Spawn12DD, StartThreeKind34_12DD, AnimateToStep4Spawn12DD, StartSixteenKind35_12DD, WalkFaceNearToState3_12DE, DripLevelYThenState3_12DE
.export LevelYWordByWorkD12DE, RunTimerThenStep12DF, CountToSound12DF, SetRasterByScroll12DF, StartFrameByArgSet6_12DF

; @disc load stage 12
; @disc code StageSubStepPlay12CDSteps 6B:822D 7
; @disc bytes StageSectionHandover12CDScroll 6B:843C 2
; @disc bytes StageSectionHandover12CDPlayer 6B:843E 2
; @disc code StageDeathByStep12CDSteps 6B:87C7 7
; @disc bytes BossFlashMaskCell12CEMasks 6B:8D1D 8
; @disc code StageSubModeTally12CFSteps 6B:934E 8 pick=9587:TallyStockBonus12CF
; @disc bytes TallyBoard12CFCells 6B:9613 62
; @disc bytes TileAddRowByColumnByte12D0Add 6B:9C7A 8 at=TileIndexRowColumn12D0Add:0,TileAddRow12D0Add:0
; @disc bytes StartSlot16KindByField92_12DAAdpcm 70:B041 6
; @disc bytes StartSlot16KindByField92_12DAKinds 70:B047 5
; @disc bytes StartSlot16KindByField92_12DAScripts 70:B04C 5
; @disc bytes FallBurstsThenKind2A12DBList 70:B4A3 15
; @disc bytes StartAngleByFacingArg12DDSteps 71:C2B6 2
; @disc bytes StartAngleByFacingArg12DDAngles 71:C2B8 8
; @disc bytes SlowHomeAndBob12DDList 71:C351 7
; @disc bytes AnimateToStep3Spawn12DDList 71:C5F4 9
; @disc bytes AnimateToStep4Spawn12DDList 71:C63E 13
; @disc bytes DripLevelYThenState3_12DEList 71:CD3C 9
; @disc bytes LevelYWordByWorkD12DEWords 71:CD59 16

.segment "CODE"
.a8
.i8

; @original StageVec800C_12CD 6B:800C
; WHAT IT DOES: Goes to ProbeBoxes12D0.
; HOW: JMP.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StageVec800C_12CD:
.a8
.i8
    JUMP ProbeBoxes12D0

; @original StageVec800F_12CD 6B:800F
; WHAT IT DOES: Goes to ProbeBoxesFlagged12D0.
; HOW: JMP.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StageVec800F_12CD:
.a8
.i8
    JUMP ProbeBoxesFlagged12D0

; @original StageCameraStep12CD 6B:80BF
; WHAT IT DOES: The camera's frame with the overlay's bank 7 mapped, as StageCameraStep (Stage 0C's overlay).
; HOW: MapOverlayBank7, then the tail JMP to CameraStep12D5.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StageCameraStep12CD:
.a8
.i8
    CALL MapOverlayBank7
    JUMP CameraStep12D5

; @original StageScrollSpeedsOff12CD 6B:80C5
; WHAT IT DOES: Stops the layers' scroll: maps the overlay's bank 7 and runs its ClearScrollSpeedsC, as
; StageScrollSpeedsOff (Stage 0C's overlay).
; HOW: MapOverlayBank7, then the tail JMP to ClearScrollSpeedsC.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StageScrollSpeedsOff12CD:
.a8
.i8
    CALL MapOverlayBank7
    JUMP ClearScrollSpeedsC

; @original StageSubStepPlay12CD 6B:81BA
; WHAT IT DOES: The stage's play sub-step, one frame, as StageSubStepPlay: the demo's pad, the fade's countdown and
; the pause (paused, StagePausedStep instead); the wave counter, the player's slow timer (script 9 in slot 7 at its
; end, the scroll steps cleared and the player run on even counts only while it runs), the player's frame and,
; unless a sub-step is asked for, the player and camera, StageCameraStep12CD and the player's objects (or the walk
; to the middle while zField8E's bit 7 is set), the scroll and objects, the hit tests, the stage's frame and the
; player's move; last the handler for zSubStep (cleared) from a table (Stage 0C's overlay).
; HOW: JSRs in turn; BBR0 of zPaused; the slow timer's 16-bit count down; TST #1 of its low byte; zSubStep doubled
; indexes a word table jumped through. PlayerSlowTimer is tested for zero as one 16-bit load (Z identical; the next instructions load A); the scroll steps are cleared as 16-bit stores. The slow timer's count down stays two byte decrements: the original decrements the low byte first and the high byte when it reaches 0 (not on a borrow), which is not a word decrement.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StageSubStepPlay12CD:
.a8
.i8
    CALL StageDemoPadStep
    CALL StageFadeTimer
    CALL StagePauseToggle
    BBR_KEEP 0, zPaused, StageSubStepPlay12CD_at0
    JUMP StagePausedStep
StageSubStepPlay12CD_at0:
    inc <zWaveCounter
    rep #$20
    .a16
    lda PlayerSlowTimer
    sep #$20
    .a8
    beq StageSubStepPlay12CD_at1
    dec PlayerSlowTimer
    bne StageSubStepPlay12CD_at2
    dec PlayerSlowTimer+1
    bne StageSubStepPlay12CD_at2
    lda #$09
    ldx #$07
    CALL VecStartScriptSlotKind1
StageSubStepPlay12CD_at2:
    rep #$20
    .a16
    stz ScrollStepX
    stz ScrollStepY
    sep #$20
    .a8
    TST_KEEP $01, PlayerSlowTimer
    bne StageSubStepPlay12CD_at3
StageSubStepPlay12CD_at1:
    CALL StagePlayerFrame
    lda <zSubStep
    bne StageSubStepPlay12CD_at4
    CALL VecPlayerAndCameraFrame
StageSubStepPlay12CD_at3:
    lda <zField8E
    bpl StageSubStepPlay12CD_at5
    CALL StagePlayerToCentre
    bra StageSubStepPlay12CD_at6
StageSubStepPlay12CD_at5:
    jsr StageCameraStep12CD
    TST_KEEP $01, PlayerSlowTimer
    bne StageSubStepPlay12CD_at6
    CALL StagePlayerObjects
StageSubStepPlay12CD_at6:
    CALL StepScrollAndRunObjects
    CALL HitTestAllObjectsLong
    CALL StepStageFrameLong
    CALL MapOverlayBanks5And6
    CALL RichterApplyMoveAndPushGoTo
StageSubStepPlay12CD_at4:
    lda <zSubStep
    stz <zSubStep
    asl a
    tax
    jmp (StageSubStepPlay12CDSteps,x)

; @original StageSubStepPlay12CDIdle 6B:823C
; WHAT IT DOES: Nothing: the handler of the sub-step 1 in StageSubStepPlay12CD's table (a second rts after the empty handler at $823B).
; HOW: rts.
; Entry, exit: every register and flag kept.
; @entry StageSubStepPlay12CDIdle 6B:823C
StageSubStepPlay12CDIdle:
.a8
.i8
    rts

; @original StageSectionHandover12CD 6B:8513
; WHAT IT DOES: The stage's fifth sub-step: scrolls on, moving the player with the camera, until ScrollXLo reaches
; 0; then moves to the next section, plays its music change, reloads the scroll tables, loads the section's entry
; and starts the next sub-step's run (Stage 0C's overlay).
; HOW: Table reads by zField8C, TAI fills from KernelZeros and calls of the overlay's set-up. ScrollStepX is one 16-bit store (the table byte in the high half).
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
StageSectionHandover12CD:
.a8
.i8
    lda <zField8C
    dec a
    and #$01
    tay
    lda StageSectionHandover12CDScroll,y
    xba
    lda #$00
    rep #$20
    .a16
    sta ScrollStepX
    sep #$20
    .a8
    lda OBJ_X
    clc
    adc StageSectionHandover12CDPlayer,y
    sta OBJ_X
    jsr StageCameraStep12CD
    CALL StepScrollAndRunObjects
    lda ScrollX
    beq StageSectionHandover12CD_at0
    rts
StageSectionHandover12CD_at0:
    lda <zField8C
    cmp #$07
    bcs StageSectionHandover12CD_at1
    CALL StageSectionNext12CD
    sta <zField86
    bra StageSectionHandover12CD_at2
StageSectionHandover12CD_at1:
    inc <zField83
    lda <zStage
    cmp #$83
    beq StageSectionHandover12CD_at2
    cmp #$89
    beq StageSectionHandover12CD_at2
    cmp #$0C
    beq StageSectionHandover12CD_at3
    cmp #$8C
    beq StageSectionHandover12CD_at4
    cmp #$8E
    beq StageSectionHandover12CD_at2
    SMB_KEEP 4, <zField8E
    lda #$FE
    CALL VecSoundCommand
    bra StageSectionHandover12CD_at2
StageSectionHandover12CD_at3:
    lda <zField92
    cmp #$04
    beq StageSectionHandover12CD_at4
    lda #$1C
    clc
    adc <zCharacter
    CALL VecAdpcmLoad
StageSectionHandover12CD_at4:
    lda #$5B
    sta <zFadeSound
    CALL VecSoundCommand
StageSectionHandover12CD_at2:
    SMB_KEEP 1, <zField8E
    lda <zField8C
    cmp #$07
    bcs StageSectionHandover12CD_at5
    CALL StartStageListsT
StageSectionHandover12CD_at5:
    CALL ExpandStageVramRunsT
    php                             ; the original's two block fills (TAI from KernelZeros: zeros) keep A, X, Y and the flags
    phx
    ldx #$2F
StageSectionHandover12CD_zero1:
    stz ScrollXFrac,x               ; $30 bytes: the scroll fractions, positions and steps
    dex
    bpl StageSectionHandover12CD_zero1
    CLEAR_ORIG_3E66_136             ; $88 bytes from ScrollColumnBlocks, by the original's addresses
    plx
    plp
    lda <zField8E
    pha
    CALL LoadStageEntryT
    pla
    sta <zField8E
    lda <zRasterEffect
    cmp #$0E
    beq StageSectionHandover12CD_at6
    cmp #$0F
    bne StageSectionHandover12CD_at7
StageSectionHandover12CD_at6:
    CALL SetUpStageScrollTwice12CE
    bra StageSectionHandover12CD_at8
StageSectionHandover12CD_at7:
    lda CameraMode
    cmp #$0D
    beq StageSectionHandover12CD_at9
    cmp #$11
    bne StageSectionHandover12CD_at8
StageSectionHandover12CD_at9:
    CALL MapOverlayBank7
    CALL StageSetUpScroll12D5
    CALL LoadStageEntryT
StageSectionHandover12CD_at8:
    RMB_KEEP 1, <zField8E
    lda <zField8C
    cmp #$09
    bcs StageSectionHandover12CD_at10
    cmp #$07
    bcs StageSectionHandover12CD_at11
StageSectionHandover12CD_at10:
    CALL SetUpStageObjectsT
StageSectionHandover12CD_at11:
    stz <zField8C
    stz <zPaused
    lda #$01
    sta <zGameSubMode
    rts

; @original StageDeathByStep12CD 6B:87A1
; WHAT IT DOES: A frame of the sub-mode whose step is zField80, as StageDeathByStep: but for step 3 the camera and
; objects run with TimeSlowMode 3 and their hit tests, then TimeSlowMode 0; then the step's handler from a table
; (Stage 0C's overlay).
; HOW: INC zWaveCounter, StepStageFrameLong; a compare with 3; StageCameraStep12CD, StepScrollAndRunObjects,
; HitTestAllObjectsLong; MapOverlayBanks5And6; zField80 doubled indexes a word table jumped through.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StageDeathByStep12CD:
.a8
.i8
    inc <zWaveCounter
    CALL StepStageFrameLong
    lda <zField80
    cmp #$03
    beq StageDeathByStep12CD_at0
    lda #$03
    sta TimeSlowMode
    jsr StageCameraStep12CD
    CALL StepScrollAndRunObjects
    CALL HitTestAllObjectsLong
    stz TimeSlowMode
StageDeathByStep12CD_at0:
    CALL MapOverlayBanks5And6
    lda <zField80
    asl a
    tax
    jmp (StageDeathByStep12CDSteps,x)

; @original GaugeCheckAndStep12CE 6B:8C83
; WHAT IT DOES: With BossGaugeEnding (slot 85's OBJ_WORK_D) not 0 goes to BossGaugeFlash; else moves the boss gauge
; one step toward slot $10's health: down (cell masked, BossGaugeShown one less) or up (BossGaugeShown one more,
; cell ORed in). A negative health is held at 0 for one step of itself and put back; once the gauge shows 0, that
; negative value goes into BossGaugeEnding (Stage 0C's overlay).
; HOW: LDA and a jump; compare with BossGaugeShown; SetGaugeAddress with AndVramDataLong ($0F, $FF) or
; OrVramDataLong ($F0, 0); PHA, STZ, a BSR to itself, PLA.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
GaugeCheckAndStep12CE:
.a8
.i8
    lda BossGaugeEnding
    beq GaugeCheckAndStep12CE_at0
    JUMP BossGaugeFlash
GaugeCheckAndStep12CE_at0:
    lda OBJ_HEALTH+16
    bmi GaugeCheckAndStep12CE_at1
    cmp BossGaugeShown
    beq GaugeCheckAndStep12CE_at2
    bcs GaugeCheckAndStep12CE_at3
    lda BossGaugeShown              ; the gauge value, cleared in its sprite cell (SprGaugeClear, snes/native/sprites.s)
    CALL SprGaugeClear
    ldx #$0F
    ldy #$FF
    dec BossGaugeShown
    rts
GaugeCheckAndStep12CE_at1:
    pha
    stz OBJ_HEALTH+16
    jsr GaugeCheckAndStep12CE
    pla
    sta OBJ_HEALTH+16
    ldy BossGaugeShown
    bne GaugeCheckAndStep12CE_at2
    sta BossGaugeEnding
    rts
GaugeCheckAndStep12CE_at3:
    inc BossGaugeShown
    lda BossGaugeShown              ; the gauge value, lit in its sprite cell (SprGaugeSet, snes/native/sprites.s)
    CALL SprGaugeSet
    ldx #$F0
    ldy #$00
GaugeCheckAndStep12CE_at2:
    rts

; @original BossFlashMaskCell12CE 6B:8D64
; WHAT IT DOES: Masks one cell (its sprite slot) of $40 words with random bits and a pattern picked by the flash's step, as
; BossFlashMaskCell (Stage 0C's overlay).
; HOW: As BossFlashMaskCell (stage_boss_flash.s): A the slot, kept on the stack; per word 0-63 the mask (the step's pattern OR a
; random byte OR zRandom2 OR zRandom1) in zTemp00 and SprAndWord.
; Entry: A the slot. Exit: X $40, Z set; A, Y, C and V as the last SprAndWord left them.
BossFlashMaskCell12CE:
.a8
.i8
    pha
    ldx #$00
BossFlashMaskCell12CE_at0:
    lda BossFlashStep
    and #$07
    tay
    CALL VecNextRandom
    ora <zRandom2
    ora <zRandom1
    ora BossFlashMaskCell12CEMasks,y
    sta <zTemp00
    lda $01,s
    CALL SprAndWord
    inx
    cpx #$40
    bne BossFlashMaskCell12CE_at0
    pla
    rts

; @original StageSubModeTally12CF 6B:933F
; WHAT IT DOES: The tally's frame: the wave counter, the stage's frame, the scroll and objects, then the tally's
; step zField80 names from a table of eight: TallyStart12CF, TallyBoard12CF, TallyReveal12CF, TallyPause12CF,
; TallyCount12CF, TallyWaitPress12CF, TallyStockBonus12CF, TallyEnd12CF (Stage 0C's overlay).
; HOW: INC zWaveCounter; StepStageFrameLong, StepScrollAndRunObjects; zField80 doubled indexes a word table jumped
; through.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StageSubModeTally12CF:
.a8
.i8
    inc <zWaveCounter
    CALL StepStageFrameLong
    CALL StepScrollAndRunObjects
    lda <zField80
    asl a
    tax
    jmp (StageSubModeTally12CFSteps,x)

; @original TallyStart12CF 6B:935E
; WHAT IT DOES: The tally's first step: after TallyWait12CF, with zStage $10 goes to TallyStartStage10_12CF; else
; stops the sound, plays sound $5D and runs on into TallyNext12CF (Stage 0C's overlay).
; HOW: TallyWait12CF; a compare of zStage; StopSound and SoundCommand; the fall into TallyNext12CF.
; Entry: X as the caller set it; Y as the caller set it. Exit: as TallyWait12CF when it ends the step; else as
; TallyNext12CF.
TallyStart12CF:
.a8
.i8
    jsr TallyWait12CF
    lda <zStage
    cmp #$10
    beq TallyStartStage10_12CF
    CALL VecStopSound
    lda #$5D
    CALL VecSoundCommand

; @original TallyNext12CF 6B:936F
; WHAT IT DOES: Moves the tally on to its next step (Stage 0C's overlay).
; HOW: INC zField80.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
TallyNext12CF:
.a8
.i8
    inc <zField80
    rts

; @original TallyStartStage10_12CF 6B:9372
; WHAT IT DOES: TallyStart12CF's path for zStage $10: stops the sound, plays sound $5E, moves the tally on a step
; and takes one off slot 0's OBJ_WORK_E, so the next wait runs from $FF (Stage 0C's overlay).
; HOW: StopSound, SoundCommand, INC zField80, DEC OBJ_WORK_E.
; Entry: X as the caller set it; Y as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its
; last instruction or call left them.
TallyStartStage10_12CF:
.a8
.i8
    CALL VecStopSound
    lda #$5E
    CALL VecSoundCommand
    inc <zField80
    dec OBJ_WORK_E
    rts

; @original TallyResetStage10_12CF 6B:9380
; WHAT IT DOES: TallyBoard12CF's path for zStage $10: after TallyWait12CF sets bit 2 of zModeEvents (ModeStage's
; request for the stage's clear with the score saved), takes one off slot 0's OBJ_WORK_E and goes to ResetGameState
; (Stage 0C's overlay).
; HOW: TallyWait12CF; SMB2; DEC; the tail JMP to VecResetGameState.
; Entry: X as the caller set it. Exit: as TallyWait12CF when it ends the step; else as ResetGameState.
TallyResetStage10_12CF:
.a8
.i8
    jsr TallyWait12CF
    SMB_KEEP 2, <zModeEvents
    dec OBJ_WORK_E
    JUMP VecResetGameState

; @original TallyBoard12CF 6B:938B
; WHAT IT DOES: The tally's board: with zStage $10 goes to TallyResetStage10_12CF; else script $16 in slot 0, the
; stage's spawn rows 5 to 7, the hearts kept in BossGaugeEnding, the full-health mark at $2ABB set to $18 when
; zPlayerHealth is $5C, three blocks of VRAM words cleared (ClearVramBlocks12CF: $0E at $5000, $0C at $5400, $0A at
; $5D80), the board's 62 cells copied into StageMaskBuffer; TallyNext12CF, then runs on into TallyDigits12CF (Stage
; 0C's overlay).
; HOW: StartScriptSlot0Kind1; SpawnStageObjectLong for X 5, 6, 7; stores; ClearVramBlocks12CF three times; a copy
; loop of $3E bytes; TallyNext12CF; the fall into TallyDigits12CF.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
TallyBoard12CF:
.a8
.i8
    lda <zStage
    cmp #$10
    beq TallyResetStage10_12CF
    lda #$16
    CALL VecStartScriptSlot0Kind1
    ldx #$05
    CALL SpawnStageObjectLong
    inx
    CALL SpawnStageObjectLong
    inx
    CALL SpawnStageObjectLong
    lda <zField94
    sta BossGaugeEnding
    lda <zPlayerHealth
    cmp #$5C
    bne TallyBoard12CF_at0
    lda #$18
    sta OBJ_FRAME+83
TallyBoard12CF_at0:
    ldx #0                                     ; the board's first cell to clear
    lda #$0E
    CALL ClearVramBlocks12CF
    ldx #14                                     ; the board's first cell to clear
    lda #$0C
    CALL ClearVramBlocks12CF
    ldx #26                                     ; the board's first cell to clear
    lda #$0A
    CALL ClearVramBlocks12CF
    ldx #$00
TallyBoard12CF_at1:
    lda TallyBoard12CFCells,x
    sta StageMaskBuffer,x
    inx
    cpx #$3E
    bne TallyBoard12CF_at1
    jsr TallyNext12CF

; @original TallyDigits12CF 6B:93DB
; WHAT IT DOES: Puts the health and hearts on the board as digits: zPlayerHealth's tens and units (SplitTens12CF)
; in StageMaskBuffer cells $11 and $12, zField94's two BCD digits in cells $21 and $22, each one more than the
; digit; a leading zero is left out (Stage 0C's overlay).
; HOW: SplitTens12CF; INX/INC and compares with 1; shifts and a mask of zField94; stores.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
TallyDigits12CF:
.a8
.i8
    lda <zPlayerHealth
    jsr SplitTens12CF
    inx
    cpx #$01
    beq TallyDigits12CF_at0
    stx StageMaskBuffer+17
TallyDigits12CF_at0:
    inc a
    sta StageMaskBuffer+18
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    cmp #$01
    beq TallyDigits12CF_at1
    sta StageMaskBuffer+33
TallyDigits12CF_at1:
    lda <zField94
    and #$0F
    inc a
    sta StageMaskBuffer+34
    rts

; @original TallyReveal12CF 6B:9403
; WHAT IT DOES: The board's reveal, under the stage's banks: once all 62 cells of StageMaskBuffer are 0, slot 0's
; OBJ_WORK_E $40 and TallyNext12CF. Else a random cell not yet 0 is stepped a shade ($40, cleared when it carries)
; and drawn: cells 0 to 9 as a 16-word glyph from the picture at $C034 at the VRAM rows from $5D80
; (SetVramWriteAddress12CF), the others by TallyCell12CF (Stage 0C's overlay).
; HOW: MapStageBanksLong; a loop down X; NextRandom masked to $3F until it gives a live cell below $3E; shifts into
; zTemp08-09, the glyph's address in zTemp10-11; a loop of 16 words with SXY to VDC_DATA.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
TallyReveal12CF:
.a8
.i8
    CALL MapStageBanksLong
    ldx #$3D
TallyReveal12CF_at3:
    lda StageMaskBuffer,x
    bne TallyReveal12CF_at2
    dex
    bpl TallyReveal12CF_at3
    lda #$40
    sta OBJ_WORK_E
    jmp TallyNext12CF
TallyReveal12CF_at2:
    CALL VecNextRandom
    and #$3F
    cmp #$3E
    bcs TallyReveal12CF_at2
    tax
    lda StageMaskBuffer,x
TallyReveal12CF_at1:
    beq TallyReveal12CF_at2
    sta <zTemp00
    adc #$40
    sta StageMaskBuffer,x
    bcc TallyReveal12CF_at4
TallyReveal12CF_at0:
    stz StageMaskBuffer,x
TallyReveal12CF_at4:
    JUMP TallyRevealDraw12CF                  ; the video half: draws the cell X (its byte before the step in zTemp00)

; (not converted, hardware) @original TallyCell12CF 6B:948E
; WHAT IT DOES: Draws one board cell from index $0A up: the cell's place gives the VRAM word (rows of eight from
; $5008) and which of its bytes the cell fills; eight bytes of its glyph from the picture at $BF54 go into that
; byte, the other byte written back as read (Stage 0C's overlay).
; HOW: A subtract of $0A and shifts into zTemp01-02 and zTemp08-09, the glyph's address in zTemp10-11;
; SetVramAddressesLong; BBS0 of zTemp01 picks the byte; a loop of eight reads and writes of VDC_DATA.
; Entry: A as the caller set it; D as the caller left it. Exit: Y 8, Z and C set; A the last byte read or written;
; X the VRAM address's low byte; zTemp01-02 and zTemp08-11 changed.


; @original TallyPause12CF 6B:9513
; WHAT IT DOES: A pause of the tally: after TallyWait12CF, slot 0's OBJ_WORK_E $40 and TallyNext12CF (Stage 0C's
; overlay).
; HOW: TallyWait12CF; a store; the tail JMP to TallyNext12CF.
; Entry: X as the caller set it. Exit: as TallyWait12CF when it ends the step; else as TallyNext12CF, A $40.
TallyPause12CF:
.a8
.i8
    jsr TallyWait12CF
    lda #$40
    sta OBJ_WORK_E
    jmp TallyNext12CF

; @original TallyCount12CF 6B:951E
; WHAT IT DOES: The tally's count: while there is health, zPlayerHealth one less, redrawn (TallyHealth12CF), 1
; point; then, after TallyWait12CF, while there are hearts zField94 one less in BCD, redrawn (TallyHearts12CF), $10
; points. A carry from the score gives a life (StockUpWithSound12CF) and puts zStock in StageShownStock; the
; score's rows are blended and sound 1 plays when zWaveCounter's low two bits are 0. With both at 0 the wait is $C0
; and the tally goes on to TallyEnd12CF, or, with the full-health mark at $2ABB set, the wait is $40 and it goes on
; to TallyWaitPress12CF (Stage 0C's overlay).
; HOW: DEC zPlayerHealth or SED/SBC/CLD; AddScoreByte's carry; StockUpWithSound12CF by BSR;
; BlendStageScoreRowsLong; SoundCommand; two INCs of zField80 (two DECs back with the mark) and TallyNext12CF.
; Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
TallyCount12CF:
.a8
.i8
    lda <zPlayerHealth
    beq TallyCount12CF_at0
    dec <zPlayerHealth
    jsr TallyHealth12CF
    lda #$01
    bra TallyCount12CF_at1
TallyCount12CF_at0:
    jsr TallyWait12CF
    lda <zField94
    beq TallyCount12CF_at2
    sed
    sec
    sbc #$01
    sta <zField94
    cld
    jsr TallyHearts12CF
    lda #$10
TallyCount12CF_at1:
    CALL VecAddScoreByte
    bcc TallyCount12CF_at3
    CALL StockUpWithSound12CF
    lda <zStock
    sta StageShownStock
TallyCount12CF_at3:
    CALL BlendStageScoreRowsLong
    lda <zWaveCounter
    and #$03
    bne TallyCount12CF_at4
    lda #$01
    CALL VecSoundCommand
TallyCount12CF_at4:
    rts
TallyCount12CF_at2:
    lda #$C0
    sta OBJ_WORK_E
    inc <zField80
    inc <zField80
    lda OBJ_FRAME+83
    beq TallyCount12CF_at5
    dec <zField80
    dec <zField80
    lda #$40
    sta OBJ_WORK_E
TallyCount12CF_at5:
    jmp TallyNext12CF

; @original TallyWaitPress12CF 6B:9573
; WHAT IT DOES: After TallyWait12CF sets bit 1 of zPaused and runs StagePausedStep; once that bit is clear, slot
; 0's OBJ_WORK_E $20 and TallyNext12CF (Stage 0C's overlay).
; HOW: TallyWait12CF; SMB1; StagePausedStep; BBR1 of zPaused; a store and the tail JMP to TallyNext12CF.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
TallyWaitPress12CF:
.a8
.i8
    jsr TallyWait12CF
    SMB_KEEP 1, <zPaused
    CALL StagePausedStep
    BBR_KEEP 1, zPaused, TallyWaitPress12CF_at0
    rts
TallyWaitPress12CF_at0:
    lda #$20
    sta OBJ_WORK_E
    jmp TallyNext12CF

; @original TallyStockBonus12CF 6B:9587
; WHAT IT DOES: The stock bonus: after TallyWait12CF, a life (StockUpWithSound12CF), the stock redrawn
; (BlendStockRows), slot 0's OBJ_WORK_E $80 and TallyNext12CF (Stage 0C's overlay).
; HOW: TallyWait12CF; StockUpWithSound12CF by BSR; BlendStockRows; a store; the tail JMP to TallyNext12CF.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
TallyStockBonus12CF:
.a8
.i8
    jsr TallyWait12CF
    CALL StockUpWithSound12CF
    CALL BlendStockRows
    lda #$80
    sta OBJ_WORK_E
    jmp TallyNext12CF

; @original TallyEnd12CF 6B:95AA
; WHAT IT DOES: The tally's end: after TallyWait12CF, zField94 back from the hearts TallyBoard12CF kept in
; BossGaugeEnding, and zModeDone one up (Stage 0C's overlay).
; HOW: TallyWait12CF; a copy; INC zModeDone.
; Entry: X as the caller set it. Exit: as TallyWait12CF when it ends the step; else A the hearts, N and Z from
; zModeDone's increment.
TallyEnd12CF:
.a8
.i8
    jsr TallyWait12CF
    lda BossGaugeEnding
    sta <zField94
    inc <zModeDone
    rts

; @original TallyWait12CF 6B:95B5
; WHAT IT DOES: The tally steps' wait: while slot 0's OBJ_WORK_E is not 0 it takes one off and pulls its caller's
; return address, so the caller's step ends there for this frame (Stage 0C's overlay).
; HOW: LDA and BEQ of OBJ_WORK_E; DEC and two PLAs before the RTS.
; Entry: nothing in the registers. Exit: true when it pulled its caller's return address. A and the flags as the
; pulls left them; X and Y kept.
TallyWait12CF:
.a8
.i8
    lda OBJ_WORK_E
    beq TallyWait12CF_at0
    dec OBJ_WORK_E
    pla
    pla
TallyWait12CF_at0:
    rts

; @original TallyHealth12CF 6B:95C0
; WHAT IT DOES: Redraws the board's health: the stage's banks mapped, the digits put in (TallyDigits12CF), the
; units' cell $12 drawn (TallyDigitCell12CF); from 10 up the tens' cell $11 too, below 10 one block of VRAM words
; at $5440 cleared (ClearVramBlocks12CF) (Stage 0C's overlay).
; HOW: MapStageBanksLong; TallyDigits12CF; TallyDigitCell12CF by BSR; a compare; a branch to TallyDigitCell12CF or
; a jump to ClearVramBlocks12CF.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
TallyHealth12CF:
.a8
.i8
    CALL MapStageBanksLong
    jsr TallyDigits12CF
    ldx #$12
    jsr TallyDigitCell12CF
    lda <zPlayerHealth
    cmp #$0A
    bcc TallyHealth12CF_at0
    ldx #$11
    bra TallyDigitCell12CF
TallyHealth12CF_at0:
    ldx #15                                     ; the board's first cell to clear
    lda #$01
    JUMP ClearVramBlocks12CF

; @original TallyHearts12CF 6B:95DD
; WHAT IT DOES: Redraws the board's hearts as TallyHealth12CF does the health: the units' cell $22, and from $10 up
; (BCD) the tens' cell $21, below it one block of VRAM words at $5540 cleared (Stage 0C's overlay).
; HOW: MapStageBanksLong; TallyDigits12CF; TallyDigitCell12CF by BSR; a compare; a branch to TallyDigitCell12CF or
; a jump to ClearVramBlocks12CF.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
TallyHearts12CF:
.a8
.i8
    CALL MapStageBanksLong
    jsr TallyDigits12CF
    ldx #$22
    jsr TallyDigitCell12CF
    lda <zField94
    cmp #$10
    bcc TallyHearts12CF_at0
    ldx #$21
    bra TallyDigitCell12CF
TallyHearts12CF_at0:
    ldx #19                                     ; the board's first cell to clear
    lda #$01
    JUMP ClearVramBlocks12CF

; @original TallyDigitCell12CF 6B:95FA
; WHAT IT DOES: Draws board cell X at every shade from its value up: TallyCell12CF for the cell, then the cell
; stepped by $40 until it carries (Stage 0C's overlay).
; HOW: X kept on the stack across TallyCell12CF; an add of $40; a loop.
; Entry: X as the caller set it; D as the caller left it. Exit: A the cell plus $40, C set, N and Z from it; X the
; cell; Y 8.
TallyDigitCell12CF:
.a8
.i8
    phx
    lda StageMaskBuffer,x
    sta <zTemp00
    txa
    CALL TallyCell12CF
    plx
    lda StageMaskBuffer,x
    clc
    adc #$40
    bcs TallyDigitCell12CF_at0
    sta StageMaskBuffer,x
    bra TallyDigitCell12CF
TallyDigitCell12CF_at0:
    rts

; (not converted, hardware) @original ClearVramBlocks12CF 6B:9671
; WHAT IT DOES: Clears A blocks of $40 VRAM words from the address X (low) and Y (high) (Stage 0C's overlay).
; HOW: The count in zTemp00; SetVramWriteAddress12CF; ST1 and ST2 of 0 in a loop of $40, the count down.
; Entry: X as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.


; @original SplitTens12CF 6B:9684
; WHAT IT DOES: Splits A into tens and units by repeated subtraction of 10 (Stage 0C's overlay).
; HOW: CLX; INX and SBC #10 until the borrow; ADC #10 and DEX.
; Entry: A as the caller set it; D as the caller left it. Exit: X the tens, A the units, C set.
SplitTens12CF:
.a8
.i8
    CLX_KEEP
SplitTens12CF_at0:
    inx
    sec
    sbc #$0A
    bcs SplitTens12CF_at0
    adc #$0A
    dex
    rts

; (not converted, hardware) @original SetVramWriteAddress12CF 6B:9698
; WHAT IT DOES: Sets the VDC's write address to X (low) and Y (high) and selects the data register, for
; TallyReveal12CF and ClearVramBlocks12CF (Stage 0C's overlay).
; HOW: SelectVramWriteAddress, X and Y to VDC_DATA, the tail JMP to SelectVramData.
; Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.


; @original TileAddRowByColumnByte12D0 6B:9C0F
; WHAT IT DOES: A tile handler of Stage 0C's overlay: Y is the column's table byte plus 1; goes on to add zTemp02
; by it.
; HOW: LDA, INC, TAY and a branch into TileAddRow12D0.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
TileAddRowByColumnByte12D0:
.a8
.i8
    ldy <zTemp00
    lda TileAddRowByColumnByte12D0Add,y
    inc a
    tay
    bra TileAddRow12D0

; @original TileIndexRowColumn12D0 6B:9C18
; WHAT IT DOES: A tile handler of Stage 0C's overlay: eight times zTemp02 plus the column's table byte plus 1 is
; the index into TileRowFromIndex12D0's rows.
; HOW: Shifts, an add, INC and a branch.
; Entry: D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left them.
TileIndexRowColumn12D0:
.a8
.i8
    lda <zTemp02
    asl a
    asl a
    asl a
    ldy <zTemp00
    clc
    adc TileIndexRowColumn12D0Add,y
    inc a
    JUMP TileRowFromIndex12D0

; @original TileAddRowAtColumn12D0 6B:9C26
; WHAT IT DOES: A tile handler of Stage 0C's overlay: Y is the column zTemp00, then runs into TileAddRow12D0.
; HOW: LDY.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
TileAddRowAtColumn12D0:
.a8
.i8
    ldy <zTemp00

; @original TileAddRow12D0 6B:9C28
; WHAT IT DOES: zTemp02 plus the table byte at Y plus 1, stored by TileRowStore12D0 (Stage 0C's overlay).
; HOW: LDA, an add, INC and a branch.
; Entry: Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
TileAddRow12D0:
.a8
.i8
    lda <zTemp02
    clc
    adc TileAddRow12D0Add,y
    inc a
    JUMP TileRowStore12D0

; @original StartSlot16KindByField92_12DA 70:AFD8
; WHAT IT DOES: With zField92 4 sets slot 0's OBJ_WORK_E $80 and OBJ_WORK_F $10. Counts OBJ_WORK_D down; at zero
; loads the ADPCM a table gives by zField92 (plus zCharacter; none for 0), plays sound $74, starts script $88 in
; slot 5, script 0 as the sole slot 3, and the script a table gives in slot 8; sets zField8E's bit 2; clears slot
; $10 and starts there, at this place, the kind a table gives by zField92; then state 5 with zField92 4 or more,
; else the state on (Stage 0C's overlay).
; HOW: DEC; table reads by zField92; AdpcmLoad, SoundCommand, StartScriptSlotKind1, StartSoleScriptSlot; an ORA;
; ClearObjectInY and StartObjectAtPlace with Y $10.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
StartSlot16KindByField92_12DA:
.a8
.i8
    lda <zField92
    cmp #$04
    bne StartSlot16KindByField92_12DA_at0
    lda #$80
    sta OBJ_WORK_E
    lda #$10
    sta OBJ_WORK_F
StartSlot16KindByField92_12DA_at0:
    dec OBJ_WORK_D,x
    bne StartSlot16KindByField92_12DA_at1
    ldy <zField92
    lda StartSlot16KindByField92_12DAAdpcm,y
    beq StartSlot16KindByField92_12DA_at2
    phx
    clc
    adc <zCharacter
    CALL VecAdpcmLoad
    plx
StartSlot16KindByField92_12DA_at2:
    lda #$74
    CALL VecSoundCommand
    phx
    lda #$88
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$00
    ldx #$03
    CALL VecStartSoleScriptSlot
    ldy <zField92
    lda StartSlot16KindByField92_12DAScripts,y
    beq StartSlot16KindByField92_12DA_at3
    ldx #$08
    CALL VecStartScriptSlotKind1
StartSlot16KindByField92_12DA_at3:
    plx
    lda <zField8E
    ora #$04
    sta <zField8E
    ldy #$10
    CALL VecClearObjectInY
    phx
    ldx <zField92
    lda StartSlot16KindByField92_12DAKinds,x
    plx
    CALL VecStartObjectAtPlace
    lda <zField92
    cmp #$04
    bcc StartSlot16KindByField92_12DA_at4
    lda #$05
    sta OBJ_STATE,x
    rts
StartSlot16KindByField92_12DA_at4:
    inc OBJ_STATE,x
StartSlot16KindByField92_12DA_at1:
    rts

; @original MarkSaveThenWaitSlot16_12DB 70:B051
; WHAT IT DOES: Sets bytes $2C to $33 of SaveBuffer to 1; once slot $10 holds no object (kind 0), sets OBJ_WORK_D
; $50, moves zField92 on and the state on (Stage 0C's overlay).
; HOW: A store loop over Y; a test of slot $10's OBJ_KIND; stores and INCs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
MarkSaveThenWaitSlot16_12DB:
.a8
.i8
    phx                             ; the slot kept; X the index (SaveBuffer is in BW-RAM bank $42)
    ldx #$2C
    lda #$01
MarkSaveThenWaitSlot16_12DB_at0:
    sta f:SaveBuffer,x
    inx
    cpx #$34
    bcc MarkSaveThenWaitSlot16_12DB_at0
    plx
    ldy #$34
    lda OBJ_KIND+16
    bne MarkSaveThenWaitSlot16_12DB_at1
    lda #$50
    sta OBJ_WORK_D,x
    inc <zField92
    inc OBJ_STATE,x
MarkSaveThenWaitSlot16_12DB_at1:
    rts

; @original StopAndClearRaster12DB 70:B788
; WHAT IT DOES: Clears zRasterEffect and zRasterArg, the object's hit box, animation and speeds, sets OBJ_WORK_E
; $40 and steps the substate on (Stage 0C's overlay).
; HOW: STZs, a store and an INC. OBJ_VX and OBJ_VY are cleared as 16-bit stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StopAndClearRaster12DB:
.a8
.i8
    stz <zRasterEffect
    stz <zRasterArg
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
    rts

; @original FallBurstsThenKind2A12DB 70:B7AA
; WHAT IT DOES: Runs ThrowOnCounts12DB and counts OBJ_WORK_E down; at zero starts the kind $2A objects
; (StartKind2AIn32To43_12DC) and clears itself. Else, when OBJ_WORK_F's low two bits are 0, steps the frame list at
; $B4A3, moves, and adds $18 to its Y speed (Stage 0C's overlay).
; HOW: ThrowOnCounts12DB; DEC; StartKind2AIn32To43_12DC and the tail JMP to ClearObject; StepObjectFrames,
; ApplyVelocity and a 16-bit add. The list pointer is one 16-bit store; OBJ_VY gets $18 added as one 16-bit add.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallBurstsThenKind2A12DB:
.a8
.i8
    CALL ThrowOnCounts12DB
    dec OBJ_WORK_E,x
    bne FallBurstsThenKind2A12DB_at0
    CALL StartKind2AIn32To43_12DC
    JUMP VecClearObject
FallBurstsThenKind2A12DB_at0:
    lda OBJ_WORK_F,x
    and #$03
    bne FallBurstsThenKind2A12DB_at1
    rep #$20
    .a16
    lda #.loword(FallBurstsThenKind2A12DBList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_VY,y
    adc #$0018
    sta OBJ_VY,y
    sep #$20
    .a8
FallBurstsThenKind2A12DB_at1:
    rts

; @original AimThenFallToState2_12DC 70:BE5F
; WHAT IT DOES: Runs AimTrailThenSteer12DC and falls (FallToFloorA4_12DC); on landing goes to state 2, substate 0
; (Stage 0C's overlay).
; HOW: The calls; the fall's carry; stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
AimThenFallToState2_12DC:
.a8
.i8
    CALL AimTrailThenSteer12DC
    CALL FallToFloorA4_12DC
    bcc AimThenFallToState2_12DC_at0
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
AimThenFallToState2_12DC_at0:
    rts

; @original StartAngleByFacingArg12DD 71:C284
; WHAT IT DOES: Counts OBJ_WORK_H up. In state 0 starts the object, moves it once by an X step by facing and Y step
; $F6, and sets OBJ_WORK_D from a table by facing and OBJ_START_ARG and OBJ_WORK_E 3; in later states runs
; SlowHomeAndBob12DD (Stage 0C's overlay).
; HOW: INC; LoadObjectRecord; table reads by OBJ_FACING_LEFT and by four times it plus OBJ_START_ARG;
; ApplyVelocity. The high bytes of OBJ_VX and OBJ_VY alone are stored (byte data).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartAngleByFacingArg12DD:
.a8
.i8
    inc OBJ_WORK_H,x
    lda OBJ_STATE,x
    bne SlowHomeAndBob12DD
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    lda StartAngleByFacingArg12DDSteps,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    lda #$F6
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    lda OBJ_FACING_LEFT,x
    asl a
    asl a
    clc
    adc OBJ_START_ARG,x
    tay
    lda StartAngleByFacingArg12DDAngles,y
    sta OBJ_WORK_D,x
    lda #$03
    sta OBJ_WORK_E,x
    rts

; @original SlowHomeAndBob12DD 71:C2C0
; WHAT IT DOES: Steps the frame list at $C351 and moves at angle OBJ_WORK_D with speed OBJ_WORK_E-F, slowing by $20
; a frame down to $0100, where it sets hit box 2; turns the angle toward the player by 1, moves along Y by $0100
; scaled by the cosine of OBJ_WORK_G and adds 4 to it; unless slot $10 is kind $2C in a state other than 6, becomes
; kind $9C in state 0 (Stage 0C's overlay).
; HOW: StepObjectFrames, SetVelocityFromAngle, ApplyVelocity; a 16-bit subtract; AngleToPlayer, TurnAngleToward;
; ScaleByCosine's product at $14-$15 as the Y speed, ApplyVelocityY; compares of slot $10's kind and state. The list pointer and the speed word $0100 are 16-bit stores; the cosine's product (SpriteFlipMask-zPlaneRowsLeft) is one 16-bit copy into OBJ_VY.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SlowHomeAndBob12DD:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(SlowHomeAndBob12DDList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_E,x
    cmp #$02
    bcs SlowHomeAndBob12DD_at0
    lda OBJ_WORK_F,x
    bne SlowHomeAndBob12DD_at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    bra SlowHomeAndBob12DD_at1
SlowHomeAndBob12DD_at0:
    lda OBJ_WORK_F,x
    sec
    sbc #$20
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    sbc #$00
    sta OBJ_WORK_E,x
SlowHomeAndBob12DD_at1:
    CALL VecAngleToPlayer
    sta <zTemp02
    lda #$01
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_G,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <SpriteFlipMask
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    lda OBJ_WORK_G,x
    clc
    adc #$04
    sta OBJ_WORK_G,x
    lda OBJ_KIND+16
    cmp #$2C
    bne SlowHomeAndBob12DD_at2
    lda OBJ_STATE+16
    cmp #$06
    bne SlowHomeAndBob12DD_at3
SlowHomeAndBob12DD_at2:
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
SlowHomeAndBob12DD_at3:
    rts

; @original WalkFaceNearToState3_12DD 71:C45A
; WHAT IT DOES: Walks by the state's list (WalkByStateList12DD) with OBJ_WORK_E its facing; when OBJ_WORK_D's low
; two bits are 0 faces the player and goes to state 3 with the player less than $60 across; otherwise runs
; RestThenState4_12DD (Stage 0C's overlay).
; HOW: The call; SideOfPlayer's bit 0; DistanceXToPlayer; a store or the JMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WalkFaceNearToState3_12DD:
.a8
.i8
    CALL WalkByStateList12DD
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    and #$03
    bne WalkFaceNearToState3_12DD_at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    CALL VecDistanceXToPlayer
    cmp #$60
    bcc WalkFaceNearToState3_12DD_at1
WalkFaceNearToState3_12DD_at0:
    JUMP RestThenState4_12DD
WalkFaceNearToState3_12DD_at1:
    lda #$03
    sta OBJ_STATE,x
    rts

; @original AnimateToStep3Spawn12DD 71:C5CE
; WHAT IT DOES: Steps the frame list at $C5F4: when the frame changes to animation step 3 runs
; StartThreeKind34_12DD; at the list's end clears zRasterEffect and zRasterArg and goes to state 2, substate 0
; (Stage 0C's overlay).
; HOW: StepObjectFrames' Z and C; a compare of OBJ_ANIM_STEP; the JMP; STZs and stores. The list pointer is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
AnimateToStep3Spawn12DD:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimateToStep3Spawn12DDList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq AnimateToStep3Spawn12DD_at0
    bcc AnimateToStep3Spawn12DD_at1
    lda OBJ_ANIM_STEP,x
    cmp #$03
    bne AnimateToStep3Spawn12DD_at1
    jmp StartThreeKind34_12DD
AnimateToStep3Spawn12DD_at0:
    stz <zRasterEffect
    stz <zRasterArg
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
AnimateToStep3Spawn12DD_at1:
    rts

; @original StartThreeKind34_12DD 71:C5FD
; WHAT IT DOES: Starts kind $34 objects at this place in slots $48 to $4A, with OBJ_START_ARG 0 to 2 and OBJ_WORK_D
; this object's facing (Stage 0C's overlay).
; HOW: A loop over Y of ClearObjectInY and StartObjectAtPlace, the count in zTemp00.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartThreeKind34_12DD:
.a8
.i8
    ldy #$48
    stz <zTemp00
StartThreeKind34_12DD_at0:
    CALL VecClearObjectInY
    lda #$34
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_START_ARG,y
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_D,y
    inc <zTemp00
    iny
    cpy #$4B
    bcc StartThreeKind34_12DD_at0
    rts

; @original AnimateToStep4Spawn12DD 71:C61C
; WHAT IT DOES: Steps the frame list at $C63E: when the frame changes to animation step 4 runs
; StartSixteenKind35_12DD; at the list's end goes to state 2, substate 0 (Stage 0C's overlay).
; HOW: StepObjectFrames' Z and C; a compare of OBJ_ANIM_STEP; the JMP; stores. The list pointer is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
AnimateToStep4Spawn12DD:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimateToStep4Spawn12DDList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq AnimateToStep4Spawn12DD_at0
    bcc AnimateToStep4Spawn12DD_at1
    lda OBJ_ANIM_STEP,x
    cmp #$04
    bne AnimateToStep4Spawn12DD_at1
    jmp StartSixteenKind35_12DD
AnimateToStep4Spawn12DD_at0:
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
AnimateToStep4Spawn12DD_at1:
    rts

; @original StartSixteenKind35_12DD 71:C64B
; WHAT IT DOES: Starts kind $35 objects at this place in slots $20 to $2F, with OBJ_START_ARG 0 to $0F and
; OBJ_WORK_I slot $10's facing (Stage 0C's overlay).
; HOW: A loop over Y of ClearObjectInY and StartObjectAtPlace, the count in zTemp00.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartSixteenKind35_12DD:
.a8
.i8
    ldy #$20
    stz <zTemp00
StartSixteenKind35_12DD_at0:
    CALL VecClearObjectInY
    lda #$35
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_START_ARG,y
    lda OBJ_FACING_LEFT+16
    sta OBJ_WORK_I,y
    inc <zTemp00
    iny
    cpy #$30
    bcc StartSixteenKind35_12DD_at0
    rts

; @original WalkFaceNearToState3_12DE 71:CB13
; WHAT IT DOES: Walks (WalkByTable12DE) with OBJ_WORK_E its facing; when OBJ_WORK_D's low two bits are 0 faces the
; player and goes to state 3 with the player less than $48 across; otherwise runs RestThenState4_12DE (Stage 0C's
; overlay).
; HOW: The call; SideOfPlayer's bit 0; DistanceXToPlayer; a store or the JMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WalkFaceNearToState3_12DE:
.a8
.i8
    CALL WalkByTable12DE
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    and #$03
    bne WalkFaceNearToState3_12DE_at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    CALL VecDistanceXToPlayer
    cmp #$48
    bcc WalkFaceNearToState3_12DE_at1
WalkFaceNearToState3_12DE_at0:
    JUMP RestThenState4_12DE
WalkFaceNearToState3_12DE_at1:
    lda #$03
    sta OBJ_STATE,x
    rts

; @original DripLevelYThenState3_12DE 71:CD1A
; WHAT IT DOES: Runs DripWhileEarly12DE and LevelYWordByWorkD12DE and steps the frame list at $CD3C; at its end
; clears the word at $3EB8 (RasterWaterWanted, LevelYHi) and goes to state 3, substate 0 (Stage 0C's overlay).
; HOW: The calls; StepObjectFrames' Z; STZs and stores. The list pointer is one 16-bit store; the level word RasterWaterWanted-LevelYHi is cleared as one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DripLevelYThenState3_12DE:
.a8
.i8
    CALL DripWhileEarly12DE
    jsr LevelYWordByWorkD12DE
    rep #$20
    .a16
    lda #.loword(DripLevelYThenState3_12DEList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne DripLevelYThenState3_12DE_at0
    rep #$20
    .a16
    stz RasterWaterWanted
    sep #$20
    .a8
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
DripLevelYThenState3_12DE_at0:
    rts

; @original LevelYWordByWorkD12DE 71:CD45
; WHAT IT DOES: Sets the word at $3EB8 (RasterWaterWanted low, LevelYHi high; ScrollYFromLevelWord copies it to the
; scroll) from a table by OBJ_WORK_D's low three bits (Stage 0C's overlay).
; HOW: A doubled index into a word table; two stores. The table's word is one 16-bit copy into RasterWaterWanted-LevelYHi.
; Entry: X the object. Exit: X kept; no caller reads more.
LevelYWordByWorkD12DE:
.a8
.i8
    lda OBJ_WORK_D,x
    and #$07
    asl a
    tay
    rep #$20
    .a16
    lda LevelYWordByWorkD12DEWords,y
    sta RasterWaterWanted
    sep #$20
    .a8
    rts

; @original RunTimerThenStep12DF 71:D026
; WHAT IT DOES: In state 0 loads the object's record; in state 1 counts the state on and sets OBJ_WORK_D to a
; random timer (RandomTimerC0), or to $C0 when zCharacter is 0; in later states runs CountToSound12DF (Stage 0C's
; overlay).
; HOW: A test of OBJ_STATE and DEC A.
; Entry: X the object; Y as the caller left it (CountToSound12DF's sound saves it). Exit: X kept; no caller reads
; more (it ends an object's handler).
RunTimerThenStep12DF:
.a8
.i8
    lda OBJ_STATE,x
    bne RunTimerThenStep12DF_at0
    JUMP VecLoadObjectRecord
RunTimerThenStep12DF_at0:
    dec a
    bne CountToSound12DF
    inc OBJ_STATE,x
    lda <zCharacter
    beq RunTimerThenStep12DF_c0
    JUMP RandomTimerC0                      ; the original runs on into it
RunTimerThenStep12DF_c0:
    JUMP TimerFromA_C0

; @original CountToSound12DF 71:D041
; WHAT IT DOES: Unless zField83 is set, counts OBJ_WORK_D down; at 0 starts script $89 in script slot 5, gives
; sound command $4F and takes a new random timer. Then, every frame, starts on list channel 4 the list numbered by
; bits 1 to 3 of ScrollXLo (vector $403C) (Stage 0C's overlay).
; HOW: DEC, StartScriptSlotKind1, SoundCommand, BSR to RandomTimerC0, then LSR and AND of ScrollXLo.
; Entry: X the object; Y as the caller left it (the sound command saves it). Exit: X kept; no caller reads more (it
; ends an object's handler).
CountToSound12DF:
.a8
.i8
    lda <zField83
    bne CountToSound12DF_at0
    dec OBJ_WORK_D,x
    bne CountToSound12DF_at0
    phx
    ldx #$05
    lda #$89
    CALL VecStartScriptSlotKind1
    plx
    lda #$4F
    CALL VecSoundCommand
    CALL RandomTimerC0
CountToSound12DF_at0:
    lda ScrollX
    lsr a
    and #$07
    phx
    ldx #$04
    CALL VecStartListChannelKind3
    plx
    rts

; @original SetRasterByScroll12DF 71:D068
; WHAT IT DOES: zRasterEffect takes $1D while ScrollXHiScreen is 1 and ScrollXLo is $48 to $DF, otherwise 0 (Stage
; 0C's overlay).
; HOW: Compares and a store.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
SetRasterByScroll12DF:
.a8
.i8
    lda ScrollXHiScreen
    cmp #$01
    bne SetRasterByScroll12DF_at0
    lda ScrollX
    cmp #$E0
    bcs SetRasterByScroll12DF_at0
    lda ScrollX
    cmp #$48
    bcc SetRasterByScroll12DF_at0
    lda #$1D
    sta <zRasterEffect
    rts
SetRasterByScroll12DF_at0:
    lda #$00
    sta <zRasterEffect
    rts

; @original StartFrameByArgSet6_12DF 71:D087
; WHAT IT DOES: In state 0 starts the object with OBJ_START_ARG as its frame and sprite set 6 (Stage 0C's overlay).
; HOW: LoadObjectRecord and two stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartFrameByArgSet6_12DF:
.a8
.i8
    lda OBJ_STATE,x
    bne StartFrameByArgSet6_12DF_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
StartFrameByArgSet6_12DF_at0:
    rts

