; asm/rondo/system/stage_c_census.s converted for the SA-1: the stage overlay of disc sectors 03CD to 03D0 (the stage's frame by
; sub-mode, the cleared stage's walks, the pause, the display, the opening, the tally, the hit boxes, the tile probe and the
; gate) and the 031D program's tally routines. No read the game makes loads these sectors, so the original's bytes are never in
; memory and no @disc image holds them: the tables are the disc's bytes of the sectors, written out at the end of the file.
; The routines that only drive the video chip are not converted (snes/game/hw/stage_c_census.txt). Conventions:
; snes/game/CONVENTIONS.md, snes/game/player_input.s's head; snes/game/huc.inc, snes/game/slot.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export StageEntryA3CD, StageEntryC3CD, StageEntryD3CD, StageEntryE3CD, StageEntryF3CD, StageSubModeStep3CD
.export StageFrameA0003CD, StageFrameA0093CD, StageFrameA08D3CD, StageFrameA0673CD, DemoStart3CD, DemoStep3CD
.export DemoAdvance3CD, DemoPlay3CD, StageSubModeStart3CD, StageFadeTimer3CD, StagePauseToggle3CD, StageFrameSkip3CD
.export StageSubModePlay3CD, StageSubStepDeath3CD, StageSubStepCleared3CD, StageSubStepFadeOut3CD, StageSubStepFadeOutB3CD, StageSubStepTally3CD
.export StageSubModeDeath3CD, StageDeathPhase3CD, StageDeathRespawn3CD, StageDeathRespawnB3CD, StageDeathFallLeft3CD, StageDeathFallStart3CD
.export StageDeathFallBackLeft3CD, StageDeathFallRight3CD, StageSubModeCleared3CD, StageClearedNextStage3CD, StageWalkSprite3CD, StageClearedWalkOut3CD
.export StageClearedWaitObjects3CD, StageClearedWalk3CD, StageClearedWaitScroll3CD, StageClearedWalkBack3CD, StageClearedWalkOn3CD, StageClearedBossWalk3CD
.export StageBossScrollToDoor3CD, StageBossWaitDoor3CD, StageBossWalkOut3CD, StageNextRouteStage3CD, StageClearedLastWalk3CD, StageClearedFrame3CD
.export StageClearedClearBit3CD, StageClearedWalkOff3CD, StageClearedEnding3CD, StageCenterPlayer3CD, StageDeathByStep3CD, StageDeathLeapStart3CD
.export StageDeathFall3CD, StagePauseCdThenStock3CD, EnterStageState3CD, StageSubModeOpening3CD, StageLoadRowMap3CD, StageRouteSetUpA3CD
.export StageRouteSetUpB3CD, StageResetScroll3CD, StageLoadScreen3CD, StageOverlayFrame3CD, StageLevelStart3CD, DoorHandler3CD
.export DoorHandlerB3CD, StageHudStart3CD, StageHudStep3CD, StageHudSound3CD, StageHealthBarAddress3CD, StageBossBarReset3CD
.export StageBossBar3CD, StageBossBarStep3CD, StageBossBarAddress3CD, StageBossBarFlash3CD, StageBarErase3CD, StagePausedSelect3CD
.export StagePausedFrame3CD, StageOpeningStart3CD, StageOpeningStep3CD, StageOpeningFade3CD, StageOpeningCopyRow3CD, StageFadeRowNext3CD
.export StageFadeRowSelf3CD, StageDrawStock3CD, StageDrawScoreAdd3CD, StageDrawScore3CD, StageDrawNumber3CD, StageUnpackList3CD
.export StageSubModeTally3CD, TallyStart3CD, TallyBoard3CD, TallyDigits3CD, TallyReveal3CD, TallyCell3CD
.export TallyPause3CD, TallyCount3CD, TallyWaitPress3CD, TallyStockBonus3CD, TallyEnd3CD, TallyHealth3CD
.export TallyHearts3CD, TallyDigitCell3CD, StageDrawPiece3CD, StageMapDebug3CD, StageMapDebugPage3CD, StageObjectHits3CD
.export StagePlaceHitBoxes3CD, StageHitTestObject3CD, StageHitTestNone3CD, StageHitHandler3CD, HitKindFacing3CD, HitKindReport3CD
.export HitKindSide3CD, StageProbePoints3CD, StageProbeAgain3CD, ProbeTile3CD, TileSlopeA3CD, TileSlopeB3CD
.export TileSlopeC3CD, TileStepRow3CD, TileStepPair3CD, TileRowDown3CD, TileSlopeD3CD, TileSlopeE3CD
.export TileSlopeF3CD, GateObjectStep3CD, GateStart3CD, GateWaitPlayer3CD, GateWaitStep3CD, GateOpen3CD
.export GateWaitClear3CD, GateClose3CD, StageModeEventsStep3CD, TallyWait3CD, HitKindSpawn3CD, HitKindState3CD
.export TallyStart031F, TallyBoard031F, TallyDigits031F, TallyCell031F, TallyPause031F, TallyHealth031F
.export TallyHearts031F, TallyDigitCell031F, TallyEnd031F, TallyReveal031F, TallyWaitPress031F, TallyStockBonus031F
.export TallyExtraLife031F, TallyWait031F, StageSubModeTally031F, TallyCount031F, StageSubStepNone3CD, StageSubStepNoneA3CD
.export StageSubStepNoneB3CD, StageStockCheck3CD, StageStockTake3CD, StageStockWait3CD, StageWaitThenStepTwo3CD, StageWaitThenStep3CD
.export TallyNext3CD, GateStepNone3CD, TallyNext031F

.segment "CODE"
.a8
.i8

; The demo recorder's buffer the original maps at $A000 (RAM bank $40 above zRamBaseBank, up to $E000).
DemoPadBuffer3CD = $A000

; FILL_ZERO dest, count: count bytes at dest cleared (the HuC6280's TAI from the three zero bytes); A, X, Y and every flag kept.
.macro FILL_ZERO dest, count
    .local loop
    php
    rep #$10
    .i16
    phx
    ldx #.loword((count) - 1)
loop:
    stz dest,x
    dex
    bpl loop
    plx
    plp
    .i8
.endmacro

; FILL_ZERO_LONG dest, count: as FILL_ZERO for a 24-bit dest (SaveBuffer, in bank $42).
.macro FILL_ZERO_LONG dest, count
    .local loop
    php
    rep #$10
    .i16
    phx
    pha
    ldx #.loword((count) - 1)
    lda #$00
loop:
    sta f:dest,x
    dex
    bpl loop
    pla
    plx
    plp
    .i8
.endmacro

; The word fields (OBJ_X and the other doubled arrays) reached with a slot in X (or Y): the index doubled in the other
; register and given back, A, the carry and the other registers kept as each says.
; WLOAD_X array: A := the byte array+2*X; X, Y, C and V kept, N and Z from the byte.
.macro WLOAD_X array
    phy
    php
    txa
    asl a
    tay
    plp
    lda array,y
    YKEEP
.endmacro

; WADC_X array: A := A + the byte array+2*X + C; X and Y kept, N, V, Z and C from the add.
.macro WADC_X array
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    adc array,y
    YKEEP
.endmacro

; WSTA_Y array: the byte array+2*Y := A; A, X, Y and every flag kept.
.macro WSTA_Y array
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
    sta array,x
    XKEEP
.endmacro

; LDA_SAVE_Y: A := SaveBuffer[Y] (bank $42 has no indexed long load by Y); X, Y, C and V kept, N and Z from the byte.
.macro LDA_SAVE_Y
    phx
    tyx
    lda f:SaveBuffer,x
    plx
    ora #$00
.endmacro

; STA_SAVE_Y: SaveBuffer[Y] := A; A, X, Y and every flag kept.
.macro STA_SAVE_Y
    php
    phx
    tyx
    sta f:SaveBuffer,x
    plx
    plp
.endmacro

; @original StageEntryA3CD 6B:8000
; WHAT IT DOES: The overlay's entry at $8000: goes to StageSubModeStep3CD, the stage's frame by sub-mode.
; HOW: One jump, no frame of its own.
; Entry, exit: as StageSubModeStep3CD.
StageEntryA3CD:
    .a8
    .i8
    jmp StageSubModeStep3CD

; @original StageEntryC3CD 6B:8006
; WHAT IT DOES: The overlay's entry at $8006: goes to ProbeTile3CD, the tile probe at $974F.
; HOW: One jump, no frame of its own.
; Entry, exit: as ProbeTile3CD.
StageEntryC3CD:
    .a8
    .i8
    jmp ProbeTile3CD

; @original StageEntryD3CD 6B:8009
; WHAT IT DOES: The overlay's entry at $8009: goes to ClearBitRowsFour3CD at $9097.
; HOW: One jump, no frame of its own.
; Entry, exit: as ClearBitRowsFour3CD.
StageEntryD3CD:
    .a8
    .i8
    JUMP ClearBitRowsFour3CD

; @original StageEntryE3CD 6B:800C
; WHAT IT DOES: The overlay's entry at $800C: goes to StageProbePoints3CD at $968D.
; HOW: One jump, no frame of its own.
; Entry, exit: as StageProbePoints3CD.
StageEntryE3CD:
    .a8
    .i8
    jmp StageProbePoints3CD

; @original StageEntryF3CD 6B:800F
; WHAT IT DOES: The overlay's entry at $800F: goes to StageProbeAgain3CD at $96DB.
; HOW: One jump, no frame of its own.
; Entry, exit: as StageProbeAgain3CD.
StageEntryF3CD:
    .a8
    .i8
    jmp StageProbeAgain3CD

; @original StageSubModeStep3CD 6B:8018
; WHAT IT DOES: The stage's frame: runs the handler of the sub-mode zGameSubMode holds, from the table of seven at
; $801F (0 the start, 1 play, 2 the player's death, 3 the stage cleared, 4 the death, 5 the opening, 6 the tally).
; HOW: The sub-mode doubled indexes the table, whose word is jumped through.
; Entry: nothing. Exit: as the handler leaves them; it is entered with A and X twice the sub-mode, N and Z from it,
; C the sub-mode's bit 7.
StageSubModeStep3CD:
    .a8
    .i8
    lda <zGameSubMode
    asl a
    tax
    jmp (StageSubModeHandlers3CD,x)

; @original StageFrameA0003CD 6B:8038
; WHAT IT DOES: The overlay at $A000's frame at $A000 under banks 5 and 6.
; HOW: MapOverlayBanks5And6; a jump to $A000.
; Entry: nothing. Exit: as $A000 leaves them.
StageFrameA0003CD:
    .a8
    .i8
    CALL MapOverlayBanks5And6
    JUMP RichterVecFrame

; @original StageFrameA0093CD 6B:803E
; WHAT IT DOES: The overlay at $A000's piece at $A009 under banks 5 and 6.
; HOW: MapOverlayBanks5And6; a jump to $A009.
; Entry: nothing. Exit: as $A009 leaves them.
StageFrameA0093CD:
    .a8
    .i8
    CALL MapOverlayBanks5And6
    JUMP RichterVecC3A7

; @original StageFrameA08D3CD 6B:804C
; WHAT IT DOES: The overlay at $A000's piece at $A08D under bank 7.
; HOW: MapOverlayBank7; a jump to $A08D.
; Entry: nothing. Exit: as $A08D leaves them.
StageFrameA08D3CD:
    .a8
    .i8
    CALL MapOverlayBank7
    JUMP CameraStep

; @original StageFrameA0673CD 6B:8052
; WHAT IT DOES: The overlay at $A000's piece at $A067 under bank 7.
; HOW: MapOverlayBank7; a jump to $A067.
; Entry: nothing. Exit: as $A067 leaves them.
StageFrameA0673CD:
    .a8
    .i8
    CALL MapOverlayBank7
    JUMP ClearScrollSpeeds

; @original DemoStart3CD 6B:8058
; WHAT IT DOES: Starts the demo recorder by the pad held at the stage's start: bit 4 records (mode 1, the buffer's
; first byte at $A000 cleared under bank $40 above zRamBaseBank), bit 6 plays back (mode $FF); either way the random
; seed, the wave counter, zModeEvents, zFrameTick and the recorder's bytes are cleared and its pointer set to $A000.
; HOW: Pad bits at $2229; the mode in zWaitTimer; stores. The bank mapping (a TAM of bank $40 above zRamBaseBank at $A000, with its add) is MapDemoBuffer3CD, hardware. The recorder's buffer and pointer keep the original's $A000-$DFFF (see hw/stage_c_census.txt).
; Entry: nothing. Exit: A the pad's bit or $A0, N and Z from it; C and V from the add when recording. X and Y kept.
DemoStart3CD:
    .a8
    .i8
    stz <zWaitTimer
    lda BiosPadState+1
    and #$10
    beq DemoStart3CD_at1
    inc <zWaitTimer
    CALL MapDemoBuffer3CD
    stz DemoPadBuffer3CD
    bra DemoStart3CD_at0
DemoStart3CD_at1:
    lda BiosPadState+1
    and #$40
    beq DemoStart3CD_at2
    dec <zWaitTimer
DemoStart3CD_at0:
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zModeEvents
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    stz <zScriptPtr
    lda #$A0
    sta <zScriptPtrHi
DemoStart3CD_at2:
    rts

; @original DemoStep3CD 6B:8091
; WHAT IT DOES: The demo recorder's frame, under banks $40 and $41: mode 0 does nothing; a negative mode plays back
; (DemoPlay3CD); a positive one records BiosPadState into the buffer (a full record of $FF moves on first).
; HOW: The mode in zWaitTimer; the add and two TAM; reads and writes through the pointer at $7E; DemoAdvance3CD by BSR. The two bank mappings are MapDemoBuffers3CD, hardware.
; Entry: nothing. Exit: as the step that ran left them; mode 0: A 0, N and Z from it.
DemoStep3CD:
    .a8
    .i8
    lda <zWaitTimer
    beq DemoStart3CD_at2
    CALL MapDemoBuffers3CD
    lda <zWaitTimer
    bmi DemoPlay3CD
    lda (<zScriptPtr)
    cmp #$FF
    bne DemoStep3CD_at2
    jsr DemoAdvance3CD
DemoStep3CD_at2:
    lda BiosJoyTrigger+1
    and #$04
    bne DemoStep3CD_at0
    lda (<zScriptPtr)
    beq DemoStep3CD_at1
    ldy #$01
    lda BiosPadState
    cmp (<zScriptPtr),y
    bne DemoStep3CD_at3
    lda (<zScriptPtr)
    inc a
    sta (<zScriptPtr)
    rts
DemoStep3CD_at3:
    jsr DemoAdvance3CD
DemoStep3CD_at1:
    lda #$01
    sta (<zScriptPtr)
    tay
    lda BiosPadState
    sta (<zScriptPtr),y
    rts
DemoStep3CD_at0:
    jsr DemoAdvance3CD
    bra DemoAdvance3CD_at1

; @original DemoAdvance3CD 6B:80D6
; WHAT IT DOES: Moves the demo recorder's pointer to the next record (two bytes); at $E000 the recording ends (mode
; 0); else the new record is cleared.
; HOW: A 16-bit increment of the pointer at $7E; a compare of its page.
; Entry: nothing. Exit, at the end: N and Z from the page's compare, C set. Else: A 0, Y 1, N and Z from Y.
DemoAdvance3CD:
    .a8
    .i8
    inc <zScriptPtr
    inc <zScriptPtr
    bne DemoAdvance3CD_at0
    inc <zScriptPtrHi
    lda <zScriptPtrHi
    cmp #$E0
    bne DemoAdvance3CD_at0
DemoAdvance3CD_at1:
    stz <zWaitTimer
    rts
DemoAdvance3CD_at0:
    lda #$00
    sta (<zScriptPtr)
    ldy #$01
    sta (<zScriptPtr),y
    rts

; @original DemoPlay3CD 6B:80EF
; WHAT IT DOES: The demo's playback: each record's pad is put in BiosPadState for its count of frames, its new
; presses into BiosJoyTrigger; a record with a count of 0 ends the playback, and so does the buffer's end at $E000.
; HOW: The count at $7D, the last pad at $7C; reads through the pointer at $7E; a 16-bit increment.
; Entry: nothing. Exit: as the last instruction that ran left them.
DemoPlay3CD:
    .a8
    .i8
    lda <zDemoPadFrames
    bne DemoPlay3CD_at0
    lda (<zScriptPtr)
    beq DemoAdvance3CD_at1
    sta <zDemoPadFrames
DemoPlay3CD_at0:
    ldy #$01
    lda (<zScriptPtr),y
    sta BiosPadState
    lda <zDemoPadLast
    eor #$FF
    and BiosPadState
    sta BiosJoyTrigger
    lda BiosPadState
    sta <zDemoPadLast
    dec <zDemoPadFrames
    beq DemoPlay3CD_at1
    rts
DemoPlay3CD_at1:
    inc <zScriptPtr
    inc <zScriptPtr
    bne DemoPlay3CD_at2
    inc <zScriptPtrHi
    lda <zScriptPtrHi
    cmp #$E0
    bne DemoPlay3CD_at2
    stz <zWaitTimer
DemoPlay3CD_at2:
    rts

; @original StageSubModeStart3CD 6B:8125
; WHAT IT DOES: Sub-mode 0, the stage's start: as StageSubModeStart152D (the kernel's piece at $4006, the route's
; pieces, the row map, the screen, the overlay at $A000's start, the display, the opening, the level), the pause and
; the fade cleared, sub-mode 1, zField86 zField83; the demo recorder started (DemoStart3CD). zField8E's bit 0 clear
; sends the stage to sub-mode 5 with the count at $3310 one less and PlayerStartPose 1; else $407B runs unless zStage is
; negative.
; HOW: Calls in turn $4006, StageRouteSetUpA3CD, StageRouteSetUpB3CD, StageLoadRowMap3CD, StageResetScroll3CD,
; MapOverlayBanks5And6, $A003, StageHudStart3CD, StageOpeningStart3CD, StageLevelStart3CD and DemoStart3CD.
; Entry: nothing. Exit, sub-mode 5: A 1, N and Z from it. Else: A zStage, N and Z from it, or as $407B leaves them.
StageSubModeStart3CD:
    .a8
    .i8
    CALL VecResetGameState
    jsr StageRouteSetUpA3CD
    jsr StageRouteSetUpB3CD
    jsr StageLoadRowMap3CD
    jsr StageResetScroll3CD
    CALL MapOverlayBanks5And6
    CALL RichterVecStart
    jsr StageHudStart3CD
    jsr StageOpeningStart3CD
    jsr StageLevelStart3CD
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    lda <zField83
    sta <zField86
    jsr DemoStart3CD
    BBR_KEEP 0, <zField8E, StageSubModeStart3CD_at0
    lda <zStage
    bmi StageSubModeStart3CD_at1
    CALL VecCdPlayAgain
StageSubModeStart3CD_at1:
    rts
StageSubModeStart3CD_at0:
    lda #$05
    sta <zGameSubMode
    dec OBJ_WORK_B+16
    lda #$01
    sta PlayerStartPose
    rts

; @original StageFadeTimer3CD 6B:8168
; WHAT IT DOES: The fade's countdown at $9B, as StageFadeTimer152D does it (the same code at this address).
; HOW: Two decrements of $9B; bit tests of zField8E; the sound hook or cd_fade by a tail jump.
; Entry: nothing. Exit: as StageFadeTimer152D.
StageFadeTimer3CD:
    .a8
    .i8
    lda <zFadeCount
    beq StagePauseToggle3CD_at0
    dec <zFadeCount
    beq StageFadeTimer3CD_at0
    dec <zFadeCount
    stz <zFadeActive
    BBS_KEEP 4, <zField8E, StagePauseToggle3CD_at0
    BBS_KEEP 3, <zField8E, StageFadeTimer3CD_at1
    lda #$00
    JUMP BiosCdFade
StageFadeTimer3CD_at1:
    lda <zFadeSound
    JUMP VecSoundCommand
StageFadeTimer3CD_at0:
    lda #$01
    sta <zFadeActive
    lda <zField8E
    and #$18
    bne StagePauseToggle3CD_at0
    lda #$0C
    JUMP BiosCdFade

; @original StagePauseToggle3CD 6B:8192
; WHAT IT DOES: Pauses or unpauses on Run, as StagePauseToggle152D, and not while zDisplayDelay is set.
; HOW: $3C XOR 1; BiosJoyTrigger's bit 3; zDisplayDelay; zPaused's bit 1; zPaused XOR 3.
; Entry: nothing. Exit: A the last value loaded or computed, N and Z from it. X, Y, C and V kept.
StagePauseToggle3CD:
    .a8
    .i8
    lda <zFadeActive
    eor #$01
    beq StagePauseToggle3CD_at0
    lda BiosJoyTrigger
    and #$08
    beq StagePauseToggle3CD_at0
    lda <zDisplayDelay
    bne StagePauseToggle3CD_at0
    BBS_KEEP 1, <zPaused, StagePauseToggle3CD_at0
    lda <zPaused
    eor #$03
    sta <zPaused
StagePauseToggle3CD_at0:
    rts

; @entry StageSubStepNone3CD 6B:81D3
; The RTS that StageSubModePlay3CD calls (the census names it StageSubStepNone152DAt81D3).
StageSubStepNone3CD:
    .a8
    .i8
    rts

; @original StageFrameSkip3CD 6B:81D4
; WHAT IT DOES: Lets its caller run one frame in eight: on the others it drops its caller's return address, so its
; RTS ends the caller too. No code of the overlay calls it.
; HOW: zFrameTick's low three bits; two PLA.
; Entry: nothing. Exit, the eighth frame: A 0, Z set. Else: the frame dropped, A the return address's high byte less
; one, N and Z from it.
StageFrameSkip3CD:
    .a8
    .i8
    lda <zFrameTick
    and #$07
    beq StageFrameSkip3CD_at0
    pla
    pla
    rts
StageFrameSkip3CD_at0:
    rts

; @original StageSubModePlay3CD 6B:81DE
; WHAT IT DOES: Sub-mode 1, the stage in play: the demo recorder, the fade and the pause; paused, the paused frame.
; Else the events step; the stage's timer PlayerSlowTimerLo-3BE9 counted down (at its end the kernel's piece at $4015
; with A 9 and X 7), and while it runs the scroll's steps cleared and, on odd counts, the overlay's frame skipped;
; unless a sub-step is asked for the kernel's piece at $40D8; then for a stage with zField8E's bit 7 the scroll by
; StageCenterPlayer3CD, else the overlay's piece at $A08D (and $A009 on even counts); the overlays' frame, the
; objects' hits and the display; then the sub-step zSubStep held (cleared) from the table at $8250.
; HOW: Calls; TST of the timer's bit 0; the sub-step doubled indexes the table, whose word is jumped through. 16-bit runs (rep #$20 / sep #$20): ScrollStepX, ScrollStepY.
; Entry: nothing. Exit: as the sub-step's handler leaves them; paused: as StagePausedFrame3CD.
StageSubModePlay3CD:
    .a8
    .i8
    jsr StageSubStepNone3CD
    jsr DemoStep3CD
    jsr StageFadeTimer3CD
    jsr StagePauseToggle3CD
    lda <zPaused
    beq StageSubModePlay3CD_at1
    jmp StagePausedFrame3CD
StageSubModePlay3CD_at1:
    jsr StageModeEventsStep3CD
    rep #$20
    .a16
    lda PlayerSlowTimer         ; zero test of the word (Z)
    sep #$20
    .a8
    beq StageSubModePlay3CD_at2
    dec PlayerSlowTimer
    bne StageSubModePlay3CD_at3
    dec PlayerSlowTimer+1
    bne StageSubModePlay3CD_at3
    lda #$09
    ldx #$07
    CALL VecStartScriptSlotKind1
StageSubModePlay3CD_at3:
    rep #$20
    .a16
    stz ScrollStepX
    stz ScrollStepY
    sep #$20
    .a8
    TST_KEEP $01, PlayerSlowTimer
    bne StageSubModePlay3CD_at4
StageSubModePlay3CD_at2:
    jsr StageFrameA0003CD
    lda <zSubStep
    bne StageSubModePlay3CD_at5
    CALL VecPlayerAndCameraFrame
StageSubModePlay3CD_at4:
    lda <zField8E
StageSubModePlay3CD_at0:
    bpl StageSubModePlay3CD_at6
    jsr StageCenterPlayer3CD
    bra StageSubModePlay3CD_at7
StageSubModePlay3CD_at6:
    jsr StageFrameA08D3CD
    TST_KEEP $01, PlayerSlowTimer
    bne StageSubModePlay3CD_at7
    jsr StageFrameA0093CD
StageSubModePlay3CD_at7:
    jsr StageOverlayFrame3CD
    jsr StageObjectHits3CD
    jsr StageHudStep3CD
StageSubModePlay3CD_at5:
    lda <zSubStep
    stz <zSubStep
    asl a
    tax
    jmp (StagePlaySubSteps3CD,x)

; @entry StageSubStepNoneA3CD 6B:825E
; Play sub-step 0: nothing (the first of the table's two RTS bytes).
StageSubStepNoneA3CD:
    .a8
    .i8
    rts

; @entry StageSubStepNoneB3CD 6B:825F
; Play sub-step 1: nothing (the second of the table's two RTS bytes).
StageSubStepNoneB3CD:
    .a8
    .i8
    rts

; @original StageSubStepDeath3CD 6B:8260
; WHAT IT DOES: Sub-step 2, the player died: sub-mode 2 with zField80, zField89 and the fall's step cleared, the
; overlay at $A000's piece at $A067 (StageFrameA0673CD), the forced presses cleared; when TimeSlowMode is set it is
; cleared and the fade starts again from 2.
; HOW: Stores; StageFrameA0673CD; a jump into StageFadeTimer3CD.
; Entry: nothing. Exit: A TimeSlowMode (0), N and Z from it, the rest as $A067 left them; else as StageFadeTimer3CD.
StageSubStepDeath3CD:
    .a8
    .i8
    lda #$02
    sta <zGameSubMode
    stz <zField80
    stz <zField89
    jsr StageFrameA0673CD
    stz PadForcedPress
    stz PadForcedPressB
    stz <zFallStep
    lda TimeSlowMode
    bne StageSubStepDeath3CD_at0
    rts
StageSubStepDeath3CD_at0:
    stz TimeSlowMode
    lda #$02
    sta <zFadeCount
    jmp StageFadeTimer3CD

; @original StageSubStepCleared3CD 6B:8283
; WHAT IT DOES: Sub-step 3, the stage cleared: sub-mode 3 with its step 0 and its table at $84 picked by zField8C
; (none: 2; negative: 4; 3 to 6 or $0F up: 3; else 1, with $2743 set to 1); the overlay at $A000's piece at $A067, the
; forced presses and TimeSlowMode cleared.
; HOW: Tests and compares of zField8C; stores; StageFrameA0673CD.
; Entry: nothing. Exit: as $A067 left them.
StageSubStepCleared3CD:
    .a8
    .i8
    lda <zField8C
    beq StageSubStepCleared3CD_at0
    bmi StageSubStepCleared3CD_at1
    ldx #$01
    stx StageDoorHeld
    cmp #$03
    bcc StageSubStepCleared3CD_at2
    cmp #$07
    bcc StageSubStepCleared3CD_at3
    cmp #$0F
    bcs StageSubStepCleared3CD_at3
StageSubStepCleared3CD_at2:
    lda #$01
    bra StageSubStepCleared3CD_at4
StageSubStepCleared3CD_at3:
    lda #$03
    bra StageSubStepCleared3CD_at4
StageSubStepCleared3CD_at1:
    lda #$04
    bra StageSubStepCleared3CD_at4
StageSubStepCleared3CD_at0:
    lda #$02
StageSubStepCleared3CD_at4:
    sta <zClearKind
    lda #$03
    sta <zGameSubMode
    stz <zField85
    jsr StageFrameA0673CD
    stz PadForcedPress
    stz PadForcedPressB
    stz TimeSlowMode
    rts

; @original StageSubStepFadeOut3CD 6B:82BD
; WHAT IT DOES: Sub-step 4: sub-mode 4 with zField80 and zField89 cleared, then the overlay at $A000's piece at $A067.
; HOW: Stores; a jump to StageFrameA0673CD.
; Entry: nothing. Exit: as $A067 leaves them.
StageSubStepFadeOut3CD:
    .a8
    .i8
    lda #$04
    sta <zGameSubMode
    stz <zField80
    stz <zField89
    jmp StageFrameA0673CD

; @original StageSubStepFadeOutB3CD 6B:82C8
; WHAT IT DOES: Sub-step 5: sub-mode 4 entered at its step 5 (zField80 5, zField89 cleared), then the overlay at
; $A000's piece at $A067.
; HOW: Stores; a jump to StageFrameA0673CD.
; Entry: nothing. Exit: as $A067 leaves them.
StageSubStepFadeOutB3CD:
    .a8
    .i8
    lda #$04
    sta <zGameSubMode
    lda #$05
    sta <zField80
    stz <zField89
    jmp StageFrameA0673CD

; @original StageSubStepTally3CD 6B:82D5
; WHAT IT DOES: Sub-step 6: sub-mode 6 with zField80, zField89 and the fall's step cleared, the overlay at $A000's
; piece at $A067, the forced presses cleared, the player's step at $3358 0 and its count at $3310 $40; when
; TimeSlowMode is set it is cleared and the fade starts again from 2.
; HOW: Stores; StageFrameA0673CD; a jump into StageFadeTimer3CD.
; Entry: nothing. Exit: A TimeSlowMode (0), N and Z from it, the rest as $A067 left them; else as StageFadeTimer3CD.
StageSubStepTally3CD:
    .a8
    .i8
    lda #$06
    sta <zGameSubMode
    stz <zField80
    stz <zField89
    jsr StageFrameA0673CD
    stz PadForcedPress
    stz PadForcedPressB
    stz <zFallStep
    stz OBJ_WORK_C
    lda #$40
    sta OBJ_WORK_B+16
    lda TimeSlowMode
    bne StageSubStepTally3CD_at0
    rts
StageSubStepTally3CD_at0:
    stz TimeSlowMode
    lda #$02
    sta <zFadeCount
    jmp StageFadeTimer3CD

; @original StageSubModeDeath3CD 6B:8300
; WHAT IT DOES: Sub-mode 2, the player's death: sound command $FF, the death's phase; once the phase has put the stage
; back in sub-mode 1, the overlay at $A000's piece at $A015 and the level's start.
; HOW: The sound hook; StageDeathPhase3CD; a compare; MapOverlayBanks5And6, $A015 and a jump to StageLevelStart3CD.
; Entry: nothing. Exit: A zGameSubMode, N, Z and C from its compare with 1; else as StageLevelStart3CD.
StageSubModeDeath3CD:
    .a8
    .i8
    lda #$FF
    CALL VecSoundCommand
    jsr StageDeathPhase3CD
    lda <zGameSubMode
    cmp #$01
    beq StageSubModeDeath3CD_at0
    rts
StageSubModeDeath3CD_at0:
    CALL MapOverlayBanks5And6
    CALL RichterVecCE1D
    jmp StageLevelStart3CD

; @original StageDeathPhase3CD 6B:8318
; WHAT IT DOES: The death's phase by zField87, from the table of four at $831F.
; HOW: zField87 doubled indexes the table, whose word is jumped through.
; Entry: nothing. Exit: as the phase leaves them; it is entered with A and X twice zField87, N and Z from it, C its
; bit 7.
StageDeathPhase3CD:
    .a8
    .i8
    lda <zField87
    asl a
    tax
    jmp (StageDeathPhases3CD,x)

; @original StageDeathRespawn3CD 6B:8327
; WHAT IT DOES: Phase 0 of the death: the screen and the player put back, sub-mode 1; when zField8C is set it is
; cleared and the player's count at $3310 is $18; the step at $3358 from the two at $8346 by the facing bit.
; HOW: StageResetScroll3CD; stores; one table read.
; Entry: nothing. Exit: A the step, X the facing bit, N and Z from A; Y, C and V as StageResetScroll3CD left them.
StageDeathRespawn3CD:
    .a8
    .i8
    jsr StageResetScroll3CD
    lda #$01
    sta <zGameSubMode
    lda <zField8C
    beq StageDeathRespawn3CD_at0
    stz <zField8C
    lda #$18
    sta OBJ_WORK_B+16
StageDeathRespawn3CD_at0:
    lda OBJ_SUBSTATE+24
    and #$01
    tax
    lda StageRespawnSteps3CD,x
    sta OBJ_WORK_C
    rts

; @original StageDeathRespawnB3CD 6B:8348
; WHAT IT DOES: Phase 1 of the death: as phase 0 (the same bytes, the same table at $8346).
; HOW: StageResetScroll3CD; stores; one table read.
; Entry: nothing. Exit: as StageDeathRespawn3CD.
StageDeathRespawnB3CD:
    .a8
    .i8
    jsr StageResetScroll3CD
    lda #$01
    sta <zGameSubMode
    lda <zField8C
    beq StageDeathRespawnB3CD_at0
    stz <zField8C
    lda #$18
    sta OBJ_WORK_B+16
StageDeathRespawnB3CD_at0:
    lda OBJ_SUBSTATE+24
    and #$01
    tax
    lda StageRespawnSteps3CD,x
    sta OBJ_WORK_C
    rts

; @original StageDeathFallLeft3CD 6B:8367
; WHAT IT DOES: Phase 2 of the death, the fall to the left, as StageDeathFallLeft152D (its bytes, here running into
; this build's StageDeathFallStart3CD): step 0 sets the player's Y and runs on into StageDeathFallStart3CD; step 1
; moves the player; step 2 puts it back (StageDeathFallBackLeft3CD).
; HOW: Two decrements of the step's copy in A; the pieces of the overlay at $A000.
; Entry: nothing. Exit: as the step that ran left them.
StageDeathFallLeft3CD:
    .a8
    .i8
    lda <zFallStep
    dec a
    beq StageDeathFallStart3CD_at2
    dec a
    beq StageDeathFallBackLeft3CD
    lda #$40
    sta OBJ_Y_FRAC
    lda #$01
    sta OBJ_Y+32

; @original StageDeathFallStart3CD 6B:8379
; WHAT IT DOES: The fall's first step: the overlay at $A000's pieces at $A018 (with A 0) and $A012, and the fall's step
; at $88 counted.
; HOW: MapOverlayBanks5And6, $A018, $A012; an increment of $88.
; Entry: nothing. Exit: N and Z from the step's increment; A, X, Y, C and V as $A012 left them.
StageDeathFallStart3CD:
    .a8
    .i8
    CALL MapOverlayBanks5And6
    lda #$00
    CALL RichterVecSetAnimation
    CALL RichterVecAnimationSound
    bra StageDeathFallStart3CD_at0
StageDeathFallStart3CD_at2:
    CALL MapOverlayBanks5And6
    CALL RichterVecAnimationTick
    CALL RichterVecAnimationSound
    lda OBJ_SPRITE_ATTR+24
    beq StageDeathFallStart3CD_at1
    lda OBJ_X+17
    cmp #$10
    bcs StageDeathFallStart3CD_at0
StageDeathFallStart3CD_at1:
    ldx #$00
    JUMP RichterVecApplyVelocity
StageDeathFallStart3CD_at0:
    inc <zFallStep
    rts

; @original StageDeathFallBackLeft3CD 6B:83A2
; WHAT IT DOES: The left fall's last step: the screen and the player put back (StageResetScroll3CD), sub-mode 1,
; zField8C cleared, the count at $3310 $20 and the step at $3358 $20.
; HOW: StageResetScroll3CD; stores.
; Entry: nothing. Exit: A $20, N and Z from it; X, Y, C and V as StageResetScroll3CD left them.
StageDeathFallBackLeft3CD:
    .a8
    .i8
    jsr StageResetScroll3CD
    lda #$01
    sta <zGameSubMode
    stz <zField8C
    lda #$20
    sta OBJ_WORK_B+16
    lda #$20
    sta OBJ_WORK_C
    rts

; @original StageDeathFallRight3CD 6B:83B6
; WHAT IT DOES: Phase 3 of the death, the fall to the right: step 0 sets the player's Y ($C0, $FE), calls
; StageDeathFallStart3CD and moves the player as step 1 does; step 1 moves it while it is shown and left of X $F0;
; step 2 puts it back (StageResetScroll3CD, sub-mode 1, zField8C cleared, the count $20, the step $80).
; HOW: Two decrements of the step's copy in A; the pieces of the overlay at $A000.
; Entry: nothing. Exit: as the step that ran left them.
StageDeathFallRight3CD:
    .a8
    .i8
    lda <zFallStep
    dec a
    beq StageDeathFallRight3CD_at0
    dec a
    beq StageDeathFallRight3CD_at1
    lda #$C0
    sta OBJ_Y_FRAC
    lda #$FE
    sta OBJ_Y+32
    jsr StageDeathFallStart3CD
StageDeathFallRight3CD_at0:
    CALL MapOverlayBanks5And6
    CALL RichterVecAnimationTick
    CALL RichterVecAnimationSound
    lda OBJ_SPRITE_ATTR+24
    beq StageDeathFallRight3CD_at2
    lda OBJ_X+17
    cmp #$F0
    bcc StageDeathFallRight3CD_at3
StageDeathFallRight3CD_at2:
    ldx #$00
    JUMP RichterVecApplyVelocity
StageDeathFallRight3CD_at3:
    inc <zFallStep
    rts
StageDeathFallRight3CD_at1:
    jsr StageResetScroll3CD
    lda #$01
    sta <zGameSubMode
    stz <zField8C
    lda #$20
    sta OBJ_WORK_B+16
    lda #$80
    sta OBJ_WORK_C
    rts

; @original StageSubModeCleared3CD 6B:83FB
; WHAT IT DOES: Sub-mode 3, the stage cleared: the events step, then the step of the table $84 picked from the five at
; $8405 (the next stage's start, the walk out, the walk out after the boss, the last walk, the stage's end).
; HOW: StageModeEventsStep152D (its bytes at $81AD); $84 doubled indexes the table, whose word is jumped through.
; Entry: nothing. Exit: as the step leaves them; it is entered with A and X twice $84, N and Z from it, C its bit 7.
StageSubModeCleared3CD:
    .a8
    .i8
    jsr StageModeEventsStep3CD
    lda <zClearKind
    asl a
    tax
    jmp (StageClearedTables3CD,x)

; @original StageClearedNextStage3CD 6B:840F
; WHAT IT DOES: The cleared stage's first table: the next stage set up as the start does (the kernel's piece at $4009,
; the route's pieces, the row map, the screen, the display, zField8A 2, the overlay at $A000's start, the level) and
; put in play, sub-mode 1, unpaused, zField86 zField83.
; HOW: Calls in turn $4009, StageRouteSetUpA3CD, StageRouteSetUpB3CD, StageLoadRowMap3CD, StageResetScroll3CD,
; StageHudStart3CD, MapOverlayBanks5And6, $A003 and StageLevelStart3CD.
; Entry: nothing. Exit: A zField83, N and Z from it; X, Y, C and V as StageLevelStart3CD left them.
StageClearedNextStage3CD:
    .a8
    .i8
    CALL VecClearScreenState
    jsr StageRouteSetUpA3CD
    jsr StageRouteSetUpB3CD
    jsr StageLoadRowMap3CD
    jsr StageResetScroll3CD
    jsr StageHudStart3CD
    lda #$02
    sta <zField8A
    CALL MapOverlayBanks5And6
    CALL RichterVecStart
    jsr StageLevelStart3CD
    stz <zPaused
    lda #$01
    sta <zGameSubMode
    lda <zField83
    sta <zField86
    rts

; @original StageWalkSprite3CD 6B:8445
; WHAT IT DOES: The walking player's sprite at $2A58 by the character (the two at $8453), then the overlay at $A000's
; piece at $A012.
; HOW: MapOverlayBanks5And6; a table read; a jump to $A012.
; Entry: nothing. Exit: as $A012 leaves them.
StageWalkSprite3CD:
    .a8
    .i8
    CALL MapOverlayBanks5And6
    ldx <zCharacter
    lda StageWalkSprites3CD,x
    sta OBJ_SPRITE_SET+72
    JUMP RichterVecAnimationSound

; @original StageClearedWalkOut3CD 6B:8455
; WHAT IT DOES: The cleared stage's second table: the kernel's piece at $4096 under bank 7, then its step at $85 from
; the five at $8462 (the wait for the objects, the walk, the scroll's wait, the walk back, the walk on).
; HOW: MapOverlayBank7; $4096; $85 doubled indexes the table, whose word is jumped through.
; Entry: nothing. Exit: as the step leaves them.
StageClearedWalkOut3CD:
    .a8
    .i8
    CALL MapOverlayBank7
    CALL VecStreamScrollStep
    lda <zField85
    asl a
    tax
    jmp (StageClearedWalkOutSteps3CD,x)

; @original StageClearedWaitObjects3CD 6B:846C
; WHAT IT DOES: A step of the cleared stage: the walking sprite, the overlay at $A000's pieces at $A009 and $A08D and
; the overlays' frame; once no object slot from $40 down to 1 holds a state from 1 to $7F at $27D0, $2743 cleared and
; the step counted.
; HOW: StageWalkSprite3CD, StageFrameA0093CD, StageFrameA08D3CD, StageOverlayFrame3CD; a loop down X.
; Entry: nothing. Exit, an object busy: A its state, X its slot, N and Z from A. Else: X 0, N and Z from the step's
; increment.
StageClearedWaitObjects3CD:
    .a8
    .i8
    jsr StageWalkSprite3CD
    jsr StageFrameA0093CD
    jsr StageFrameA08D3CD
    jsr StageOverlayFrame3CD
    ldx #$40
StageClearedWaitObjects3CD_at1:
    lda OBJ_STATE+40,x
    bmi StageClearedWaitObjects3CD_at0
    bne StageClearedWaitScroll3CD_at0
StageClearedWaitObjects3CD_at0:
    dex
    bne StageClearedWaitObjects3CD_at1
    stz StageDoorHeld
    inc <zField85
    rts

; @original StageClearedWalk3CD 6B:848A
; WHAT IT DOES: A step of the cleared stage: the player walks the scroll ($3E86 the step from $8439 by the side, $3E7E
; and $3E00 cleared, its X moved by $843B); at the side's end ($843D) the overlay's piece at $A067 runs, $3E86 is
; cleared and the step counted.
; HOW: The side from zField8C; table reads, an add; StageFrameA08D3CD, StageOverlayFrame3CD; a compare. 16-bit runs (rep #$20 / sep #$20): ScrollStepX.
; Entry: nothing. Exit, short of the end: A the X, N, Z and C from the compare, Y the side. At the end: N and Z from
; the step's increment, the rest as $A067 left them.
StageClearedWalk3CD:
    .a8
    .i8
    lda <zField8C
    dec a
    and #$01
    tay
    lda StageWalkScrollSteps3CD,y
    xba
    lda #$00                    ; A the step byte as the high byte, the low byte 0
    rep #$20
    .a16
    sta ScrollStepX
    sep #$20
    .a8
    stz ScrollXFrac
    lda OBJ_X+17
    clc
    adc StageWalkXSteps3CD,y
    sta OBJ_X+17
    jsr StageFrameA08D3CD
    jsr StageOverlayFrame3CD
    lda <zField8C
    dec a
    and #$01
    tay
    lda OBJ_X+17
    cmp StageWalkXEnds3CD,y
    beq StageClearedWalk3CD_at0
    rts
StageClearedWalk3CD_at0:
    jsr StageFrameA0673CD
    stz ScrollStepX+1
    inc <zField85
    rts

; @original StageClearedWaitScroll3CD 6B:84C4
; WHAT IT DOES: A step of the cleared stage: the overlays' frame; once zField8C is negative the step is counted.
; HOW: StageOverlayFrame3CD; a test; an increment.
; Entry: nothing. Exit: A zField8C, N and Z from it or from the step's increment.
StageClearedWaitScroll3CD:
    .a8
    .i8
    jsr StageOverlayFrame3CD
    lda <zField8C
    bpl StageClearedWaitScroll3CD_at0
    inc <zField85
StageClearedWaitScroll3CD_at0:
    rts

; @original StageClearedWalkBack3CD 6B:84CE
; WHAT IT DOES: A step of the cleared stage: the player walks back (count $E0, step from $8441 by the side, the
; overlay at $A000's frame, its X moved back by $843B); at the side's mark ($843F) zField8C loses bit 7, the player
; stops, zField8A is 2, the overlay's piece at $A003 and the walking sprite run and the step is counted.
; HOW: The side from zField8C; table reads; StageFrameA0003CD; a subtract and a compare; stores; $A003,
; StageWalkSprite3CD.
; Entry: nothing. Exit, short of the mark: A the X, N, Z and C from the compare, V from the subtract, Y the side. At
; the mark: N and Z from the step's increment.
StageClearedWalkBack3CD:
    .a8
    .i8
    lda #$E0
    sta OBJ_WORK_B+16
    lda <zField8C
    dec a
    and #$01
    tay
    lda StageWalkBackSteps3CD,y
    sta OBJ_WORK_C
    jsr StageFrameA0003CD
    lda <zField8C
    dec a
    and #$01
    tay
    lda OBJ_X+17
    sec
    sbc StageWalkXSteps3CD,y
    sta OBJ_X+17
    cmp StageWalkBackMarks3CD,y
    beq StageClearedWalkBack3CD_at0
    rts
StageClearedWalkBack3CD_at0:
    lda <zField8C
    and #$7F
    sta <zField8C
    stz OBJ_WORK_B+16
    stz OBJ_WORK_C
    lda #$02
    sta <zField8A
    CALL RichterVecStart
    jsr StageWalkSprite3CD
    inc <zField85
    rts

; @original StageClearedWalkOn3CD 6B:8511
; WHAT IT DOES: The cleared stage's last step: the player walks on with the scroll until ScrollXLo is 0; then the next
; stage: below zField8C 7 the route's next stage from the table at $9D60 (zField82 counted, into zField83 and
; zField86), else zField83 counted with zField8E's bit 4 set and sound $FF; zField8E's bit 1 set; the route's pieces
; below 7, the row map, the scroll's bytes at $3E00 (48) and $3E66 (136) cleared, the screen loaded (with zField8E
; kept, and again under bank 7 after $A74E for camera mode $0D); bit 1 cleared; the level started unless zField8C is 7
; or 8; zField8C and the pause cleared, sub-mode 1.
; HOW: As StageClearedWalk3CD for the walk; calls, TAI, bit changes. 16-bit runs (rep #$20 / sep #$20): ScrollStepX.
; Entry: nothing. Exit, walking: A ScrollXLo, N and Z from it. Else: A 1, N and Z from it.
StageClearedWalkOn3CD:
    .a8
    .i8
    lda <zField8C
    dec a
    and #$01
    tay
    lda StageWalkScrollSteps3CD,y
    xba
    lda #$00                    ; A the step byte as the high byte, the low byte 0
    rep #$20
    .a16
    sta ScrollStepX
    sep #$20
    .a8
    lda OBJ_X+17
    clc
    adc StageWalkXSteps3CD,y
    sta OBJ_X+17
    jsr StageFrameA08D3CD
    jsr StageOverlayFrame3CD
    lda ScrollX
    beq StageClearedWalkOn3CD_at0
    rts
StageClearedWalkOn3CD_at0:
    lda <zField8C
    cmp #$07
    bcs StageClearedWalkOn3CD_at1
    inc <zField82
    lda <zField82
    tay
    lda StageRouteStages3CD,y
    sta <zField83
    sta <zField86
    bra StageClearedWalkOn3CD_at2
StageClearedWalkOn3CD_at1:
    inc <zField83
    SMB_KEEP 4, <zField8E
    lda #$FF
    CALL VecSoundCommand
StageClearedWalkOn3CD_at2:
    SMB_KEEP 1, <zField8E
    lda <zField8C
    cmp #$07
    bcs StageClearedWalkOn3CD_at3
    jsr StageRouteSetUpA3CD
    jsr StageRouteSetUpB3CD
StageClearedWalkOn3CD_at3:
    jsr StageLoadRowMap3CD
    FILL_ZERO ScrollXFrac, $0030
    FILL_ZERO ScrollColumnBlocks, $0088
    lda <zField8E
    pha
    jsr StageLoadScreen3CD
    pla
    sta <zField8E
    lda CameraMode
    cmp #$0D
    bne StageClearedWalkOn3CD_at4
    CALL MapOverlayBank7
    CALL StageOverlayWindow_74E
    jsr StageLoadScreen3CD
StageClearedWalkOn3CD_at4:
    RMB_KEEP 1, <zField8E
    lda <zField8C
    cmp #$09
    bcs StageClearedWalkOn3CD_at6
    cmp #$07
    bcs StageClearedWalkOn3CD_at5
StageClearedWalkOn3CD_at6:
    jsr StageLevelStart3CD
StageClearedWalkOn3CD_at5:
    stz <zField8C
    stz <zPaused
    lda #$01
    sta <zGameSubMode
    rts

; @original StageClearedBossWalk3CD 6B:85A3
; WHAT IT DOES: The cleared stage's third table, after a boss: the fade's countdown, then its step at $85 from the
; three at $85AD (the scroll to the boss's door, the wait for the door, the walk out).
; HOW: StageFadeTimer3CD; $85 doubled indexes the table, whose word is jumped through.
; Entry: nothing. Exit: as the step leaves them.
StageClearedBossWalk3CD:
    .a8
    .i8
    jsr StageFadeTimer3CD
    lda <zField85
    asl a
    tax
    jmp (StageBossWalkSteps3CD,x)

; @original StageBossScrollToDoor3CD 6B:85B3
; WHAT IT DOES: A step after the boss: the walking sprite and the overlay at $A000's piece at $A009, the scroll stepped
; by 1 with the player's X one less, the overlays' frame; once ScrollXHi is 4 the overlay's piece at $A067 runs, the
; scroll's steps are cleared, sound $58 is sent and the step counted.
; HOW: StageWalkSprite3CD, StageFrameA0093CD; stores and a decrement; StageFrameA08D3CD, StageOverlayFrame3CD; a 16-bit runs (rep #$20 / sep #$20): ScrollStepX.
; compare; StageFrameA0673CD, the sound hook.
; Entry: nothing. Exit, short of 4: A ScrollXHi, N, Z and C from the compare. Else: N and Z from the step's increment.
StageBossScrollToDoor3CD:
    .a8
    .i8
    jsr StageWalkSprite3CD
    jsr StageFrameA0093CD
    rep #$20
    .a16
    lda #$0100
    sta ScrollStepX
    sep #$20
    .a8
    dec OBJ_X+17
    jsr StageFrameA08D3CD
    jsr StageOverlayFrame3CD
    lda ScrollX+1
    cmp #$04
    beq StageBossScrollToDoor3CD_at0
    rts
StageBossScrollToDoor3CD_at0:
    jsr StageFrameA0673CD
    stz ScrollStepX+1
    stz ScrollStepX+4
    lda #$58
    CALL VecSoundCommand
    inc <zField85
    rts

; @original StageBossWaitDoor3CD 6B:85E3
; WHAT IT DOES: A step after the boss: the overlay at $A000's piece at $A009 and the overlays' frame; once the door's
; byte at $283A is 4 and its animation step at $340A is 0, the player's step at $3358 is $20 and the step counted.
; HOW: StageFrameA0093CD, StageOverlayFrame3CD; two tests; a store and an increment.
; Entry: nothing. Exit: A the last byte tested, N and Z from its test, or $20 with N and Z from the increment.
StageBossWaitDoor3CD:
    .a8
    .i8
    jsr StageFrameA0093CD
    jsr StageOverlayFrame3CD
    lda OBJ_SUBSTATE+58
    cmp #$04
    bne StageBossWaitDoor3CD_at0
    lda OBJ_ANIM_STEP+2
    bne StageBossWaitDoor3CD_at0
    lda #$20
    sta OBJ_WORK_C
    inc <zField85
StageBossWaitDoor3CD_at0:
    rts

; @original StageBossWalkOut3CD 6B:85FD
; WHAT IT DOES: The last step after the boss: the player walks out (count $B8) with the overlay at $A000's frame, the
; kernel's piece at $40D8 and the piece at $A009; at X $F0 the route's next stage (StageNextRouteStage3CD).
; HOW: StageFrameA0003CD, $40D8, $A009, StageFrameA08D3CD, StageOverlayFrame3CD; a compare; a branch to
; StageNextRouteStage3CD.
; Entry: nothing. Exit, short of $F0: A the X, N, Z and C from the compare. Else: as StageNextRouteStage3CD.
StageBossWalkOut3CD:
    .a8
    .i8
    lda #$B8
    sta OBJ_WORK_B+16
    jsr StageFrameA0003CD
    CALL VecPlayerAndCameraFrame
    CALL RichterVecC3A7
    jsr StageFrameA08D3CD
    jsr StageOverlayFrame3CD
    lda OBJ_X+17
    cmp #$F0
    beq StageNextRouteStage3CD
    rts

; @original StageNextRouteStage3CD 6B:8619
; WHAT IT DOES: The route's next stage: zDisplayDelay 2, the player stopped, $2743 cleared, zField82 counted and the
; stage from the table at $9D60 into zField83, $84 and the byte at $2A58 cleared.
; HOW: Stores; an increment; a table read.
; Entry: nothing. Exit: A 0 (CLA keeps the flags), N and Z from the table's load, Y zField82.
StageNextRouteStage3CD:
    .a8
    .i8
    lda #$02
    sta <zDisplayDelay
    stz OBJ_WORK_B+16
    stz StageDoorHeld
    stz OBJ_WORK_C
    inc <zField82
    lda <zField82
    tay
    lda StageRouteStages3CD,y
    sta <zField83
    CLA_KEEP
    sta <zClearKind
    stz OBJ_SPRITE_SET+72
    rts

; @original StageClearedLastWalk3CD 6B:8637
; WHAT IT DOES: The cleared stage's fourth table: the kernel's piece at $4096 under bank 7, then its step at $85 from
; the five at $8644 (the wait for the objects, a frame, the scroll's wait, zField8C's bit 7 cleared, the walk off).
; HOW: MapOverlayBank7; $4096; $85 doubled indexes the table, whose word is jumped through.
; Entry: nothing. Exit: as the step leaves them.
StageClearedLastWalk3CD:
    .a8
    .i8
    CALL MapOverlayBank7
    CALL VecStreamScrollStep
    lda <zField85
    asl a
    tax
    jmp (StageLastWalkSteps3CD,x)

; @original StageClearedFrame3CD 6B:864E
; WHAT IT DOES: A step of the last walk: the overlays' frame and the step counted.
; HOW: StageOverlayFrame3CD; an increment.
; Entry: nothing. Exit: N and Z from the increment; the rest as StageOverlayFrame3CD left them.
StageClearedFrame3CD:
    .a8
    .i8
    jsr StageOverlayFrame3CD
    inc <zField85
    rts

; @original StageClearedClearBit3CD 6B:8654
; WHAT IT DOES: A step of the last walk: the overlays' frame, zField8C's bit 7 cleared and the step counted.
; HOW: StageOverlayFrame3CD; a mask; an increment.
; Entry: nothing. Exit: A zField8C, N and Z from the step's increment.
StageClearedClearBit3CD:
    .a8
    .i8
    jsr StageOverlayFrame3CD
    lda <zField8C
    and #$7F
    sta <zField8C
    inc <zField85
    rts

; @original StageClearedWalkOff3CD 6B:8660
; WHAT IT DOES: The last walk off the screen: the overlays' frame; the player's step and count from $8441 by the side,
; the overlay at $A000's frame, its X moved by $8439 (its page at $2B30 too when it wraps); at the side's mark ($8443):
; below zField8C $0F zModeDone is counted; from $0F up the stage goes on to the room zField8C less one over 16 and the
; entry 2 or 3 by the side, through StageSubStepDeath3CD.
; HOW: StageOverlayFrame3CD; table reads; StageFrameA0003CD; adds and a compare; shifts; a jump to
; StageSubStepDeath3CD.
; Entry: nothing. Exit: as the last instruction or piece that ran left them.
StageClearedWalkOff3CD:
    .a8
    .i8
    jsr StageOverlayFrame3CD
    lda <zField8C
    dec a
    and #$01
    tay
    lda StageWalkBackSteps3CD,y
    sta OBJ_WORK_C
    sta OBJ_WORK_B+16
    jsr StageFrameA0003CD
    lda <zField8C
    dec a
    and #$01
    tay
    lda StageWalkScrollSteps3CD,y
    clc
    adc OBJ_X+17
    sta OBJ_X+17
    bne StageClearedWalkOff3CD_at0
    lda StageWalkScrollSteps3CD,y
    clc
    adc OBJ_SPRITE_ATTR+24
    sta OBJ_SPRITE_ATTR+24
StageClearedWalkOff3CD_at0:
    lda <zField8C
    dec a
    and #$01
    tay
    lda OBJ_X+17
    cmp StageWalkOffMarks3CD,y
    bne StageClearedWalkOff3CD_at1
    lda <zField8C
    cmp #$0F
    bcs StageClearedWalkOff3CD_at2
    inc <zModeDone
StageClearedWalkOff3CD_at1:
    rts
StageClearedWalkOff3CD_at2:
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
    jmp StageSubStepDeath3CD

; @original StageClearedEnding3CD 6B:86BB
; WHAT IT DOES: The cleared stage's fifth table: sound $FF and the overlay at $A000's piece at $A015; zField8C keeps
; only its low seven bits; when they are 0 the route goes on (StageNextRouteStage3CD), else zModeDone is counted.
; HOW: The sound hook; MapOverlayBanks5And6, $A015; a mask; a jump to StageNextRouteStage3CD.
; Entry: nothing. Exit: as StageNextRouteStage3CD, or A zField8C's bits, N and Z from zModeDone's increment.
StageClearedEnding3CD:
    .a8
    .i8
    lda #$FF
    CALL VecSoundCommand
    CALL MapOverlayBanks5And6
    CALL RichterVecCE1D
    lda <zField8C
    and #$7F
    bne StageClearedEnding3CD_at0
    stz <zField8C
    jmp StageNextRouteStage3CD
StageClearedEnding3CD_at0:
    sta <zField8C
    inc <zModeDone
    rts

; @original StageCenterPlayer3CD 6B:86D6
; WHAT IT DOES: The play frame's scroll while zField8E's bit 7 is set: the player's count at $3310 $80 and its step
; cleared, the overlay at $A000's piece at $A009. Unless the byte at $2860 is set or the player's state at $2818 is 2
; or more, PlayerStartPose is 1 and the player is walked to the screen's middle ($80) by 4 a frame with the scroll
; moving the other way and the overlay's piece at $A08D; there the centring ends.
; HOW: Tests; StageFrameA0093CD; adds, masks and compares; StageFrameA08D3CD; stores and a bit cleared. 16-bit runs (rep #$20 / sep #$20): ScrollStepX.
; Entry: nothing. Exit: as the last instruction or piece that ran left them.
StageCenterPlayer3CD:
    .a8
    .i8
    lda OBJ_SUBSTATE+96
    bne StageCenterPlayer3CD_at0
    lda OBJ_SUBSTATE+24
    cmp #$02
    bcc StageCenterPlayer3CD_at1
StageCenterPlayer3CD_at0:
    lda #$80
    sta OBJ_WORK_B+16
    stz OBJ_WORK_C
    jsr StageFrameA0093CD
    rts
StageCenterPlayer3CD_at1:
    lda #$80
    sta OBJ_WORK_B+16
    stz OBJ_WORK_C
    lda #$01
    sta PlayerStartPose
    jsr StageFrameA0093CD
    lda OBJ_X+17
    clc
    adc #$02
    and #$FC
    cmp #$80
    beq StageCenterPlayer3CD_at5
    lda OBJ_X+17
    bmi StageCenterPlayer3CD_at2
    rep #$20
    .a16
    lda #$FC00
    sta ScrollStepX
    sep #$20
    .a8
    lda OBJ_X+17
    clc
    adc #$04
    sta OBJ_X+17
    bra StageCenterPlayer3CD_at3
StageCenterPlayer3CD_at2:
    rep #$20
    .a16
    lda #$0400
    sta ScrollStepX
    sep #$20
    .a8
    lda OBJ_X+17
    clc
    adc #$FC
    sta OBJ_X+17
StageCenterPlayer3CD_at3:
    jsr StageFrameA08D3CD
    lda OBJ_X+17
    clc
    adc #$02
    and #$F8
    cmp #$80
    bne StageCenterPlayer3CD_at4
StageCenterPlayer3CD_at5:
    RMB_KEEP 7, <zField8E
    stz OBJ_WORK_B+16
    stz PlayerStartPose
StageCenterPlayer3CD_at4:
    rts

; @original StageDeathByStep3CD 6B:874B
; WHAT IT DOES: Sub-mode 4, the death: the events step and the display; unless the death is at its step 3, the
; overlay's piece at $A08D for the raster effects $0C and $0D, the overlays' frame on every fourth frame, and
; TimeSlowMode cleared; then the step at zField80 from the seven at $8779, under banks 5 and 6.
; HOW: StageModeEventsStep152D, StageHudStep3CD; compares; StageFrameA08D3CD; TST of zFrameTick;
; StageOverlayFrame3CD; MapOverlayBanks5And6; zField80 doubled indexes the table, whose word is jumped through.
; Entry: nothing. Exit: as the step leaves them.
StageDeathByStep3CD:
    .a8
    .i8
    jsr StageModeEventsStep3CD
    jsr StageHudStep3CD
    lda <zField80
    cmp #$03
    beq StageDeathByStep3CD_at3
    lda <zRasterEffect
    cmp #$0C
    beq StageDeathByStep3CD_at0
    cmp #$0D
    bne StageDeathByStep3CD_at1
StageDeathByStep3CD_at0:
    jsr StageFrameA08D3CD
StageDeathByStep3CD_at1:
    TST_KEEP $03, <zFrameTick
    bne StageDeathByStep3CD_at2
    jsr StageOverlayFrame3CD
StageDeathByStep3CD_at2:
    stz TimeSlowMode
StageDeathByStep3CD_at3:
    CALL MapOverlayBanks5And6
    lda <zField80
    asl a
    tax
    jmp (StageDeathSteps3CD,x)

; @original StageDeathLeapStart3CD 6B:8787
; WHAT IT DOES: The death's first step: the overlay at $A000's pieces at $A00C and $A012, and the step counted.
; HOW: Two calls and an increment of zField80.
; Entry: nothing. Exit: N and Z from the increment; A, X, Y, C and V as $A012 left them.
StageDeathLeapStart3CD:
    .a8
    .i8
    CALL RichterVecC023
    CALL RichterVecAnimationSound
    inc <zField80
    rts

; @original StageDeathFall3CD 6B:8790
; WHAT IT DOES: The death's second step: the overlay at $A000's piece at $A00F, and $A012 again when it changed the byte
; at $2A58; once zField89 is set the step is counted.
; HOW: The byte kept on the stack across $A00F and compared after it; a test; an increment.
; Entry: nothing. Exit: A zField89, N and Z from it or from zField80's increment.
StageDeathFall3CD:
    .a8
    .i8
    lda OBJ_SPRITE_SET+72
    pha
    CALL RichterVecC076
    pla
    cmp OBJ_SPRITE_SET+72
    beq StageDeathFall3CD_at1
    CALL RichterVecAnimationSound
StageDeathFall3CD_at1:
    lda <zField89
    bne StageDeathFall3CD_at0
    rts
StageDeathFall3CD_at0:
    inc <zField80
    rts

; @original StagePauseCdThenStock3CD 6B:87A8
; WHAT IT DOES: The death's third step: the CD paused (cd_pause until it answers 0); with no stock left zModeDone is
; $80 (the game over), else a life is taken from zStock (at $87C0 in StageStockCheck152D's bytes), the wait at
; zWaitTimer3 set to $60 and the step counted.
; HOW: cd_pause in a loop; a test of zStock; a decimal subtract and stores.
; Entry: D clear, as the game keeps it. Exit, no stock: A $80, N and Z from it. Else: A $60, N and Z from zField80's
; increment, C from the subtract; X 0.
StagePauseCdThenStock3CD:
    .a8
    .i8
    CALL BiosCdPause
    tax
    bne StagePauseCdThenStock3CD
    lda <zStock
    bne StageStockTake3CD
    lda #$80
    sta <zModeDone
    rts

; @entry StageStockCheck3CD 6B:87B7
; The death's step with the stock tested: none left goes straight to the wait; else step 2 (the bytes of StageStockCheck152D).
StageStockCheck3CD:
    .a8
    .i8
    lda <zStock
    beq StageStockWait3CD
    lda #$02
    sta <zField80
    rts

; @entry StageStockTake3CD 6B:87C0
; A life taken from zStock in decimal, then the wait (StagePauseCdThenStock3CD branches here with the stock in A).
StageStockTake3CD:
    .a8
    .i8
    sed
    sec
    sbc #$01
    cld
    sta <zStock

; @entry StageStockWait3CD 6B:87C7
; The wait after a death: $60 frames in zWaitTimer3 and the next step.
StageStockWait3CD:
    .a8
    .i8
    lda #$60
    sta <zWaitTimer3
    inc <zField80
    rts

; @entry StageWaitThenStepTwo3CD 6B:87CE
; Counts zWaitTimer3 down; when it runs out, step 2.
StageWaitThenStepTwo3CD:
    .a8
    .i8
    dec <zWaitTimer3
    beq StageWaitThenStepTwo3CD_at0
    rts
StageWaitThenStepTwo3CD_at0:
    lda #$02
    sta <zField80
    rts

; @entry StageWaitThenStep3CD 6B:87D8
; Counts zWaitTimer3 down; when it runs out, the next step.
StageWaitThenStep3CD:
    .a8
    .i8
    dec <zWaitTimer3
    beq StageWaitThenStep3CD_at0
    rts
StageWaitThenStep3CD_at0:
    inc <zField80
    rts

; @original EnterStageState3CD 6B:87E0
; WHAT IT DOES: The death's last step: the stage starts again from sub-mode 0, zField83 back to zField86, zField8A and
; zField8F cleared, zField8E's bit 2 cleared; when zStage is negative the CD is paused first and bit 3 set.
; HOW: Stores and bit changes; cd_pause in a loop.
; Entry: nothing. Exit: A 0, N and Z from it.
EnterStageState3CD:
    .a8
    .i8
    lda <zField86
    sta <zField83
    stz <zField8A
    stz <zField8F
    RMB_KEEP 2, <zField8E
    lda <zStage
    bpl EnterStageState3CD_at0
EnterStageState3CD_at1:
    CALL BiosCdPause
    tax
    bne EnterStageState3CD_at1
    SMB_KEEP 3, <zField8E
EnterStageState3CD_at0:
    lda #$00
    sta <zGameSubMode
    rts

; @original StageSubModeOpening3CD 6B:87FB
; WHAT IT DOES: Sub-mode 5, the stage's opening: the events step, the display, the overlay at $A000's frame and its
; piece at $A08D, the overlays' frame, the opening's step; once zField8E's bit 0 is set TimeSlowMode is cleared,
; sub-mode 1 (the player's count at $3310 1) and PlayerStartPose cleared.
; HOW: StageModeEventsStep152D, StageHudStep3CD, StageFrameA0003CD, StageFrameA08D3CD, StageOverlayFrame3CD,
; StageOpeningStep3CD; a bit test; stores.
; Entry: nothing. Exit: A 1, N and Z from it when the stage goes into play; else as StageOpeningStep3CD left them.
StageSubModeOpening3CD:
    .a8
    .i8
    jsr StageModeEventsStep3CD
    jsr StageHudStep3CD
    jsr StageFrameA0003CD
    jsr StageFrameA08D3CD
    jsr StageOverlayFrame3CD
    jsr StageOpeningStep3CD
    BBR_KEEP 0, <zField8E, StageSubModeOpening3CD_at0
    stz TimeSlowMode
    lda #$01
    sta <zGameSubMode
    sta OBJ_WORK_B+16
    stz PlayerStartPose
StageSubModeOpening3CD_at0:
    rts

; @original StageLoadRowMap3CD 6B:881E
; WHAT IT DOES: Fills the stage's row map at $3A00 as StageLoadRowMap152D does, from the route's list in the table
; at $9D69 by zField82.
; HOW: TAI; the list's address in zTemp00-01; two loops, the run bit rotated into zTemp02. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: nothing. Exit: A $FF, Z set, C set; X the map index reached, Y the list offset after the end. Clobbers
; zTemp00-02.
StageLoadRowMap3CD:
    .a8
    .i8
    FILL_ZERO OBJ_HITBOX_DY+32, $00FF
    lda <zField82
    asl a
    tay
    rep #$20
    .a16
    lda StageRowMapLists3CD,y
    sta <zTemp00
    sep #$20
    .a8
    CLY_KEEP
StageLoadRowMap3CD_at1:
    lda (<zTemp00),y
    tax
    iny
StageLoadRowMap3CD_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne StageLoadRowMap3CD_at0
    rts
StageLoadRowMap3CD_at0:
    asl a
    rol <zTemp02
    lsr a
    sta OBJ_HITBOX_DY+32,x
    inx
    BBS_KEEP 0, <zTemp02, StageLoadRowMap3CD_at1
    bra StageLoadRowMap3CD_at2

; @original StageRouteSetUpA3CD 6B:884D
; WHAT IT DOES: The kernel's pieces at $403F and at $400C (A the route's byte from the table at $9D57 by zField82),
; then the route's list unpacked into SaveBuffer (StageUnpackList3CD).
; HOW: Two calls into the kernel; a jump to StageUnpackList3CD.
; Entry: nothing. Exit: as StageUnpackList3CD.
StageRouteSetUpA3CD:
    .a8
    .i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageRouteListNumbers3CD,x
    CALL VecStartListChannel0Kind2
    jmp StageUnpackList3CD

; @original StageRouteSetUpB3CD 6B:885B
; WHAT IT DOES: The kernel's piece at $4015 with X 7 and A the route's byte from the table at $9D5A by zField82 twice
; plus the character.
; HOW: A shift and an add; a table read; a jump into the kernel.
; Entry: nothing. Exit: as $4015 leaves them.
StageRouteSetUpB3CD:
    .a8
    .i8
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageRouteScriptNumbers3CD,x
    ldx #$07
    JUMP VecStartScriptSlotKind1

; @original StageResetScroll3CD 6B:8878
; WHAT IT DOES: Sets the stage's screen up: the scroll's page and X kept in zBiosAl and zBiosAh, the kernel's piece at
; $4009, the scroll cleared, the byte at $2ED8 cleared and the screen loaded (zField8E kept); the overlay at $A000's
; piece at $A74E under bank 7; for a raster effect the table at $886A marks, the screen is loaded again and $A79D runs;
; then the scroll cleared and it runs on into StageLoadScreen3CD.
; HOW: Stores; $4009; TAI; StageLoadScreen3CD by BSR; MapOverlayBank7, $A74E; a table read by zRasterEffect.
; Entry: nothing. Exit: as StageLoadScreen3CD.
StageResetScroll3CD:
    .a8
    .i8
    lda ScrollX
    xba
    lda ScrollXHiScreen
    rep #$20
    .a16
    sta <zBiosAl                ; zBiosAl-zBiosAh, adjacent: the screen byte low, the scroll's low byte high
    sep #$20
    .a8
    CALL VecClearScreenState
    FILL_ZERO ScrollXFrac, $0030
    FILL_ZERO ScrollColumnBlocks, $0088
    stz OBJ_VY+160
    lda <zField8E
    pha
    jsr StageLoadScreen3CD
    pla
    sta <zField8E
    CALL MapOverlayBank7
    CALL StageOverlayWindow_74E
    ldy <zRasterEffect
    lda EffectSecondSetUp3CD,y
    beq StageResetScroll3CD_at0
    FILL_ZERO ScrollXFrac, $0030
    FILL_ZERO ScrollColumnBlocks, $0088
    lda <zField8E
    pha
    jsr StageLoadScreen3CD
    pla
    sta <zField8E
    CALL StageOverlayWindow_79D
StageResetScroll3CD_at0:
    FILL_ZERO ScrollXFrac, $0030
    FILL_ZERO ScrollColumnBlocks, $0088

; @original StageLoadScreen3CD 6B:88D2
; WHAT IT DOES: Loads the stage's screen from its record (the table at $9D91 by zField83): the scroll's screen pages, X
; and Y, the camera mode, the band's byte at $3E66 and the scroll's limits; unless zField8E's bit 1 keeps the player
; (it is then cleared): a first byte of 0 restores the scroll's page and X kept in zBiosAl and zBiosAh, else it is the
; player's X; then the player's Y at $2C50, the bytes at $2C08 and $2B30 cleared, and for a character other than 0 in
; the states 5 to 8 at $2818 the player's X moved by the table at $899A; then zRasterEffect (zRasterArg cleared) and,
; unless negative, the byte at $2AA0.
; HOW: The record's address in zTemp00-01; a byte at a time through it, each stored where it goes. 16-bit runs (rep #$20 / sep #$20): zTemp00, ScrollX.
; Entry: nothing. Exit: A the record's last byte read, N and Z from it, Y past it. Clobbers zTemp00-01.
StageLoadScreen3CD:
    .a8
    .i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
    .a16
    lda StageScreenRecords3CD,y
    sta <zTemp00
    sep #$20
    .a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, StageLoadScreen3CD_at5
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra StageLoadScreen3CD_at0
StageLoadScreen3CD_at5:
    lda (<zTemp00),y
    bne StageLoadScreen3CD_at1
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    xba
    lda <zBiosAh                ; ScrollX := the screen byte's bit 0 over the BIOS byte, one 16-bit store
    rep #$20
    .a16
    sta ScrollX
    sep #$20
    .a8
    iny
    bra StageLoadScreen3CD_at2
StageLoadScreen3CD_at1:
    iny
    sta OBJ_X+17
StageLoadScreen3CD_at2:
    lda (<zTemp00),y
    iny
    sta OBJ_X_FRAC+48
    stz OBJ_X+128
    stz OBJ_SPRITE_ATTR+24
    lda <zCharacter
    beq StageLoadScreen3CD_at0
    lda OBJ_SUBSTATE+24
    cmp #$05
    bcc StageLoadScreen3CD_at0
    sec
    sbc #$05
    cmp #$04
    bcs StageLoadScreen3CD_at0
    tax
    lda OBJ_X+17
    clc
    adc StageScreenXAdds3CD,x
    sta OBJ_X+17
StageLoadScreen3CD_at0:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi StageLoadScreen3CD_at3
    iny
    sta OBJ_FRAME+56
    bra StageLoadScreen3CD_at4
StageLoadScreen3CD_at3:
    iny
StageLoadScreen3CD_at4:
    rts

; @original StageOverlayFrame3CD 6B:899E
; WHAT IT DOES: The frame of the overlays above: the kernel's piece at $4096 under bank 7, then the piece at $A000
; under banks 8 and 9 above zRamBaseBank.
; HOW: MapOverlayBank7, $4096; the add and two TAM; $A000. The mapping of banks 8 and 9 above zRamBaseBank is MapOverlayBanks8And9, hardware; the piece at $A000 under them is RunObjects (70:A000).
; Entry: nothing. Exit: as $A000 leaves them.
StageOverlayFrame3CD:
    .a8
    .i8
    CALL MapOverlayBank7
    CALL VecStreamScrollStep
    CALL MapOverlayBanks8And9
    JUMP RunObjects

; @original StageLevelStart3CD 6B:89B2
; WHAT IT DOES: Starts the stage's level: the kernel's piece at $4057, then under bank 7 the level's stream and axis
; from the four bytes at $9E21 by zField83, the 32 event flags cleared when the fourth byte is not 0, the kernel's
; piece at $4093 and the overlays' frame.
; HOW: $4057, MapOverlayBank7; table reads; a loop of stores with Y kept on the stack; $4093; StageOverlayFrame3CD.
; Entry: nothing. Exit: as StageOverlayFrame3CD.
StageLevelStart3CD:
    .a8
    .i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageLevelRecords3CD,y
    sta LevelStreamLo
    lda StageLevelRecords3CD+1,y
    sta LevelStreamHi
    lda StageLevelRecords3CD+2,y
    sta LevelAxis
    lda StageLevelRecords3CD+3,y
    beq StageLevelStart3CD_at0
    phy
    CLY_KEEP
StageLevelStart3CD_at1:
    lda #$00
    sta EventFlags,y
    iny
    cpy #$20
    bcc StageLevelStart3CD_at1
    ply
StageLevelStart3CD_at0:
    CALL VecStreamFullWalk
    jsr StageOverlayFrame3CD
    rts

; @original DoorHandler3CD 6B:89E8
; WHAT IT DOES: An object handler for a door the pad's override opens, as DoorHandler152D with the kernel's piece at
; $40D2 where that has $A36C, and zField8C set to 1 when the door is taken.
; HOW: Loads, shifts through the carry and stores; the tests and the stores of the door.
; Entry: X the object. Exit: A the last value loaded or masked, N and Z from it; X kept.
DoorHandler3CD:
    .a8
    .i8
    lda OBJ_SUBSTATE+24,x
    bne DoorHandler3CD_at0
    CALL VecLoadObjectRecord
    lda OBJ_WORK_A+64,x
    tay
    and #$0F
    sta OBJ_WORK_B+16,x
    tya
    rol a
    rol a
    rol a
    tay
    and #$03
    sta OBJ_WORK_C,x
    tya
    rol a
    rol a
    and #$03
    sta OBJ_HEALTH+32,x
    rts
DoorHandler3CD_at0:
    stz OBJ_WORK_L+24,x
    ldy OBJ_HEALTH+32,x
    lda PadOverrides,y
    beq DoorHandler3CD_at1
    lda OBJ_HIT_STATUS+80,x
    beq DoorHandler3CD_at1
    cmp #$05
    bcs DoorHandler3CD_at1
    lda OBJ_WORK_B+16,x
    sta <zField83
    lda OBJ_WORK_C,x
    sta <zField87
    lda #$01
    sta <zField8C
    lda #$02
    sta <zSubStep
    rts
DoorHandler3CD_at1:
    stz OBJ_HIT_STATUS+80,x
    rts

; @original DoorHandlerB3CD 6B:8A37
; WHAT IT DOES: An object handler for a door: not yet placed, $40D2 and the packed byte unpacked (its room in five
; bits). Placed: the byte at $3790 cleared; a door whose packed byte has bit 7 needs PlayerDoorReady; with the byte at
; $3BD3 other than 1 and the object's state at $31F0 from 1 to 4 the stage goes through it (zField83 the room,
; zField87 the entry, zField8C 0, zSubStep 2, the player's Y bytes at $2CE0 and $2D28 cleared); else the state is
; cleared (at $3BD3 1 nothing is done).
; HOW: Loads, shifts and stores; the tests and the stores of the door.
; Entry: X the object. Exit: A the last value loaded or computed, N and Z from it; X kept.
DoorHandlerB3CD:
    .a8
    .i8
    lda OBJ_SUBSTATE+24,x
    bne DoorHandlerB3CD_at1
    CALL VecLoadObjectRecord
    lda OBJ_WORK_A+64,x
    tay
    and #$1F
    sta OBJ_WORK_B+16,x
    tya
    rol a
    rol a
    rol a
    and #$03
    sta OBJ_WORK_C,x
DoorHandlerB3CD_at0:
    rts
DoorHandlerB3CD_at1:
    stz OBJ_WORK_L+24,x
    lda OBJ_WORK_A+64,x
    bpl DoorHandlerB3CD_at2
    lda PlayerDoorReady
    beq DoorHandler3CD_at1
DoorHandlerB3CD_at2:
    lda PlayerMayLeaveTop
    dec a
    beq DoorHandlerB3CD_at0
    lda OBJ_HIT_STATUS+80,x
    beq DoorHandler3CD_at1
    cmp #$05
    bcs DoorHandler3CD_at1
    lda OBJ_WORK_B+16,x
    sta <zField83
    lda OBJ_WORK_C,x
    sta <zField87
    stz <zField8C
    lda #$02
    sta <zSubStep
    stz OBJ_Y+32
    stz OBJ_Y_FRAC
    rts

; @original StageHudStart3CD 6B:8A85
; WHAT IT DOES: Draws the stage's display at its start: the pieces 0 and 1 (StageDrawPiece3CD), the stock and the
; points to add; zField8E's bit 5 cleared; then runs on into StageHudStep3CD.
; HOW: Calls with X 0 and 1; a bit cleared.
; Entry: nothing. Exit: as StageHudStep3CD.
StageHudStart3CD:
    .a8
    .i8
    ldx #$00
    jsr StageDrawPiece3CD
    inx
    jsr StageDrawPiece3CD
    jsr StageDrawStock3CD
    jsr StageDrawScoreAdd3CD
    RMB_KEEP 5, <zField8E

; @original StageHudStep3CD 6B:8A95
; WHAT IT DOES: The stage's display each frame, as StageHudStep152D: the item's glow; the item's frame at $2A9E from
; the table at $8B18 by zField93 (for the characters, frames $72 for item $0D and $71 for $11, with $2C96 $28 instead
; of $24); the health bar a step toward zPlayerHealth (sounds $0E and $40); the hearts' digits; the boss's bar while
; zField8E's bit 2 is set.
; HOW: StageHudSound3CD; compares; StageHealthBarAddress3CD by BSR with AndVramData or OrVramData (census duplicates
; at $9425 and $9434, through map_draw.c's C); the sound hook; StageDrawDigit3CD; a jump to StageBossBar3CD.
; Entry: nothing. Exit: as the last piece that ran left them.
StageHudStep3CD:
    .a8
    .i8
    jsr StageHudSound3CD
    lda #$24
    sta OBJ_Y+61
    ldx <zField93
    lda StageItemFrames3CD,x
    ldx <zCharacter
    beq StageHudStep3CD_at0
    cmp #$0D
    beq StageHudStep3CD_at1
    cmp #$11
    bne StageHudStep3CD_at0
    ldx #$28
    stx OBJ_Y+61
    lda #$71
    bra StageHudStep3CD_at0
StageHudStep3CD_at1:
    lda #$72
StageHudStep3CD_at0:
    sta OBJ_FRAME+54
    lda <zPlayerHealth
    cmp <zField99
    beq StageHudStep3CD_at2
    bcs StageHudStep3CD_at8
    jsr StageHealthBarAddress3CD
    ldx #$FF
    ldy #$F0
    CALL AndVramData
    dec <zField99
    bra StageHudStep3CD_at3
StageHudStep3CD_at8:
    BBR_KEEP 5, <zField8E, StageHudStep3CD_at4
    BBS_KEEP 6, <zField8E, StageHudStep3CD_at4
    lda #$0E
    CALL VecSoundCommand
    SMB_KEEP 6, <zField8E
StageHudStep3CD_at4:
    inc <zField99
    jsr StageHealthBarAddress3CD
    ldx #$00
    ldy #$0F
    CALL OrVramData
    bra StageHudStep3CD_at5
StageHudStep3CD_at2:
    SMB_KEEP 5, <zField8E
StageHudStep3CD_at3:
    BBR_KEEP 6, <zField8E, StageHudStep3CD_at5
    RMB_KEEP 6, <zField8E
    lda #$40
    CALL VecSoundCommand
StageHudStep3CD_at5:
    lda <zField94
    cmp <zField95
    beq StageHudStep3CD_at6
    sta <zField95
    and #$0F
    ldx #$08
    CALL StageDrawDigit3CD
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    ldx #$09
    CALL StageDrawDigit3CD
StageHudStep3CD_at6:
    BBS_KEEP 2, <zField8E, StageHudStep3CD_at7
    rts
StageHudStep3CD_at7:
    jmp StageBossBar3CD

; @original StageHudSound3CD 6B:8B21
; WHAT IT DOES: The item's glow: the kernel's piece at $4018 with X 1 and A the colour of the step the wave counter's
; low three bits (masked by RichterItemReady) pick from the eight at $8B31.
; HOW: Two ANDs and a table read; a jump into the kernel.
; Entry: nothing. Exit: as $4018 leaves them.
StageHudSound3CD:
    .a8
    .i8
    lda <zWaveCounter
    and #$07
    and RichterItemReady
    tax
    lda StageItemGlowColours3CD,x
    ldx #$01
    JUMP VecStartScriptSlotKind4

; @original StageHealthBarAddress3CD 6B:8B39
; WHAT IT DOES: Points the VDC at the health bar's piece for the shown health zField99, as StageHealthBarAddress152D.
; HOW: A subtract, nibbles and shifts into zTemp00-01, an add; SetVramAddresses3CD with the address in X and Y. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: nothing. Exit, zField99 0: A 0, N and Z from it. Else: as SetVramAddresses3CD. Clobbers zTemp00-01.
StageHealthBarAddress3CD:
    .a8
    .i8
    lda <zField99
    beq StageHealthBarAddress3CD_at0
    lda #$5E
    sec
    sbc <zField99
    rep #$20
    .a16
    and #$00FF
    pha
    and #$00F0
    asl a
    asl a
    asl a
    sta <zTemp00                ; the high nibble * 8, a word (the original's ASL and ROL of the pair)
    pla
    and #$000F
    clc
    adc <zTemp00
    clc
    adc #$6500                  ; the VRAM address in one 16-bit sum
    sep #$20
    .a8
    tax
    xba
    tay
    CALL SetVramAddresses3CD
StageHealthBarAddress3CD_at0:
    rts

; @original StageBossBarReset3CD 6B:8B62
; WHAT IT DOES: The boss's bar drawn anew (StageDrawPiece3CD 2) and its length at $2745 cleared; then runs on into
; StageBossBar3CD. Reached from StageBossBar3CD while the boss's frame at $2A9D is 0.
; HOW: A call with X 2; a store.
; Entry: nothing. Exit: as StageBossBar3CD.
StageBossBarReset3CD:
    .a8
    .i8
    ldx #$02
    jsr StageDrawPiece3CD
    stz BossBarLength

; @original StageBossBar3CD 6B:8B6A
; WHAT IT DOES: The boss's bar each frame, as StageBossBar152D.
; HOW: Tests; a decrement; a branch or run into StageBossBarStep3CD.
; Entry: nothing. Exit: as StageBossBarStep3CD.
StageBossBar3CD:
    .a8
    .i8
    lda OBJ_FRAME+53
    beq StageBossBarReset3CD
    lda OBJ_X+155
    cmp #$D8
    beq StageBossBarStep3CD
    dec OBJ_X+155

; @original StageBossBarStep3CD 6B:8B79
; WHAT IT DOES: Moves the boss's bar at $2745 one step toward the boss's health at $3128, as StageBossBarStep152D; the
; flash (StageBossBarFlash3CD) while the count at $330D is not 0.
; HOW: Compares; StageBossBarAddress3CD by BSR with AndVramData or OrVramData; the health on the stack across the call
; of itself.
; Entry: nothing. Exit: as the last piece that ran left them.
StageBossBarStep3CD:
    .a8
    .i8
    lda OBJ_WORK_B+13
    beq StageBossBarStep3CD_at0
    jmp StageBossBarFlash3CD
StageBossBarStep3CD_at0:
    lda OBJ_LOOP_FLAGS+56
    bmi StageBossBarStep3CD_at1
    cmp BossBarLength
    beq StageBossBarStep3CD_at2
    bcs StageBossBarStep3CD_at3
    jsr StageBossBarAddress3CD
    ldx #$0F
    ldy #$FF
    CALL AndVramData
    dec BossBarLength
    rts
StageBossBarStep3CD_at1:
    pha
    stz OBJ_LOOP_FLAGS+56
    jsr StageBossBarStep3CD
    pla
    sta OBJ_LOOP_FLAGS+56
    ldy BossBarLength
    bne StageBossBarStep3CD_at2
    sta OBJ_WORK_B+13
    rts
StageBossBarStep3CD_at3:
    inc BossBarLength
    jsr StageBossBarAddress3CD
    ldx #$F0
    ldy #$00
    CALL OrVramData
StageBossBarStep3CD_at2:
    rts

; @original StageBossBarAddress3CD 6B:8BBA
; WHAT IT DOES: Points the VDC at the boss's bar's piece for the length at $2745, as StageBossBarAddress152D, from
; $7D40.
; HOW: The page in zTemp08-09; a subtract, nibbles and shifts into zTemp00-01, adds; SetVramAddresses3CD. 16-bit runs (rep #$20 / sep #$20): zTemp08, zTemp00.
; Entry: nothing. Exit, length 0: A 0, N and Z from it. Else: as SetVramAddresses3CD. Clobbers zTemp00-01, zTemp08-09.
StageBossBarAddress3CD:
    .a8
    .i8
    lda BossBarLength
    beq StageBossBarStep3CD_at2
    rep #$20
    .a16
    stz <zTemp08
    sep #$20
    .a8
    cmp #$3F
    bcc StageBossBarAddress3CD_at0
    lda #$C0
    sta <zTemp08
    inc <zTemp09
StageBossBarAddress3CD_at0:
    lda #$5E
    sec
    sbc BossBarLength
    rep #$20
    .a16
    and #$00FF
    pha
    and #$00F0
    asl a
    asl a
    asl a
    sta <zTemp00                ; the high nibble * 8, a word
    pla
    and #$000F
    clc
    adc #$0040
    clc
    adc <zTemp00
    clc
    adc #$7D00
    clc
    adc <zTemp08                ; plus the bar's place (zTemp08-09): the VRAM address in one 16-bit sum
    sep #$20
    .a8
    tax
    xba
    tay
    CALL SetVramAddresses3CD
StageBossBarAddress3CD_at1:
    rts

; @original StageBossBarFlash3CD 6B:8C1B
; WHAT IT DOES: The boss's bar at its end, as StageBossBarFlash152D (the addresses at $8C03, StageBarErase3CD); the
; speed's high byte at $2DB5 counted only when its low byte carries.
; HOW: A loop of four in zTemp01; an add and an increment; the kernel; stores.
; Entry: nothing. Exit: A the boss's page, N and Z from it, the rest as $4045 left them.
StageBossBarFlash3CD:
    .a8
    .i8
    lda <zWaveCounter
    and #$01
    sta <zTemp01
StageBossBarFlash3CD_at0:
    lda <zTemp01
    asl a
    tax
    ldy StageBossBarPieces3CD+1,x
    lda StageBossBarPieces3CD,x
    tax
    jsr StageBarErase3CD
    inc <zTemp01
    inc <zTemp01
    lda <zTemp01
    cmp #$08
    bcc StageBossBarFlash3CD_at0
    inc OBJ_WORK_C+69
    lda OBJ_VX+74
    clc
    adc #$0C
    sta OBJ_VX+74
    bcc StageBossBarFlash3CD_at1
    inc OBJ_VX+107
StageBossBarFlash3CD_at1:
    ldx #$45
    CALL VecApplyVelocity
    lda OBJ_X_FRAC+45
    beq StageBossBarAddress3CD_at1
    stz OBJ_FRAME+53
    RMB_KEEP 2, <zField8E
    rts

; @original StageBarErase3CD 6B:8C5A
; WHAT IT DOES: Blanks a bar's piece in VRAM at the address in X and Y, in 64 words: each word ANDed (AndVramData,
; through its C) with a mask of the kernel's random piece at $4051, zRandom2, zRandom1 and the flash step's row of
; the table at $8C13, X kept on the stack.
; HOW: SetVramAddresses3CD; a loop down X.
; Entry: X, Y the VRAM address. Exit: X 0, N and Z from it; A the word's high byte, Y the mask.
StageBarErase3CD:
    .a8
    .i8
    CALL SetVramAddresses3CD
    ldx #$40
StageBarErase3CD_at0:
    lda OBJ_WORK_C+69
    and #$07
    tay
    CALL VecNextRandom
    ora <zRandom2
    ora <zRandom1
    ora StageBarEraseMasks3CD,y
    phx
    tax
    tay
    CALL AndVramData
    plx
    dex
    bne StageBarErase3CD_at0
    rts

; @original StagePausedSelect3CD 6B:8D5D
; WHAT IT DOES: The pause screen's choice, reached from StagePausedFrame3CD: Select with Run (bits 7 and 2 of
; BiosJoyTrigger together) draws the map's debug marks (StageMapDebug3CD); else as StagePausedSelect152D, the choices
; from the table at $8D51 and the frames from $8B18.
; HOW: Pad bits; table reads; stores; a jump to StageMapDebug3CD.
; Entry: nothing. Exit, no press: A 0, N and Z from it. Else: A $99, N and Z from it, X the new choice.
StagePausedSelect3CD:
    .a8
    .i8
    lda BiosJoyTrigger
    and #$84
    cmp #$84
    bne StagePausedSelect3CD_at0
    jmp StageMapDebug3CD
StagePausedSelect3CD_at0:
    lda BiosJoyTrigger
    and #$50
    beq StagePausedFrame3CD_at4
    ldx <zField93
    and #$40
    beq StagePausedSelect3CD_at1
    inx
    inx
StagePausedSelect3CD_at1:
    lda StagePausedChoices3CD,x
    sta <zField93
    tax
    lda StageItemFrames3CD,x
    sta OBJ_FRAME+54
    lda #$01
    sta PlayerItemFirstUse
    lda #$99
    sta <zField94
    rts

; @original StagePausedFrame3CD 6B:8D8E
; WHAT IT DOES: The paused frame. zPaused's bit 1 clear: the choice (StagePausedSelect3CD). Else zPaused counts up by
; 4 a frame (its bits 2 up the menu's step, bit 0 the side it scrolls from) through the menu's rows (the table of four
; bytes a row at $8E0D, from $19 down or up to $1A); past them only bit 0 is kept. Steps $25 and $27 at the end of the
; scroll redraw the score, or the stock and the points to add.
; HOW: Shifts of zPaused through zTemp00; a subtract; the row's step through the kernel (pause_menu_row); jumps to
; StageDrawScore3CD or StageDrawScoreAdd3CD, a call of StageDrawStock3CD.
; Entry: nothing. Exit: as the step that ran left them.
StagePausedFrame3CD:
    .a8
    .i8
    lda <zPaused
    lsr a
    ror <zTemp00
    lsr a
    bcc StagePausedSelect3CD
    rol <zTemp00
    bcc StagePausedFrame3CD_at0
    cmp #$1A
    bcc StagePausedFrame3CD_at1
StagePausedFrame3CD_at2:
    lda <zPaused
    and #$01
    sta <zPaused
StagePausedFrame3CD_at4:
    rts
StagePausedFrame3CD_at0:
    sta <zTemp00
    lda #$19
    sec
    sbc <zTemp00
    bcc StagePausedFrame3CD_at2
StagePausedFrame3CD_at1:
    lsr a
    php
    asl a
    asl a
    tax
    lda <zPaused
    clc
    adc #$04
    sta <zPaused
    plp
    bcs StagePausedFrame3CD_at3
    stx <zTemp00
    lda StagePausedMenuRows3CD,x
    ldx #$02
    CALL VecStartScriptSlotKind4
    ldx <zTemp00
    lda StagePausedMenuRows3CD+1,x
    ldx #$03
    CALL VecStartScriptSlotKind4
    ldx <zTemp00
    lda StagePausedMenuRows3CD+3,x
    sta OBJ_FRAME+55
    lda <zPaused
    sta <zTemp01
    ldx <zTemp00
    lda StagePausedMenuRows3CD+2,x
    beq StagePausedFrame3CD_at4
    lsr <zTemp01
    bcc StagePausedFrame3CD_at5
    cmp #$65
    beq StagePausedFrame3CD_at4
    bne StagePausedFrame3CD_at6
StagePausedFrame3CD_at5:
    cmp #$64
    beq StagePausedFrame3CD_at4
StagePausedFrame3CD_at6:
    ldx #$04
    JUMP VecStartListChannelKind2
StagePausedFrame3CD_at3:
    lda <zPaused
    lsr a
    bcc StagePausedFrame3CD_at7
    cmp #$25
    bne StagePausedFrame3CD_at4
    jmp StageDrawScore3CD
StagePausedFrame3CD_at7:
    cmp #$27
    bne StagePausedFrame3CD_at4
    jsr StageDrawStock3CD
    jmp StageDrawScoreAdd3CD

; @original StageOpeningStart3CD 6B:8E41
; WHAT IT DOES: Starts the stage's opening when zField8E's bit 0 is clear, as StageOpeningStart152D without its sound:
; the display's pieces 3 and 4, the opening's objects placed, TimeSlowMode 2, the wait at $33E4 cleared.
; HOW: A bit test; calls with X 3 and 4; stores.
; Entry: nothing. Exit, bit 0 set: everything kept. Else: A 2, N and Z from it, X 4, Y and the flags as
; StageDrawPiece3CD left them.
StageOpeningStart3CD:
    .a8
    .i8
    BBR_KEEP 0, <zField8E, StageOpeningStart3CD_at0
    rts
StageOpeningStart3CD_at0:
    ldx #$03
    jsr StageDrawPiece3CD
    inx
    jsr StageDrawPiece3CD
    dec OBJ_X+9
    dec OBJ_X_FRAC+45
    lda #$04
    sta OBJ_Y+168
    sta OBJ_VX+107
    lda #$20
    sta OBJ_WORK_B+84
    sta OBJ_WORK_B+85
    lda #$02
    sta TimeSlowMode
    stz OBJ_HIT_TAKEN+52
    rts

; @original StageOpeningStep3CD 6B:8E6D
; WHAT IT DOES: One frame of the stage's opening: the kernel's piece at $407B once (for a stage other than 0), the two
; objects stepped as in StageOpeningStep152D (their steps from $8EEA and $8EF0), but moved by the kernel's pieces at
; $4063 (object $45) and $4060 (object $44); at the first's step 7 the opening ends; at the second's step 6 the
; screen's row fade runs (StageOpeningFade3CD).
; HOW: Decrements and table reads; the kernel; a branch to StageOpeningFade3CD.
; Entry: nothing. Exit: as the last piece that ran left them.
StageOpeningStep3CD:
    .a8
    .i8
    lda OBJ_HIT_TAKEN+52
    bne StageOpeningStep3CD_at0
    lda <zStage
    beq StageOpeningStep3CD_at1
    CALL VecCdPlayAgain
StageOpeningStep3CD_at1:
    inc OBJ_HIT_TAKEN+52
StageOpeningStep3CD_at0:
    dec OBJ_WORK_B+85
    bne StageOpeningStep3CD_at2
    inc OBJ_WORK_B+13
    ldy OBJ_WORK_B+13
    cpy #$07
    bne StageOpeningStep3CD_at3
    stz OBJ_FRAME+53
    SMB_KEEP 0, <zField8E
    rts
StageOpeningStep3CD_at3:
    lda StageOpeningSpeeds3CD,y
    lsr a
    sta OBJ_VX+107
    lda #$00
    ror a
    sta OBJ_VX+74
    lda StageOpeningCounts3CD,y
    sta OBJ_WORK_B+85
StageOpeningStep3CD_at2:
    lda OBJ_WORK_B+13
    cmp #$06
    bne StageOpeningStep3CD_at4
    lda OBJ_WORK_B+85
    cmp #$1F
    bne StageOpeningStep3CD_at5
    stz OBJ_FRAME+52
StageOpeningStep3CD_at5:
    sta OBJ_WORK_C+68
StageOpeningStep3CD_at4:
    ldx #$45
    CALL VecApplyVelocityY
    dec OBJ_WORK_B+84
    bne StageOpeningStep3CD_at6
    inc OBJ_WORK_B+12
    ldy OBJ_WORK_B+12
    lda StageOpeningSpeeds3CD,y
    lsr a
    sta OBJ_Y+168
    lda #$00
    ror a
    sta OBJ_Y_FRAC+68
    lda StageOpeningCounts3CD,y
    sta OBJ_WORK_B+84
StageOpeningStep3CD_at6:
    ldx #$44
    CALL VecApplyVelocityX
    lda OBJ_WORK_B+12
    cmp #$06
    beq StageOpeningStep3CD_at7
    rts
StageOpeningStep3CD_at7:
    lda OBJ_WORK_C+68
    bra StageOpeningFade3CD

; @original StageOpeningFade3CD 6B:8F07
; WHAT IT DOES: The opening's fade of the screen's rows with A the count, as StageOpeningFade152D: the level and the
; group of rows from the table at $8EF7, each row faded by StageOpeningCopyRow3CD after the kernel's piece at $4051;
; the row's address moves on with its high byte counted only on a carry.
; HOW: Masks, a subtract and table reads into zTemp10-12 and zProduct0; a loop of rows. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: A the count. Exit: N and Z from the row count's decrement (Z set); C and V from the address's add.
StageOpeningFade3CD:
    .a8
    .i8
    sta <SpritesLeft
    cmp #$20
    bcc StageOpeningFade3CD_at0
    and #$1F
    lsr a
    bcc StageOpeningFade3CD_at1
    clc
    adc #$10
StageOpeningFade3CD_at1:
    adc #$20
StageOpeningFade3CD_at0:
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
    lda StageOpeningFadeGroups3CD,x
    sta <zTemp10
    sep #$20
    .a8
    lda StageOpeningFadeGroups3CD+2,x
    sta <zTemp12
    lda StageOpeningFadeGroups3CD+3,x
    sta <zProduct0
StageOpeningFade3CD_at3:
    CALL VecNextRandom
    jsr StageOpeningCopyRow3CD
    lda <zTemp10
    clc
    adc <zProduct0
    sta <zTemp10
    bcc StageOpeningFade3CD_at2
    inc <zTemp11
StageOpeningFade3CD_at2:
    dec <zTemp12
    bne StageOpeningFade3CD_at3
    rts

; @original StageOpeningCopyRow3CD 6B:8F52
; WHAT IT DOES: Fades one row of the screen in VRAM, as StageOpeningCopyRow152D, the passes over the buffer at $3980 by
; StageFadeRowNext3CD and StageFadeRowSelf3CD; then runs on into the write back (StageOpeningWriteRow152D, whose bytes
; are at $8FA1).
; HOW: SetVramAddresses3CD; loops of the VDC's data port and of the buffer. The read of 64 VRAM words into the buffer is StageRowRead3CD, hardware; the write back (the 152D copy's StageOpeningWriteRow152D bytes it runs on into) is a JUMP to it.
; Entry: zTemp10-11 the row's address, zMultiplierHi the level. Exit: as StageOpeningWriteRow152D. Clobbers zTemp00.
StageOpeningCopyRow3CD:
    .a8
    .i8
    CALL StageRowRead3CD
    ldy <SpritesLeft
    cpy #$10
    bcc StageOpeningCopyRow3CD_at0
    CLEAR_ORIG_3980_128                 ; the 128 bytes at the original's $3980 (OBJ_HITBOX_DX+80 there), by its addresses
    JUMP StageOpeningWriteRow152D
StageOpeningCopyRow3CD_at0:
    dey
    beq StageOpeningCopyRow3CD_at2
    CLX_KEEP
StageOpeningCopyRow3CD_at3:
    lda <zRandom2
    sec
    ror a
    ora <zRandom2
    sta <zTemp00
    jsr StageFadeRowNext3CD
    inx
    inx
    dey
    bne StageOpeningCopyRow3CD_at3
StageOpeningCopyRow3CD_at2:
    ldy <SpritesLeft
    CLX_KEEP
StageOpeningCopyRow3CD_at4:
    lda <zRandom2
    ora <zRandom3
    sta <zTemp00
    jsr StageFadeRowSelf3CD
    inx
    inx
    dey
    bne StageOpeningCopyRow3CD_at4
    JUMP StageOpeningWriteRow152D

; @original StageFadeRowNext3CD 6B:8FB4
; WHAT IT DOES: One word of the row's fade: its eight bytes (the four planes' pairs, offsets from $8FEA) at $3980 + X
; each the next word's byte ANDed with the mask in zTemp00.
; HOW: X in zTemp08; X and Y kept on the stack; a loop down X.
; Entry: X the word's offset, zTemp00 the mask. Exit: X and Y kept, N and Z from X; A the last byte written; C and V
; from the last add.
StageFadeRowNext3CD:
    .a8
    .i8
    stx <zTemp08
    phx
    phy
    ldx #$07
StageFadeRowNext3CD_at0:
    lda StageFadeRowOffsets3CD,x
    clc
    adc <zTemp08
    tay
    lda OBJ_HITBOX_DX+82,y
    and <zTemp00
    sta OBJ_HITBOX_DX+80,y
    dex
    bpl StageFadeRowNext3CD_at0
    ply
    plx
    rts

; @original StageFadeRowSelf3CD 6B:8FCF
; WHAT IT DOES: One word of the row's fade: its eight bytes ANDed in place with the mask in zTemp00.
; HOW: X in zTemp08; X and Y kept on the stack; a loop down X.
; Entry: X the word's offset, zTemp00 the mask. Exit: as StageFadeRowNext3CD.
StageFadeRowSelf3CD:
    .a8
    .i8
    stx <zTemp08
    phx
    phy
    ldx #$07
StageFadeRowSelf3CD_at0:
    lda StageFadeRowOffsets3CD,x
    clc
    adc <zTemp08
    tay
    lda OBJ_HITBOX_DX+80,y
    and <zTemp00
    sta OBJ_HITBOX_DX+80,y
    dex
    bpl StageFadeRowSelf3CD_at0
    ply
    plx
    rts

; @original StageDrawStock3CD 6B:8FF2
; WHAT IT DOES: Draws the stock zStock (two digits at places 0 and 1).
; HOW: StageDrawNumber3CD with X 0, X kept on the stack across it.
; Entry: nothing. Exit: X kept, N and Z from it; A, Y, C and V as StageDrawNumber3CD left them.
StageDrawStock3CD:
    .a8
    .i8
    phx
    lda <zStock
    ldx #$00
    jsr StageDrawNumber3CD
    plx
    rts

; @original StageDrawScoreAdd3CD 6B:8FFB
; WHAT IT DOES: Draws the points to add, zScoreAddLo and zScoreAddHi (four digits from place 3).
; HOW: StageDrawNumber3CD with X 3 and 5, X kept on the stack across them.
; Entry: nothing. Exit: X kept, N and Z from it; A, Y, C and V as StageDrawNumber3CD left them.
StageDrawScoreAdd3CD:
    .a8
    .i8
    phx
    lda <zScoreAddLo
    ldx #$03
    jsr StageDrawNumber3CD
    lda <zScoreAddHi
    ldx #$05
    jsr StageDrawNumber3CD
    plx
    rts

; @original StageDrawScore3CD 6B:900C
; WHAT IT DOES: Draws the score zScore0-2 (six digits from place 1).
; HOW: StageDrawNumber3CD with X 1, 3 and 5, X kept on the stack across them.
; Entry: nothing. Exit: X kept, N and Z from it; A, Y, C and V as StageDrawNumber3CD left them.
StageDrawScore3CD:
    .a8
    .i8
    phx
    lda <zScore0
    ldx #$01
    jsr StageDrawNumber3CD
    lda <zScore1
    ldx #$03
    jsr StageDrawNumber3CD
    lda <zScore2
    ldx #$05
    jsr StageDrawNumber3CD
    plx
    rts

; @original StageDrawNumber3CD 6B:9024
; WHAT IT DOES: Draws the two decimal digits of A at the places X and X + 1, the low digit first.
; HOW: StageDrawDigit3CD with the low nibble, X and A kept on the stack; then a jump to it with the high nibble.
; Entry: A the number, X the place. Exit: as StageDrawDigit3CD.
StageDrawNumber3CD:
    .a8
    .i8
    phx
    pha
    and #$0F
    CALL StageDrawDigit3CD
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    plx
    inx
    JUMP StageDrawDigit3CD

; @original StageUnpackList3CD 6B:9035
; WHAT IT DOES: Unpacks the route's list (the table at $9D63 by zField82) into memory, as StageUnpackList152D; the
; pointers' high bytes are counted only on a carry.
; HOW: TAI; the list in zTemp00-01, the target in zTemp02-03, the count in zTemp04. SaveBuffer is in bank $42: reached long, by STA_SAVE_Y with Y as X. The targets the packed list names are the original's addresses (see hw/stage_c_census.txt). 16-bit runs (rep #$20 / sep #$20): zTemp00, zTemp02.
; Entry: nothing. Exit: A $FF, Z set, C set. Clobbers zTemp00-04.
StageUnpackList3CD:
    .a8
    .i8
    FILL_ZERO_LONG SaveBuffer, $02FF
    lda <zField82
    asl a
    tay
    rep #$20
    .a16
    lda StageUnpackLists3CD,y
    sta <zTemp00
    sep #$20
    .a8
    CLY_KEEP
StageUnpackList3CD_at0:
    lda (<zTemp00),y
    STA_SAVE_Y
    iny
    cpy #$08
    bne StageUnpackList3CD_at0
    lda #$08
    bra StageUnpackList3CD_at1
StageUnpackList3CD_at7:
    lda (<zTemp00)
    bne StageUnpackList3CD_at2
    ldy #$01
    rep #$20
    .a16
    lda (<zTemp00),y            ; the buffer's address, two script bytes
    sta <zTemp02
    sep #$20
    .a8
    iny
    lda #$03
    bra StageUnpackList3CD_at1
StageUnpackList3CD_at2:
    cmp #$FF
    bne StageUnpackList3CD_at3
    rts
StageUnpackList3CD_at3:
    sta <zTemp04
    tax
    ldy #$01
    lda (<zTemp00),y
    CLY_KEEP
StageUnpackList3CD_at4:
    sta (<zTemp02),y
    iny
    dex
    bne StageUnpackList3CD_at4
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc StageUnpackList3CD_at5
    inc <zTemp03
StageUnpackList3CD_at5:
    lda #$02
StageUnpackList3CD_at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc StageUnpackList3CD_at6
    inc <zTemp01
StageUnpackList3CD_at6:
    bra StageUnpackList3CD_at7

; @original StageSubModeTally3CD 6B:90FD
; WHAT IT DOES: Sub-mode 6, the tally after the boss: the events step, the display, the overlays' frame, then the
; tally's step at zField80 from the eight at $910D (the start, the board, the board's reveal, a pause, the health and
; hearts counted into the score, a wait, the stock bonus, the end).
; HOW: StageModeEventsStep152D, StageHudStep3CD, StageOverlayFrame3CD; zField80 doubled indexes the table, whose
; word is jumped through.
; Entry: nothing. Exit: as the step leaves them; it is entered with A and X twice zField80, N and Z from it, C its
; bit 7.
StageSubModeTally3CD:
    .a8
    .i8
    jsr StageModeEventsStep3CD
    jsr StageHudStep3CD
    jsr StageOverlayFrame3CD
    lda <zField80
    asl a
    tax
    jmp (TallySteps3CD,x)

; @original TallyStart3CD 6B:911D
; WHAT IT DOES: The tally's first step, after the wait: the kernel's piece at $4087, sound $46, and the next step
; (runs on into TallyNext152D).
; HOW: TallyWait152D; $4087; the sound hook.
; Entry: nothing. Exit: as TallyWait152D when it ends the step; else as TallyNext152D.
TallyStart3CD:
    .a8
    .i8
    jsr TallyWait3CD
    CALL VecStopSound
    lda #$46
    CALL VecSoundCommand

; @entry TallyNext3CD 6B:9128
; The tally's next step: the INC and RTS that TallyStart3CD runs on into (TallyNext152D's bytes).
TallyNext3CD:
    .a8
    .i8
    inc <zField80
    rts

; @original TallyBoard3CD 6B:912B
; WHAT IT DOES: The tally's board: the kernel's piece at $4012 (A $16), the display's pieces 5 to 7
; (StageDrawPiece3CD), the hearts kept at $330D, the full-health mark ($2A9B $18 at zPlayerHealth $5C), three
; blocks of VRAM words cleared (StageClearWords3CD: $0E at $5000, $0C at $5400, $0A at $5D80), the board's cells
; at $3980 from the 62 at $93A9; the next step (TallyNext152D), then runs on into TallyDigits3CD.
; HOW: Calls; a copy loop.
; Entry: nothing. Exit: as TallyDigits3CD.
TallyBoard3CD:
    .a8
    .i8
    lda #$16
    CALL VecStartScriptSlot0Kind1
    ldx #$05
    jsr StageDrawPiece3CD
    inx
    jsr StageDrawPiece3CD
    inx
    jsr StageDrawPiece3CD
    lda <zField94
    sta OBJ_WORK_B+13
    lda <zPlayerHealth
    cmp #$5C
    bne TallyBoard3CD_at0
    lda #$18
    sta OBJ_FRAME+51
TallyBoard3CD_at0:
    ldx #$00
    ldy #$50
    lda #$0E
    CALL StageClearWords3CD
    ldx #$00
    ldy #$54
    lda #$0C
    CALL StageClearWords3CD
    ldx #$80
    ldy #$5D
    lda #$0A
    CALL StageClearWords3CD
    CLX_KEEP
TallyBoard3CD_at1:
    lda TallyBoardCells3CD,x
    sta OBJ_HITBOX_DX+80,x
    inx
    cpx #$3E
    bne TallyBoard3CD_at1
    jsr TallyNext3CD

; @original TallyDigits3CD 6B:9175
; WHAT IT DOES: Puts the health and the hearts on the board as digits: zPlayerHealth's tens and units
; (StageSplitTens152D) at $3991 and $3992, zField94's two BCD digits at $39A1 and $39A2, each one more than the digit;
; a leading zero is left out.
; HOW: StageSplitTens152D; shifts and masks; stores.
; Entry: nothing. Exit: A the hearts' last cell, N and Z from its increment; X the health's tens cell; C from the
; compare, V from the split's add. Y kept.
TallyDigits3CD:
    .a8
    .i8
    lda <zPlayerHealth
    CALL StageSplitTens152D
    inx
    cpx #$01
    beq TallyDigits3CD_at0
    stx OBJ_HITBOX_HALF_W+9
TallyDigits3CD_at0:
    inc a
    sta OBJ_HITBOX_HALF_W+10
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    cmp #$01
    beq TallyDigits3CD_at1
    sta OBJ_HITBOX_HALF_W+25
TallyDigits3CD_at1:
    lda <zField94
    and #$0F
    inc a
    sta OBJ_HITBOX_HALF_W+26
    rts

; @original TallyReveal3CD 6B:919D
; WHAT IT DOES: The board's reveal, under the stage's banks: once all 62 cells at $3980 are 0 the reveal is done
; (zPaused's bit 1 set, the wait at $3310 $40, the next step). Else a random cell that is not yet 0 is stepped by $40
; (cleared when it carries), and drawn: a cell of the first ten columns as its 16-word glyph from the picture at $C034
; (rows from $5D80); the others by TallyCell3CD.
; HOW: MapStageBanks (a census duplicate at $93E7); a loop down X; the kernel's random piece at $4051 until it gives a The 16-word write of the glyph into VRAM (SetVramWriteAddress3CD and the loop) is TallyRevealWrite3CD, hardware. 16-bit runs (rep #$20 / sep #$20): zTemp08, zTemp10.
; live cell; shifts into zTemp08-09, the glyph's address in zTemp10-11; SetVramWriteAddress3CD; a loop of 16 words
; with SXY.
; Entry: nothing. Exit: as the last instruction that ran left them.
TallyReveal3CD:
    .a8
    .i8
    CALL MapStageBanks
    ldx #$3D
TallyReveal3CD_at1:
    lda OBJ_HITBOX_DX+80,x
    bne TallyReveal3CD_at0
    dex
    bpl TallyReveal3CD_at1
    SMB_KEEP 1, <zPaused
    lda #$40
    sta OBJ_WORK_B+16
    jmp TallyNext3CD
TallyReveal3CD_at0:
    CALL VecNextRandom
    and #$3F
    cmp #$3E
    bcs TallyReveal3CD_at0
    tax
    lda OBJ_HITBOX_DX+80,x
    beq TallyReveal3CD_at0
    sta <zTemp00
    adc #$40
    sta OBJ_HITBOX_DX+80,x
    bcc TallyReveal3CD_at2
    stz OBJ_HITBOX_DX+80,x
TallyReveal3CD_at2:
    txa
    and #$3F
    cmp #$0A
    bcs TallyCell3CD
    rep #$20
    .a16
    and #$00FF
    asl a                       ; zTemp08-09 := the cell's value * 64 (the original's LSR and ROR of the pair, as a word)
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp08
    sep #$20
    .a8
    lda <zTemp00
    lsr a
    lsr a
    and #$30
    clc
    adc #$80
    rep #$20
    .a16
    and #$00FF
    clc
    adc <zTemp08
    clc
    adc #$5D00                  ; the VRAM address in one 16-bit sum
    sep #$20
    .a8
    tax
    xba
    tay
    lda <zTemp00
    dec a
    and #$3F
    rep #$20
    .a16
    and #$00FF
    asl a                       ; zTemp08-09 := the value * 32 (the original's three LSR and ROR of the pair, as a word)
    asl a
    asl a
    asl a
    asl a
    sta <zTemp08
    clc
    adc #$C034
    sta <zTemp10                ; zTemp10-11 := $C034 plus it
    sep #$20
    .a8
    JUMP TallyRevealWrite3CD

; @original TallyCell3CD 6B:922A
; WHAT IT DOES: Draws one of the board's cells past the first ten columns: A the cell's index, zTemp00 its value
; (its top two bits the shade, its low six the glyph). The cell's place gives the VRAM word (rows of eight from $5008,
; odd and even halves) and which of the word's bytes it fills; eight bytes of the glyph from the picture at $BF54
; (eight a glyph) go into that byte, the other byte written back as it was.
; HOW: A subtract and shifts into zTemp01-02 and zTemp08-09, the glyph's address in zTemp10-11; SetVramAddresses3CD; The reads and writes of the VRAM word with the glyph's rows are TallyCellWrite3CD, hardware. 16-bit runs (rep #$20 / sep #$20): zTemp08, zTemp10.
; a loop of eight reads and writes of the VDC's data port.
; Entry: A the cell's index ($0A up), C set; zTemp00 the cell's value. Exit: Y 8, Z set, C set; A the last byte read
; or written; X the VRAM address's low byte. Clobbers zTemp01-02, zTemp08-11.
TallyCell3CD:
    .a8
    .i8
    sec
    sbc #$0A
    tax
    sta <zTemp01
    lsr a
    and #$1C
    BBR_KEEP 2, <zTemp01, TallyCell3CD_at0
    ora #$20
TallyCell3CD_at0:
    sta <zTemp02
    lda <zTemp01
    and #$03
    ora <zTemp02
    sta <zTemp01
    stz <zTemp08
    lsr a
    lsr <zTemp08
    lsr a
    ror <zTemp08
    lsr a
    ror <zTemp08
    sta <zTemp09
    lda <zTemp00
    lsr a
    lsr a
    and #$30
    clc
    adc #$08
    clc
    adc <zTemp08
    tax
    lda #$50
    adc <zTemp09
    tay
    lda <zTemp00
    dec a
    and #$3F
    stz <zTemp09
    asl a
    rol <zTemp09
    asl a
    rol <zTemp09
    asl a
    rol <zTemp09
    sta <zTemp08
    rep #$20
    .a16
    lda #$BF54
    clc
    adc <zTemp08                ; zTemp08-09 plus $BF54, one 16-bit add
    sta <zTemp10
    sep #$20
    .a8
    CALL SetVramAddresses3CD
    JUMP TallyCellWrite3CD
TallyCell3CD_at3:
    rts

; @original TallyPause3CD 6B:92AF
; WHAT IT DOES: A pause of the tally: after the wait, the next wait at $3310 set to $40 and the next step.
; HOW: TallyWait152D; a store; a jump to TallyNext152D.
; Entry: nothing. Exit: as TallyWait152D when it ends the step; else as TallyNext152D, A $40.
TallyPause3CD:
    .a8
    .i8
    jsr TallyWait3CD
    lda #$40
    sta OBJ_WORK_B+16
    jmp TallyNext3CD

; @original TallyCount3CD 6B:92BA
; WHAT IT DOES: The tally's count: the paused frame's menu step with zPaused's bit 0 set for it; while zPaused's bit 1
; is clear the health is counted into the score (zPlayerHealth down by one, its cells redrawn by TallyHealth3CD, 1
; point by the kernel's piece at $408A), then after the wait the hearts (zField94 down by one in BCD, TallyHearts3CD,
; $10 points); the score redrawn and sound 1 every fourth event. With both at 0 the tally goes on two steps, or, when
; the full-health mark at $2A9B is set, stays with zPaused's bit 1 set and the wait at $3310 $40.
; HOW: Bit changes; StagePausedFrame3CD; decrements; $408A; StageDrawScore3CD; the sound hook.
; Entry: nothing. Exit: as the last piece that ran left them.
TallyCount3CD:
    .a8
    .i8
    SMB_KEEP 0, <zPaused
    jsr StagePausedFrame3CD
    RMB_KEEP 0, <zPaused
    BBS_KEEP 1, <zPaused, TallyCell3CD_at3
    lda <zPlayerHealth
    beq TallyCount3CD_at0
    dec <zPlayerHealth
    jsr TallyHealth3CD
    lda #$01
    bra TallyCount3CD_at1
TallyCount3CD_at0:
    jsr TallyWait3CD
    lda <zField94
    beq TallyCount3CD_at2
    sed
    sec
    sbc #$01
    sta <zField94
    cld
    jsr TallyHearts3CD
    lda #$10
TallyCount3CD_at1:
    CALL VecAddScoreByte
    jsr StageDrawScore3CD
    lda <zModeEvents
    and #$03
    bne TallyCount3CD_at3
    lda #$01
    CALL VecSoundCommand
TallyCount3CD_at3:
    rts
TallyCount3CD_at2:
    dec OBJ_WORK_B+16
    inc <zField80
    inc <zField80
    lda OBJ_FRAME+51
    beq TallyCount3CD_at4
    dec <zField80
    dec <zField80
    SMB_KEEP 1, <zPaused
    lda #$40
    sta OBJ_WORK_B+16
TallyCount3CD_at4:
    jmp TallyNext3CD

; @original TallyWaitPress3CD 6B:9310
; WHAT IT DOES: A wait of the tally: after the wait, the paused frame's menu step; once zPaused's bit 1 is clear the
; wait at $3310 is $20 and the next step.
; HOW: TallyWait152D; StagePausedFrame3CD; a bit test; a store and a jump to TallyNext152D.
; Entry: nothing. Exit: as the last piece that ran left them.
TallyWaitPress3CD:
    .a8
    .i8
    jsr TallyWait3CD
    jsr StagePausedFrame3CD
    BBR_KEEP 1, <zPaused, TallyWaitPress3CD_at0
    rts
TallyWaitPress3CD_at0:
    lda #$20
    sta OBJ_WORK_B+16
    jmp TallyNext3CD

; @original TallyStockBonus3CD 6B:9322
; WHAT IT DOES: The stock bonus: after the wait, zStock up by one in BCD (kept at 99), redrawn (StageDrawStock3CD),
; sound $3E, the wait at $3310 one less and the next step.
; HOW: TallyWait152D; SED, ADC, CLD; StageDrawStock3CD; the sound hook; a decrement; a jump to TallyNext152D.
; Entry: D clear, as the game keeps it. Exit: as TallyNext152D.
TallyStockBonus3CD:
    .a8
    .i8
    jsr TallyWait3CD
    sed
    lda <zStock
    clc
    adc #$01
    bcc TallyStockBonus3CD_at0
    lda #$99
TallyStockBonus3CD_at0:
    sta <zStock
    cld
    jsr StageDrawStock3CD
    lda #$3E
    CALL VecSoundCommand
    dec OBJ_WORK_B+16
    jmp TallyNext3CD

; @original TallyEnd3CD 6B:9340
; WHAT IT DOES: The tally's end: after the wait, zField94 back from the hearts kept at $330D and zModeDone counted.
; HOW: TallyWait152D; a store; an increment.
; Entry: nothing. Exit: A the hearts, N and Z from zModeDone's increment.
TallyEnd3CD:
    .a8
    .i8
    jsr TallyWait3CD
    lda OBJ_WORK_B+13
    sta <zField94
    inc <zModeDone
    rts

; @original TallyHealth3CD 6B:9356
; WHAT IT DOES: Redraws the board's health: the stage's banks mapped, the digits put in (TallyDigits3CD), the units'
; cell $12 stepped (TallyDigitCell3CD); from 10 up the tens' cell $11 too, below it the tens' place cleared.
; HOW: MapStageBanks (a census duplicate at $93E7); TallyDigits3CD; TallyDigitCell3CD by BSR; a compare; a branch to
; TallyDigitCell3CD or a jump to StageClearWords3CD.
; Entry: nothing. Exit: as TallyDigitCell3CD or StageClearWords3CD.
TallyHealth3CD:
    .a8
    .i8
    CALL MapStageBanks
    jsr TallyDigits3CD
    ldx #$12
    jsr TallyDigitCell3CD
    lda <zPlayerHealth
    cmp #$0A
    bcc TallyHealth3CD_at0
    ldx #$11
    bra TallyDigitCell3CD
TallyHealth3CD_at0:
    ldx #$40
    ldy #$54
    lda #$01
    JUMP StageClearWords3CD

; @original TallyHearts3CD 6B:9373
; WHAT IT DOES: Redraws the board's hearts as TallyHealth3CD does the health: the units' cell $22, and from $10 up
; (BCD) the tens' cell $21, below it the tens' place cleared.
; HOW: MapStageBanks (a census duplicate at $93E7); TallyDigits3CD; TallyDigitCell3CD by BSR; a compare; a branch to
; TallyDigitCell3CD or a jump to StageClearWords3CD.
; Entry: nothing. Exit: as TallyDigitCell3CD or StageClearWords3CD.
TallyHearts3CD:
    .a8
    .i8
    CALL MapStageBanks
    jsr TallyDigits3CD
    ldx #$22
    jsr TallyDigitCell3CD
    lda <zField94
    cmp #$10
    bcc TallyHearts3CD_at0
    ldx #$21
    bra TallyDigitCell3CD
TallyHearts3CD_at0:
    ldx #$40
    ldy #$55
    lda #$01
    JUMP StageClearWords3CD

; @original TallyDigitCell3CD 6B:9390
; WHAT IT DOES: Draws the board's cell X at every shade from its value up: TallyCell3CD for the cell, then the cell
; stepped by $40 until it carries.
; HOW: X kept on the stack across TallyCell3CD; an add; a loop.
; Entry: X the cell. Exit: A the cell plus $40, C set, N and Z from it; X the cell; Y 8.
TallyDigitCell3CD:
    .a8
    .i8
    phx
    lda OBJ_HITBOX_DX+80,x
    sta <zTemp00
    txa
    jsr TallyCell3CD
    plx
    lda OBJ_HITBOX_DX+80,x
    clc
    adc #$40
    bcs TallyDigitCell3CD_at0
    sta OBJ_HITBOX_DX+80,x
    bra TallyDigitCell3CD
TallyDigitCell3CD_at0:
    rts

; @original StageDrawPiece3CD 6B:9443
; WHAT IT DOES: Places one of the display's pieces, X from 0 to 7: the kernel's piece at $405D gives a slot for the
; object the table at $9463 names, and the slot takes its sprite, set, X and Y from the tables at $946B, $9473,
; $947B and $9483.
; HOW: Table reads by X; $405D; stores by the slot in Y. The slot's X word is stored with Y doubled (WSTA_Y).
; Entry: X the piece. Exit: A the Y written, N and Z from it; X and Y as $405D left them; C and V as it left them.
StageDrawPiece3CD:
    .a8
    .i8
    lda StagePieceObjects3CD,x
    tay
    CALL VecClearObjectInY
    lda StagePieceSprites3CD,x
    sta OBJ_SPRITE_SET+72,y
    lda StagePieceSets3CD,x
    sta OBJ_SPRITE_SET,y
    lda StagePieceX3CD,x
    WSTA_Y OBJ_X+17
    lda StagePieceY3CD,x
    sta OBJ_X_FRAC+48,y
    rts

; @original StageMapDebug3CD 6B:948B
; WHAT IT DOES: The map's debug marks, from the pause screen: for each of SaveBuffer's pages 1 to 3 that is in use (its
; byte at $7D01 to $7D03 not negative) the page's cells are marked on the screen (StageMapDebugPage3CD; page 1 from its
; cell $10, at the rows $10, $20 and $30).
; HOW: Three tests and calls.
; Entry: nothing. Exit: as the last test or call left them.
StageMapDebug3CD:
    .a8
    .i8
    lda f:SaveBuffer+1
    bmi StageMapDebug3CD_at0
    ldy #$10
    lda #$7D
    ldx #$10
    jsr StageMapDebugPage3CD
StageMapDebug3CD_at0:
    lda f:SaveBuffer+2
    bmi StageMapDebug3CD_at2
    ldy #$00
    lda #$7E
    ldx #$20
    jsr StageMapDebugPage3CD
StageMapDebug3CD_at2:
    lda f:SaveBuffer+3
    bmi StageMapDebug3CD_at1
    ldy #$00
    lda #$7F
    ldx #$30
    jsr StageMapDebugPage3CD
StageMapDebug3CD_at1:
    rts

; @original StageMapDebugPage3CD 6B:94B4
; WHAT IT DOES: Marks a page's cells on the screen: for each cell from Y to $FF of the page at A00 that is not 0, the
; 16 VRAM words at the cell's place (Y times 8, the high byte ORed with X) filled with $55AA.
; HOW: The page in zTemp00-01, the row in zTemp02; the kernel's pieces at $4021 and $4027; shifts into zTemp03; ST1 The 16 VRAM words of a cell's mark are StageMarkCell3CD, hardware (Y the cell, zTemp02 the row's high byte).
; and ST2 in a loop.
; Entry: A the page's high byte, X the row's high byte, Y the first cell. Exit: Y 0, Z set; A, X, C and V as the last
; cell left them. Clobbers zTemp00-03.
StageMapDebugPage3CD:
    .a8
    .i8
    stz <zTemp00
    sta <zTemp01
    stx <zTemp02
StageMapDebugPage3CD_at2:
    lda (<zTemp00),y
    beq StageMapDebugPage3CD_at0
    CALL StageMarkCell3CD
StageMapDebugPage3CD_at0:
    iny
    bne StageMapDebugPage3CD_at2
    rts

; @original StageObjectHits3CD 6B:94EA
; WHAT IT DOES: The objects' hits each frame: the hit boxes of slots 0 to 15 placed (StagePlaceHitBoxes3CD), then for
; objects $47 down to $10 the object's test against them (StageHitTestObject3CD) and the step of its hit timer at $3790
; (while it runs the object's state at $31F0 is cleared).
; HOW: X kept on the stack; calls in a loop down X.
; Entry: nothing. Exit: X kept, N and Z from it; C clear; A, Y and V as the last object's step left them.
StageObjectHits3CD:
    .a8
    .i8
    phx
    jsr StagePlaceHitBoxes3CD
    ldx #$47
StageObjectHits3CD_at1:
    jsr StageHitTestObject3CD
    lda OBJ_WORK_L+24,x
    beq StageObjectHits3CD_at0
    stz OBJ_HIT_STATUS+80,x
    dec OBJ_WORK_L+24,x
StageObjectHits3CD_at0:
    dex
    cpx #$10
    bcs StageObjectHits3CD_at1
    plx
    rts

; @original StagePlaceHitBoxes3CD 6B:9505
; WHAT IT DOES: Places the hit boxes of slots 0 to 15: with no event a box is off the page ($2733 1); else its X (the
; slot's X moved by its offset at $3670, negated when it faces the other way) and Y (moved by the offset at $3700) at
; $2713 and $2723, and the two high bytes ORed into $2733.
; HOW: A loop up X; 16-bit adds with the sign in zTemp00, the offset in zTemp01. As StageProbePoints3CD.
; Entry: nothing. Exit: X $10, Z set, C set; A the last page byte.
StagePlaceHitBoxes3CD:
    .a8
    .i8
    ldx #$00
StagePlaceHitBoxes3CD_at5:
    lda OBJ_EVENT_ID+56,x
    bne StagePlaceHitBoxes3CD_at0
    lda #$01
    sta HitboxHi+3,x
    bra StagePlaceHitBoxes3CD_at1
StagePlaceHitBoxes3CD_at0:
    lda OBJ_WORK_I,x
    sta <zTemp01
    lda OBJ_FRAME+56,x
    beq StagePlaceHitBoxes3CD_at2
    lda <zTemp01
    eor #$FF
    inc a
    sta <zTemp01
StagePlaceHitBoxes3CD_at2:
    stz <zTemp00
    lda <zTemp01
    bpl StagePlaceHitBoxes3CD_at3
    dec <zTemp00
StagePlaceHitBoxes3CD_at3:
    clc
    WADC_X OBJ_X+17
    sta HitboxXLo+3,x
    lda OBJ_SPRITE_ATTR+24,x
    adc <zTemp00
    sta HitboxHi+3,x
    stz <zTemp00
    lda OBJ_WORK_J+56,x
    bpl StagePlaceHitBoxes3CD_at4
    dec <zTemp00
StagePlaceHitBoxes3CD_at4:
    lda OBJ_X_FRAC+48,x
    clc
    adc OBJ_WORK_J+56,x
    sta HitboxYLo+3,x
    WLOAD_X OBJ_X+128
    adc <zTemp00
    ora HitboxHi+3,x
    sta HitboxHi+3,x
StagePlaceHitBoxes3CD_at1:
    inx
    cpx #$10
    bcc StagePlaceHitBoxes3CD_at5
    rts

; @original StageHitTestObject3CD 6B:955F
; WHAT IT DOES: Tests object X against the hit boxes: its state at $31F0 cleared; with an event and a reach, its point
; (its X moved by its facing offset, its Y by the offset at $3700) on the screen's page is tested against the boxes of
; slots 15 down to 0 (only slot 0 for an event with bit 7); a box within both reaches is a hit (StageHitHandler3CD).
; HOW: Tests; 16-bit adds with the sign in zTemp00; the point in $2702-$2703, the reaches in $2704-$2705; a loop As StageProbePoints3CD.
; down Y; jumps to the RTS at $95FB and a branch to StageHitHandler3CD.
; Entry: X the object. Exit: as the last test or the handler left them.
StageHitTestObject3CD:
    .a8
    .i8
    stz OBJ_HIT_STATUS+80,x
    lda OBJ_EVENT_ID+56,x
    bne StageHitTestObject3CD_at0
    jmp StageHitTestNone3CD
StageHitTestObject3CD_at0:
    lda OBJ_WORK_I+72,x
    ora OBJ_WORK_K+40,x
    bne StageHitTestObject3CD_at1
    jmp StageHitTestNone3CD
StageHitTestObject3CD_at1:
    lda OBJ_WORK_I,x
    sta <zTemp01
    lda OBJ_FRAME+56,x
    beq StageHitTestObject3CD_at2
    lda <zTemp01
    eor #$FF
    inc a
    sta <zTemp01
StageHitTestObject3CD_at2:
    stz <zTemp00
    lda <zTemp01
    bpl StageHitTestObject3CD_at3
    dec <zTemp00
StageHitTestObject3CD_at3:
    clc
    WADC_X OBJ_X+17
    sta StreamStepHi
    lda OBJ_SPRITE_ATTR+24,x
    adc <zTemp00
    bne StageHitTestNone3CD
    stz <zTemp00
    lda OBJ_WORK_J+56,x
    bpl StageHitTestObject3CD_at4
    dec <zTemp00
StageHitTestObject3CD_at4:
    clc
    adc OBJ_X_FRAC+48,x
    sta StreamStepHi+1
    WLOAD_X OBJ_X+128
    adc <zTemp00
    bne StageHitTestNone3CD
    lda OBJ_EVENT_ID+56,x
    bpl StageHitTestObject3CD_at5
    CLY_KEEP
    bra StageHitTestObject3CD_at6
StageHitTestObject3CD_at5:
    ldy #$0F
StageHitTestObject3CD_at6:
    lda HitboxHi+3,y
    bne StageHitTestObject3CD_at9
    lda OBJ_WORK_I+72,x
    clc
    adc OBJ_WORK_I+72,y
    sta StreamStepHi+2
    lda OBJ_WORK_K+40,x
    clc
    adc OBJ_WORK_K+40,y
    sta StreamStepHi+3
    lda StreamStepHi
    sec
    sbc HitboxXLo+3,y
    bcs StageHitTestObject3CD_at7
    eor #$FF
    inc a
StageHitTestObject3CD_at7:
    cmp StreamStepHi+2
    bcs StageHitTestObject3CD_at9
    lda StreamStepHi+1
    sec
    sbc HitboxYLo+3,y
    bcs StageHitTestObject3CD_at8
    eor #$FF
    inc a
StageHitTestObject3CD_at8:
    cmp StreamStepHi+3
    bcc StageHitHandler3CD
StageHitTestObject3CD_at9:
    dey
    bpl StageHitTestObject3CD_at6

; @original StageHitTestNone3CD 6B:95FB
; WHAT IT DOES: Nothing: the return StageHitTestObject3CD goes to for an object it does not test, and falls into.
; HOW: RTS.
; Entry, exit: all kept.
StageHitTestNone3CD:
    .a8
    .i8
    rts

; @original StageHitHandler3CD 6B:95FC
; WHAT IT DOES: Object X hit slot Y's box, as StageHitHandler152D: the hitter kept at $35E0, zHitSlot the slot, the
; slot's kind's handler from the table of 15 at $961A.
; HOW: Stores; a table read into zTemp00-01 and a jump through it. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object, Y the slot. Exit: kind 0: A 0, N and Z from it. Else: as the handler leaves them.
StageHitHandler3CD:
    .a8
    .i8
    txa
    sta OBJ_WORK_G+32,y
    sty <zHitSlot
    lda OBJ_WORK_F+48,y
    beq StageHitHandler3CD_at0
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda StageHitHandlers3CD,y
    sta <zTemp00
    sep #$20
    .a8
    ldy <zHitSlot
    jmp (zTemp00)
StageHitHandler3CD_at0:
    rts

; @original HitKindFacing3CD 6B:9655
; WHAT IT DOES: Hit kind 6: the slot's side at $3628 from the object's facing (bit 0 of $2FF8, plus one); unless it is
; 2, runs on into HitKindReport3CD.
; HOW: A mask and an increment; a compare.
; Entry: X the object, Y the slot. Exit: side 2: A 2, Z set, C set. Else as HitKindReport3CD.
HitKindFacing3CD:
    .a8
    .i8
    lda OBJ_SPRITE_FLIP+16,x
    and #$01
    inc a
    sta OBJ_WORK_H+16,y
HitKindFacing3CD_at0:
    cmp #$02
    bne :+
    jmp HitKindState3CD_rts
:

; @original HitKindReport3CD 6B:9662
; WHAT IT DOES: Hit kinds 5, 10, 11, 13, 14 and 15: the hit's point ($2702-$2703) and hit box 3's X and Y ($2716,
; $2726) kept in StageHitReport's four bytes, then the object takes the slot's kind (runs on into the bytes of
; HitKindState152D at $967A).
; HOW: Loads and stores.
; Entry: X the object, Y the slot. Exit: as HitKindState152D.
HitKindReport3CD:
    .a8
    .i8
    lda StreamStepHi
    sta StageHitReport
    lda StreamStepHi+1
    sta StageHitReport+1
    lda HitboxXLo+6
    sta StageHitReport+2
    lda HitboxYLo+6
    sta StageHitReport+3

; @original HitKindSide3CD 6B:9681
; WHAT IT DOES: Hit kind 9: the slot's side at $3628 from bit 1 of the object's $2FF8 (plus one); unless it is 2, the
; hit is reported. The compare and what follows are HitKindFacing3CD's bytes at $965E.
; HOW: A mask, a shift and an increment; a branch into HitKindFacing3CD's bytes.
; Entry: X the object, Y the slot. Exit: as HitKindFacing3CD.
HitKindSide3CD:
    .a8
    .i8
    lda OBJ_SPRITE_FLIP+16,x
    and #$02
    lsr a
    inc a
    sta OBJ_WORK_H+16,y
    bra HitKindFacing3CD_at0

; @original StageProbePoints3CD 6B:968D
; WHAT IT DOES: Probes the map at an object's four points (the list the index in A names, from the table at $D756:
; four offsets of X and Y a point from the object's position): for each, ProbeTile3CD's answer at $26F6 and the
; tile's column and row at $26FA and $26FE.
; HOW: The list in zTemp0C-0D, the count in zTemp0A; the point into zTemp00-03; Y kept on the stack across The word fields of the object's X and Y are reached with X doubled (WLOAD_X, WADC_X). 16-bit runs (rep #$20 / sep #$20): zTemp0C.
; ProbeTile3CD.
; Entry: A the list, X the object. Exit: A 4, Z set, C set; Y past the last point; X kept as ProbeTile3CD keeps it.
StageProbePoints3CD:
    .a8
    .i8
    asl a
    tay
    rep #$20
    .a16
    lda StageProbePointLists3CD,y
    sta <zTemp0C
    sep #$20
    .a8
    CLY_KEEP
    sty <zTemp0A
StageProbePoints3CD_at0:
    lda (<zTemp0C),y
    clc
    WADC_X OBJ_X+17
    sta <zTemp00
    iny
    lda (<zTemp0C),y
    adc OBJ_SPRITE_ATTR+24,x
    sta <zTemp01
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_X_FRAC+48,x
    sta <zTemp02
    iny
    lda (<zTemp0C),y
    WADC_X OBJ_X+128
    sta <zTemp03
    iny
    phy
    jsr ProbeTile3CD
    ldy <zTemp0A
    sta TileHit+3,y
    lda <zTemp00
    sta TileDepthX+3,y
    lda <zTemp02
    sta TileDepthY+3,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne StageProbePoints3CD_at0
    rts

; @original StageProbeAgain3CD 6B:96DB
; WHAT IT DOES: Probes an object's four points (StageProbePoints3CD), then each point whose answer has bit 0 set and
; bit 7 clear again 8 pixels higher; when the second probe's answer has bit 0 set the first answer keeps only bits 1
; to 6.
; HOW: A kept on the stack across StageProbePoints3CD; the list again; for each point a test of its answer, the point As StageProbePoints3CD. 16-bit runs (rep #$20 / sep #$20): zTemp0C.
; into zTemp00-03 and $FFF8 added to its Y, ProbeTile3CD with Y kept on the stack.
; Entry: A the list, X the object. Exit: A 4, Z set, C set; Y past the last point.
StageProbeAgain3CD:
    .a8
    .i8
    pha
    jsr StageProbePoints3CD
    pla
    asl a
    tay
    rep #$20
    .a16
    lda StageProbePointLists3CD,y
    sta <zTemp0C
    sep #$20
    .a8
    CLY_KEEP
    sty <zTemp0A
StageProbeAgain3CD_at2:
    phy
    ldy <zTemp0A
    lda TileHit+3,y
    ply
    and #$81
    bmi StageProbeAgain3CD_at0
    beq StageProbeAgain3CD_at0
    lda (<zTemp0C),y
    clc
    WADC_X OBJ_X+17
    sta <zTemp00
    iny
    lda (<zTemp0C),y
    adc OBJ_SPRITE_ATTR+24,x
    sta <zTemp01
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_X_FRAC+48,x
    sta <zTemp02
    iny
    lda (<zTemp0C),y
    WADC_X OBJ_X+128
    sta <zTemp03
    iny
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    jsr ProbeTile3CD
    ldy <zTemp0A
    and #$01
    beq StageProbeAgain3CD_at1
    ldy <zTemp0A
    lda TileHit+3,y
    and #$7E
    sta TileHit+3,y
StageProbeAgain3CD_at1:
    ply
StageProbeAgain3CD_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp StageProbeAgain3CD_at2
:
    rts
StageProbeAgain3CD_at0:
    iny
    iny
    iny
    iny
    bra StageProbeAgain3CD_at3

; @original ProbeTile3CD 6B:974F
; WHAT IT DOES: Says what the map holds at a point, as ProbeTile152D up to the attribute: a page of bit 7 gives 0, an
; attribute below $80 or from $90 up is the answer; $80 to $8F go to their handlers (the table of 16 at $97E6), with A
; the attribute, which set the row in the tile (zTemp02) and answer $81.
; HOW: 9-bit adds of the point and the scroll into zTemp04-07; the kernel's pieces at $4024 and $4027; the entry in The read of the map word from VRAM (the video chip's read address, its data port) is ProbeTileRead3CD, hardware; the pointer through SaveBuffer's page stays the original's. 16-bit runs (rep #$20 / sep #$20): zTemp00, ScrollX, zTemp04, zTemp08, zTemp02, ScrollY, zTemp06, zTemp05.
; zTemp08-09; the handler's address in zTemp04-05 and a jump through it.
; Entry: zTemp00-01 X, zTemp02-03 Y. Exit: A the answer, N and Z from it; zTemp00 the column, zTemp02 the row.
; Clobbers zTemp04-09.
ProbeTile3CD:
    .a8
    .i8
    rep #$20
    .a16
    lda <zTemp00
    clc
    adc ScrollX
    and #$01FF                  ; the point's place across the 512-pixel table
    sta <zTemp04
    lsr a
    lsr a
    lsr a
    and #$003F
    sta <zTemp08                ; the tile column (zTemp08 is free until the map word is read)
    lda <zTemp02
    clc
    adc ScrollY
    and #$01FF
    sta <zTemp06
    sep #$20
    .a8
    lda <zTemp06
    and #$07
    sta <zTemp02
    lda <zTemp04
    and #$07
    sta <zTemp00
    rep #$20
    .a16
    lda <zTemp06
    asl a
    asl a
    asl a
    and #$0FC0
    ora <zTemp08
    sta <zTemp05                ; the map word's number: zTemp05 its low byte, zTemp07 its high byte
    sep #$20
    .a8
    xba
    sta <zTemp07
    CALL ProbeTileRead3CD
    tay
    LDA_SAVE_Y
    bmi ProbeTile3CD_at2
    lda <zTemp08
    clc
    adc #$00
    sta <zTemp08
    LDA_SAVE_Y
    adc #$7D
    sta <zTemp09
    lda (<zTemp08)
    bmi ProbeTile3CD_at0
    rts
ProbeTile3CD_at2:
    lda #$00
ProbeTile3CD_at1:
    rts
ProbeTile3CD_at0:
    cmp #$90
    bcs ProbeTile3CD_at1
    pha
    sbc #$7F
    asl a
    tay
    rep #$20
    .a16
    lda TileHalfSteps3CD,y
    sta <zTemp04
    sep #$20
    .a8
    pla
    jmp (zTemp04)

; @original TileSlopeA3CD 6B:9806
; WHAT IT DOES: Tile attribute $80: the row moved by the table at $989C by the column; answers $81.
; HOW: A table read and an add.
; Entry: zTemp00 the column, zTemp02 the row. Exit: A $81, N set; Y the column; C and V from the add.
TileSlopeA3CD:
    .a8
    .i8
    ldy <zTemp00
    lda TileAttr80Moves3CD,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileSlopeB3CD 6B:9813
; WHAT IT DOES: Tile attribute $81: the row from the 8 by 8 table at $98A4; answers $81.
; HOW: Shifts, an add and a table read.
; Entry: zTemp00 the column, zTemp02 the row. Exit: A $81, N set; Y the index; C and V from the add.
TileSlopeB3CD:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileAttr81Rows3CD,y
    sta <zTemp02
    lda #$81
    rts

; @original TileSlopeC3CD 6B:9824
; WHAT IT DOES: Tile attribute $82: the row from the 8 by 8 table at $98E4; answers $81.
; HOW: Shifts, an add and a table read.
; Entry: zTemp00 the column, zTemp02 the row. Exit: as TileSlopeB3CD.
TileSlopeC3CD:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileAttr82Rows3CD,y
    sta <zTemp02
    lda #$81
    rts

; @original TileStepRow3CD 6B:9835
; WHAT IT DOES: Tile attributes $87 to $8A: the row moved by the table at $988C by the attribute less $83; answers $81.
; HOW: A subtract, a table read and an add.
; Entry: A the attribute, zTemp02 the row. Exit: A $81, N set; Y the index; C and V from the add.
TileStepRow3CD:
    .a8
    .i8
    sec
    sbc #$83
    tay
    lda TileStepMoves3CD,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileStepPair3CD 6B:9844
; WHAT IT DOES: Tile attributes $8C to $8F: the row moved by one of a pair in the table at $9894 (the attribute less
; $8C doubled, the second when the column's bit 2 is clear); answers $81.
; HOW: A subtract and a shift; BBS2 of zTemp00; a table read and an add.
; Entry: A the attribute, zTemp00 the column, zTemp02 the row. Exit: as TileStepRow3CD.
TileStepPair3CD:
    .a8
    .i8
    sec
    sbc #$8C
    asl a
    tay
    BBS_KEEP 2, <zTemp00, TileStepPair3CD_at0
    iny
TileStepPair3CD_at0:
    lda TileStepPairMoves3CD,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileRowDown3CD 6B:9858
; WHAT IT DOES: Tile attributes $86 and $8B: the row one lower; answers $81.
; HOW: An increment.
; Entry: zTemp02 the row. Exit: A $81, N set. X, Y, C and V kept.
TileRowDown3CD:
    .a8
    .i8
    inc <zTemp02
    lda #$81
    rts

; @original TileSlopeD3CD 6B:985D
; WHAT IT DOES: Tile attribute $83: the row moved by the table at $9924 by the column; answers $81.
; HOW: A table read and an add.
; Entry: zTemp00 the column, zTemp02 the row. Exit: as TileSlopeA3CD.
TileSlopeD3CD:
    .a8
    .i8
    ldy <zTemp00
    lda TileAttr83Moves3CD,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileSlopeE3CD 6B:986A
; WHAT IT DOES: Tile attribute $84: the row from the 8 by 8 table at $992C; answers $81.
; HOW: Shifts, an add and a table read.
; Entry: zTemp00 the column, zTemp02 the row. Exit: as TileSlopeB3CD.
TileSlopeE3CD:
    .a8
    .i8
    lda <zTemp02
TileSlopeE3CD_at0:
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileAttr84Rows3CD,y
    sta <zTemp02
    lda #$81
    rts

; @original TileSlopeF3CD 6B:987B
; WHAT IT DOES: Tile attribute $85: the row from the 8 by 8 table at $996C; answers $81.
; HOW: Shifts, an add and a table read.
; Entry: zTemp00 the column, zTemp02 the row. Exit: as TileSlopeB3CD.
TileSlopeF3CD:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileAttr85Rows3CD,y
    sta <zTemp02
    lda #$81
    rts

; @original GateObjectStep3CD 6B:99AC
; WHAT IT DOES: An object handler for the stage's gate, as GateObjectStep152D: its step at $2818 from the table of
; seven at $99BE. No code of the overlay reaches it; the census counts none of its bytes.
; HOW: The step doubled indexes the table; its word goes through zTemp00-01 and is jumped through. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the step leaves them.
GateObjectStep3CD:
    .a8
    .i8
    lda OBJ_SUBSTATE+24,x
    asl a
    tay
    rep #$20
    .a16
    lda GateSteps3CD,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original GateStart3CD 6B:99CC
; WHAT IT DOES: The gate's first step: the kernel's piece at $40D2 and its sprite at $2A58 from the two at $99DC by
; bit 0 of its packed byte; then the RTS at $99DB (StageSubStepNone152D's kind, run on into).
; HOW: $40D2; a table read.
; Entry: X the object. Exit: A the sprite, N and Z from it, Y the bit.
GateStart3CD:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda OBJ_WORK_A+64,x
    and #$01
    tay
    lda GateSprites3CD,y
    sta OBJ_SPRITE_SET+72,x

; @entry GateStepNone3CD 6B:99DB
; The gate's step that does nothing: the RTS that GateStart3CD runs on into.
GateStepNone3CD:
    .a8
    .i8
    rts

; @original GateWaitPlayer3CD 6B:99E0
; WHAT IT DOES: The gate waits for the player, as GateWaitPlayer152D, with camera mode 1 cleared when the stage is
; cleared through it; a packed byte with a high nibble other than $F names the sound, and camera mode is cleared;
; with no high nibble, packed bytes 2 to 5 start the card's CD fade of type $0C.
; HOW: Tests; stores; shifts; the kernel's piece at $400F with X 6 (X on the stack); a jump to cd_fade.
; Entry: X the object. Exit: as the last test, the kernel or cd_fade left them; X kept.
GateWaitPlayer3CD:
    .a8
    .i8
    lda LevelFullWalk+2
    eor #$01
    and PlayerDoorReady
    beq GateWaitPlayer3CD_at0
    lda OBJ_HIT_STATUS+80,x
    beq GateWaitPlayer3CD_at0
    cmp #$03
    bcs GateWaitPlayer3CD_at0
    lda OBJ_WORK_A+64,x
    and #$0F
    inc a
    sta <zField8C
    lda CameraMode
    dec a
    bne GateWaitPlayer3CD_at1
    stz CameraMode
GateWaitPlayer3CD_at1:
    lda #$03
    sta <zSubStep
    inc OBJ_SUBSTATE+24,x
    stz OBJ_WORK_B+16,x
    lda #$04
    sta OBJ_HEALTH+32,x
    lda OBJ_WORK_A+64,x
    and #$F0
    beq GateWaitPlayer3CD_at2
    stz <zRasterEffect
    stz CameraMode
    cmp #$F0
    beq GateWaitPlayer3CD_at0
    lsr a
    lsr a
    lsr a
    lsr a
    ora #$80
    phx
    ldx #$06
    CALL VecStartListChannelKind2
    plx
GateWaitPlayer3CD_at0:
    rts
GateWaitPlayer3CD_at2:
    lda OBJ_WORK_A+64,x
    cmp #$02
    bcc GateWaitPlayer3CD_at0
    cmp #$06
    bcs GateWaitPlayer3CD_at0
    lda #$0C
    JUMP BiosCdFade

; @original GateWaitStep3CD 6B:9A41
; WHAT IT DOES: The gate waits for the cleared stage's step at $85 to reach 2, then goes on.
; HOW: A compare; an increment.
; Entry: X the object. Exit: A $85, N, Z and C from the compare, or N and Z from the step's increment.
GateWaitStep3CD:
    .a8
    .i8
    lda <zField85
    cmp #$02
    bne GateWaitClear3CD_at0
    inc OBJ_SUBSTATE+24,x
    rts

; @original GateOpen3CD 6B:9A4B
; WHAT IT DOES: The gate opens, as GateOpen152D, with sound $56 at the end.
; HOW: A countdown at $32C8; a compare; gate_frame; the sound hook by a jump.
; Entry: X the object. Exit: as the last instruction, the sound hook or the kernel left them; X kept.
GateOpen3CD:
    .a8
    .i8
    dec OBJ_HEALTH+32,x
    bne GateOpen3CD_at0
    inc OBJ_WORK_B+16,x
    lda OBJ_WORK_B+16,x
    cmp #$04
    bne GateOpen3CD_at1
    inc OBJ_SUBSTATE+24,x
    lda <zField8C
    ora #$80
    sta <zField8C
    lda #$56
    JUMP VecSoundCommand
GateOpen3CD_at1:
    lda #$04
    sta OBJ_HEALTH+32,x
    lda OBJ_WORK_A+64,x
    and #$01
    tay
    lda GateSprites3CD,y
    clc
    adc OBJ_WORK_B+16,x
    sta OBJ_SPRITE_SET+72,x
    clc
    adc GateListAdds3CD,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
GateOpen3CD_at0:
    rts

; @original GateWaitClear3CD 6B:9A89
; WHAT IT DOES: The gate waits until zField8C loses bit 7, then goes on with its timer 4; a gate whose packed byte is 2
; to 5 skips its closing.
; HOW: A test; stores; compares; a second increment.
; Entry: X the object. Exit: A zField8C, N and Z from it; or A the packed byte, N, Z and C from its compare, or N and Z
; from the second increment.
GateWaitClear3CD:
    .a8
    .i8
    lda <zField8C
    bmi GateWaitClear3CD_at0
    inc OBJ_SUBSTATE+24,x
    lda #$04
    sta OBJ_HEALTH+32,x
    lda OBJ_WORK_A+64,x
    cmp #$02
    bcc GateWaitClear3CD_at1
    cmp #$06
    bcc GateWaitClear3CD_at2
GateWaitClear3CD_at1:
    bra GateWaitClear3CD_at0
GateWaitClear3CD_at2:
    inc OBJ_SUBSTATE+24,x
GateWaitClear3CD_at0:
    rts

; @original GateClose3CD 6B:9AA6
; WHAT IT DOES: The gate closes, as GateClose152D, with sound $56 at the end.
; HOW: A countdown at $32C8; a decrement; gate_frame; the sound hook by a jump.
; Entry: X the object. Exit: as the last instruction, the sound hook or the kernel left them; X kept.
GateClose3CD:
    .a8
    .i8
    dec OBJ_HEALTH+32,x
    bne GateClose3CD_at0
    dec OBJ_WORK_B+16,x
    bpl GateClose3CD_at1
    inc OBJ_SUBSTATE+24,x
    lda #$56
    JUMP VecSoundCommand
GateClose3CD_at1:
    lda #$04
    sta OBJ_HEALTH+32,x
    lda OBJ_WORK_A+64,x
    and #$01
    tay
    lda GateSprites3CD,y
    clc
    adc OBJ_WORK_B+16,x
    sta OBJ_SPRITE_SET+72,x
    clc
    adc GateListAdds3CD,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
GateClose3CD_at0:
    rts

; @original StageModeEventsStep3CD 6B:81AD
; WHAT IT DOES: As StageModeEventsStep152D (152D:0B1), whose bytes these are.
; HOW: The same instructions; none of its absolute operands points into its own bytes, so it runs the same here.
; Entry: nothing. Exit: as StageModeEventsStep152D: A the last value masked, N and Z from the last compare or mask; C
; from the last compare; V from the add. X and Y kept.
StageModeEventsStep3CD:
    .a8
    .i8
    inc <zWaveCounter
    lda <zModeEvents
    clc
    adc #$11
    cmp #$50
    bcc StageModeEventsStep3CD_at0
    and #$0F
StageModeEventsStep3CD_at0:
    sta <zModeEvents
    and #$03
    cmp #$03
    bne StageModeEventsStep3CD_at1
    inc <zModeEvents
    lda <zModeEvents
    and #$0C
    cmp #$0C
    bne StageModeEventsStep3CD_at1
    lda <zModeEvents
    and #$F0
    sta <zModeEvents
StageModeEventsStep3CD_at1:
    rts

; @original TallyWait3CD 6B:934B
; WHAT IT DOES: As TallyWait152D (152F:34D), whose bytes these are.
; HOW: The same instructions; none of its absolute operands points into its own bytes, so it runs the same here.
; Entry: nothing. Exit: as TallyWait152D: count 0, A 0, N and Z from it, the rest kept; else the caller's frame
; dropped, A the last byte pulled, N and Z from it.
TallyWait3CD:
    .a8
    .i8
    lda OBJ_WORK_B+16
    beq TallyWait3CD_at0
    dec OBJ_WORK_B+16
    pla
    pla
TallyWait3CD_at0:
    rts

; @original HitKindSpawn3CD 6B:9638
; WHAT IT DOES: As HitKindSpawn152D (152F:5C7), whose bytes these are.
; HOW: The same instructions; none of its absolute operands points into its own bytes, so it runs the same here.
; Entry: X the object, Y the slot. Exit: as HitKindSpawn152D: A the last byte loaded, N and Z from it. X, Y, C and
; V kept.
HitKindSpawn3CD:
    .a8
    .i8
    lda OBJ_WORK_F+48,y
    sta OBJ_HIT_STATUS+80,x
    lda OBJ_HIT_STATUS+80
    bne HitKindSpawn3CD_at0
    lda HitStoreGateB
    bne HitKindSpawn3CD_at0
    lda OBJ_HIT_STATUS+8,x
    sta OBJ_HIT_STATUS+80
    lda OBJ_PACE+24,x
    sta OBJ_LOOP_FLAGS+40
HitKindSpawn3CD_at0:
    rts

; @original HitKindState3CD 6B:967A
; WHAT IT DOES: As HitKindState152D (152F:5F1), whose bytes these are.
; HOW: The same instructions; none of its absolute operands points into its own bytes, so it runs the same here.
; Entry: X the object, Y the slot. Exit: as HitKindState152D: A the kind, N and Z from it. X, Y, C and V kept.
HitKindState3CD:
    .a8
    .i8
    lda OBJ_WORK_F+48,y
    sta OBJ_HIT_STATUS+80,x
HitKindState3CD_rts:
    rts

; @original TallyStart031F 6B:9310
; WHAT IT DOES: The tally screen's first step: after its wait, the sound stopped, sound $52, the next step.
; HOW: TallyStart3CD's code with this program's wait and sound.
; Entry: nothing.
TallyStart031F:
    .a8
    .i8
    jsr TallyWait031F
    CALL VecStopSound
    lda #$52
    CALL VecSoundCommand

; @entry TallyNext031F 6B:931B
; The tally's next step: the INC and RTS that TallyStart031F runs on into.
TallyNext031F:
    .a8
    .i8
    inc <zField80
    rts

; @original TallyBoard031F 6B:931E
; WHAT IT DOES: As TallyBoard3CD: the tally board set up, then run on into its digits.
; HOW: TallyBoard3CD's code with this program's cells, bytes and routines.
; Entry: nothing.
TallyBoard031F:
    .a8
    .i8
    lda #$16
    CALL VecStartScriptSlot0Kind1
    ldx #$05
    CALL SpawnStageObject031F
    inx
    CALL SpawnStageObject031F
    inx
    CALL SpawnStageObject031F
    lda <zField94
    sta OBJ_WORK_D+85
    lda <zPlayerHealth
    cmp #$5C
    bne TallyBoard031F_at0
    lda #$18
    sta OBJ_FRAME+83
TallyBoard031F_at0:
    ldx #$00
    ldy #$50
    lda #$0E
    CALL ClearVramRows031F
    ldx #$00
    ldy #$54
    lda #$0C
    CALL ClearVramRows031F
    ldx #$80
    ldy #$5D
    lda #$0A
    CALL ClearVramRows031F
    CLX_KEEP
TallyBoard031F_at1:
    lda TallyCellSource031F,x
    sta StageMaskBuffer,x
    inx
    cpx #$3E
    bne TallyBoard031F_at1
    jsr TallyNext031F

; @original TallyDigits031F 6B:9368
; WHAT IT DOES: As TallyDigits3CD: the health's and the hearts' digits put in the board's cells.
; HOW: TallyDigits3CD's code with this program's cells, bytes and routines.
; Entry: nothing.
TallyDigits031F:
    .a8
    .i8
    lda <zPlayerHealth
    CALL StageSplitTens152D
    inx
    cpx #$01
    beq TallyDigits031F_at0
    stx StageMaskBuffer+17
TallyDigits031F_at0:
    inc a
    sta StageMaskBuffer+18
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    cmp #$01
    beq TallyDigits031F_at1
    sta StageMaskBuffer+33
TallyDigits031F_at1:
    lda <zField94
    and #$0F
    inc a
    sta StageMaskBuffer+34
    rts

; @original TallyCell031F 6B:941B
; WHAT IT DOES: As TallyCell3CD: one cell of the board drawn.
; HOW: TallyCell3CD's code with this program's cells, bytes and routines. The reads and writes of the VRAM word with the glyph's rows are TallyCellWrite031F, hardware. 16-bit runs (rep #$20 / sep #$20): zTemp08, zTemp10.
; Entry: A the cell, zTemp00 its value.
TallyCell031F:
    .a8
    .i8
    sec
    sbc #$0A
    tax
    sta <zTemp01
    lsr a
    and #$1C
    BBR_KEEP 2, <zTemp01, TallyCell031F_at0
    ora #$20
TallyCell031F_at0:
    sta <zTemp02
    lda <zTemp01
    and #$03
    ora <zTemp02
    sta <zTemp01
    stz <zTemp08
    lsr a
    lsr <zTemp08
    lsr a
    ror <zTemp08
    lsr a
    ror <zTemp08
    sta <zTemp09
    lda <zTemp00
    lsr a
    lsr a
    and #$30
    clc
    adc #$08
    clc
    adc <zTemp08
    tax
    lda #$50
    adc <zTemp09
    tay
    lda <zTemp00
    dec a
    and #$3F
    stz <zTemp09
    asl a
    rol <zTemp09
    asl a
    rol <zTemp09
    asl a
    rol <zTemp09
    sta <zTemp08
    rep #$20
    .a16
    lda #$BF54
    clc
    adc <zTemp08                ; zTemp08-09 plus $BF54, one 16-bit add
    sta <zTemp10
    sep #$20
    .a8
    CALL SetVramAddresses031F
    JUMP TallyCellWrite031F
TallyCell031F_at3:
    rts

; @original TallyPause031F 6B:94A0
; WHAT IT DOES: As TallyPause3CD: after its wait, a wait of $40 and the next step.
; HOW: TallyPause3CD's code with this program's cells, bytes and routines.
; Entry: nothing.
TallyPause031F:
    .a8
    .i8
    jsr TallyWait031F
    lda #$40
    sta OBJ_TALLY_WAIT
    jmp TallyNext031F

; @original TallyHealth031F 6B:954D
; WHAT IT DOES: As TallyHealth3CD: the board's health redrawn.
; HOW: TallyHealth3CD's code with this program's cells, bytes and routines.
; Entry: nothing.
TallyHealth031F:
    .a8
    .i8
    CALL MapStageBanks
    jsr TallyDigits031F
    ldx #$12
    jsr TallyDigitCell031F
    lda <zPlayerHealth
    cmp #$0A
    bcc TallyHealth031F_at0
    ldx #$11
    bra TallyDigitCell031F
TallyHealth031F_at0:
    ldx #$40
    ldy #$54
    lda #$01
    JUMP ClearVramRows031F

; @original TallyHearts031F 6B:956A
; WHAT IT DOES: As TallyHearts3CD: the board's hearts redrawn.
; HOW: TallyHearts3CD's code with this program's cells, bytes and routines.
; Entry: nothing.
TallyHearts031F:
    .a8
    .i8
    CALL MapStageBanks
    jsr TallyDigits031F
    ldx #$22
    jsr TallyDigitCell031F
    lda <zField94
    cmp #$10
    bcc TallyHearts031F_at0
    ldx #$21
    bra TallyDigitCell031F
TallyHearts031F_at0:
    ldx #$40
    ldy #$55
    lda #$01
    JUMP ClearVramRows031F

; @original TallyDigitCell031F 6B:9587
; WHAT IT DOES: As TallyDigitCell3CD: a cell stepped to its end.
; HOW: TallyDigitCell3CD's code with this program's cells, bytes and routines.
; Entry: X the cell.
TallyDigitCell031F:
    .a8
    .i8
    phx
    lda StageMaskBuffer,x
    sta <zTemp00
    txa
    jsr TallyCell031F
    plx
    lda StageMaskBuffer,x
    clc
    adc #$40
    bcs TallyDigitCell031F_at0
    sta StageMaskBuffer,x
    bra TallyDigitCell031F
TallyDigitCell031F_at0:
    rts

; @original TallyEnd031F 6B:9537
; WHAT IT DOES: As TallyEnd3CD: after its wait, the kept health to zField94, zModeDone counted.
; HOW: TallyEnd3CD's code with this program's cells, bytes and routines.
; Entry: nothing.
TallyEnd031F:
    .a8
    .i8
    jsr TallyWait031F
    lda OBJ_WORK_D+85
    sta <zField94
    inc <zModeDone
    rts

; @original TallyReveal031F 6B:9390
; WHAT IT DOES: As TallyReveal3CD, but the reveal's end does not set bit 1 of zPaused: one cell of the board revealed a call.
; HOW: TallyReveal3CD's code without its SMB1. The 16-word write of the glyph into VRAM (SetVramAddressXY031F and the loop) is TallyRevealWrite031F, hardware. 16-bit runs (rep #$20 / sep #$20): zTemp08, zTemp10.
; Entry: nothing.
TallyReveal031F:
    .a8
    .i8
    CALL MapStageBanks
    ldx #$3D
TallyReveal031F_at1:
    lda StageMaskBuffer,x
    bne TallyReveal031F_at0
    dex
    bpl TallyReveal031F_at1
    lda #$40
    sta OBJ_TALLY_WAIT
    jmp TallyNext031F
TallyReveal031F_at0:
    CALL VecNextRandom
    and #$3F
    cmp #$3E
    bcs TallyReveal031F_at0
    tax
    lda StageMaskBuffer,x
    beq TallyReveal031F_at0
    sta <zTemp00
    adc #$40
    sta StageMaskBuffer,x
    bcc TallyReveal031F_at2
    stz StageMaskBuffer,x
TallyReveal031F_at2:
    txa
    and #$3F
    cmp #$0A
    bcc :+
    jmp TallyCell031F
:
    rep #$20
    .a16
    and #$00FF
    asl a                       ; zTemp08-09 := the cell's value * 64 (the original's LSR and ROR of the pair, as a word)
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp08
    sep #$20
    .a8
    lda <zTemp00
    lsr a
    lsr a
    and #$30
    clc
    adc #$80
    rep #$20
    .a16
    and #$00FF
    clc
    adc <zTemp08
    clc
    adc #$5D00                  ; the VRAM address in one 16-bit sum
    sep #$20
    .a8
    tax
    xba
    tay
    lda <zTemp00
    dec a
    and #$3F
    rep #$20
    .a16
    and #$00FF
    asl a                       ; zTemp08-09 := the value * 32 (the original's three LSR and ROR of the pair, as a word)
    asl a
    asl a
    asl a
    asl a
    sta <zTemp08
    clc
    adc #$C034
    sta <zTemp10                ; zTemp10-11 := $C034 plus it
    sep #$20
    .a8
    JUMP TallyRevealWrite031F

; @original TallyWaitPress031F 6B:9500
; WHAT IT DOES: After its wait, bit 1 of zPaused set and the paused step run until it clears that bit; then a wait of $20 and the next step.
; HOW: TallyWaitPress3CD with an SMB1, the call to $8EA0 and its own wait byte.
; Entry: nothing.
TallyWaitPress031F:
    .a8
    .i8
    jsr TallyWait031F
    SMB_KEEP 1, <zPaused
    CALL StagePausedStep
    BBR_KEEP 1, <zPaused, TallyWaitPress031F_at0
    rts
TallyWaitPress031F_at0:
    lda #$20
    sta OBJ_TALLY_WAIT
    jmp TallyNext031F

; @original TallyStockBonus031F 6B:9514
; WHAT IT DOES: After its wait, an extra life (TallyExtraLife031F), the routine at $9103, a wait of $80 and the next step.
; HOW: A BSR, a JSR, a store and a jump.
; Entry: nothing.
TallyStockBonus031F:
    .a8
    .i8
    jsr TallyWait031F
    jsr TallyExtraLife031F
    CALL BlendStageStockRows031F
    lda #$80
    sta OBJ_TALLY_WAIT
    jmp TallyNext031F

; @original TallyExtraLife031F 6B:9524
; WHAT IT DOES: A life more: the player's stock one up in decimal, 99 at most, and sound $48.
; HOW: SED, CLC, ADC, CLD; a store; the sound.
; Entry: nothing.
TallyExtraLife031F:
    .a8
    .i8
    sed
    lda <zStock
    clc
    adc #$01
    bcc TallyExtraLife031F_at0
    lda #$99
TallyExtraLife031F_at0:
    sta <zStock
    cld
    lda #$48
    CALL VecSoundCommand
    rts

; @original TallyWait031F 6B:9542
; WHAT IT DOES: The tally steps' wait: while OBJ_TALLY_WAIT is not 0, one less and the caller's return dropped.
; HOW: TallyWait152D's code on OBJ_TALLY_WAIT.
; Entry: nothing.
TallyWait031F:
    .a8
    .i8
    lda OBJ_TALLY_WAIT
    beq TallyWait031F_at0
    dec OBJ_TALLY_WAIT
    pla
    pla
TallyWait031F_at0:
    rts

; @original StageSubModeTally031F 6B:92F1
; WHAT IT DOES: Sub-mode 6 in the 031D program, the tally after the boss: zWaveCounter counted, the stage's frame, the scroll and objects,
; then the tally's step at zField80 from the eight at $9300.
; HOW: An increment; JSRs to the routines loaded at $8B23 and $8A05; zField80 doubled indexes the table, whose word is jumped
; through.
; Entry: nothing. Exit: as the step leaves them; it is entered with A and X twice zField80, N and Z from it, C its bit 7.
StageSubModeTally031F:
    .a8
    .i8
    inc <zWaveCounter
    CALL StepStageFrame031E
    CALL StepScrollAndRunObjects026E
    lda <zField80
    asl a
    tax
    jmp (TallySteps031F,x)

; @original TallyCount031F 6B:94AB
; WHAT IT DOES: The tally's count: while there is health it is counted into the score (zPlayerHealth down by one, the board's health
; redrawn, 1 point); then after the wait the hearts (zField94 down by one in BCD, redrawn, $10 points). A carry from the
; score gives a life more and puts zStock in StageShownStock. The score's rows are blended, and sound 1 plays every fourth frame. With
; both at 0 the tally goes on two steps with a wait of $C0, or, with the full-health mark at $2ABB set, stays with a wait
; of $40.
; HOW: Decrements; TallyHealth031F, TallyWait031F, TallyHearts031F; the kernel's score add; TallyExtraLife031F by BSR on a
; carry; the routine loaded at $915E.
; Entry: D clear, as the game keeps it. Exit: as the last piece that ran left them.
TallyCount031F:
    .a8
    .i8
    lda <zPlayerHealth
    beq TallyCount031F_at0
    dec <zPlayerHealth
    jsr TallyHealth031F
    lda #$01
    bra TallyCount031F_at1
TallyCount031F_at0:
    jsr TallyWait031F
    lda <zField94
    beq TallyCount031F_at2
    sed
    sec
    sbc #$01
    sta <zField94
    cld
    jsr TallyHearts031F
    lda #$10
TallyCount031F_at1:
    CALL VecAddScoreByte
    bcc TallyCount031F_at3
    jsr TallyExtraLife031F
    lda <zStock
    sta StageShownStock
TallyCount031F_at3:
    CALL BlendStageScoreRows031F
    lda <zWaveCounter
    and #$03
    bne TallyCount031F_at4
    lda #$01
    CALL VecSoundCommand
TallyCount031F_at4:
    rts
TallyCount031F_at2:
    lda #$C0
    sta OBJ_TALLY_WAIT
    inc <zField80
    inc <zField80
    lda OBJ_FRAME+83
    beq TallyCount031F_at5
    dec <zField80
    dec <zField80
    lda #$40
    sta OBJ_TALLY_WAIT
TallyCount031F_at5:
    jmp TallyNext031F

; ---- the overlay's tables, the disc's bytes of sectors 03CD-03D0 and 031D-0320 ----

; the stage frame's seven sub-mode handlers by zGameSubMode (6B:801F)
StageSubModeHandlers3CD:
    .addr StageSubModeStart3CD, StageSubModePlay3CD, StageSubModeDeath3CD, StageSubModeCleared3CD
    .addr StageDeathByStep3CD, StageSubModeOpening3CD, StageSubModeTally3CD

; the play sub-step handlers by zSubStep (6B:8250)
StagePlaySubSteps3CD:
    .addr StageSubStepNoneA3CD, StageSubStepNoneB3CD, StageSubStepDeath3CD, StageSubStepCleared3CD
    .addr StageSubStepFadeOut3CD, StageSubStepFadeOutB3CD, StageSubStepTally3CD

; the death's four phase handlers by zField87 (6B:831F)
StageDeathPhases3CD:
    .addr StageDeathRespawn3CD, StageDeathRespawnB3CD, StageDeathFallLeft3CD, StageDeathFallRight3CD

; the respawned player's step by the facing bit (6B:8346)
StageRespawnSteps3CD:
    .byte $80,$20

; the cleared stage's five step tables' handlers by $84 (6B:8405)
StageClearedTables3CD:
    .addr StageClearedNextStage3CD, StageClearedWalkOut3CD, StageClearedBossWalk3CD, StageClearedLastWalk3CD
    .addr StageClearedEnding3CD

; the walk's scroll step by the side (6B:8439)
StageWalkScrollSteps3CD:
    .byte $01,$FF

; the walking player's X step by the side (6B:843B)
StageWalkXSteps3CD:
    .byte $FF,$01

; the walk's last X by the side (6B:843D)
StageWalkXEnds3CD:
    .byte $70,$90

; the walk back's last X by the side (6B:843F)
StageWalkBackMarks3CD:
    .byte $B0,$50

; the walking player's step back by the side (6B:8441)
StageWalkBackSteps3CD:
    .byte $20,$80

; the walk off's last X by the side (6B:8443)
StageWalkOffMarks3CD:
    .byte $40,$C0

; the walking player's sprite by the character (6B:8453)
StageWalkSprites3CD:
    .byte $47,$01

; the walk out's five step handlers by $85 (6B:8462)
StageClearedWalkOutSteps3CD:
    .addr StageClearedWaitObjects3CD, StageClearedWalk3CD, StageClearedWaitScroll3CD, StageClearedWalkBack3CD
    .addr StageClearedWalkOn3CD

; the step handlers after a boss by $85 (6B:85AD)
StageBossWalkSteps3CD:
    .addr StageBossScrollToDoor3CD, StageBossWaitDoor3CD, StageBossWalkOut3CD

; the last walk's five step handlers by $85 (6B:8644)
StageLastWalkSteps3CD:
    .addr StageClearedWaitObjects3CD, StageClearedFrame3CD, StageClearedWaitScroll3CD, StageClearedClearBit3CD
    .addr StageClearedWalkOff3CD

; the death's seven step handlers by zField80 (6B:8779)
StageDeathSteps3CD:
    .addr StageDeathLeapStart3CD, StageDeathFall3CD, StagePauseCdThenStock3CD, StageWaitThenStep3CD
    .addr EnterStageState3CD, StageStockCheck3CD, StageWaitThenStepTwo3CD

; not zero when the section's raster effect has a second set-up, by effect (6B:886A)
EffectSecondSetUp3CD:
    .byte $00,$00,$00,$01,$00,$01,$01,$01,$01,$01,$01,$00,$01,$01

; the X added to the player's start for the second character by its state less 5 (6B:899A)
StageScreenXAdds3CD:
    .byte $F8,$08,$08,$F8

; the item's frame by zField93 (6B:8B18)
StageItemFrames3CD:
    .byte $00,$00,$0E,$11,$0F,$0D,$10,$13,$12

; the item glow's eight colours (6B:8B31)
StageItemGlowColours3CD:
    .byte $13,$14,$15,$16,$17,$16,$15,$14

; the boss's bar's VRAM addresses, a word each (6B:8C03)
StageBossBarPieces3CD:
    .byte $00,$7E,$40,$7E,$80,$7E,$C0,$7E,$00,$7F,$40,$7F,$80,$7F,$C0,$7F

; the bar erase's mask row by the flash step (6B:8C13)
StageBarEraseMasks3CD:
    .byte $7E,$18,$00,$00,$7E,$3C,$00,$00

; the pause screen's item choices (ten of them; the 152D copy's SoundRatePresets) (6B:8D51)
StagePausedChoices3CD:
    .byte $02,$02,$02,$02,$03,$04,$05,$06,$07,$08

; the pause menu's rows, four bytes a row (6B:8E0D)
StagePausedMenuRows3CD:
    .byte $09,$12,$00,$01,$0A,$12,$00,$01,$0B,$12,$00,$01,$0C,$12,$00,$01
    .byte $0D,$12,$65,$01,$0D,$12,$61,$02,$0D,$12,$62,$02,$06,$0E,$63,$02
    .byte $06,$0E,$64,$01,$07,$0F,$00,$01,$08,$10,$00,$01,$09,$11,$00,$01
    .byte $09,$12,$00,$01

; the opening's objects' speed by step (6B:8EEA)
StageOpeningSpeeds3CD:
    .byte $1C,$04,$03,$02,$01,$00

; the opening's objects' count by step (6B:8EF0)
StageOpeningCounts3CD:
    .byte $00,$10,$10,$10,$10,$20,$3F

; the opening fade's row groups, four bytes a group: VRAM address, rows, step (6B:8EF7)
StageOpeningFadeGroups3CD:
    .byte $00,$6C,$05,$40,$40,$6D,$01,$40,$80,$6D,$05,$80,$C0,$6D,$05,$80

; the row fade's eight byte offsets, the four planes' pairs (6B:8FEA)
StageFadeRowOffsets3CD:
    .byte $00,$01,$20,$21,$40,$41,$60,$61

; the tally's eight step handlers by zField80 (6B:910D)
TallySteps3CD:
    .addr TallyStart3CD, TallyBoard3CD, TallyReveal3CD, TallyPause3CD
    .addr TallyCount3CD, TallyWaitPress3CD, TallyStockBonus3CD, TallyEnd3CD

; the tally board's 62 cells (6B:93A9)
TallyBoardCells3CD:
    .byte $01,$02,$03,$04,$05,$06,$07,$05,$03,$08,$14,$13,$10,$0F,$00,$00
    .byte $00,$00,$01,$00,$0B,$00,$00,$02,$01,$00,$12,$0F,$0C,$19,$1B,$00
    .byte $00,$00,$01,$00,$0B,$00,$02,$01,$01,$00,$16,$17,$00,$0E,$0C,$15
    .byte $0C,$11,$0F,$00,$0D,$17,$16,$1C,$1A,$00,$02,$1C,$18,$00

; the display piece's object by piece (6B:9463)
StagePieceObjects3CD:
    .byte $47,$46,$45,$44,$45,$43,$44,$45

; the display piece's sprite by piece (6B:946B)
StagePieceSprites3CD:
    .byte $01,$00,$15,$04,$03,$00,$16,$17

; the display piece's sprite set by piece (6B:9473)
StagePieceSets3CD:
    .byte $05,$03,$05,$05,$05,$05,$05,$05

; the display piece's X by piece (6B:947B)
StagePieceX3CD:
    .byte $08,$1C,$FF,$70,$58,$80,$80,$80

; the display piece's Y by piece (6B:9483)
StagePieceY3CD:
    .byte $10,$24,$10,$60,$80,$60,$60,$60

; the hit kinds' handlers from kind 1, a word each (6B:961A)
StageHitHandlers3CD:
    .addr HitKindSpawn3CD, HitKindSpawn3CD, HitKindSpawn3CD, HitKindSpawn3CD
    .addr HitKindReport3CD, HitKindFacing3CD, HitKindState3CD, HitKindState3CD
    .addr HitKindSide3CD, HitKindReport3CD, HitKindReport3CD, HitKindState3CD
    .addr HitKindReport3CD, HitKindReport3CD, HitKindReport3CD

; the tile attributes' $80 to $8F handlers, a word each (the original's TileHalfStepsB+1) (6B:97E6)
TileHalfSteps3CD:
    .addr TileSlopeA3CD, TileSlopeB3CD, TileSlopeC3CD, TileSlopeD3CD
    .addr TileSlopeE3CD, TileSlopeF3CD, TileRowDown3CD, TileStepRow3CD
    .addr TileStepRow3CD, TileStepRow3CD, TileStepRow3CD, TileRowDown3CD
    .addr TileStepPair3CD, TileStepPair3CD, TileStepPair3CD, TileStepPair3CD

; the row's move by the attribute less $83, attributes $87 to $8A (6B:988C)
TileStepMoves3CD:
    .byte $FF,$FE,$FD,$FC,$FB,$FA,$F9,$F8

; the row's move for attributes $8C to $8F, a pair each by the attribute less $8C (6B:9894)
TileStepPairMoves3CD:
    .byte $F9,$FA,$FB,$FC,$FD,$FE,$FF,$00

; attribute $80's move of the row in the tile by column (6B:989C)
TileAttr80Moves3CD:
    .byte $00,$00,$01,$01,$02,$02,$03,$03

; attribute $81's row in the tile, 8 by 8 (6B:98A4)
TileAttr81Rows3CD:
    .byte $F8,$F8,$F9,$F9,$FA,$FA,$FB,$FB,$F9,$F9,$FA,$FA,$FB,$FB,$FC,$FC
    .byte $FA,$FA,$FB,$FB,$FC,$FC,$FD,$FD,$FB,$FB,$FC,$FC,$FD,$FD,$FE,$FE
    .byte $FC,$FC,$FD,$FD,$FE,$FE,$FF,$FF,$FD,$FD,$FE,$FE,$FF,$FF,$00,$00
    .byte $FE,$FE,$FF,$FF,$00,$00,$01,$01,$FF,$FF,$00,$00,$01,$01,$02,$02

; attribute $82's row in the tile, 8 by 8 (6B:98E4)
TileAttr82Rows3CD:
    .byte $FC,$FC,$FD,$FD,$FE,$FE,$FF,$FF,$FD,$FD,$FE,$FE,$FF,$FF,$00,$00
    .byte $FE,$FE,$FF,$FF,$00,$00,$01,$01,$FF,$FF,$00,$00,$01,$01,$02,$02
    .byte $00,$00,$01,$01,$02,$02,$03,$03,$01,$01,$02,$02,$03,$03,$04,$04
    .byte $02,$02,$03,$03,$04,$04,$05,$05,$03,$03,$04,$04,$05,$05,$06,$06

; attribute $83's move of the row in the tile by column (6B:9924)
TileAttr83Moves3CD:
    .byte $03,$03,$02,$02,$01,$01,$00,$00

; attribute $84's row in the tile, 8 by 8 (6B:992C)
TileAttr84Rows3CD:
    .byte $FB,$FB,$FA,$FA,$F9,$F9,$F8,$F8,$FC,$FC,$FB,$FB,$FA,$FA,$F9,$F9
    .byte $FD,$FD,$FC,$FC,$FB,$FB,$FA,$FA,$FE,$FE,$FD,$FD,$FC,$FC,$FB,$FB
    .byte $FF,$FF,$FE,$FE,$FD,$FD,$FC,$FC,$00,$00,$FF,$FF,$FE,$FE,$FD,$FD
    .byte $01,$01,$00,$00,$FF,$FF,$FE,$FE,$02,$02,$01,$01,$00,$00,$FF,$FF

; attribute $85's row in the tile, 8 by 8 (the original's TileRowOffsets+4) (6B:996C)
TileAttr85Rows3CD:
    .byte $FF,$FF,$FE,$FE,$FD,$FD,$FC,$FC,$00,$00,$FF,$FF,$FE,$FE,$FD,$FD
    .byte $01,$01,$00,$00,$FF,$FF,$FE,$FE,$02,$02,$01,$01,$00,$00,$FF,$FF
    .byte $03,$03,$02,$02,$01,$01,$00,$00,$04,$04,$03,$03,$02,$02,$01,$01
    .byte $05,$05,$04,$04,$03,$03,$02,$02,$06,$06,$05,$05,$04,$04,$03,$03

; the gate's step handlers by its state, a word each (6B:99BE)
GateSteps3CD:
    .addr GateStart3CD, GateWaitPlayer3CD, GateWaitStep3CD, GateOpen3CD
    .addr GateWaitClear3CD, GateClose3CD, GateStepNone3CD

; the gate's sprite by bit 0 of its packed byte (6B:99DC)
GateSprites3CD:
    .byte $05,$09

; the list added to the gate's frame by bit 0 of its packed byte (6B:99DE)
GateListAdds3CD:
    .byte $61,$5D

; the route's three packed lists: eight bytes, then runs (0, a target, or a count and a byte), $FF at the end (6B:9AD9)
StageUnpackListData3CD:
    .byte $FF,$FF,$01,$02,$FF,$FF,$FF,$FF,$00,$41,$7E,$13,$03,$00,$8E,$7E
    .byte $08,$03,$00,$45,$7F,$08,$03,$04,$08,$01,$03,$01,$08,$00,$56,$7F
    .byte $06,$03,$02,$08,$0C,$03,$FF,$FF,$00,$FF,$FF,$FF,$FF,$FF,$FF,$00
    .byte $11,$7D,$0A,$03,$00,$4D,$7D,$33,$03,$02,$05,$02,$04,$04,$03,$FF
    .byte $FF,$00,$FF,$02,$FF,$FF,$FF,$FF,$00,$11,$7D,$0A,$03,$00,$4D,$7D
    .byte $33,$03,$02,$05,$02,$04,$15,$03,$10,$08,$00,$77,$7F,$01,$03,$FF

; the route's list channel 0 list by zField82 (6B:9D57)
StageRouteListNumbers3CD:
    .byte $80,$81,$82

; the route's script for slot 7 by zField82 twice plus the character (6B:9D5A)
StageRouteScriptNumbers3CD:
    .byte $89,$8C,$8A,$8D,$8B,$8E

; the route's stages, the next by zField82 (6B:9D60)
StageRouteStages3CD:
    .byte $00,$01,$02

; the route's packed list by zField82, a pointer each (6B:9D63)
StageUnpackLists3CD:
    .addr StageUnpackListData3CD, StageUnpackListData3CD+39, StageUnpackListData3CD+64

; the route's row map list by zField82, a pointer each (6B:9D69)
StageRowMapLists3CD:
    .addr StageRowMapData3CD, StageRowMapData3CD+13, StageRowMapData3CD+23

; the row map lists (6B:9D6F)
StageRowMapData3CD:
    .byte $00,$01,$02,$03,$04,$85,$10,$01,$02,$03,$04,$05,$FF,$00,$06,$07
    .byte $08,$09,$0A,$0B,$0C,$0D,$FF,$00,$0C,$0D,$0E,$8F,$10,$10,$11,$12
    .byte $13,$FF

; the stage's screen record by zField83, a pointer each (6B:9D91)
StageScreenRecords3CD:
    .addr StageScreenData3CD, StageScreenData3CD+14, StageScreenData3CD+28, StageScreenData3CD+42
    .addr StageScreenData3CD+56, StageScreenData3CD+70, StageScreenData3CD+84, StageScreenData3CD+98
    .addr StageScreenData3CD+112

; the screen records, fourteen bytes each (6B:9DA3)
StageScreenData3CD:
    .byte $00,$00,$00,$00,$03,$08,$00,$04,$00,$00,$20,$AA,$03,$00,$00,$00
    .byte $00,$00,$04,$08,$00,$05,$00,$00,$20,$AA,$00,$00,$00,$00,$00,$00
    .byte $05,$08,$00,$03,$00,$00,$30,$AA,$00,$00,$00,$01,$00,$00,$00,$08
    .byte $00,$02,$00,$00,$80,$0A,$00,$01,$01,$00,$20,$00,$00,$08,$00,$03
    .byte $00,$00,$80,$CA,$00,$00,$02,$00,$9F,$00,$00,$08,$00,$03,$00,$00
    .byte $80,$CA,$00,$01,$01,$01,$BF,$00,$00,$08,$00,$02,$00,$00,$80,$0A
    .byte $00,$00,$03,$01,$00,$00,$00,$08,$03,$03,$00,$00,$10,$6A,$00,$00
    .byte $02,$01,$00,$00,$00,$08,$00,$02,$00,$00,$EF,$6A,$00,$01

; the level's bytes by zField83: stream (a word), axis, and the event flags' clear (6B:9E21)
StageLevelRecords3CD:
    .byte $4B,$AF,$00,$01,$3B,$B0,$00,$01,$F9,$B0,$00,$01,$11,$B2,$00,$00
    .byte $F9,$B0,$00,$00,$F9,$B0,$00,$00,$11,$B2,$00,$00,$ED,$B2,$00,$00

; the tally's eight step handlers by zField80 (6B:9300)
TallySteps031F:
    .addr TallyStart031F, TallyBoard031F, TallyReveal031F, TallyPause031F
    .addr TallyCount031F, TallyWaitPress031F, TallyStockBonus031F, TallyEnd031F

; the tally screen's first cells, $3E of them (6B:95A0)
TallyCellSource031F:
    .byte $01,$02,$03,$04,$05,$06,$07,$05,$03,$08,$14,$13,$10,$0F,$00,$00
    .byte $00,$00,$01,$00,$0B,$00,$00,$02,$01,$00,$12,$0F,$0C,$19,$1B,$00
    .byte $00,$00,$01,$00,$0B,$00,$02,$01,$01,$00,$16,$17,$00,$0E,$0C,$15
    .byte $0C,$11,$0F,$00,$0D,$17,$16,$1C,$1A,$00,$02,$1C,$18,$00


; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; StageProbePointLists3CD (probe lists of the program at sector 03CD)
; @disc load raw 03DD 71 12
; @disc ptrs StageProbePointLists3CD 71:D756 14
; @disc bytes StageProbePointLists3CDLists 71:D772 208
