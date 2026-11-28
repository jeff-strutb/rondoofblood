; @routine 12CD:00C StageVec800C_12CD
; @run 6B:800C
; WHAT IT DOES: Goes to ProbeBoxes12D0.
; HOW: JMP.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StageVec800C_12CD:
    jmp ProbeBoxes12D0

; @routine 12CD:00F StageVec800F_12CD
; @run 6B:800F
; WHAT IT DOES: Goes to ProbeBoxesFlagged12D0.
; HOW: JMP.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StageVec800F_12CD:
    jmp ProbeBoxesFlagged12D0

; @routine 12CD:0BF StageCameraStep12CD
; @run 6B:80BF
; WHAT IT DOES: The camera's frame with the overlay's bank 7 mapped, as StageCameraStep (Stage 0C's overlay).
; HOW: MapOverlayBank7, then the tail JMP to CameraStep12D5.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StageCameraStep12CD:
    jsr MapOverlayBank7
    jmp CameraStep12D5

; @routine 12CD:0C5 StageScrollSpeedsOff12CD
; @run 6B:80C5
; WHAT IT DOES: Stops the layers' scroll: maps the overlay's bank 7 and runs its ClearScrollSpeedsC, as
; StageScrollSpeedsOff (Stage 0C's overlay).
; HOW: MapOverlayBank7, then the tail JMP to ClearScrollSpeedsC.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StageScrollSpeedsOff12CD:
    jsr MapOverlayBank7
    jmp ClearScrollSpeedsC

; @routine 12CD:1BA StageSubStepPlay12CD
; @run 6B:81BA
; WHAT IT DOES: The stage's play sub-step, one frame, as StageSubStepPlay: the demo's pad, the fade's countdown and
; the pause (paused, StagePausedStep instead); the wave counter, the player's slow timer (script 9 in slot 7 at its
; end, the scroll steps cleared and the player run on even counts only while it runs), the player's frame and,
; unless a sub-step is asked for, the player and camera, StageCameraStep12CD and the player's objects (or the walk
; to the middle while zField8E's bit 7 is set), the scroll and objects, the hit tests, the stage's frame and the
; player's move; last the handler for zSubStep (cleared) from a table (Stage 0C's overlay).
; HOW: JSRs in turn; BBR0 of zPaused; the slow timer's 16-bit count down; TST #1 of its low byte; zSubStep doubled
; indexes a word table jumped through.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StageSubStepPlay12CDSteps = $822D ; the handler for each zSubStep, a word each: $823B, $823C, $823D, $8260, $82A2, $82AD, $82BA
StageSubStepPlay12CD:
    jsr StageDemoPadStep
    jsr StageFadeTimer
    jsr StagePauseToggle
    bbr0 zPaused,StageSubStepPlay12CD_at0
    jmp StagePausedStep
StageSubStepPlay12CD_at0:
    inc z:zWaveCounter
    lda a:PlayerSlowTimerLo
    ora a:PlayerSlowTimerHi
    beq StageSubStepPlay12CD_at1
    dec a:PlayerSlowTimerLo
    bne StageSubStepPlay12CD_at2
    dec a:PlayerSlowTimerHi
    bne StageSubStepPlay12CD_at2
    lda #$09
    ldx #$07
    jsr VecStartScriptSlotKind1
StageSubStepPlay12CD_at2:
    stz a:ScrollStepXHi
    stz a:ScrollStepXLo
    stz a:ScrollStepYHi
    stz a:ScrollStepYLo
    tst #$01,a:PlayerSlowTimerLo
    bne StageSubStepPlay12CD_at3
StageSubStepPlay12CD_at1:
    jsr StagePlayerFrame
    lda z:zSubStep
    bne StageSubStepPlay12CD_at4
    jsr VecPlayerAndCameraFrame
StageSubStepPlay12CD_at3:
    lda z:zField8E
    bpl StageSubStepPlay12CD_at5
    jsr StagePlayerToCentre
    bra StageSubStepPlay12CD_at6
StageSubStepPlay12CD_at5:
    jsr StageCameraStep12CD
    tst #$01,a:PlayerSlowTimerLo
    bne StageSubStepPlay12CD_at6
    jsr StagePlayerObjects
StageSubStepPlay12CD_at6:
    jsr StepScrollAndRunObjects
    jsr HitTestAllObjectsLong
    jsr StepStageFrameLong
    jsr MapOverlayBanks5And6
    jsr RichterApplyMoveAndPushGoTo
StageSubStepPlay12CD_at4:
    lda z:zSubStep
    stz z:zSubStep
    asl a
    tax
    jmp (StageSubStepPlay12CDSteps,x)

; @routine 12CD:513 StageSectionHandover12CD
; @run 6B:8513
; WHAT IT DOES: The stage's fifth sub-step: scrolls on, moving the player with the camera, until ScrollXLo reaches
; 0; then moves to the next section, plays its music change, reloads the scroll tables, loads the section's entry
; and starts the next sub-step's run (Stage 0C's overlay).
; HOW: Table reads by zField8C, TAI fills from KernelZeros and calls of the overlay's set-up.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
StageSectionHandover12CDScroll = $843C ; the scroll speed high byte for each of the two directions
StageSectionHandover12CDPlayer = $843E ; what the player's X gains each frame, by direction
StageSectionHandover12CD:
    lda z:zField8C
    dec a
    and #$01
    tay
    lda a:StageSectionHandover12CDScroll,y
    sta a:ScrollStepXHi
    stz a:ScrollStepXLo
    lda a:OBJ_X_LO
    clc
    adc a:StageSectionHandover12CDPlayer,y
    sta a:OBJ_X_LO
    jsr StageCameraStep12CD
    jsr StepScrollAndRunObjects
    lda a:ScrollXLo
    beq StageSectionHandover12CD_at0
    rts
StageSectionHandover12CD_at0:
    lda z:zField8C
    cmp #$07
    bcs StageSectionHandover12CD_at1
    jsr StageSectionNext12CD
    sta z:zField86
    bra StageSectionHandover12CD_at2
StageSectionHandover12CD_at1:
    inc z:zField83
    lda z:zStage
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
    smb4 z:zField8E
    lda #$FE
    jsr VecSoundCommand
    bra StageSectionHandover12CD_at2
StageSectionHandover12CD_at3:
    lda z:zField92
    cmp #$04
    beq StageSectionHandover12CD_at4
    lda #$1C
    clc
    adc z:zCharacter
    jsr VecAdpcmLoad
StageSectionHandover12CD_at4:
    lda #$5B
    sta z:zFadeSound
    jsr VecSoundCommand
StageSectionHandover12CD_at2:
    smb1 z:zField8E
    lda z:zField8C
    cmp #$07
    bcs StageSectionHandover12CD_at5
    jsr StartStageListsT
StageSectionHandover12CD_at5:
    jsr ExpandStageVramRunsT
    tai KernelZeros,ScrollXFrac,$0030
    tai KernelZeros,ScrollColumnBlocks,$0088
    lda z:zField8E
    pha
    jsr LoadStageEntryT
    pla
    sta z:zField8E
    lda z:zRasterEffect
    cmp #$0E
    beq StageSectionHandover12CD_at6
    cmp #$0F
    bne StageSectionHandover12CD_at7
StageSectionHandover12CD_at6:
    jsr SetUpStageScrollTwice12CE
    bra StageSectionHandover12CD_at8
StageSectionHandover12CD_at7:
    lda a:CameraMode
    cmp #$0D
    beq StageSectionHandover12CD_at9
    cmp #$11
    bne StageSectionHandover12CD_at8
StageSectionHandover12CD_at9:
    jsr MapOverlayBank7
    jsr StageSetUpScroll12D5
    jsr LoadStageEntryT
StageSectionHandover12CD_at8:
    rmb1 z:zField8E
    lda z:zField8C
    cmp #$09
    bcs StageSectionHandover12CD_at10
    cmp #$07
    bcs StageSectionHandover12CD_at11
StageSectionHandover12CD_at10:
    jsr SetUpStageObjectsT
StageSectionHandover12CD_at11:
    stz z:zField8C
    stz z:zPaused
    lda #$01
    sta z:zGameSubMode
    rts

; @routine 12CD:7A1 StageDeathByStep12CD
; @run 6B:87A1
; WHAT IT DOES: A frame of the sub-mode whose step is zField80, as StageDeathByStep: but for step 3 the camera and
; objects run with TimeSlowMode 3 and their hit tests, then TimeSlowMode 0; then the step's handler from a table
; (Stage 0C's overlay).
; HOW: INC zWaveCounter, StepStageFrameLong; a compare with 3; StageCameraStep12CD, StepScrollAndRunObjects,
; HitTestAllObjectsLong; MapOverlayBanks5And6; zField80 doubled indexes a word table jumped through.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StageDeathByStep12CDSteps = $87C7 ; the handler for each zField80, a word each: $87D5, $87DE, $87F3, $8823, $882B, $8802, $8819
StageDeathByStep12CD:
    inc z:zWaveCounter
    jsr StepStageFrameLong
    lda z:zField80
    cmp #$03
    beq StageDeathByStep12CD_at0
    lda #$03
    sta a:TimeSlowMode
    jsr StageCameraStep12CD
    jsr StepScrollAndRunObjects
    jsr HitTestAllObjectsLong
    stz a:TimeSlowMode
StageDeathByStep12CD_at0:
    jsr MapOverlayBanks5And6
    lda z:zField80
    asl a
    tax
    jmp (StageDeathByStep12CDSteps,x)

; @routine 12CE:483 GaugeCheckAndStep12CE
; @run 6B:8C83
; @stop 8CC4
; WHAT IT DOES: With BossGaugeEnding (slot 85's OBJ_WORK_D) not 0 goes to BossGaugeFlash; else moves the boss gauge
; one step toward slot $10's health: down (cell masked, BossGaugeShown one less) or up (BossGaugeShown one more,
; cell ORed in). A negative health is held at 0 for one step of itself and put back; once the gauge shows 0, that
; negative value goes into BossGaugeEnding (Stage 0C's overlay).
; HOW: LDA and a jump; compare with BossGaugeShown; SetGaugeAddress with AndVramDataLong ($0F, $FF) or
; OrVramDataLong ($F0, 0); PHA, STZ, a BSR to itself, PLA.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
GaugeCheckAndStep12CE:
    lda a:BossGaugeEnding
    beq GaugeCheckAndStep12CE_at0
    jmp BossGaugeFlash
GaugeCheckAndStep12CE_at0:
    lda a:OBJ_HEALTH+16
    bmi GaugeCheckAndStep12CE_at1
    cmp a:BossGaugeShown
    beq GaugeCheckAndStep12CE_at2
    bcs GaugeCheckAndStep12CE_at3
    bsr SetGaugeAddress
    ldx #$0F
    ldy #$FF
    jsr AndVramDataLong
    dec a:BossGaugeShown
    rts
GaugeCheckAndStep12CE_at1:
    pha
    stz a:OBJ_HEALTH+16
    bsr GaugeCheckAndStep12CE
    pla
    sta a:OBJ_HEALTH+16
    ldy a:BossGaugeShown
    bne GaugeCheckAndStep12CE_at2
    sta a:BossGaugeEnding
    rts
GaugeCheckAndStep12CE_at3:
    inc a:BossGaugeShown
    bsr SetGaugeAddress
    ldx #$F0
    ldy #$00
    jsr OrVramDataLong
GaugeCheckAndStep12CE_at2:
    rts

; @routine 12CE:564 BossFlashMaskCell12CE
; @run 6B:8D64
; WHAT IT DOES: Masks one cell of VRAM, $40 words, with random bits and a pattern picked by the flash's step, as
; BossFlashMaskCell (Stage 0C's overlay).
; HOW: SetVramAddressesLong from X and Y; for each word NextRandom ORed with zRandom2, zRandom1 and the pattern by
; BossFlashStep's low three bits is both masks of AndVramDataLong, X kept on the stack.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
BossFlashMaskCell12CEMasks = $8D1D ; the mask pattern for each value of BossFlashStep's low three bits
BossFlashMaskCell12CE:
    jsr SetVramAddressesLong
    ldx #$40
BossFlashMaskCell12CE_at0:
    lda a:BossFlashStep
    and #$07
    tay
    jsr VecNextRandom
    ora z:zRandom2
    ora z:zRandom1
    ora a:BossFlashMaskCell12CEMasks,y
    phx
    tax
    tay
    jsr AndVramDataLong
    plx
    dex
    bne BossFlashMaskCell12CE_at0
    rts

; @routine 12CF:33F StageSubModeTally12CF
; @run 6B:933F
; WHAT IT DOES: The tally's frame: the wave counter, the stage's frame, the scroll and objects, then the tally's
; step zField80 names from a table of eight: TallyStart12CF, TallyBoard12CF, TallyReveal12CF, TallyPause12CF,
; TallyCount12CF, TallyWaitPress12CF, TallyStockBonus12CF, TallyEnd12CF (Stage 0C's overlay).
; HOW: INC zWaveCounter; StepStageFrameLong, StepScrollAndRunObjects; zField80 doubled indexes a word table jumped
; through.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StageSubModeTally12CFSteps = $934E ; the tally step for each zField80, a word each: $935E, $938B, $9403, $9513, $951E, $9573, $9587, $95AA
StageSubModeTally12CF:
    inc z:zWaveCounter
    jsr StepStageFrameLong
    jsr StepScrollAndRunObjects
    lda z:zField80
    asl a
    tax
    jmp (StageSubModeTally12CFSteps,x)

; @routine 12CF:35E TallyStart12CF
; @run 6B:935E
; WHAT IT DOES: The tally's first step: after TallyWait12CF, with zStage $10 goes to TallyStartStage10_12CF; else
; stops the sound, plays sound $5D and runs on into TallyNext12CF (Stage 0C's overlay).
; HOW: TallyWait12CF; a compare of zStage; StopSound and SoundCommand; the fall into TallyNext12CF.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it. Exit: as TallyWait12CF when it ends the step; else as
; TallyNext12CF.
TallyStart12CF:
    jsr TallyWait12CF
    lda z:zStage
    cmp #$10
    beq TallyStartStage10_12CF
    jsr VecStopSound
    lda #$5D
    jsr VecSoundCommand

; @routine 12CF:36F TallyNext12CF
; @run 6B:936F
; WHAT IT DOES: Moves the tally on to its next step (Stage 0C's overlay).
; HOW: INC zField80.
; WAITS: no.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
TallyNext12CF:
    inc z:zField80
    rts

; @routine 12CF:372 TallyStartStage10_12CF
; @run 6B:9372
; WHAT IT DOES: TallyStart12CF's path for zStage $10: stops the sound, plays sound $5E, moves the tally on a step
; and takes one off slot 0's OBJ_WORK_E, so the next wait runs from $FF (Stage 0C's overlay).
; HOW: StopSound, SoundCommand, INC zField80, DEC OBJ_WORK_E.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its
; last instruction or call left them.
TallyStartStage10_12CF:
    jsr VecStopSound
    lda #$5E
    jsr VecSoundCommand
    inc z:zField80
    dec a:OBJ_WORK_E
    rts

; @routine 12CF:380 TallyResetStage10_12CF
; @run 6B:9380
; WHAT IT DOES: TallyBoard12CF's path for zStage $10: after TallyWait12CF sets bit 2 of zModeEvents (ModeStage's
; request for the stage's clear with the score saved), takes one off slot 0's OBJ_WORK_E and goes to ResetGameState
; (Stage 0C's overlay).
; HOW: TallyWait12CF; SMB2; DEC; the tail JMP to VecResetGameState.
; WAITS: no.
; Entry: X as the caller set it. Exit: as TallyWait12CF when it ends the step; else as ResetGameState.
TallyResetStage10_12CF:
    jsr TallyWait12CF
    smb2 z:zModeEvents
    dec a:OBJ_WORK_E
    jmp VecResetGameState

; @routine 12CF:38B TallyBoard12CF
; @run 6B:938B
; WHAT IT DOES: The tally's board: with zStage $10 goes to TallyResetStage10_12CF; else script $16 in slot 0, the
; stage's spawn rows 5 to 7, the hearts kept in BossGaugeEnding, the full-health mark at $2ABB set to $18 when
; zPlayerHealth is $5C, three blocks of VRAM words cleared (ClearVramBlocks12CF: $0E at $5000, $0C at $5400, $0A at
; $5D80), the board's 62 cells copied into StageMaskBuffer; TallyNext12CF, then runs on into TallyDigits12CF (Stage
; 0C's overlay).
; HOW: StartScriptSlot0Kind1; SpawnStageObjectLong for X 5, 6, 7; stores; ClearVramBlocks12CF three times; a copy
; loop of $3E bytes; TallyNext12CF; the fall into TallyDigits12CF.
; WAITS: no.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
TallyBoard12CFCells = $9613 ; the board's 62 cells as they start: a glyph number in the low six bits (0 an empty cell), the shade bits 0
TallyBoard12CF:
    lda z:zStage
    cmp #$10
    beq TallyResetStage10_12CF
    lda #$16
    jsr VecStartScriptSlot0Kind1
    ldx #$05
    jsr SpawnStageObjectLong
    inx
    jsr SpawnStageObjectLong
    inx
    jsr SpawnStageObjectLong
    lda z:zField94
    sta a:BossGaugeEnding
    lda z:zPlayerHealth
    cmp #$5C
    bne TallyBoard12CF_at0
    lda #$18
    sta a:OBJ_FACING_LEFT-5
TallyBoard12CF_at0:
    clx
    ldy #$50
    lda #$0E
    jsr ClearVramBlocks12CF
    clx
    ldy #$54
    lda #$0C
    jsr ClearVramBlocks12CF
    ldx #$80
    ldy #$5D
    lda #$0A
    jsr ClearVramBlocks12CF
    clx
TallyBoard12CF_at1:
    lda a:TallyBoard12CFCells,x
    sta a:StageMaskBuffer,x
    inx
    cpx #$3E
    bne TallyBoard12CF_at1
    jsr TallyNext12CF

; @routine 12CF:3DB TallyDigits12CF
; @run 6B:93DB
; WHAT IT DOES: Puts the health and hearts on the board as digits: zPlayerHealth's tens and units (SplitTens12CF)
; in StageMaskBuffer cells $11 and $12, zField94's two BCD digits in cells $21 and $22, each one more than the
; digit; a leading zero is left out (Stage 0C's overlay).
; HOW: SplitTens12CF; INX/INC and compares with 1; shifts and a mask of zField94; stores.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
TallyDigits12CF:
    lda z:zPlayerHealth
    jsr SplitTens12CF
    inx
    cpx #$01
    beq TallyDigits12CF_at0
    stx a:StageMaskBuffer+17
TallyDigits12CF_at0:
    inc a
    sta a:StageMaskBuffer+18
    lda z:zField94
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    cmp #$01
    beq TallyDigits12CF_at1
    sta a:StageMaskBuffer+33
TallyDigits12CF_at1:
    lda z:zField94
    and #$0F
    inc a
    sta a:StageMaskBuffer+34
    rts

; @routine 12CF:403 TallyReveal12CF
; @run 6B:9403
; WHAT IT DOES: The board's reveal, under the stage's banks: once all 62 cells of StageMaskBuffer are 0, slot 0's
; OBJ_WORK_E $40 and TallyNext12CF. Else a random cell not yet 0 is stepped a shade ($40, cleared when it carries)
; and drawn: cells 0 to 9 as a 16-word glyph from the picture at $C034 at the VRAM rows from $5D80
; (SetVramWriteAddress12CF), the others by TallyCell12CF (Stage 0C's overlay).
; HOW: MapStageBanksLong; a loop down X; NextRandom masked to $3F until it gives a live cell below $3E; shifts into
; zTemp08-09, the glyph's address in zTemp10-11; a loop of 16 words with SXY to VDC_DATA.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
TallyReveal12CF:
    jsr MapStageBanksLong
    ldx #$3D
TallyReveal12CF_at3:
    lda a:StageMaskBuffer,x
    bne TallyReveal12CF_at2
    dex
    bpl TallyReveal12CF_at3
    lda #$40
    sta a:OBJ_WORK_E
    jmp TallyNext12CF
TallyReveal12CF_at2:
    jsr VecNextRandom
    and #$3F
    cmp #$3E
    bcs TallyReveal12CF_at2
    tax
    lda a:StageMaskBuffer,x
TallyReveal12CF_at1:
    beq TallyReveal12CF_at2
    sta z:zTemp00
    adc #$40
    sta a:StageMaskBuffer,x
    bcc TallyReveal12CF_at4
TallyReveal12CF_at0:
    stz a:StageMaskBuffer,x
TallyReveal12CF_at4:
    txa
    and #$3F
    cmp #$0A
    bcs TallyCell12CF
    stz z:zTemp08
    lsr a
    ror z:zTemp08
    lsr a
    ror z:zTemp08
    sta z:zTemp09
    lda z:zTemp00
    lsr a
    lsr a
    and #$30
    clc
    adc #$80
    clc
    adc z:zTemp08
    tax
    lda #$5D
    adc z:zTemp09
    tay
    lda z:zTemp00
    dec a
    and #$3F
    stz z:zTemp08
    lsr a
    ror z:zTemp08
    lsr a
    ror z:zTemp08
    lsr a
    ror z:zTemp08
    sta z:zTemp09
    lda #$34
    clc
    adc z:zTemp08
    sta z:zTemp10
    lda #$C0
    adc z:zTemp09
    sta z:zTemp11
    jsr SetVramWriteAddress12CF
    cly
    ldx #$10
TallyReveal12CF_at5:
    sxy
    lda (zTemp10),y
    sta a:VDC_DATA_LO
    sxy
    lda (zTemp10),y
    sta a:VDC_DATA_HI
    iny
    inx
    cpy #$10
    bne TallyReveal12CF_at5
    rts

; @routine 12CF:48E TallyCell12CF
; @run 6B:948E
; WHAT IT DOES: Draws one board cell from index $0A up: the cell's place gives the VRAM word (rows of eight from
; $5008) and which of its bytes the cell fills; eight bytes of its glyph from the picture at $BF54 go into that
; byte, the other byte written back as read (Stage 0C's overlay).
; HOW: A subtract of $0A and shifts into zTemp01-02 and zTemp08-09, the glyph's address in zTemp10-11;
; SetVramAddressesLong; BBS0 of zTemp01 picks the byte; a loop of eight reads and writes of VDC_DATA.
; WAITS: no.
; Entry: A as the caller set it; D as the caller left it. Exit: Y 8, Z and C set; A the last byte read or written;
; X the VRAM address's low byte; zTemp01-02 and zTemp08-11 changed.
TallyCell12CF:
    sec
    sbc #$0A
    tax
    sta z:zTemp01
    lsr a
    and #$1C
    bbr2 zTemp01,TallyCell12CF_at0
    ora #$20
TallyCell12CF_at0:
    sta z:zTemp02
    lda z:zTemp01
    and #$03
    ora z:zTemp02
    sta z:zTemp01
    stz z:zTemp08
    lsr a
    lsr z:zTemp08
    lsr a
    ror z:zTemp08
    lsr a
    ror z:zTemp08
    sta z:zTemp09
    lda z:zTemp00
    lsr a
    lsr a
    and #$30
    clc
    adc #$08
    clc
    adc z:zTemp08
    tax
    lda #$50
    adc z:zTemp09
    tay
    lda z:zTemp00
    dec a
    and #$3F
    stz z:zTemp09
    asl a
    rol z:zTemp09
    asl a
    rol z:zTemp09
    asl a
    rol z:zTemp09
    sta z:zTemp08
    lda #$54
    clc
    adc z:zTemp08
    sta z:zTemp10
    lda #$BF
    adc z:zTemp09
    sta z:zTemp11
    jsr SetVramAddressesLong
    cly
    bbs0 zTemp01,TallyCell12CF_at1
TallyCell12CF_at2:
    lda a:VDC_DATA_LO
    sta a:VDC_DATA_LO
    lda a:VDC_DATA_HI
    lda (zTemp10),y
    sta a:VDC_DATA_HI
    iny
    cpy #$08
    bne TallyCell12CF_at2
    rts
TallyCell12CF_at1:
    lda a:VDC_DATA_LO
    lda (zTemp10),y
    sta a:VDC_DATA_LO
    lda a:VDC_DATA_HI
    sta a:VDC_DATA_HI
    iny
    cpy #$08
    bne TallyCell12CF_at1
    rts

; @routine 12CF:513 TallyPause12CF
; @run 6B:9513
; WHAT IT DOES: A pause of the tally: after TallyWait12CF, slot 0's OBJ_WORK_E $40 and TallyNext12CF (Stage 0C's
; overlay).
; HOW: TallyWait12CF; a store; the tail JMP to TallyNext12CF.
; WAITS: no.
; Entry: X as the caller set it. Exit: as TallyWait12CF when it ends the step; else as TallyNext12CF, A $40.
TallyPause12CF:
    jsr TallyWait12CF
    lda #$40
    sta a:OBJ_WORK_E
    jmp TallyNext12CF

; @routine 12CF:51E TallyCount12CF
; @run 6B:951E
; WHAT IT DOES: The tally's count: while there is health, zPlayerHealth one less, redrawn (TallyHealth12CF), 1
; point; then, after TallyWait12CF, while there are hearts zField94 one less in BCD, redrawn (TallyHearts12CF), $10
; points. A carry from the score gives a life (StockUpWithSound12CF) and puts zStock in StageShownStock; the
; score's rows are blended and sound 1 plays when zWaveCounter's low two bits are 0. With both at 0 the wait is $C0
; and the tally goes on to TallyEnd12CF, or, with the full-health mark at $2ABB set, the wait is $40 and it goes on
; to TallyWaitPress12CF (Stage 0C's overlay).
; HOW: DEC zPlayerHealth or SED/SBC/CLD; AddScoreByte's carry; StockUpWithSound12CF by BSR;
; BlendStageScoreRowsLong; SoundCommand; two INCs of zField80 (two DECs back with the mark) and TallyNext12CF.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
TallyCount12CF:
    lda z:zPlayerHealth
    beq TallyCount12CF_at0
    dec z:zPlayerHealth
    jsr TallyHealth12CF
    lda #$01
    bra TallyCount12CF_at1
TallyCount12CF_at0:
    jsr TallyWait12CF
    lda z:zField94
    beq TallyCount12CF_at2
    sed
    sec
    sbc #$01
    sta z:zField94
    cld
    jsr TallyHearts12CF
    lda #$10
TallyCount12CF_at1:
    jsr VecAddScoreByte
    bcc TallyCount12CF_at3
    bsr StockUpWithSound12CF
    lda z:zStock
    sta a:StageShownStock
TallyCount12CF_at3:
    jsr BlendStageScoreRowsLong
    lda z:zWaveCounter
    and #$03
    bne TallyCount12CF_at4
    lda #$01
    jsr VecSoundCommand
TallyCount12CF_at4:
    rts
TallyCount12CF_at2:
    lda #$C0
    sta a:OBJ_WORK_E
    inc z:zField80
    inc z:zField80
    lda a:OBJ_FACING_LEFT-5
    beq TallyCount12CF_at5
    dec z:zField80
    dec z:zField80
    lda #$40
    sta a:OBJ_WORK_E
TallyCount12CF_at5:
    jmp TallyNext12CF

; @routine 12CF:573 TallyWaitPress12CF
; @run 6B:9573
; WHAT IT DOES: After TallyWait12CF sets bit 1 of zPaused and runs StagePausedStep; once that bit is clear, slot
; 0's OBJ_WORK_E $20 and TallyNext12CF (Stage 0C's overlay).
; HOW: TallyWait12CF; SMB1; StagePausedStep; BBR1 of zPaused; a store and the tail JMP to TallyNext12CF.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
TallyWaitPress12CF:
    jsr TallyWait12CF
    smb1 z:zPaused
    jsr StagePausedStep
    bbr1 zPaused,TallyWaitPress12CF_at0
    rts
TallyWaitPress12CF_at0:
    lda #$20
    sta a:OBJ_WORK_E
    jmp TallyNext12CF

; @routine 12CF:587 TallyStockBonus12CF
; @run 6B:9587
; WHAT IT DOES: The stock bonus: after TallyWait12CF, a life (StockUpWithSound12CF), the stock redrawn
; (BlendStockRows), slot 0's OBJ_WORK_E $80 and TallyNext12CF (Stage 0C's overlay).
; HOW: TallyWait12CF; StockUpWithSound12CF by BSR; BlendStockRows; a store; the tail JMP to TallyNext12CF.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
TallyStockBonus12CF:
    jsr TallyWait12CF
    bsr StockUpWithSound12CF
    jsr BlendStockRows
    lda #$80
    sta a:OBJ_WORK_E
    jmp TallyNext12CF

; @routine 12CF:5AA TallyEnd12CF
; @run 6B:95AA
; WHAT IT DOES: The tally's end: after TallyWait12CF, zField94 back from the hearts TallyBoard12CF kept in
; BossGaugeEnding, and zModeDone one up (Stage 0C's overlay).
; HOW: TallyWait12CF; a copy; INC zModeDone.
; WAITS: no.
; Entry: X as the caller set it. Exit: as TallyWait12CF when it ends the step; else A the hearts, N and Z from
; zModeDone's increment.
TallyEnd12CF:
    jsr TallyWait12CF
    lda a:BossGaugeEnding
    sta z:zField94
    inc z:zModeDone
    rts

; @routine 12CF:5B5 TallyWait12CF
; @run 6B:95B5
; WHAT IT DOES: The tally steps' wait: while slot 0's OBJ_WORK_E is not 0 it takes one off and pulls its caller's
; return address, so the caller's step ends there for this frame (Stage 0C's overlay).
; HOW: LDA and BEQ of OBJ_WORK_E; DEC and two PLAs before the RTS.
; WAITS: no.
; Entry: nothing in the registers. Exit: true when it pulled its caller's return address. A and the flags as the
; pulls left them; X and Y kept.
TallyWait12CF:
    lda a:OBJ_WORK_E
    beq TallyWait12CF_at0
    dec a:OBJ_WORK_E
    pla
    pla
TallyWait12CF_at0:
    rts

; @routine 12CF:5C0 TallyHealth12CF
; @run 6B:95C0
; WHAT IT DOES: Redraws the board's health: the stage's banks mapped, the digits put in (TallyDigits12CF), the
; units' cell $12 drawn (TallyDigitCell12CF); from 10 up the tens' cell $11 too, below 10 one block of VRAM words
; at $5440 cleared (ClearVramBlocks12CF) (Stage 0C's overlay).
; HOW: MapStageBanksLong; TallyDigits12CF; TallyDigitCell12CF by BSR; a compare; a branch to TallyDigitCell12CF or
; a jump to ClearVramBlocks12CF.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
TallyHealth12CF:
    jsr MapStageBanksLong
    jsr TallyDigits12CF
    ldx #$12
    bsr TallyDigitCell12CF
    lda z:zPlayerHealth
    cmp #$0A
    bcc TallyHealth12CF_at0
    ldx #$11
    bra TallyDigitCell12CF
TallyHealth12CF_at0:
    ldx #$40
    ldy #$54
    lda #$01
    jmp ClearVramBlocks12CF

; @routine 12CF:5DD TallyHearts12CF
; @run 6B:95DD
; WHAT IT DOES: Redraws the board's hearts as TallyHealth12CF does the health: the units' cell $22, and from $10 up
; (BCD) the tens' cell $21, below it one block of VRAM words at $5540 cleared (Stage 0C's overlay).
; HOW: MapStageBanksLong; TallyDigits12CF; TallyDigitCell12CF by BSR; a compare; a branch to TallyDigitCell12CF or
; a jump to ClearVramBlocks12CF.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
TallyHearts12CF:
    jsr MapStageBanksLong
    jsr TallyDigits12CF
    ldx #$22
    bsr TallyDigitCell12CF
    lda z:zField94
    cmp #$10
    bcc TallyHearts12CF_at0
    ldx #$21
    bra TallyDigitCell12CF
TallyHearts12CF_at0:
    ldx #$40
    ldy #$55
    lda #$01
    jmp ClearVramBlocks12CF

; @routine 12CF:5FA TallyDigitCell12CF
; @run 6B:95FA
; WHAT IT DOES: Draws board cell X at every shade from its value up: TallyCell12CF for the cell, then the cell
; stepped by $40 until it carries (Stage 0C's overlay).
; HOW: X kept on the stack across TallyCell12CF; an add of $40; a loop.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A the cell plus $40, C set, N and Z from it; X the
; cell; Y 8.
TallyDigitCell12CF:
    phx
    lda a:StageMaskBuffer,x
    sta z:zTemp00
    txa
    jsr TallyCell12CF
    plx
    lda a:StageMaskBuffer,x
    clc
    adc #$40
    bcs TallyDigitCell12CF_at0
    sta a:StageMaskBuffer,x
    bra TallyDigitCell12CF
TallyDigitCell12CF_at0:
    rts

; @routine 12CF:671 ClearVramBlocks12CF
; @run 6B:9671
; WHAT IT DOES: Clears A blocks of $40 VRAM words from the address X (low) and Y (high) (Stage 0C's overlay).
; HOW: The count in zTemp00; SetVramWriteAddress12CF; ST1 and ST2 of 0 in a loop of $40, the count down.
; WAITS: no.
; Entry: X as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
ClearVramBlocks12CF:
    sta z:zTemp00
    jsr SetVramWriteAddress12CF
ClearVramBlocks12CF_at1:
    ldx #$40
ClearVramBlocks12CF_at0:
    st1 #$00
    st2 #$00
    dex
    bne ClearVramBlocks12CF_at0
    dec z:zTemp00
    bne ClearVramBlocks12CF_at1
    rts

; @routine 12CF:684 SplitTens12CF
; @run 6B:9684
; WHAT IT DOES: Splits A into tens and units by repeated subtraction of 10 (Stage 0C's overlay).
; HOW: CLX; INX and SBC #10 until the borrow; ADC #10 and DEX.
; WAITS: no.
; Entry: A as the caller set it; D as the caller left it. Exit: X the tens, A the units, C set.
SplitTens12CF:
    clx
SplitTens12CF_at0:
    inx
    sec
    sbc #$0A
    bcs SplitTens12CF_at0
    adc #$0A
    dex
    rts

; @routine 12CF:698 SetVramWriteAddress12CF
; @run 6B:9698
; WHAT IT DOES: Sets the VDC's write address to X (low) and Y (high) and selects the data register, for
; TallyReveal12CF and ClearVramBlocks12CF (Stage 0C's overlay).
; HOW: SelectVramWriteAddress, X and Y to VDC_DATA, the tail JMP to SelectVramData.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
SetVramWriteAddress12CF:
    jsr VecSelectVramWriteAddress
    stx a:VDC_DATA_LO
    sty a:VDC_DATA_HI
    jmp VecSelectVramData

; @routine 12D0:40F TileAddRowByColumnByte12D0
; @run 6B:9C0F
; WHAT IT DOES: A tile handler of Stage 0C's overlay: Y is the column's table byte plus 1; goes on to add zTemp02
; by it.
; HOW: LDA, INC, TAY and a branch into TileAddRow12D0.
; WAITS: no.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
TileAddRowByColumnByte12D0Add = $9C7A ; a byte for each column zTemp00
TileAddRowByColumnByte12D0:
    ldy z:zTemp00
    lda a:TileAddRowByColumnByte12D0Add,y
    inc a
    tay
    bra TileAddRow12D0

; @routine 12D0:418 TileIndexRowColumn12D0
; @run 6B:9C18
; WHAT IT DOES: A tile handler of Stage 0C's overlay: eight times zTemp02 plus the column's table byte plus 1 is
; the index into TileRowFromIndex12D0's rows.
; HOW: Shifts, an add, INC and a branch.
; WAITS: no.
; Entry: D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left them.
TileIndexRowColumn12D0Add = $9C7A ; a byte for each column zTemp00
TileIndexRowColumn12D0:
    lda z:zTemp02
    asl a
    asl a
    asl a
    ldy z:zTemp00
    clc
    adc a:TileIndexRowColumn12D0Add,y
    inc a
    bra TileRowFromIndex12D0

; @routine 12D0:426 TileAddRowAtColumn12D0
; @run 6B:9C26
; WHAT IT DOES: A tile handler of Stage 0C's overlay: Y is the column zTemp00, then runs into TileAddRow12D0.
; HOW: LDY.
; WAITS: no.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
TileAddRowAtColumn12D0:
    ldy z:zTemp00

; @routine 12D0:428 TileAddRow12D0
; @run 6B:9C28
; WHAT IT DOES: zTemp02 plus the table byte at Y plus 1, stored by TileRowStore12D0 (Stage 0C's overlay).
; HOW: LDA, an add, INC and a branch.
; WAITS: no.
; Entry: Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
TileAddRow12D0Add = $9C7A ; a byte for each column zTemp00
TileAddRow12D0:
    lda z:zTemp02
    clc
    adc a:TileAddRow12D0Add,y
    inc a
    bra TileRowStore12D0

; @routine 12DA:7D8 StartSlot16KindByField92_12DA
; @run 70:AFD8
; WHAT IT DOES: With zField92 4 sets slot 0's OBJ_WORK_E $80 and OBJ_WORK_F $10. Counts OBJ_WORK_D down; at zero
; loads the ADPCM a table gives by zField92 (plus zCharacter; none for 0), plays sound $74, starts script $88 in
; slot 5, script 0 as the sole slot 3, and the script a table gives in slot 8; sets zField8E's bit 2; clears slot
; $10 and starts there, at this place, the kind a table gives by zField92; then state 5 with zField92 4 or more,
; else the state on (Stage 0C's overlay).
; HOW: DEC; table reads by zField92; AdpcmLoad, SoundCommand, StartScriptSlotKind1, StartSoleScriptSlot; an ORA;
; ClearObjectInY and StartObjectAtPlace with Y $10.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
StartSlot16KindByField92_12DAAdpcm = $B041 ; for each zField92, the number zCharacter is added to for the ADPCM load ($1E, 0, $20, 0, 0, 0), 0 none
StartSlot16KindByField92_12DAKinds = $B047 ; the kind started in slot $10 for each zField92 ($28, $2C, $31, $37, $BC)
StartSlot16KindByField92_12DAScripts = $B04C ; the script started in slot 8 for each zField92 ($A0 to $A3, $A1), 0 none
StartSlot16KindByField92_12DA:
    lda z:zField92
    cmp #$04
    bne StartSlot16KindByField92_12DA_at0
    lda #$80
    sta a:OBJ_WORK_E
    lda #$10
    sta a:OBJ_WORK_F
StartSlot16KindByField92_12DA_at0:
    dec a:OBJ_WORK_D,x
    bne StartSlot16KindByField92_12DA_at1
    ldy z:zField92
    lda a:StartSlot16KindByField92_12DAAdpcm,y
    beq StartSlot16KindByField92_12DA_at2
    phx
    clc
    adc z:zCharacter
    jsr VecAdpcmLoad
    plx
StartSlot16KindByField92_12DA_at2:
    lda #$74
    jsr VecSoundCommand
    phx
    lda #$88
    ldx #$05
    jsr VecStartScriptSlotKind1
    cla
    ldx #$03
    jsr VecStartSoleScriptSlot
    ldy z:zField92
    lda a:StartSlot16KindByField92_12DAScripts,y
    beq StartSlot16KindByField92_12DA_at3
    ldx #$08
    jsr VecStartScriptSlotKind1
StartSlot16KindByField92_12DA_at3:
    plx
    lda z:zField8E
    ora #$04
    sta z:zField8E
    ldy #$10
    jsr VecClearObjectInY
    phx
    ldx z:zField92
    lda a:StartSlot16KindByField92_12DAKinds,x
    plx
    jsr VecStartObjectAtPlace
    lda z:zField92
    cmp #$04
    bcc StartSlot16KindByField92_12DA_at4
    lda #$05
    sta a:OBJ_STATE,x
    rts
StartSlot16KindByField92_12DA_at4:
    inc a:OBJ_STATE,x
StartSlot16KindByField92_12DA_at1:
    rts

; @routine 12DB:051 MarkSaveThenWaitSlot16_12DB
; @run 70:B051
; WHAT IT DOES: Sets bytes $2C to $33 of SaveBuffer to 1; once slot $10 holds no object (kind 0), sets OBJ_WORK_D
; $50, moves zField92 on and the state on (Stage 0C's overlay).
; HOW: A store loop over Y; a test of slot $10's OBJ_KIND; stores and INCs.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
MarkSaveThenWaitSlot16_12DB:
    ldy #$2C
    lda #$01
MarkSaveThenWaitSlot16_12DB_at0:
    sta a:SaveBuffer,y
    iny
    cpy #$34
    bcc MarkSaveThenWaitSlot16_12DB_at0
    lda a:OBJ_KIND+16
    bne MarkSaveThenWaitSlot16_12DB_at1
    lda #$50
    sta a:OBJ_WORK_D,x
    inc z:zField92
    inc a:OBJ_STATE,x
MarkSaveThenWaitSlot16_12DB_at1:
    rts

; @routine 12DB:788 StopAndClearRaster12DB
; @run 70:B788
; WHAT IT DOES: Clears zRasterEffect and zRasterArg, the object's hit box, animation and speeds, sets OBJ_WORK_E
; $40 and steps the substate on (Stage 0C's overlay).
; HOW: STZs, a store and an INC.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StopAndClearRaster12DB:
    stz z:zRasterEffect
    stz z:zRasterArg
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    lda #$40
    sta a:OBJ_WORK_E,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 12DB:7AA FallBurstsThenKind2A12DB
; @run 70:B7AA
; WHAT IT DOES: Runs ThrowOnCounts12DB and counts OBJ_WORK_E down; at zero starts the kind $2A objects
; (StartKind2AIn32To43_12DC) and clears itself. Else, when OBJ_WORK_F's low two bits are 0, steps the frame list at
; $B4A3, moves, and adds $18 to its Y speed (Stage 0C's overlay).
; HOW: ThrowOnCounts12DB; DEC; StartKind2AIn32To43_12DC and the tail JMP to ClearObject; StepObjectFrames,
; ApplyVelocity and a 16-bit add.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
FallBurstsThenKind2A12DB:
    jsr ThrowOnCounts12DB
    dec a:OBJ_WORK_E,x
    bne FallBurstsThenKind2A12DB_at0
    jsr StartKind2AIn32To43_12DC
    jmp VecClearObject
FallBurstsThenKind2A12DB_at0:
    lda a:OBJ_WORK_F,x
    and #$03
    bne FallBurstsThenKind2A12DB_at1
    lda #$A3
    sta z:zTemp10
    lda #$B4
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr VecApplyVelocity
    lda a:OBJ_VY_LO,x
    clc
    adc #$18
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
FallBurstsThenKind2A12DB_at1:
    rts

; @routine 12DC:65F AimThenFallToState2_12DC
; @run 70:BE5F
; WHAT IT DOES: Runs AimTrailThenSteer12DC and falls (FallToFloorA4_12DC); on landing goes to state 2, substate 0
; (Stage 0C's overlay).
; HOW: The calls; the fall's carry; stores.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
AimThenFallToState2_12DC:
    jsr AimTrailThenSteer12DC
    jsr FallToFloorA4_12DC
    bcc AimThenFallToState2_12DC_at0
    lda #$02
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
AimThenFallToState2_12DC_at0:
    rts

; @routine 12DD:284 StartAngleByFacingArg12DD
; @run 71:C284
; @stop C2B6
; WHAT IT DOES: Counts OBJ_WORK_H up. In state 0 starts the object, moves it once by an X step by facing and Y step
; $F6, and sets OBJ_WORK_D from a table by facing and OBJ_START_ARG and OBJ_WORK_E 3; in later states runs
; SlowHomeAndBob12DD (Stage 0C's overlay).
; HOW: INC; LoadObjectRecord; table reads by OBJ_FACING_LEFT and by four times it plus OBJ_START_ARG;
; ApplyVelocity.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
StartAngleByFacingArg12DDSteps = $C2B6 ; the X speed's high byte by facing: $E0, $20
StartAngleByFacingArg12DDAngles = $C2B8 ; the angle, four per facing, one per OBJ_START_ARG: $E0, $80, $20, 0, then $A0, 0, $60, 0
StartAngleByFacingArg12DD:
    inc a:OBJ_WORK_H,x
    lda a:OBJ_STATE,x
    bne SlowHomeAndBob12DD
    jsr VecLoadObjectRecord
    ldy a:OBJ_FACING_LEFT,x
    lda a:StartAngleByFacingArg12DDSteps,y
    sta a:OBJ_VX_HI,x
    lda #$F6
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    lda a:OBJ_FACING_LEFT,x
    asl a
    asl a
    clc
    adc a:OBJ_START_ARG,x
    tay
    lda a:StartAngleByFacingArg12DDAngles,y
    sta a:OBJ_WORK_D,x
    lda #$03
    sta a:OBJ_WORK_E,x
    rts

; @routine 12DD:2C0 SlowHomeAndBob12DD
; @run 71:C2C0
; WHAT IT DOES: Steps the frame list at $C351 and moves at angle OBJ_WORK_D with speed OBJ_WORK_E-F, slowing by $20
; a frame down to $0100, where it sets hit box 2; turns the angle toward the player by 1, moves along Y by $0100
; scaled by the cosine of OBJ_WORK_G and adds 4 to it; unless slot $10 is kind $2C in a state other than 6, becomes
; kind $9C in state 0 (Stage 0C's overlay).
; HOW: StepObjectFrames, SetVelocityFromAngle, ApplyVelocity; a 16-bit subtract; AngleToPlayer, TurnAngleToward;
; ScaleByCosine's product at $14-$15 as the Y speed, ApplyVelocityY; compares of slot $10's kind and state.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
SlowHomeAndBob12DD:
    lda #$51
    sta z:zTemp10
    lda #$C3
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_WORK_F,x
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_E,x
    cmp #$02
    bcs SlowHomeAndBob12DD_at0
    lda a:OBJ_WORK_F,x
    bne SlowHomeAndBob12DD_at0
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    bra SlowHomeAndBob12DD_at1
SlowHomeAndBob12DD_at0:
    lda a:OBJ_WORK_F,x
    sec
    sbc #$20
    sta a:OBJ_WORK_F,x
    lda a:OBJ_WORK_E,x
    sbc #$00
    sta a:OBJ_WORK_E,x
SlowHomeAndBob12DD_at1:
    jsr VecAngleToPlayer
    sta z:zTemp02
    lda #$01
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    sta a:OBJ_WORK_D,x
    lda #$00
    sta z:zTemp00
    lda #$01
    sta z:zTemp01
    lda a:OBJ_WORK_G,x
    jsr VecScaleByCosine
    lda z:zPlaneRowsLeft
    sta a:OBJ_VY_HI,x
    lda z:SpriteFlipMask
    sta a:OBJ_VY_LO,x
    jsr VecApplyVelocityY
    lda a:OBJ_WORK_G,x
    clc
    adc #$04
    sta a:OBJ_WORK_G,x
    lda a:OBJ_KIND+16
    cmp #$2C
    bne SlowHomeAndBob12DD_at2
    lda a:OBJ_STATE+16
    cmp #$06
    bne SlowHomeAndBob12DD_at3
SlowHomeAndBob12DD_at2:
    lda #$9C
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
SlowHomeAndBob12DD_at3:
    rts

; @routine 12DD:45A WalkFaceNearToState3_12DD
; @run 71:C45A
; WHAT IT DOES: Walks by the state's list (WalkByStateList12DD) with OBJ_WORK_E its facing; when OBJ_WORK_D's low
; two bits are 0 faces the player and goes to state 3 with the player less than $60 across; otherwise runs
; RestThenState4_12DD (Stage 0C's overlay).
; HOW: The call; SideOfPlayer's bit 0; DistanceXToPlayer; a store or the JMP.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
WalkFaceNearToState3_12DD:
    jsr WalkByStateList12DD
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_WORK_E,x
    lda a:OBJ_WORK_D,x
    and #$03
    bne WalkFaceNearToState3_12DD_at0
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    jsr VecDistanceXToPlayer
    cmp #$60
    bcc WalkFaceNearToState3_12DD_at1
WalkFaceNearToState3_12DD_at0:
    jmp RestThenState4_12DD
WalkFaceNearToState3_12DD_at1:
    lda #$03
    sta a:OBJ_STATE,x
    rts

; @routine 12DD:5CE AnimateToStep3Spawn12DD
; @run 71:C5CE
; WHAT IT DOES: Steps the frame list at $C5F4: when the frame changes to animation step 3 runs
; StartThreeKind34_12DD; at the list's end clears zRasterEffect and zRasterArg and goes to state 2, substate 0
; (Stage 0C's overlay).
; HOW: StepObjectFrames' Z and C; a compare of OBJ_ANIM_STEP; the JMP; STZs and stores.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
AnimateToStep3Spawn12DD:
    lda #$F4
    sta z:zTemp10
    lda #$C5
    sta z:zTemp11
    jsr VecStepObjectFrames
    beq AnimateToStep3Spawn12DD_at0
    bcc AnimateToStep3Spawn12DD_at1
    lda a:OBJ_ANIM_STEP,x
    cmp #$03
    bne AnimateToStep3Spawn12DD_at1
    jmp StartThreeKind34_12DD
AnimateToStep3Spawn12DD_at0:
    stz z:zRasterEffect
    stz z:zRasterArg
    lda #$02
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
AnimateToStep3Spawn12DD_at1:
    rts

; @routine 12DD:5FD StartThreeKind34_12DD
; @run 71:C5FD
; WHAT IT DOES: Starts kind $34 objects at this place in slots $48 to $4A, with OBJ_START_ARG 0 to 2 and OBJ_WORK_D
; this object's facing (Stage 0C's overlay).
; HOW: A loop over Y of ClearObjectInY and StartObjectAtPlace, the count in zTemp00.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartThreeKind34_12DD:
    ldy #$48
    stz z:zTemp00
StartThreeKind34_12DD_at0:
    jsr VecClearObjectInY
    lda #$34
    jsr VecStartObjectAtPlace
    lda z:zTemp00
    sta a:OBJ_START_ARG,y
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_WORK_D,y
    inc z:zTemp00
    iny
    cpy #$4B
    bcc StartThreeKind34_12DD_at0
    rts

; @routine 12DD:61C AnimateToStep4Spawn12DD
; @run 71:C61C
; WHAT IT DOES: Steps the frame list at $C63E: when the frame changes to animation step 4 runs
; StartSixteenKind35_12DD; at the list's end goes to state 2, substate 0 (Stage 0C's overlay).
; HOW: StepObjectFrames' Z and C; a compare of OBJ_ANIM_STEP; the JMP; stores.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
AnimateToStep4Spawn12DD:
    lda #$3E
    sta z:zTemp10
    lda #$C6
    sta z:zTemp11
    jsr VecStepObjectFrames
    beq AnimateToStep4Spawn12DD_at0
    bcc AnimateToStep4Spawn12DD_at1
    lda a:OBJ_ANIM_STEP,x
    cmp #$04
    bne AnimateToStep4Spawn12DD_at1
    jmp StartSixteenKind35_12DD
AnimateToStep4Spawn12DD_at0:
    lda #$02
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
AnimateToStep4Spawn12DD_at1:
    rts

; @routine 12DD:64B StartSixteenKind35_12DD
; @run 71:C64B
; WHAT IT DOES: Starts kind $35 objects at this place in slots $20 to $2F, with OBJ_START_ARG 0 to $0F and
; OBJ_WORK_I slot $10's facing (Stage 0C's overlay).
; HOW: A loop over Y of ClearObjectInY and StartObjectAtPlace, the count in zTemp00.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartSixteenKind35_12DD:
    ldy #$20
    stz z:zTemp00
StartSixteenKind35_12DD_at0:
    jsr VecClearObjectInY
    lda #$35
    jsr VecStartObjectAtPlace
    lda z:zTemp00
    sta a:OBJ_START_ARG,y
    lda a:OBJ_FACING_LEFT+16
    sta a:OBJ_WORK_I,y
    inc z:zTemp00
    iny
    cpy #$30
    bcc StartSixteenKind35_12DD_at0
    rts

; @routine 12DE:313 WalkFaceNearToState3_12DE
; @run 71:CB13
; WHAT IT DOES: Walks (WalkByTable12DE) with OBJ_WORK_E its facing; when OBJ_WORK_D's low two bits are 0 faces the
; player and goes to state 3 with the player less than $48 across; otherwise runs RestThenState4_12DE (Stage 0C's
; overlay).
; HOW: The call; SideOfPlayer's bit 0; DistanceXToPlayer; a store or the JMP.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
WalkFaceNearToState3_12DE:
    jsr WalkByTable12DE
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_WORK_E,x
    lda a:OBJ_WORK_D,x
    and #$03
    bne WalkFaceNearToState3_12DE_at0
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    jsr VecDistanceXToPlayer
    cmp #$48
    bcc WalkFaceNearToState3_12DE_at1
WalkFaceNearToState3_12DE_at0:
    jmp RestThenState4_12DE
WalkFaceNearToState3_12DE_at1:
    lda #$03
    sta a:OBJ_STATE,x
    rts

; @routine 12DE:51A DripLevelYThenState3_12DE
; @run 71:CD1A
; WHAT IT DOES: Runs DripWhileEarly12DE and LevelYWordByWorkD12DE and steps the frame list at $CD3C; at its end
; clears the word at $3EB8 (RasterWaterWanted, LevelYHi) and goes to state 3, substate 0 (Stage 0C's overlay).
; HOW: The calls; StepObjectFrames' Z; STZs and stores.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
DripLevelYThenState3_12DE:
    jsr DripWhileEarly12DE
    jsr LevelYWordByWorkD12DE
    lda #$3C
    sta z:zTemp10
    lda #$CD
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne DripLevelYThenState3_12DE_at0
    stz a:LevelYHi
    stz a:RasterWaterWanted
    lda #$03
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
DripLevelYThenState3_12DE_at0:
    rts

; @routine 12DE:545 LevelYWordByWorkD12DE
; @run 71:CD45
; WHAT IT DOES: Sets the word at $3EB8 (RasterWaterWanted low, LevelYHi high; ScrollYFromLevelWord copies it to the
; scroll) from a table by OBJ_WORK_D's low three bits (Stage 0C's overlay).
; HOW: A doubled index into a word table; two stores.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LevelYWordByWorkD12DEWords = $CD59 ; the word for $3EB8 for each value of OBJ_WORK_D's low three bits: 5, 2, 6, 4, 4, 5, 4, 3 (high bytes 0)
LevelYWordByWorkD12DE:
    lda a:OBJ_WORK_D,x
    and #$07
    asl a
    tay
    lda a:LevelYWordByWorkD12DEWords,y
    sta a:RasterWaterWanted
    lda a:LevelYWordByWorkD12DEWords+1,y
    sta a:LevelYHi
    rts

; @routine 12DF:026 RunTimerThenStep12DF
; @run 71:D026
; WHAT IT DOES: In state 0 loads the object's record; in state 1 counts the state on and sets OBJ_WORK_D to a
; random timer (RandomTimerC0), or to $C0 when zCharacter is 0; in later states runs CountToSound12DF (Stage 0C's
; overlay).
; HOW: A test of OBJ_STATE and DEC A.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RunTimerThenStep12DF:
    lda a:OBJ_STATE,x
    bne RunTimerThenStep12DF_at0
    jmp VecLoadObjectRecord
RunTimerThenStep12DF_at0:
    dec a
    bne CountToSound12DF
    inc a:OBJ_STATE,x
    lda z:zCharacter
    beq TimerFromA_C0

; @routine 12DF:041 CountToSound12DF
; @run 71:D041
; WHAT IT DOES: Unless zField83 is set, counts OBJ_WORK_D down; at 0 starts script $89 in script slot 5, gives
; sound command $4F and takes a new random timer. Then, every frame, starts on list channel 4 the list numbered by
; bits 1 to 3 of ScrollXLo (vector $403C) (Stage 0C's overlay).
; HOW: DEC, StartScriptSlotKind1, SoundCommand, BSR to RandomTimerC0, then LSR and AND of ScrollXLo.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
CountToSound12DF:
    lda z:zField83
    bne CountToSound12DF_at0
    dec a:OBJ_WORK_D,x
    bne CountToSound12DF_at0
    phx
    ldx #$05
    lda #$89
    jsr VecStartScriptSlotKind1
    plx
    lda #$4F
    jsr VecSoundCommand
    bsr RandomTimerC0
CountToSound12DF_at0:
    lda a:ScrollXLo
    lsr a
    and #$07
    phx
    ldx #$04
    jsr VecStartListChannelKind3
    plx
    rts

; @routine 12DF:068 SetRasterByScroll12DF
; @run 71:D068
; WHAT IT DOES: zRasterEffect takes $1D while ScrollXHiScreen is 1 and ScrollXLo is $48 to $DF, otherwise 0 (Stage
; 0C's overlay).
; HOW: Compares and a store.
; WAITS: no.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
SetRasterByScroll12DF:
    lda a:ScrollXHiScreen
    cmp #$01
    bne SetRasterByScroll12DF_at0
    lda a:ScrollXLo
    cmp #$E0
    bcs SetRasterByScroll12DF_at0
    lda a:ScrollXLo
    cmp #$48
    bcc SetRasterByScroll12DF_at0
    lda #$1D
    sta z:zRasterEffect
    rts
SetRasterByScroll12DF_at0:
    lda #$00
    sta z:zRasterEffect
    rts

; @routine 12DF:087 StartFrameByArgSet6_12DF
; @run 71:D087
; WHAT IT DOES: In state 0 starts the object with OBJ_START_ARG as its frame and sprite set 6 (Stage 0C's overlay).
; HOW: LoadObjectRecord and two stores.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartFrameByArgSet6_12DF:
    lda a:OBJ_STATE,x
    bne StartFrameByArgSet6_12DF_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
StartFrameByArgSet6_12DF_at0:
    rts
