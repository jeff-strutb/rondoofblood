; asm/rondo/system/stage_b_census.s converted for the SA-1: the overlay of disc sectors 152D to 1530 (the stage's frame by
; sub-mode, the stage-cleared walks, the pause, the HUD, the opening, the continue screen, the tally, the hit boxes and the
; gate). No read the game makes loads these sectors, so the original's bytes are never in memory; the tables at the end
; are the disc's own bytes of those sectors (logical $8000 to $9FFF of bank $6B), written out. Conventions:
; snes/game/CONVENTIONS.md, snes/game/player_input.s's head; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

; The word arrays reached by the slot in X (or Y), which the original reads as two byte arrays with X as the index: the slot is
; doubled around the access and X (Y) given back. LDA_WORD_X: A the byte, C and V kept, N and Z from A. ADC_WORD_X: A + the
; byte + C, flags as ADC leaves them. STA_WORD_Y: A stored, A and the flags kept.
.macro LDA_WORD_X addr
    phx
    php
    txa
    asl a
    tax
    plp
    lda addr,x
    plx
    ora #$00
.endmacro
.macro ADC_WORD_X addr
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
    adc addr,x
    plx
    ora #$00
.endmacro
.macro STA_WORD_Y addr
    phy
    php
    pha
    tya
    asl a
    tay
    pla
    plp
    sta addr,y
    ply
    ora #$00
.endmacro

; ZERO_FILL addr, len: the HuC6280 block transfer of zeros (TAI from KernelZeros) over len bytes, 1 to 255; A, X, Y and every flag kept.
.macro ZERO_FILL addr, len
    .local fill
    php
    phx
    ldx #len
fill:
    stz addr-1,x
    dex
    bne fill
    plx
    plp
.endmacro

.export StageEntryA152D, StageEntryB152D, StageEntryC152D, StageEntryD152D, StageSubModeStep152D, StageSubModeStart152D
.export StageFadeTimer152D, StagePauseToggle152D, StageModeEventsStep152D, StageSubModePlay152D, StageSubStepNone152D, StageSubStepNoneB152D
.export StageSubStepDeath152D, StageSubStepCleared152D, StageSubStepFadeOut152D, StageSubStepFadeOutB152D, StageSubStepBoss152D, StageSubModeDeath152D
.export StageDeathPhase152D, StageDeathRespawn152D, StageDeathRespawnB152D, StageDeathFallLeft152D, StageDeathFallStart152D, StageDeathFallBackLeft152D
.export StageDeathFallRight152D, StageSubModeCleared152D, StageClearedNextStage152D, StageClearedWalkOut152D, StageClearedWaitObjects152D, StageClearedWalk152D
.export StageClearedWaitScroll152D, StageClearedWalkBack152D, StageClearedWalkOn152D, StageClearedBossWalk152D, StageBossScrollToDoor152D, StageBossWaitDoor152D
.export StageBossWalkOut152D, StageClearedLastWalk152D, StageClearedCount152D, StageClearedWalkOff152D, StageDeathByStep152D, StageDeathLeapStart152D
.export StageDeathFall152D, StagePauseCdThenStock152D, StageStockCheck152D, StageWaitThenStepTwo152D, EnterStageState152D, StageSubModeOpening152D
.export StageLoadRowMap152D, StageRouteSetUpA152D, StageRouteSetUpB152D, StageResetScroll152D, StageLoadScreen152D, StageLevelStart152D
.export DoorHandler152D, DoorHandlerB152D, StageHudStart152D, StageHudStep152D, StageHudSound152D, StageHealthBarAddress152D
.export StageBossBarReset152D, StageBossBar152D, StageBossBarStep152D, StageBossBarAddress152D, StageBossBarFlash152D, StageDigitAddress152D
.export StagePausedSelect152D, StagePausedFrame152D, StageOpeningStart152D, StageOpeningStep152D, StageOpeningFade152D, StageDrawStock152D
.export StageDrawScoreAdd152D, StageDrawScore152D, StageDrawNumber152D, ClearBitRowsFour152D, ContinueStep152D, ContinueReveal152D
.export ContinueDeadFade152D, ContinueMenuStart152D, ContinueMenu152D, ContinueBlink152D, StageSubModeTally152D, TallyStart152D
.export TallyNext152D, TallyBoard152D, TallyDigits152D, TallyPause152D, TallyCount152D, TallyWaitPress152D
.export TallyStockBonus152D, TallyEnd152D, TallyWait152D, TallyDigitCell152D, StageSplitTens152D, StageDrawPiece152D
.export StageObjectHits152D, StageHitTimer152D, StageHitNext152D, StagePlaceHitBoxes152D, StagePlaceHitBox152D, StageHitEvent152D
.export StageHitHandler152D, HitKindSpawn152D, HitKindFacing152D, HitKindState152D, HitKindSide152D, StageProbePoints152D
.export StageProbeAgain152D, GateObjectStep152D, GateStart152D, GateWaitPlayer152D, GateWaitStep152D, GateOpen152D
.export GateWaitClear152D, GateClose152D

.segment "CODE"
.a8
.i8

; @original StageEntryA152D 6B:8000
; WHAT IT DOES: The overlay's entry at $8000: goes to StageSubModeStep152D, the stage's frame by sub-mode.
; HOW: One jump, no frame of its own.
; Entry, exit: as StageSubModeStep152D.
StageEntryA152D:
.a8
.i8
    jmp StageSubModeStep152D


; @original StageEntryB152D 6B:8003
; WHAT IT DOES: The overlay's entry at $8003: goes to ContinueStep152D, the continue screen's frame by zGameSubMode.
; HOW: One jump, no frame of its own.
; Entry, exit: as ContinueStep152D.
StageEntryB152D:
.a8
.i8
    jmp ContinueStep152D


; @original StageEntryC152D 6B:8006
; WHAT IT DOES: The overlay's entry at $8006: goes to ProbeTile152D, the tile probe at $96C6.
; HOW: One jump, no frame of its own.
; Entry, exit: as ProbeTile152D.
StageEntryC152D:
.a8
.i8
    JUMP ProbeTile152D


; @original StageEntryD152D 6B:8009
; WHAT IT DOES: The overlay's entry at $8009: goes to ClearBitRowsFour152D at $8E72.
; HOW: One jump, no frame of its own.
; Entry, exit: as ClearBitRowsFour152D.
StageEntryD152D:
.a8
.i8
    jmp ClearBitRowsFour152D


; @original StageSubModeStep152D 6B:800C
; WHAT IT DOES: The stage's frame: runs the handler of the sub-mode zGameSubMode holds, from the table of seven at
; $8013 (0 the start, 1 play, 2 the player's death, 3 the stage cleared, 4 the death, 5 and 6).
; HOW: The sub-mode doubled indexes the table, whose word is jumped through.
; Entry: nothing. Exit: as the handler leaves them; it is entered with A and X twice the sub-mode, N and Z from it,
; C the sub-mode's bit 7.
StageSubModeStep152D:
.a8
.i8
    lda <zGameSubMode
    asl a
    tax
    jmp (StageSubModes152D,x)


; @original StageSubModeStart152D 6B:8034
; WHAT IT DOES: Sub-mode 0, the stage's start: sets the stage up (the kernel's piece at $4006, the route's pieces, the
; row map, the screen, the overlay at $A000's start, the display, the opening, the level), clears the pause and the
; fade, and goes on to sub-mode 1; zField86 takes zField83. When zField8E's bit 0 is clear the stage goes straight to
; sub-mode 5 instead, with the count at $3310 one less; otherwise, unless zStage is negative, the kernel's piece at
; $407B runs last.
; HOW: Calls in turn $4006, StageRouteSetUpA152D, StageRouteSetUpB152D, StageLoadRowMap152D, StageResetScroll152D,
; MapOverlayBanks5And6, $A003, StageHudStart152D, StageOpeningStart152D and StageLevelStart152D.
; Entry: nothing. Exit, sub-mode 5: A 5, N and Z from the count's decrement. Else: A zStage, N and Z from it, or as
; $407B leaves them; X, Y, C and V as the last piece left them.
StageSubModeStart152D:
.a8
.i8
    CALL VecResetGameState
    jsr StageRouteSetUpA152D
    jsr StageRouteSetUpB152D
    jsr StageLoadRowMap152D
    jsr StageResetScroll152D
    CALL MapOverlayBanks5And6At8021
    CALL PlayerProgramStart
    jsr StageHudStart152D
    jsr StageOpeningStart152D
    jsr StageLevelStart152D
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    lda <zField83
    sta <zField86
    BBR_KEEP 0, <zField8E, StageSubModeStart152D_at0
    lda <zStage
    bmi StageSubModeStart152D_at1
    CALL VecCdPlayAgain
StageSubModeStart152D_at1:
    rts
StageSubModeStart152D_at0:
    lda #$05
    sta <zGameSubMode
    dec OBJ_WORK_B+16
    rts


; @original StageFadeTimer152D 6B:806F
; WHAT IT DOES: Counts down the stage's fade at $9B by two a frame. On the step that reaches one it marks the fade as
; running ($3C 1) and, unless zField8E's bits 3 or 4 are set, starts the card's CD fade of type $0C; on the steps after
; it clears the mark and, unless bit 4 is set, sends the sound at $9D (bit 3 set) or the CD fade of type 0.
; HOW: Two decrements of $9B with a test after each; bit tests of zField8E; the sound hook at $401B or cd_fade, reached
; by a tail jump.
; Entry: nothing. Exit: A the count first read (0: N and Z from it), or the value the last test loaded; N and Z from
; the last decrement or test; after the sound or the fade, as they leave them.
StageFadeTimer152D:
.a8
.i8
    lda <zFadeCount
    beq StageFadeTimer152D_at0
    dec <zFadeCount
    beq StageFadeTimer152D_at1
    dec <zFadeCount
    stz <zFadeActive
    BBS_KEEP 4, <zField8E, StageFadeTimer152D_at0
    BBS_KEEP 3, <zField8E, StageFadeTimer152D_at2
    CLA_KEEP
    JUMP BiosCdFade
StageFadeTimer152D_at2:
    lda <zFadeSound
    JUMP VecSoundCommand
StageFadeTimer152D_at1:
    lda #$01
    sta <zFadeActive
    lda <zField8E
    and #$18
    bne StageFadeTimer152D_at0
    lda #$0C
    JUMP BiosCdFade
StageFadeTimer152D_at0:
    rts


; @original StagePauseToggle152D 6B:809A
; WHAT IT DOES: Pauses or unpauses the stage when the first pad's button 8 (Run) is pressed, unless the fade is
; running or zPaused's bit 1 holds the pause.
; HOW: $3C XOR 1 must not be zero; BiosJoyTrigger's bit 3; zPaused's bit 1 clear; zPaused XOR 3.
; Entry: nothing. Exit: A the last value loaded or computed, N and Z from it (the bit test leaves A the pad's bit).
; X, Y, C and V kept.
StagePauseToggle152D:
.a8
.i8
    lda <zFadeActive
    eor #$01
    beq StagePauseToggle152D_at0
    lda BiosJoyTrigger
    and #$08
    beq StagePauseToggle152D_at0
    BBS_KEEP 1, <zPaused, StagePauseToggle152D_at0
    lda <zPaused
    eor #$03
    sta <zPaused
StagePauseToggle152D_at0:
    rts


; @original StageModeEventsStep152D 6B:80B1
; WHAT IT DOES: Counts the wave and steps zModeEvents: $11 added, wrapped below $50 by its low nibble; a low pair that
; reaches 3 carries into the next pair, and a second pair that reaches 3 clears the low nibble.
; HOW: An add and compares on the byte, written back after each change.
; Entry: nothing. Exit: A the last value masked, N and Z from the last compare or mask; C from the last compare; V
; from the add. X and Y kept.
StageModeEventsStep152D:
.a8
.i8
    inc <zWaveCounter
    lda <zModeEvents
    clc
    adc #$11
    cmp #$50
    bcc StageModeEventsStep152D_at0
    and #$0F
StageModeEventsStep152D_at0:
    sta <zModeEvents
    and #$03
    cmp #$03
    bne StageModeEventsStep152D_at1
    inc <zModeEvents
    lda <zModeEvents
    and #$0C
    cmp #$0C
    bne StageModeEventsStep152D_at1
    lda <zModeEvents
    and #$F0
    sta <zModeEvents
StageModeEventsStep152D_at1:
    rts


; @original StageSubModePlay152D 6B:80D7
; WHAT IT DOES: Sub-mode 1, the stage in play: the fade and the pause; paused, the paused frame (StagePausedFrame152D)
; runs instead. Else the events step and the overlay at $A000's frame; unless a sub-step is asked for, the overlay's
; pieces, the overlays' frame, the objects' hits and the display; then the sub-step zSubStep held (cleared) runs from
; the table at $8112.
; HOW: Calls StageFadeTimer152D and StagePauseToggle152D; jumps to StagePausedFrame152D; calls StageModeEventsStep152D,
; MapOverlayBanks5And6, $A000, then $A006, MapOverlayBank7, $A08D, MapOverlayBanks5And6, $A009, StageOverlayFrame152D,
; StageObjectHits152D and StageHudStep152D; the sub-step doubled indexes the table.
; Entry: nothing. Exit: as the sub-step's handler leaves them; it is entered with A and X twice the sub-step, N and Z
; from it, C its bit 7. Paused: as StagePausedFrame152D.
; (MapOverlayBank7) or base+8 (with base+9 under MPR6, before the object run). Every stage scene loads both banks
; with its own program, so calls into them are named from this by offset. Nothing loads these programs, so what is
; there is what another scene left
StageSubModePlay152D:
.a8
.i8
    jsr StageFadeTimer152D
    jsr StagePauseToggle152D
    lda <zPaused
    beq StageSubModePlay152D_at0
    jmp StagePausedFrame152D
StageSubModePlay152D_at0:
    jsr StageModeEventsStep152D
    CALL MapOverlayBanks5And6At8021
    CALL PlayerProgramFrame
    lda <zSubStep
    bne StageSubModePlay152D_at1
    CALL PlayerOvlMoved
    CALL MapOverlayBank7At802C
    CALL CameraStep
    CALL MapOverlayBanks5And6At8021
    CALL PlayerProgramObjects
    CALL StageOverlayFrame152D
    jsr StageObjectHits152D
    jsr StageHudStep152D
StageSubModePlay152D_at1:
    lda <zSubStep
    stz <zSubStep
    asl a
    tax
    jmp (StagePlaySubSteps152D,x)


; @original StageSubStepNone152D 6B:8120
; WHAT IT DOES: Sub-step 0: nothing.
; HOW: RTS.
; Entry: nothing. Exit: everything kept.
StageSubStepNone152D:
.a8
.i8
    rts


; @original StageSubStepNoneB152D 6B:8121
; WHAT IT DOES: Sub-step 1: nothing.
; HOW: RTS.
; Entry: nothing. Exit: everything kept.
StageSubStepNoneB152D:
.a8
.i8
    rts


; @original StageSubStepDeath152D 6B:8122
; WHAT IT DOES: Sub-step 2, the player died: sub-mode 2 with zField80, zField89 and the fall's step cleared, the
; overlay at $A000's piece at $A067, the forced presses cleared; when TimeSlowMode is set it is cleared and the fade
; starts again from 2.
; HOW: Stores; MapOverlayBank7 and $A067; a jump into StageFadeTimer152D.
; Entry: nothing. Exit: A TimeSlowMode (0), N and Z from it, the rest as $A067 left them; else as StageFadeTimer152D.
StageSubStepDeath152D:
.a8
.i8
    lda #$02
    sta <zGameSubMode
    stz <zField80
    stz <zField89
    CALL MapOverlayBank7At802C
    CALL ClearScrollSpeeds
    stz PadForcedPress
    stz PadForcedPressB
    stz <zFallStep
    lda TimeSlowMode
    bne StageSubStepDeath152D_at0
    rts
StageSubStepDeath152D_at0:
    stz TimeSlowMode
    lda #$02
    sta <zFadeCount
    jmp StageFadeTimer152D


; @original StageSubStepCleared152D 6B:8148
; WHAT IT DOES: Sub-step 3, the stage cleared: sub-mode 3 with its step 0, its table at $84 picked by zField8C (none:
; 2; 3 or 4: 3; else 1, with $2743 set to 1); the overlay at $A000's piece at $A067, the forced presses and
; TimeSlowMode cleared.
; HOW: Compares of zField8C; stores; MapOverlayBank7 and $A067.
; Entry: nothing. Exit: as $A067 left them.
StageSubStepCleared152D:
.a8
.i8
    lda <zField8C
    beq StageSubStepCleared152D_at0
    ldx #$01
    stx StageDoorHeld
    cmp #$03
    beq StageSubStepCleared152D_at1
    cmp #$04
    beq StageSubStepCleared152D_at1
    lda #$01
    bra StageSubStepCleared152D_at2
StageSubStepCleared152D_at1:
    lda #$03
    bra StageSubStepCleared152D_at2
StageSubStepCleared152D_at0:
    lda #$02
StageSubStepCleared152D_at2:
    sta <zClearKind
    lda #$03
    sta <zGameSubMode
    stz <zField85
    CALL MapOverlayBank7At802C
    CALL ClearScrollSpeeds
    stz PadForcedPress
    stz PadForcedPressB
    stz TimeSlowMode
    rts


; @original StageSubStepFadeOut152D 6B:817B
; WHAT IT DOES: Sub-step 4: sub-mode 4 with zField80 and zField89 cleared, and the overlay at $A000's piece at $A067.
; HOW: Stores; MapOverlayBank7 and $A067.
; Entry: nothing. Exit: as $A067 left them.
StageSubStepFadeOut152D:
.a8
.i8
    lda #$04
    sta <zGameSubMode
    stz <zField80
    stz <zField89
    CALL MapOverlayBank7At802C
    CALL ClearScrollSpeeds
    rts


; @original StageSubStepFadeOutB152D 6B:818A
; WHAT IT DOES: Sub-step 5: sub-mode 4 entered at its step 5 (zField80 5, zField89 cleared), and the overlay at $A000's
; piece at $A067.
; HOW: Stores; MapOverlayBank7 and $A067.
; Entry: nothing. Exit: as $A067 left them.
StageSubStepFadeOutB152D:
.a8
.i8
    lda #$04
    sta <zGameSubMode
    lda #$05
    sta <zField80
    stz <zField89
    CALL MapOverlayBank7At802C
    CALL ClearScrollSpeeds
    rts


; @original StageSubStepBoss152D 6B:819B
; WHAT IT DOES: Sub-step 6: sub-mode 6 with zField80, zField89 and the fall's step cleared, the overlay at $A000's
; piece at $A067, the forced presses cleared, the player's step at $3358 0 and its count at $3310 $40; when
; TimeSlowMode is set it is cleared and the fade starts again from 2.
; HOW: Stores; MapOverlayBank7 and $A067; a jump into StageFadeTimer152D.
; Entry: nothing. Exit: A TimeSlowMode (0), N and Z from it, the rest as $A067 left them; else as StageFadeTimer152D.
StageSubStepBoss152D:
.a8
.i8
    lda #$06
    sta <zGameSubMode
    stz <zField80
    stz <zField89
    CALL MapOverlayBank7At802C
    CALL ClearScrollSpeeds
    stz PadForcedPress
    stz PadForcedPressB
    stz <zFallStep
    stz OBJ_WORK_C
    lda #$40
    sta OBJ_WORK_B+16
    lda TimeSlowMode
    bne StageSubStepBoss152D_at0
    rts
StageSubStepBoss152D_at0:
    stz TimeSlowMode
    lda #$02
    sta <zFadeCount
    jmp StageFadeTimer152D


; @original StageSubModeDeath152D 6B:81C9
; WHAT IT DOES: Sub-mode 2, the player's death: sound command $FF, then the death's phase; once the phase has put the
; stage back in sub-mode 1, the overlay at $A000's piece at $A015 and the level's start.
; HOW: The sound hook at $401B; StageDeathPhase152D; a compare of zGameSubMode; MapOverlayBanks5And6, $A015 and a jump
; to StageLevelStart152D.
; Entry: nothing. Exit: A zGameSubMode, N, Z and C from its compare with 1; else as StageLevelStart152D.
StageSubModeDeath152D:
.a8
.i8
    lda #$FF
    CALL VecSoundCommand
    jsr StageDeathPhase152D
    lda <zGameSubMode
    cmp #$01
    beq StageSubModeDeath152D_at0
    rts
StageSubModeDeath152D_at0:
    CALL MapOverlayBanks5And6At8021
    CALL PlayerProgramClearObjects
    jmp StageLevelStart152D


; @original StageDeathPhase152D 6B:81E1
; WHAT IT DOES: The death's phase by zField87, from the table of four at $81E8.
; HOW: zField87 doubled indexes the table, whose word is jumped through.
; Entry: nothing. Exit: as the phase leaves them; it is entered with A and X twice zField87, N and Z from it, C its
; bit 7.
StageDeathPhase152D:
.a8
.i8
    lda <zField87
    asl a
    tax
    jmp (StageDeathPhases152D,x)


; @original StageDeathRespawn152D 6B:81F0
; WHAT IT DOES: Phase 0 of the death: the player put back and the stage in play again (sub-mode 1), the player's count
; at $3310 $18 and its step at $3358 from the two at $8209 by the facing bit of the byte at $2818.
; HOW: StageResetScroll152D; stores; one table read.
; Entry: nothing. Exit: A the step, X the facing bit, N and Z from A; Y, C and V as StageResetScroll152D left them.
StageDeathRespawn152D:
.a8
.i8
    jsr StageResetScroll152D
    lda #$01
    sta <zGameSubMode
    lda #$18
    sta OBJ_WORK_B+16
    lda OBJ_SUBSTATE+24
    and #$01
    tax
    lda StageRespawnSteps152D,x
    sta OBJ_WORK_C
    rts


; @original StageDeathRespawnB152D 6B:820B
; WHAT IT DOES: Phase 1 of the death: as phase 0 (the same bytes, the same table at $8209).
; HOW: StageResetScroll152D; stores; one table read.
; Entry: nothing. Exit: as StageDeathRespawn152D.
StageDeathRespawnB152D:
.a8
.i8
    jsr StageResetScroll152D
    lda #$01
    sta <zGameSubMode
    lda #$18
    sta OBJ_WORK_B+16
    lda OBJ_SUBSTATE+24
    and #$01
    tax
    lda StageRespawnSteps152D,x
    sta OBJ_WORK_C
    rts


; @original StageDeathFallLeft152D 6B:8224
; WHAT IT DOES: Phase 2 of the death, the fall to the left, by the fall's step at $88: step 0 sets the player's Y
; ($2D28 $40, $2CE0 1) and runs on into StageDeathFallStart152D; step 1 moves the player while it is shown and left
; of X $10, else ends through $A01E; step 2 puts the player back (StageResetScroll152D, sub-mode 1, the count at $3310
; $20, the step at $3358 $20).
; HOW: Two decrements of the step's copy in A; the pieces of the overlay at $A000 at $A01B, $A012 and $A01E.
; Entry: nothing. Exit, step 0: as StageDeathFallStart152D. Step 1, the step counted: A the player's X, N and Z from
; the increment, C from the compare; else as $A01E leaves them. Step 2: A $20, N and Z from it, the rest as
; StageResetScroll152D left them.
StageDeathFallLeft152D:
.a8
.i8
    lda <zFallStep
    dec a
    beq StageDeathFallStart152D_at2
    dec a
    beq StageDeathFallBackLeft152D
    lda #$40
    sta OBJ_Y_FRAC
    lda #$01
    sta OBJ_Y+32


; @original StageDeathFallStart152D 6B:8236
; WHAT IT DOES: The fall's first step: the overlay at $A000's pieces at $A018 (with A 0) and $A012, and the fall's
; step at $88 counted.
; HOW: MapOverlayBanks5And6, $A018, $A012; an increment of $88.
; Entry: nothing. Exit: N and Z from the step's increment; A, X, Y, C and V as $A012 left them.
StageDeathFallStart152D:
.a8
.i8
    CALL MapOverlayBanks5And6At8021
    lda #$00
    CALL PlayerProgramSetAnimation
    CALL PlayerProgramAnimationSound
    bra StageDeathFallStart152D_at0
StageDeathFallStart152D_at2:
    CALL MapOverlayBanks5And6At8021
    CALL PlayerProgramAnimationTick
    CALL PlayerProgramAnimationSound
    lda OBJ_SPRITE_ATTR+24
    beq StageDeathFallStart152D_at1
    lda OBJ_X+17
    cmp #$10
    bcs StageDeathFallStart152D_at0
StageDeathFallStart152D_at1:
    CLX_KEEP
    JUMP PlayerProgramApplyVelocity
StageDeathFallStart152D_at0:
    inc <zFallStep
    rts


; @original StageDeathFallBackLeft152D 6B:825F
; WHAT IT DOES: The left fall's last step, reached from StageDeathFallLeft152D: the screen and the player put back
; (StageResetScroll152D), sub-mode 1, the count at $3310 $20 and the step at $3358 $20.
; HOW: StageResetScroll152D; stores.
; Entry: nothing. Exit: A $20, N and Z from it; X, Y, C and V as StageResetScroll152D left them.
StageDeathFallBackLeft152D:
.a8
.i8
    jsr StageResetScroll152D
    lda #$01
    sta <zGameSubMode
    lda #$20
    sta OBJ_WORK_B+16
    lda #$20
    sta OBJ_WORK_C
    rts


; @original StageDeathFallRight152D 6B:8271
; WHAT IT DOES: Phase 3 of the death, the fall to the right, by the fall's step at $88: step 0 sets the player's Y
; ($2D28 $C0, $2CE0 $FE) and calls StageDeathFallStart152D, then moves the player as step 1 does; step 1 moves the
; player while it is shown and left of X $F0, else ends through $A01E; step 2 puts the player back
; (StageResetScroll152D, sub-mode 1, the count at $3310 $20, the step at $3358 $80).
; HOW: Two decrements of the step's copy in A; StageDeathFallStart152D; the pieces of the overlay at $A000 at $A01B,
; $A012 and $A01E.
; Entry: nothing. Exit, steps 0 and 1, the step counted: A the player's X, N and Z from the increment, C from the
; compare; else as $A01E leaves them. Step 2: A $80, N and Z from it, the rest as StageResetScroll152D left them.
StageDeathFallRight152D:
.a8
.i8
    lda <zFallStep
    dec a
    beq StageDeathFallRight152D_at0
    dec a
    beq StageDeathFallRight152D_at1
    lda #$C0
    sta OBJ_Y_FRAC
    lda #$FE
    sta OBJ_Y+32
    jsr StageDeathFallStart152D
StageDeathFallRight152D_at0:
    CALL MapOverlayBanks5And6At8021
    CALL PlayerProgramAnimationTick
    CALL PlayerProgramAnimationSound
    lda OBJ_SPRITE_ATTR+24
    beq StageDeathFallRight152D_at2
    lda OBJ_X+17
    cmp #$F0
    bcc StageDeathFallRight152D_at3
StageDeathFallRight152D_at2:
    CLX_KEEP
    JUMP PlayerProgramApplyVelocity
StageDeathFallRight152D_at3:
    inc <zFallStep
    rts
StageDeathFallRight152D_at1:
    jsr StageResetScroll152D
    lda #$01
    sta <zGameSubMode
    lda #$20
    sta OBJ_WORK_B+16
    lda #$80
    sta OBJ_WORK_C
    rts


; @original StageSubModeCleared152D 6B:82B4
; WHAT IT DOES: Sub-mode 3, the stage cleared: the events step, then the step of the table $84 picked (the next stage's
; start, the walk out, the boss's walk out, the walk out after the boss) from the four at $82BE.
; HOW: StageModeEventsStep152D; $84 doubled indexes the table, whose word is jumped through.
; Entry: nothing. Exit: as the step leaves them; it is entered with A and X twice $84, N and Z from it, C its bit 7.
StageSubModeCleared152D:
.a8
.i8
    jsr StageModeEventsStep152D
    lda <zClearKind
    asl a
    tax
    jmp (StageClearedTables152D,x)


; @original StageClearedNextStage152D 6B:82C6
; WHAT IT DOES: The cleared stage's first table: the next stage set up as the start does (the kernel's piece at $4009,
; the route's pieces, the row map, the screen, the display, zField8A 2, the overlay at $A000's start, the level) and
; put in play, sub-mode 1,
; unpaused, zField86 zField83.
; HOW: Calls in turn $4009, StageRouteSetUpA152D, StageRouteSetUpB152D, StageLoadRowMap152D, StageResetScroll152D,
; StageHudStart152D, MapOverlayBanks5And6, $A003 and StageLevelStart152D.
; Entry: nothing. Exit: A zField83, N and Z from it; X, Y, C and V as StageLevelStart152D left them.
StageClearedNextStage152D:
.a8
.i8
    CALL VecClearScreenState
    jsr StageRouteSetUpA152D
    jsr StageRouteSetUpB152D
    jsr StageLoadRowMap152D
    jsr StageResetScroll152D
    jsr StageHudStart152D
    lda #$02
    sta <zField8A
    CALL MapOverlayBanks5And6At8021
    CALL PlayerProgramStart
    jsr StageLevelStart152D
    stz <zPaused
    lda #$01
    sta <zGameSubMode
    lda <zField83
    sta <zField86
    rts


; @original StageClearedWalkOut152D 6B:82FC
; WHAT IT DOES: The cleared stage's second table: its step at $85 from the five at $8303 (the wait for the objects,
; the walk, the scroll's wait, the walk back, the walk on to the next stage).
; HOW: $85 doubled indexes the table, whose word is jumped through.
; Entry: nothing. Exit: as the step leaves them; it is entered with A and X twice $85, N and Z from it, C its bit 7.
StageClearedWalkOut152D:
.a8
.i8
    lda <zField85
    asl a
    tax
    jmp (StageClearedWalkOutSteps152D,x)


; @original StageClearedWaitObjects152D 6B:830D
; WHAT IT DOES: A step of the cleared stage: the overlay at $A000's pieces at $A009 and $A08D and the scroll, then,
; once no object slot from $40 down to 1 holds a state from 1 to $7F in the column at $27D0, $2743 cleared and the
; step counted.
; HOW: MapOverlayBanks5And6, $A009, MapOverlayBank7, $A08D, StageOverlayFrame152D; a loop down X; a store and an
; increment.
; Entry: nothing. Exit, an object still busy: A its state, X its slot, N and Z from A. Else: X 0, N and Z from the
; step's increment; A, Y, C and V as StageOverlayFrame152D left them.
StageClearedWaitObjects152D:
.a8
.i8
    CALL MapOverlayBanks5And6At8021
    CALL PlayerProgramObjects
    CALL MapOverlayBank7At802C
    CALL CameraStep
    CALL StageOverlayFrame152D
    ldx #$40
StageClearedWaitObjects152D_at1:
    lda OBJ_STATE+40,x
    bmi StageClearedWaitObjects152D_at0
    bne StageClearedWaitScroll152D_at0
StageClearedWaitObjects152D_at0:
    dex
    bne StageClearedWaitObjects152D_at1
    stz StageDoorHeld
    inc <zField85
    rts


; @original StageClearedWalk152D 6B:832E
; WHAT IT DOES: A step of the cleared stage: the player walks the scroll ($3E74 the step from $82F0 by the side,
; $3E6C and $3E00 cleared, its X moved by $82F2); when its X reaches the side's end ($82F4) the overlay at $A000's
; piece at $A067 runs, $3E74 is cleared and the step counted.
; HOW: The side from zField8C; table reads, an add; MapOverlayBank7, $A08D, StageOverlayFrame152D, $A321; a compare.
; Entry: nothing. Exit, short of the end: A the X, N, Z and C from the compare, Y the side. At the end: N and Z from
; the step's increment, the rest as $A067 left them.
StageClearedWalk152D:
.a8
.i8
    lda <zField8C
    dec a
    and #$01
    tay
    lda StageWalkScrollSteps152D,y
    sta ScrollStepY+12
    stz ScrollColumnBlocks+6
    stz ScrollXFrac
    lda OBJ_X+17
    clc
    adc StageWalkXSteps152D,y
    sta OBJ_X+17
    CALL MapOverlayBank7At802C
    CALL CameraStep
    CALL StageOverlayFrame152D
    CALL StageOverlayWindow_321
    lda <zField8C
    dec a
    and #$01
    tay
    lda OBJ_X+17
    cmp StageWalkXEnds152D,y
    beq StageClearedWalk152D_at0
    rts
StageClearedWalk152D_at0:
    CALL MapOverlayBank7At802C
    CALL ClearScrollSpeeds
    stz ScrollStepY+12
    inc <zField85
    rts


; @original StageClearedWaitScroll152D 6B:8371
; WHAT IT DOES: A step of the cleared stage: the scroll and the overlay at $A000's piece at $A321; once zField8C is
; negative the step is counted.
; HOW: StageOverlayFrame152D, $A321; a test of zField8C; an increment.
; Entry: nothing. Exit: A zField8C, N and Z from it, or from the step's increment; X, Y, C and V as $A321 left them.
StageClearedWaitScroll152D:
.a8
.i8
    CALL StageOverlayFrame152D
    CALL StageOverlayWindow_321
    lda <zField8C
    bpl StageClearedWaitScroll152D_at0
    inc <zField85
StageClearedWaitScroll152D_at0:
    rts


; @original StageClearedWalkBack152D 6B:837E
; WHAT IT DOES: A step of the cleared stage: the player walks back (its count at $3310 $E0, its step at $3358 from
; $82F8 by the side, the overlay at $A000's frame at $A000, its X moved back by $82F2); when the X reaches the side's
; mark ($82F6) zField8C loses bit 7, the player stops, zField8A is 2, the overlay's piece at $A003 runs and the step is
; counted.
; HOW: The side from zField8C; table reads; MapOverlayBanks5And6, $A000; a subtract and a compare; stores, $A003.
; Entry: nothing. Exit, short of the mark: A the X, N, Z and C from the compare, V from the subtract, Y the side. At
; the mark: N and Z from the step's increment, the rest as $A003 left them.
StageClearedWalkBack152D:
.a8
.i8
    lda #$E0
    sta OBJ_WORK_B+16
    lda <zField8C
    dec a
    and #$01
    tay
    lda StageWalkBackSteps152D,y
    sta OBJ_WORK_C
    CALL MapOverlayBanks5And6At8021
    CALL PlayerProgramFrame
    lda <zField8C
    dec a
    and #$01
    tay
    lda OBJ_X+17
    sec
    sbc StageWalkXSteps152D,y
    sta OBJ_X+17
    cmp StageWalkBackMarks152D,y
    beq StageClearedWalkBack152D_at0
    rts
StageClearedWalkBack152D_at0:
    lda <zField8C
    and #$7F
    sta <zField8C
    stz OBJ_WORK_B+16
    stz OBJ_WORK_C
    lda #$02
    sta <zField8A
    CALL PlayerProgramStart
    inc <zField85
    rts


; @original StageClearedWalkOn152D 6B:83C1
; WHAT IT DOES: The cleared stage's last step: the player walks on with the scroll until its X low byte at $3E08 is 0;
; then the next stage: below zField8C 5 the next of the route's stages from the table at $9A5F (zField82 counted, into
; zField83 and zField86), else zField83 counted; zField8E's bit 1 set; the stage's tables, rows and objects set up
; again (the first and the last only below 5), the scroll's bytes at $3E00 and $3E54 cleared from KernelZeros, the
; screen loaded; zField8C and the pause cleared and the stage in play, sub-mode 1.
; HOW: The walk's push and frame as StageClearedWalk152D; StageRouteSetUpA152D, StageRouteSetUpB152D,
; StageLoadRowMap152D, two TAI, StageLoadScreen152D, StageLevelStart152D.
; Entry: nothing. Exit, walking: A $3E08, N and Z from it, the rest as $A321 left them. Else: A 1, N and Z from it;
; X, Y, C and V as the last piece left them, C from the compare when StageLevelStart152D did not run.
StageClearedWalkOn152D:
.a8
.i8
    lda <zField8C
    dec a
    and #$01
    tay
    lda StageWalkScrollSteps152D,y
    sta ScrollStepY+12
    stz ScrollColumnBlocks+6
    lda OBJ_X+17
    clc
    adc StageWalkXSteps152D,y
    sta OBJ_X+17
    CALL MapOverlayBank7At802C
    CALL CameraStep
    CALL StageOverlayFrame152D
    CALL StageOverlayWindow_321
    lda ScrollX
    beq StageClearedWalkOn152D_at0
    rts
StageClearedWalkOn152D_at0:
    lda <zField8C
    cmp #$05
    bcs StageClearedWalkOn152D_at1
    inc <zField82
    lda <zField82
    tay
    lda StageRouteStages152D,y
    sta <zField83
    sta <zField86
    bra StageClearedWalkOn152D_at2
StageClearedWalkOn152D_at1:
    inc <zField83
StageClearedWalkOn152D_at2:
    SMB_KEEP 1, <zField8E
    lda <zField8C
    cmp #$05
    bcs StageClearedWalkOn152D_at3
    jsr StageRouteSetUpA152D
StageClearedWalkOn152D_at3:
    jsr StageRouteSetUpB152D
    jsr StageLoadRowMap152D
    ZERO_FILL ScrollXFrac, $30
    jsr StageClearScrollState152D
    jsr StageLoadScreen152D
    lda <zField8C
    cmp #$05
    bcs StageClearedWalkOn152D_at4
    jsr StageLevelStart152D
StageClearedWalkOn152D_at4:
    stz <zField8C
    stz <zPaused
    lda #$01
    sta <zGameSubMode
    rts


; @original StageClearedBossWalk152D 6B:8436
; WHAT IT DOES: The cleared stage's third table, after a boss: the fade's countdown, then its step at $85 from the
; three at $8440 (the scroll to the boss's door, the wait for the door, the walk out).
; HOW: StageFadeTimer152D; $85 doubled indexes the table, whose word is jumped through.
; Entry: nothing. Exit: as the step leaves them; it is entered with A and X twice $85, N and Z from it, C its bit 7.
StageClearedBossWalk152D:
.a8
.i8
    jsr StageFadeTimer152D
    lda <zField85
    asl a
    tax
    jmp (StageBossWalkSteps152D,x)


; @original StageBossScrollToDoor152D 6B:8446
; WHAT IT DOES: A step after the boss: the overlay at $A000's piece at $A009, the scroll stepped by 1 with the player's
; X one less, the scroll frame; once ScrollXHi is 4 the overlay's piece at $A067 runs, the scroll's steps are cleared,
; sound command $3D is sent and the step counted.
; HOW: MapOverlayBanks5And6, $A009; stores and a decrement; MapOverlayBank7, $A08D, StageOverlayFrame152D; a compare;
; MapOverlayBank7, $A067, the sound hook at $401B.
; Entry: nothing. Exit, short of 4: A ScrollXHi, N, Z and C from the compare, the rest as StageOverlayFrame152D left
; them. Else: N and Z from the step's increment, the rest as the sound hook left them.
StageBossScrollToDoor152D:
.a8
.i8
    CALL MapOverlayBanks5And6At8021
    CALL PlayerProgramObjects
    lda #$01
    sta ScrollStepY+12
    stz ScrollColumnBlocks+6
    dec OBJ_X+17
    CALL MapOverlayBank7At802C
    CALL CameraStep
    CALL StageOverlayFrame152D
    lda ScrollX+1
    cmp #$04
    beq StageBossScrollToDoor152D_at0
    rts
StageBossScrollToDoor152D_at0:
    CALL MapOverlayBank7At802C
    CALL ClearScrollSpeeds
    stz ScrollStepY+12
    stz ScrollStepY
    lda #$3D
    CALL VecSoundCommand
    inc <zField85
    rts


; @original StageBossWaitDoor152D 6B:847C
; WHAT IT DOES: A step after the boss: the overlay at $A000's piece at $A009 and the scroll; once the door object's
; byte at $283A is 4 and its animation step at $340A is 0, the player's step at $3358 is $20 and the step is counted.
; HOW: MapOverlayBanks5And6, $A009, StageOverlayFrame152D; two tests; a store and an increment.
; Entry: nothing. Exit: A the last byte tested, N and Z from its test (C from the compare with 4), or $20 with N and Z
; from the step's increment; X, Y and V as StageOverlayFrame152D left them.
StageBossWaitDoor152D:
.a8
.i8
    CALL MapOverlayBanks5And6At8021
    CALL PlayerProgramObjects
    CALL StageOverlayFrame152D
    lda OBJ_SUBSTATE+58
    cmp #$04
    bne StageBossWaitDoor152D_at0
    lda OBJ_ANIM_STEP+2
    bne StageBossWaitDoor152D_at0
    lda #$20
    sta OBJ_WORK_C
    inc <zField85
StageBossWaitDoor152D_at0:
    rts


; @original StageBossWalkOut152D 6B:8499
; WHAT IT DOES: The last step after the boss: the player walks out (its count at $3310 $B8) with the overlay at $A000's
; frame; when its X reaches $F0 the player stops, $2743 is cleared, the next of the route's stages is taken from the
; table at $9A5F (zField82 counted, into zField83), $84 and the byte at $2A58 are cleared and the level starts.
; HOW: MapOverlayBanks5And6, $A000, $A006, $A009, MapOverlayBank7, $A08D, StageOverlayFrame152D; a compare;
; stores; a table read; StageLevelStart152D.
; Entry: nothing. Exit, short of $F0: A the X, N, Z and C from the compare, the rest as StageOverlayFrame152D left
; them. Else: as StageLevelStart152D.
StageBossWalkOut152D:
.a8
.i8
    lda #$B8
    sta OBJ_WORK_B+16
    CALL MapOverlayBanks5And6At8021
    CALL PlayerProgramFrame
    CALL PlayerOvlMoved
    CALL PlayerProgramObjects
    CALL MapOverlayBank7At802C
    CALL CameraStep
    CALL StageOverlayFrame152D
    lda OBJ_X+17
    cmp #$F0
    beq StageBossWalkOut152D_at0
    rts
StageBossWalkOut152D_at0:
    stz OBJ_WORK_B+16
    stz StageDoorHeld
    stz OBJ_WORK_C
    inc <zField82
    lda <zField82
    tay
    lda StageRouteStages152D,y
    sta <zField83
    CLA_KEEP
    sta <zClearKind
    stz OBJ_SPRITE_SET+72
    jsr StageLevelStart152D
    rts


; @original StageClearedLastWalk152D 6B:84D8
; WHAT IT DOES: The cleared stage's fourth table: its step at $85 from the four at $84DF (the wait for the objects and
; the scroll's wait of the walk out, a step that only counts, and the walk off the screen).
; HOW: $85 doubled indexes the table, whose word is jumped through.
; Entry: nothing. Exit: as the step leaves them; it is entered with A and X twice $85, N and Z from it, C its bit 7.
StageClearedLastWalk152D:
.a8
.i8
    lda <zField85
    asl a
    tax
    jmp (StageLastWalkSteps152D,x)


; @original StageClearedCount152D 6B:84E7
; WHAT IT DOES: A step of the last walk that only counts the step.
; HOW: An increment of $85.
; Entry: nothing. Exit: N and Z from the increment; A, X, Y, C and V kept.
StageClearedCount152D:
.a8
.i8
    inc <zField85
    rts


; @original StageClearedWalkOff152D 6B:84EA
; WHAT IT DOES: The last walk off the screen: the player's step and count at $3358 and $3310 from $82F8 by the side,
; the overlay at $A000's frame, the player's X moved by $82F0 (its page at $2B30 too when the X wraps to 0); when the
; X reaches the side's mark at $82FA, zModeDone is counted.
; HOW: The side from zField8C; table reads; MapOverlayBanks5And6, $A000; adds and a compare.
; Entry: nothing. Exit: A the X, N, Z and C from the compare, Y the side, V from the last add; N and Z from
; zModeDone's increment when it is counted. X as $A000 left it.
StageClearedWalkOff152D:
.a8
.i8
    lda <zField8C
    dec a
    and #$01
    tay
    lda StageWalkBackSteps152D,y
    sta OBJ_WORK_C
    sta OBJ_WORK_B+16
    CALL MapOverlayBanks5And6At8021
    CALL PlayerProgramFrame
    lda <zField8C
    dec a
    and #$01
    tay
    lda StageWalkScrollSteps152D,y
    clc
    adc OBJ_X+17
    sta OBJ_X+17
    bne StageClearedWalkOff152D_at0
    lda StageWalkScrollSteps152D,y
    clc
    adc OBJ_SPRITE_ATTR+24
    sta OBJ_SPRITE_ATTR+24
StageClearedWalkOff152D_at0:
    lda <zField8C
    dec a
    and #$01
    tay
    lda OBJ_X+17
    cmp StageWalkOffMarks152D,y
    bne StageClearedWalkOff152D_at1
    inc <zModeDone
StageClearedWalkOff152D_at1:
    rts


; @original StageDeathByStep152D 6B:852C
; WHAT IT DOES: Sub-mode 4, the death: the events step and the rows, then the step at
; zField80 from the seven at $8542 (the death leap, its fall, the CD's stop and the stock taken, the waits, the
; restart).
; HOW: StageModeEventsStep152D, StageHudStep152D; a compare that branches to the next instruction either way;
; MapOverlayBanks5And6; zField80 doubled indexes the table, whose word is jumped through. Step 3, at $85A1, is the
; bytes of StageWaitTimerStep (stage_mode.c, 024E:023), a census duplicate run through its C.
; Entry: nothing. Exit: as the step leaves them; it is entered with A and X twice zField80, N and Z from it, C its
; bit 7.
StageDeathByStep152D:
.a8
.i8
    jsr StageModeEventsStep152D
    jsr StageHudStep152D
    lda <zField80
    cmp #$03
    beq StageDeathByStep152D_at0
StageDeathByStep152D_at0:
    CALL MapOverlayBanks5And6At8021
    lda <zField80
    asl a
    tax
    jmp (StageDeathSteps152D,x)


; @original StageDeathLeapStart152D 6B:8550
; WHAT IT DOES: The death's first step: the overlay at $A000's pieces at $A00C and $A012, and the step counted.
; HOW: Two calls and an increment of zField80.
; Entry: nothing. Exit: N and Z from the increment; A, X, Y, C and V as $A012 left them.
StageDeathLeapStart152D:
.a8
.i8
    CALL PlayerProgramDeathLeap
    CALL PlayerProgramAnimationSound
    inc <zField80
    rts


; @original StageDeathFall152D 6B:8559
; WHAT IT DOES: The death's second step: the overlay at $A000's piece at $A00F, and $A012 again when it changed the byte
; at $2A58; once zField89 is set the step is counted.
; HOW: The byte kept on the stack across $A00F and compared after it; a test of zField89; an increment.
; Entry: nothing. Exit: A zField89, N and Z from it or from zField80's increment; C from the compare, or as $A012 left
; it; X, Y and V as the last call left them.
StageDeathFall152D:
.a8
.i8
    lda OBJ_SPRITE_SET+72
    pha
    CALL PlayerProgramDeathObjects
    pla
    cmp OBJ_SPRITE_SET+72
    beq StageDeathFall152D_at0
    CALL PlayerProgramAnimationSound
StageDeathFall152D_at0:
    lda <zField89
    bne StageDeathFall152D_at1
    rts
StageDeathFall152D_at1:
    inc <zField80
    rts


; @original StagePauseCdThenStock152D 6B:8571
; WHAT IT DOES: The death's third step: the CD paused (cd_pause until it answers 0); with no stock left zModeDone is
; $80 (the game over), else a life is taken from zStock, the wait at zWaitTimer3 set to $60 and the step counted.
; HOW: cd_pause in a loop; a test of zStock; a decimal subtract (SED, SBC, CLD) and stores, at $8589 in
; StageStockCheck152D's bytes.
; Entry: D clear, as the game keeps it. Exit, no stock: A $80, N and Z from it. Else: A $60, N and Z from zField80's
; increment, C from the subtract; X 0; Y and V as cd_pause left them.
StagePauseCdThenStock152D:
.a8
.i8
    CALL BiosCdPause
    tax
    bne StagePauseCdThenStock152D
    lda <zStock
    bne StageStockCheck152D_at1
    lda #$80
    sta <zModeDone
    rts


; @original StageStockCheck152D 6B:8580
; WHAT IT DOES: A death step: with stock left the death goes back to its third step (zField80 2); with none the wait at
; zWaitTimer3 is set to $60 and the step counted. Its bytes from $8589 also take a life for StagePauseCdThenStock152D.
; HOW: A test of zStock; stores and an increment.
; Entry: nothing. Exit, stock left: A 2, N and Z from it. Else: A $60, N and Z from zField80's increment. X, Y, C and V
; kept.
StageStockCheck152D:
.a8
.i8
    lda <zStock
    beq StageStockCheck152D_at0
    lda #$02
    sta <zField80
    rts
StageStockCheck152D_at1:
    sed
    sec
    sbc #$01
    cld
    sta <zStock
StageStockCheck152D_at0:
    lda #$60
    sta <zWaitTimer3
    inc <zField80
    rts


; @original StageWaitThenStepTwo152D 6B:8597
; WHAT IT DOES: A death step: counts zWaitTimer3 down, and when it reaches 0 the death goes back to its third step
; (zField80 2).
; HOW: A decrement; a store.
; Entry: nothing. Exit: N and Z from the decrement, A kept; at 0, A 2 with N and Z from it. X, Y, C and V kept.
StageWaitThenStepTwo152D:
.a8
.i8
    dec <zWaitTimer3
    beq StageWaitThenStepTwo152D_at0
    rts
StageWaitThenStepTwo152D_at0:
    lda #$02
    sta <zField80
    rts


; @original EnterStageState152D 6B:85A9
; WHAT IT DOES: The death's last step: the stage starts again from sub-mode 0, zField83 back to zField86, zField8A and
; zField8F cleared, zField8E's bit 2 cleared; when zStage is negative the CD is paused first and zField8E's bit 3 set.
; HOW: Stores and bit changes; cd_pause in a loop.
; Entry: nothing. Exit: A 0, N and Z from it; X 0 after cd_pause; Y, C and V as cd_pause left them.
EnterStageState152D:
.a8
.i8
    lda <zField86
    sta <zField83
    stz <zField8A
    stz <zField8F
    RMB_KEEP 2, <zField8E
    lda <zStage
    bpl EnterStageState152D_at1
EnterStageState152D_at0:
    CALL BiosCdPause
    tax
    bne EnterStageState152D_at0
    SMB_KEEP 3, <zField8E
EnterStageState152D_at1:
    lda #$00
    sta <zGameSubMode
    rts


; @original StageSubModeOpening152D 6B:85C4
; WHAT IT DOES: Sub-mode 5, the stage's opening: the events step, the rows, the overlay at $A000's frame, the scroll,
; the opening's piece at $8BD5; once zField8E's bit 0 is set TimeSlowMode and the player's count at $3310 are
; cleared and the stage is in play, sub-mode 1.
; HOW: StageModeEventsStep152D, StageHudStep152D, MapOverlayBanks5And6, $A000, StageOverlayFrame152D, MapOverlayBank7,
; $A08D, StageOpeningStep152D; a bit test; stores.
; Entry: nothing. Exit: A 1, N and Z from it when the stage goes into play; else as StageOpeningStep152D left them.
StageSubModeOpening152D:
.a8
.i8
    jsr StageModeEventsStep152D
    jsr StageHudStep152D
    CALL MapOverlayBanks5And6At8021
    CALL PlayerProgramFrame
    CALL StageOverlayFrame152D
    CALL MapOverlayBank7At802C
    CALL CameraStep
    jsr StageOpeningStep152D
    BBR_KEEP 0, <zField8E, StageSubModeOpening152D_at0
    stz TimeSlowMode
    lda #$01
    sta <zGameSubMode
    stz OBJ_WORK_B+16
StageSubModeOpening152D_at0:
    rts


; @original StageLoadRowMap152D 6B:85EA
; WHAT IT DOES: Fills the stage's row map at $3A00: cleared from KernelZeros (255 bytes), then unpacked from the
; route's list (the table at $9A68 by zField82): a byte that starts a run gives the map's index, and each byte after
; it is a row's value in its low seven bits, its bit 7 saying that the next byte starts a new run; $FF ends the list.
; HOW: TAI; the list's address in zTemp00-01; two loops, the run bit rotated into zTemp02. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: nothing. Exit: A $FF, Z set, C set; X the map index reached, Y the list offset after the end. V kept.
; Clobbers zTemp00-02.
StageLoadRowMap152D:
.a8
.i8
    ZERO_FILL OBJ_HITBOX_DY+32, $FF
    lda <zField82
    asl a
    tay
    rep #$20
.a16
    lda StageRowMapLists152D,y
    sta <zTemp00
    sep #$20
.a8
    CLY_KEEP
StageLoadRowMap152D_at1:
    lda (<zTemp00),y
    tax
    iny
StageLoadRowMap152D_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne StageLoadRowMap152D_at0
    rts
StageLoadRowMap152D_at0:
    asl a
    rol <zTemp02
    lsr a
    sta OBJ_HITBOX_DY+32,x
    inx
    BBS_KEEP 0, <zTemp02, StageLoadRowMap152D_at1
    bra StageLoadRowMap152D_at2


; @original StageRouteSetUpA152D 6B:8619
; WHAT IT DOES: The kernel's pieces at $403F and at $400C (with A the route's byte from the table at $9A59 by
; zField82), then the route's list unpacked into SaveBuffer (StageUnpackList152D).
; HOW: Two calls into the kernel; a jump to StageUnpackList152D.
; Entry: nothing. Exit: as StageUnpackList152D.
StageRouteSetUpA152D:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageRouteListNumbers152D,x
    CALL VecStartListChannel0Kind2
    JUMP StageUnpackList152D


; @original StageRouteSetUpB152D 6B:8627
; WHAT IT DOES: The kernel's piece at $4015 with A the route's byte from the table at $9A5C by zField82 and X 7.
; HOW: A table read; a jump into the kernel.
; Entry: nothing. Exit: as $4015 leaves them.
StageRouteSetUpB152D:
.a8
.i8
    ldx <zField82
    lda StageRouteScriptNumbers152D,x
    ldx #$07
    JUMP VecStartScriptSlotKind1


; @original StageResetScroll152D 6B:8631
; WHAT IT DOES: Sets the stage's screen up: the kernel's piece at $4009, the scroll cleared and loaded for the stage
; (zField8E kept), the overlay at $A000's piece at $A5EB; for the raster effects 3, 5 and 6 the screen is loaded a
; second time and $A626 runs; then the scroll is cleared and it runs on into StageLoadScreen152D.
; HOW: $4009; TAI twice and StageLoadScreen152D by BSR; MapOverlayBank7, $A5EB; compares of zRasterEffect.
; Entry: nothing. Exit: as StageLoadScreen152D.
StageResetScroll152D:
.a8
.i8
    CALL VecClearScreenState
    ZERO_FILL ScrollXFrac, $30
    jsr StageClearScrollState152D
    lda <zField8E
    pha
    jsr StageLoadScreen152D
    pla
    sta <zField8E
    CALL MapOverlayBank7At802C
    CALL StageOverlayWindow_5EB
    lda <zRasterEffect
    cmp #$05
    beq StageResetScroll152D_at1
    cmp #$06
    beq StageResetScroll152D_at1
    cmp #$03
    bne StageResetScroll152D_at0
StageResetScroll152D_at1:
    ZERO_FILL ScrollXFrac, $30
    jsr StageClearScrollState152D
    lda <zField8E
    pha
    jsr StageLoadScreen152D
    pla
    sta <zField8E
    CALL StageOverlayWindow_626
StageResetScroll152D_at0:
    ZERO_FILL ScrollXFrac, $30
    jsr StageClearScrollState152D


; @original StageLoadScreen152D 6B:8685
; WHAT IT DOES: Loads the stage's screen from its record (the table at $9A90 by zField83): the scroll's pages, X and Y,
; steps, speeds and limits; unless zField8E's bit 1 asks to keep the player (it is then cleared), the player's X and
; the two bytes at $2C50 and $2C08 and its page; for a character other than 0 the player's X is moved by the table at
; $8730 by the byte at $2818 less 5; then zRasterEffect (zRasterArg cleared) and the byte at $2AA0.
; HOW: The record's address in zTemp00-01; a byte at a time through it, each stored where it goes. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: nothing. Exit: A the record's last byte, N and Z from it, Y past it; X, C and V as the moves of the player
; left them. Clobbers zTemp00-01.
; (StageLoadScreen)
StageLoadScreen152D:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageScreenRecords152D,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollStepX+12
    sta ScrollStepX+14
    sta ScrollStepX+1
    sta ScrollStepX+3
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    lda (<zTemp00),y
    iny
    sta ScrollStepY+13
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
    sta ScrollSpeedX+6
    lda (<zTemp00),y
    iny
    sta ScrollBgy
    lda (<zTemp00),y
    iny
    sta ScrollSpeedY+6
    lda (<zTemp00),y
    iny
    sta CameraScreenByte+6
    lda (<zTemp00),y
    iny
    sta RasterWaterLine
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi+6
    BBR_KEEP 1, <zField8E, StageLoadScreen152D_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra StageLoadScreen152D_at1
StageLoadScreen152D_at0:
    lda (<zTemp00),y
    iny
    sta OBJ_X+17
    lda (<zTemp00),y
    iny
    sta OBJ_X_FRAC+48
    stz OBJ_X+128
    stz OBJ_SPRITE_ATTR+24
    lda <zCharacter
    beq StageLoadScreen152D_at1
    lda OBJ_SUBSTATE+24
    cmp #$05
    bcc StageLoadScreen152D_at1
    sec
    sbc #$05
    tax
    lda OBJ_X+17
    clc
    adc StageScreenXAdds152D,x
    sta OBJ_X+17
StageLoadScreen152D_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    iny
    sta OBJ_FRAME+56
    rts


; @original StageLevelStart152D 6B:8748
; WHAT IT DOES: Starts the stage's level: the kernel's piece at $4057 under bank 7, the level's stream and axis from
; the four bytes at $9B20 by zField83, the 32 event flags cleared when the fourth byte is not 0, then the overlay at
; $A000's piece at $ADAF.
; HOW: MapOverlayBank7, $4057; table reads; a loop of stores with Y kept on the stack; $ADAF. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: StageLevelRecords152D, LevelStreamLo handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: as $ADAF leaves them.
; (StageLevelStart)
StageLevelStart152D:
.a8
.i8
    CALL MapOverlayBank7At802C
    CALL VecClearEnemySlots
    lda <zField83
    asl a
    asl a
    tay
    rep #$20
.a16
    lda StageLevelRecords152D,y
    sta LevelStreamLo
    sep #$20
.a8
    lda StageLevelRecords152D+2,y
    sta LevelAxis
    lda StageLevelRecords152D+3,y
    beq StageLevelStart152D_at0
    phy
    CLY_KEEP
StageLevelStart152D_at1:
    lda #$00
    sta EventFlags,y
    iny
    cpy #$20
    bcc StageLevelStart152D_at1
    ply
StageLevelStart152D_at0:
    CALL StageOverlayWindow_DAF
    rts


; @original DoorHandler152D 6B:877B
; WHAT IT DOES: An object handler for a door the pad's override opens. Not yet placed (its byte at $2818 0): $A36C, and
; the object's packed byte at $2F20 unpacked into its room ($3310), the room's entry ($3358) and the pad override's
; index ($32C8). Placed: the byte at $3790 cleared, and when the override at PadOverrides by that index is set and the
; object's state at $31F0 is 1 to 4, the stage goes through the door (zField83 the room, zField87 the entry, zSubStep
; 2); otherwise the state is cleared.
; HOW: Loads, shifts through the carry and stores; the tests and the stores of the door.
; Entry: X the object. Exit: A the last value loaded or masked, N and Z from it, C from the shifts or the compare, Y
; the packed byte shifted or the override's index; X kept.
DoorHandler152D:
.a8
.i8
    lda OBJ_SUBSTATE+24,x
    bne DoorHandler152D_at0
    CALL StageOverlayWindow_36C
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
DoorHandler152D_at0:
    stz OBJ_WORK_L+24,x
    ldy OBJ_HEALTH+32,x
    lda PadOverrides,y
    beq DoorHandler152D_at1
    lda OBJ_HIT_STATUS+80,x
    beq DoorHandler152D_at1
    cmp #$05
    bcs DoorHandler152D_at1
    lda OBJ_WORK_B+16,x
    sta <zField83
    lda OBJ_WORK_C,x
    sta <zField87
    lda #$02
    sta <zSubStep
    rts
DoorHandler152D_at1:
    stz OBJ_HIT_STATUS+80,x
    rts


; @original DoorHandlerB152D 6B:87C6
; WHAT IT DOES: An object handler for a door PlayerDoorReady opens: as DoorHandler152D, with no pad override (the
; packed byte gives the room and the entry only), the gate PlayerDoorReady. Its fall-back that clears the state is
; DoorHandler152D's bytes at $87C2.
; HOW: Loads, shifts through the carry and stores; the tests and the stores of the door.
; Entry: X the object. Exit: as DoorHandler152D, Y the packed byte when it was unpacked.
DoorHandlerB152D:
.a8
.i8
    lda OBJ_SUBSTATE+24,x
    bne DoorHandlerB152D_at0
    CALL StageOverlayWindow_36C
    lda OBJ_WORK_A+64,x
    tay
    and #$0F
    sta OBJ_WORK_B+16,x
    tya
    rol a
    rol a
    rol a
    and #$03
    sta OBJ_WORK_C,x
    rts
DoorHandlerB152D_at0:
    stz OBJ_WORK_L+24,x
    lda PlayerDoorReady
    beq DoorHandler152D_at1
    lda OBJ_HIT_STATUS+80,x
    beq DoorHandler152D_at1
    cmp #$05
    bcs DoorHandler152D_at1
    lda OBJ_WORK_B+16,x
    sta <zField83
    lda OBJ_WORK_C,x
    sta <zField87
    lda #$02
    sta <zSubStep
    rts


; @original StageHudStart152D 6B:8801
; WHAT IT DOES: Draws the stage's display at its start: the pieces 0 and 1 of StageDrawPiece152D, the stock and the
; points to add (StageDrawStock152D, StageDrawScoreAdd152D); zField8E's bit 5 cleared; then runs on into
; StageHudStep152D.
; HOW: Calls with X 0 and 1; a bit cleared.
; Entry: nothing. Exit: as StageHudStep152D.
StageHudStart152D:
.a8
.i8
    CLX_KEEP
    jsr StageDrawPiece152D
    inx
    jsr StageDrawPiece152D
    jsr StageDrawStock152D
    jsr StageDrawScoreAdd152D
    RMB_KEEP 5, <zField8E


; @original StageHudStep152D 6B:8811
; WHAT IT DOES: The stage's display each frame: the item sound's step, the item's frame at $2A9E from the table at
; $8878 by zField93; the health bar moved one step toward zPlayerHealth (zField99 the shown health: down, the bar's
; piece cleared; up, set, with sound $0B once when the bar was full and zField8E's bit 6 not yet set), sound $2C when
; it reaches it after rising; the hearts' two digits when zField94 changed; and while zField8E's bit 2 is set the
; boss's bar (StageBossBar152D).
; HOW: StageHudSound152D; compares of zPlayerHealth with zField99; StageHealthBarAddress152D by BSR with AndVramData
; or OrVramData (census duplicates at $942A and $9439, through map_draw.c's C); the sound hook; StageDrawDigit152D for
; each digit; a jump to StageBossBar152D.
; Entry: nothing. Exit: as the last piece that ran left them.
StageHudStep152D:
.a8
.i8
    jsr StageHudSound152D
    ldx <zField93
    lda StageItemFrames152D,x
    sta OBJ_FRAME+54
    lda <zPlayerHealth
    cmp <zField99
    beq StageHudStep152D_at0
    bcs StageHudStep152D_at1
    jsr StageHealthBarAddress152D
    ldx #$FF
    ldy #$F0
    CALL AndVramDataAt942A
    dec <zField99
    bra StageHudStep152D_at6
StageHudStep152D_at1:
    BBR_KEEP 5, <zField8E, StageHudStep152D_at2
    BBS_KEEP 6, <zField8E, StageHudStep152D_at2
    lda #$0B
    CALL VecSoundCommand
    SMB_KEEP 6, <zField8E
StageHudStep152D_at2:
    inc <zField99
    jsr StageHealthBarAddress152D
    ldx #$00
    ldy #$0F
    CALL OrVramDataAt9439
    bra StageHudStep152D_at3
StageHudStep152D_at0:
    SMB_KEEP 5, <zField8E
StageHudStep152D_at6:
    BBR_KEEP 6, <zField8E, StageHudStep152D_at3
    RMB_KEEP 6, <zField8E
    lda #$2C
    CALL VecSoundCommand
StageHudStep152D_at3:
    lda <zField94
    cmp <zField95
    beq StageHudStep152D_at4
    sta <zField95
    and #$0F
    ldx #$08
    CALL StageDrawDigit152D
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    ldx #$09
    CALL StageDrawDigit152D
StageHudStep152D_at4:
    BBS_KEEP 2, <zField8E, StageHudStep152D_at5
    rts
StageHudStep152D_at5:
    jmp StageBossBar152D


; @original StageHudSound152D 6B:8881
; WHAT IT DOES: The item's glow: the kernel's piece at $4018 with X 1 and A the colour of the step the wave counter's
; low three bits (masked by RichterItemReady) pick from the eight at $8891.
; HOW: Two ANDs and a table read; a jump into the kernel.
; Entry: nothing. Exit: as $4018 leaves them.
StageHudSound152D:
.a8
.i8
    lda <zWaveCounter
    and #$07
    and RichterItemReady
    tax
    lda StageItemGlowColours152D,x
    ldx #$01
    JUMP VecStartScriptSlotKind4


; @original StageHealthBarAddress152D 6B:8899
; WHAT IT DOES: Points the VDC at the health bar's piece for the shown health zField99 ($5E less it, in the rows from
; $6500), unless zField99 is 0.
; HOW: A subtract, nibbles and shifts into zTemp00-01, an add; SetVramAddresses152D with the address in X and
; Y. 16-bit: zTemp00 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit, zField99 0: A 0, N and Z from it. Else: A 2, N and Z clear; X and Y the address, C from the
; add, V from it. Clobbers zTemp00-01.
StageHealthBarAddress152D:
.a8
.i8
    lda <zField99
    beq StageHealthBarAddress152D_at0
    lda #$5E
    sec
    sbc <zField99
    rep #$20
.a16
    and #$00FF
    pha
    and #$000F
    clc
    adc #$6500
    sta <zTemp00                ; $6500 plus the low nibble
    pla
    and #$00F0
    asl a
    asl a
    asl a                       ; the high nibble times 8
    clc
    adc <zTemp00                ; the address: one 16-bit sum
    sep #$20
.a8
    tax
    xba
    tay
    CALL SetVramAddresses152D
StageHealthBarAddress152D_at0:
    rts


; @original StageBossBarReset152D 6B:88C2
; WHAT IT DOES: The boss's bar drawn anew (StageDrawPiece152D 2) and its length at $2745 set to $5C; then runs on into
; StageBossBar152D. Reached from StageBossBar152D while the boss's frame at $2A9D is 0.
; HOW: A call with X 2; a store.
; Entry: nothing. Exit: as StageBossBar152D.
StageBossBarReset152D:
.a8
.i8
    ldx #$02
    jsr StageDrawPiece152D
    lda #$5C
    sta BossBarLength


; @original StageBossBar152D 6B:88CC
; WHAT IT DOES: The boss's bar each frame: while the boss's frame at $2A9D is 0 the bar is drawn anew
; (StageBossBarReset152D); the boss's X at $2BBD is moved left until it reaches $D8; then StageBossBarStep152D.
; HOW: Tests; a decrement; a branch or run into StageBossBarStep152D.
; Entry: nothing. Exit: as StageBossBarStep152D.
StageBossBar152D:
.a8
.i8
    lda OBJ_FRAME+53
    beq StageBossBarReset152D
    lda OBJ_X+155
    cmp #$D8
    beq StageBossBarStep152D
    dec OBJ_X+155


; @original StageBossBarStep152D 6B:88DB
; WHAT IT DOES: Moves the boss's bar at $2745 one step toward the boss's health at $3128: down, the piece cleared; up,
; set. A negative health is the boss's end: the bar is stepped with a health of 0 (by a call of this routine) and the
; health put back; once the bar is empty, the count at $330D takes the health. While the count at $330D is not 0 the
; bar flashes instead (StageBossBarFlash152D).
; HOW: Compares; StageBossBarAddress152D by BSR with AndVramData or OrVramData (map_draw.c's C, census duplicates at
; $942A and $9439); the health kept on the stack across the call of itself.
; Entry: nothing. Exit: as the last piece that ran left them; at the bar, A the health, N, Z and C from the compare.
StageBossBarStep152D:
.a8
.i8
    lda OBJ_WORK_B+13
    beq StageBossBarStep152D_at0
    jmp StageBossBarFlash152D
StageBossBarStep152D_at0:
    lda OBJ_LOOP_FLAGS+56
    bmi StageBossBarStep152D_at1
    cmp BossBarLength
    beq StageBossBarStep152D_at2
    bcs StageBossBarStep152D_at3
    jsr StageBossBarAddress152D
    ldx #$0F
    ldy #$FF
    CALL AndVramDataAt942A
    dec BossBarLength
    rts
StageBossBarStep152D_at1:
    pha
    stz OBJ_LOOP_FLAGS+56
    jsr StageBossBarStep152D
    pla
    sta OBJ_LOOP_FLAGS+56
    ldy BossBarLength
    bne StageBossBarStep152D_at2
    sta OBJ_WORK_B+13
    rts
StageBossBarStep152D_at3:
    inc BossBarLength
    jsr StageBossBarAddress152D
    ldx #$F0
    ldy #$00
    CALL OrVramDataAt9439
StageBossBarStep152D_at2:
    rts


; @original StageBossBarAddress152D 6B:891C
; WHAT IT DOES: Points the VDC at the boss's bar's piece for the length at $2745 ($5E less it, from $5D40, a page on
; at $3F and more), unless the length is 0.
; HOW: The page in zTemp08-09; a subtract, nibbles and shifts into zTemp00-01, adds; SetVramAddresses152D with the
; address in X and Y. 16-bit: zTemp00, zTemp08 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit, length 0: A 0, N and Z from it. Else: A 2, N and Z clear; X and Y the address, C and V from the
; last add. Clobbers zTemp00-01 and zTemp08-09.
StageBossBarAddress152D:
.a8
.i8
    lda BossBarLength
    beq StageBossBarStep152D_at2
    stz <zTemp08
    stz <zTemp09
    cmp #$3F
    bcc StageBossBarAddress152D_at0
    lda #$C0
    sta <zTemp08
    inc <zTemp09
StageBossBarAddress152D_at0:
    lda #$5E
    sec
    sbc BossBarLength
    rep #$20
.a16
    and #$00FF
    pha
    and #$000F
    clc
    adc #$5D40
    sta <zTemp00                ; $5D40 plus the low nibble
    pla
    and #$00F0
    asl a
    asl a
    asl a                       ; the high nibble times 8
    clc
    adc <zTemp00
    clc
    adc <zTemp08                ; plus the base word zTemp08-09: the address, one 16-bit sum
    sep #$20
.a8
    tax
    xba
    tay
    CALL SetVramAddresses152D
StageBossBarAddress152D_at1:
    rts


; @original StageBossBarFlash152D 6B:897D
; WHAT IT DOES: The boss's bar at its end: every other piece of the four (by the wave counter's bit 0, from the table
; of addresses at $8965) blanked by StageBarErase152D; the flash's step at $339D counted; the boss's speed at $2DFD and
; $2DB5 raised by $0C; the kernel's piece at $4045 with X $45; once the boss's page at $2C4D is 0 the boss's frame at
; $2A9D and zField8E's bit 2 are cleared.
; HOW: A loop of four in zTemp01; adds; the kernel; stores.
; Entry: nothing. Exit: A the boss's page, N and Z from it, the rest as $4045 left them.
StageBossBarFlash152D:
.a8
.i8
    lda <zWaveCounter
    and #$01
    sta <zTemp01
StageBossBarFlash152D_at0:
    lda <zTemp01
    asl a
    tax
    ldy StageBossBarPieces152D+1,x
    lda StageBossBarPieces152D,x
    tax
    CALL StageBarErase152D
    inc <zTemp01
    inc <zTemp01
    lda <zTemp01
    cmp #$08
    bcc StageBossBarFlash152D_at0
    inc OBJ_WORK_C+69
    lda OBJ_VX+74
    clc
    adc #$0C
    sta OBJ_VX+74
    lda #$00
    adc OBJ_VX+107
    sta OBJ_VX+107
    ldx #$45
    CALL VecApplyVelocity
    lda OBJ_X_FRAC+45
    beq StageBossBarAddress152D_at1
    stz OBJ_FRAME+53
    RMB_KEEP 2, <zField8E
    rts


; @original StageDigitAddress152D 6B:8A69
; WHAT IT DOES: Points the VDC at the display's place zTemp04 (its even pair) from the table of addresses at $8A78.
; HOW: Two table reads; a jump to SetVramAddresses152D.
; Entry: zTemp04 the place. Exit: A 2, N and Z clear; X and Y the address.
StageDigitAddress152D:
.a8
.i8
    lda <zTemp04
    and #$FE
    tax
    lda StageDigitAddresses152D,x
    ldy StageDigitAddresses152D+1,x
    tax
    JUMP SetVramAddresses152D


; @original StagePausedSelect152D 6B:8ACC
; WHAT IT DOES: The pause screen's choice, reached from StagePausedFrame152D: on the first pad's left or right (bits 4
; and 6 of BiosJoyTrigger) the sub-weapon at zField93 moves to the next or the one before (the table at $8AC0, two on
; for right), its frame at $2A9E from the table at $8878, PlayerItemFirstUse 1 and zField94 $99.
; HOW: Pad bits; table reads; stores.
; Entry: nothing. Exit, no press: A 0, N and Z from it. Else: A $99, N and Z from it, X the new choice. Y, C and V
; kept.
; (StagePausedSelect)
StagePausedSelect152D:
.a8
.i8
    lda BiosJoyTrigger
    and #$50
    beq StagePausedFrame152D_at4
    ldx <zField93
    and #$40
    beq StagePausedSelect152D_at0
    inx
    inx
StagePausedSelect152D_at0:
    lda StagePausedItemOrder152D,x
    sta <zField93
    tax
    lda StageItemFrames152D,x
    sta OBJ_FRAME+54
    lda #$01
    sta PlayerItemFirstUse
    lda #$99
    sta <zField94
    rts


; @original StagePausedFrame152D 6B:8AF1
; WHAT IT DOES: The paused frame. zPaused's bit 1 clear: the choice (StagePausedSelect152D). Else zPaused counts up by
; 4 a frame (its bits 2 up the menu's step, bit 0 the side it scrolls from) through the menu's rows (the table of four
; bytes a row at $8B70, from $19 down or up to $1A); past them only bit 0 is kept. Steps $25 and $27 at the end of the
; scroll redraw the score, or the stock and the points to add.
; HOW: Shifts of zPaused through zTemp00; a subtract; the row's step through the kernel (pause_menu_row); jumps to
; StageDrawScore152D or StageDrawScoreAdd152D, a call of StageDrawStock152D.
; Entry: nothing. Exit: as the step that ran left them.
StagePausedFrame152D:
.a8
.i8
    lda <zPaused
    lsr a
    ror <zTemp00
    lsr a
    bcc StagePausedSelect152D
    rol <zTemp00
    bcc StagePausedFrame152D_at0
    cmp #$1A
    bcc StagePausedFrame152D_at1
StagePausedFrame152D_at2:
    lda <zPaused
    and #$01
    sta <zPaused
StagePausedFrame152D_at4:
    rts
StagePausedFrame152D_at0:
    sta <zTemp00
    lda #$19
    sec
    sbc <zTemp00
    bcc StagePausedFrame152D_at2
StagePausedFrame152D_at1:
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
    bcs StagePausedFrame152D_at3
    stx <zTemp00
    lda StagePausedMenuRows152D,x
    ldx #$02
    CALL VecStartScriptSlotKind4
    ldx <zTemp00
    lda StagePausedMenuRows152D+1,x
    ldx #$03
    CALL VecStartScriptSlotKind4
    ldx <zTemp00
    lda StagePausedMenuRows152D+3,x
    sta OBJ_FRAME+55
    lda <zPaused
    sta <zTemp01
    ldx <zTemp00
    lda StagePausedMenuRows152D+2,x
    beq StagePausedFrame152D_at4
    lsr <zTemp01
    bcc StagePausedFrame152D_at5
    cmp #$65
    beq StagePausedFrame152D_at4
    bne StagePausedFrame152D_at6
StagePausedFrame152D_at5:
    cmp #$64
    beq StagePausedFrame152D_at4
StagePausedFrame152D_at6:
    ldx #$04
    JUMP VecStartListChannelKind2
StagePausedFrame152D_at3:
    lda <zPaused
    lsr a
    bcc StagePausedFrame152D_at7
    cmp #$25
    bne StagePausedFrame152D_at4
    jmp StageDrawScore152D
StagePausedFrame152D_at7:
    cmp #$27
    bne StagePausedFrame152D_at4
    jsr StageDrawStock152D
    jmp StageDrawScoreAdd152D


; @original StageOpeningStart152D 6B:8BA4
; WHAT IT DOES: Starts the stage's opening when zField8E's bit 0 is clear: the display's pieces 3 and 4
; (StageDrawPiece152D), the opening's objects placed (pages at $2B74 and $2C4D one less, speeds at $2D24 and $2DB5 4,
; counts at $3354 and $3355 $20), TimeSlowMode 2, sound $3B, the CD's wait at $33E4 cleared.
; HOW: A bit test; calls with X 3 and 4; stores; the sound hook.
; Entry: nothing. Exit, bit 0 set: everything kept. Else: as the sound hook left them.
StageOpeningStart152D:
.a8
.i8
    BBR_KEEP 0, <zField8E, StageOpeningStart152D_at0
    rts
StageOpeningStart152D_at0:
    ldx #$03
    jsr StageDrawPiece152D
    inx
    jsr StageDrawPiece152D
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
    lda #$3B
    CALL VecSoundCommand
    stz OBJ_HIT_TAKEN+52
    rts


; @original StageOpeningStep152D 6B:8BD5
; WHAT IT DOES: One frame of the stage's opening: once the ADPCM is idle the kernel's piece at $407B runs once ($33E4
; set). Two objects move in steps: each step's count ($3355, $3354) runs down, then the step's number ($330D, $330C)
; counts on and its speed and count come from the tables at $8C86 and $8C8C; at the first's step 7 the opening ends
; (the boss's frame at $2A9D cleared, zField8E's bit 0 set, $407B if not yet run). At the first's step 6 the count is
; kept at $339C ($2A9C cleared at $1F); at the second's step 6 the screen's row fade runs with it
; (StageOpeningFade152D).
; HOW: ad_stat; decrements and table reads; 24-bit adds of the speeds into the positions.
; Entry: nothing. Exit: as the last piece that ran left them.
StageOpeningStep152D:
.a8
.i8
    lda OBJ_HIT_TAKEN+52
    bne StageOpeningStep152D_at0
    CALL BiosAdStat
    tax
    bne StageOpeningStep152D_at0
    CALL VecCdPlayAgain
    inc OBJ_HIT_TAKEN+52
StageOpeningStep152D_at0:
    dec OBJ_WORK_B+85
    bne StageOpeningStep152D_at1
    inc OBJ_WORK_B+13
    ldy OBJ_WORK_B+13
    cpy #$07
    bne StageOpeningStep152D_at2
    stz OBJ_FRAME+53
    SMB_KEEP 0, <zField8E
    lda OBJ_HIT_TAKEN+52
    bne StageOpeningStep152D_at3
    CALL VecCdPlayAgain
StageOpeningStep152D_at3:
    rts
StageOpeningStep152D_at2:
    lda StageOpeningSpeeds152D,y
    lsr a
    sta OBJ_VX+107
    lda #$00
    ror a
    sta OBJ_VX+74
    lda StageOpeningCounts152D,y
    sta OBJ_WORK_B+85
StageOpeningStep152D_at1:
    lda OBJ_WORK_B+13
    cmp #$06
    bne StageOpeningStep152D_at4
    lda OBJ_WORK_B+85
    cmp #$1F
    bne StageOpeningStep152D_at5
    stz OBJ_FRAME+52
StageOpeningStep152D_at5:
    sta OBJ_WORK_C+68
StageOpeningStep152D_at4:
    lda OBJ_VX+74
    clc
    adc OBJ_Y+26
    sta OBJ_Y+26
    lda OBJ_VX+107
    adc OBJ_Y+59
    sta OBJ_Y+59
    lda #$00
    adc OBJ_X_FRAC+45
    sta OBJ_X_FRAC+45
    dec OBJ_WORK_B+84
    bne StageOpeningStep152D_at6
    inc OBJ_WORK_B+12
    ldy OBJ_WORK_B+12
    lda StageOpeningSpeeds152D,y
    lsr a
    sta OBJ_Y+168
    lda #$00
    ror a
    sta OBJ_Y_FRAC+68
    lda StageOpeningCounts152D,y
    sta OBJ_WORK_B+84
StageOpeningStep152D_at6:
    lda OBJ_Y_FRAC+68
    clc
    adc OBJ_X+120
    sta OBJ_X+120
    lda OBJ_Y+168
    adc OBJ_X+153
    sta OBJ_X+153
    lda #$00
    adc OBJ_X+9
    sta OBJ_X+9
    lda OBJ_WORK_B+12
    cmp #$06
    beq StageOpeningStep152D_at7
    rts
StageOpeningStep152D_at7:
    lda OBJ_WORK_C+68
    bra StageOpeningFade152D


; @original StageOpeningFade152D 6B:8CA3
; WHAT IT DOES: The opening's fade of the screen's rows, with A the count kept at $339C: from it the rows' fade level
; (zMultiplierHi, $10 less the low nibble) and the group of rows (the table of four bytes a group at $8C93: the first
; row's VRAM address, the count of rows, the step between them); each row is faded by StageOpeningCopyRow152D after
; the kernel's piece at $4051.
; HOW: Masks, a subtract and table reads into zTemp10-12 and zProduct0; a loop of rows with a 16-bit add. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last). Also 16-bit: StageOpeningFadeGroups152D, zTemp10, zTemp12, zProduct0 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the count. Exit: N and Z from the last row count's decrement (Z set); A the address's high byte, C and V
; from its add; X and Y as StageOpeningCopyRow152D left them.
; (StageOpeningFade)
StageOpeningFade152D:
.a8
.i8
    sta <SpritesLeft
    cmp #$20
    bcc StageOpeningFade152D_at0
    and #$1F
    lsr a
    bcc StageOpeningFade152D_at1
    clc
    adc #$10
StageOpeningFade152D_at1:
    adc #$20
StageOpeningFade152D_at0:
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
    lda StageOpeningFadeGroups152D,x
    sta <zTemp10
    sep #$20
.a8
    rep #$20
.a16
    lda StageOpeningFadeGroups152D+2,x
    sta <zTemp12
    sep #$20
.a8
    xba
StageOpeningFade152D_at2:
    CALL VecNextRandom
    CALL StageOpeningCopyRow152D
    rep #$20
.a16
    lda <zProduct0
    and #$00FF
    clc
    adc <zTemp10                ; the row pointer plus the byte: one 16-bit add
    sta <zTemp10
    sep #$20
.a8
    dec <zTemp12
    bne StageOpeningFade152D_at2
    rts


; @original StageDrawStock152D 6B:8DCB
; WHAT IT DOES: Draws the stock zStock (two digits at places 0 and 1).
; HOW: StageDrawNumber152D with X 0, X kept on the stack across it.
; Entry: nothing. Exit: X kept, N and Z from it; A, Y, C and V as StageDrawNumber152D left them.
StageDrawStock152D:
.a8
.i8
    phx
    lda <zStock
    CLX_KEEP
    jsr StageDrawNumber152D
    plx
    rts


; @original StageDrawScoreAdd152D 6B:8DD4
; WHAT IT DOES: Draws the points to add, zScoreAddLo and zScoreAddHi (four digits from place 3).
; HOW: StageDrawNumber152D with X 3 and 5, X kept on the stack across them.
; Entry: nothing. Exit: X kept, N and Z from it; A, Y, C and V as StageDrawNumber152D left them.
StageDrawScoreAdd152D:
.a8
.i8
    phx
    lda <zScoreAddLo
    ldx #$03
    jsr StageDrawNumber152D
    lda <zScoreAddHi
    ldx #$05
    jsr StageDrawNumber152D
    plx
    rts


; @original StageDrawScore152D 6B:8DE5
; WHAT IT DOES: Draws the score zScore0-2 (six digits from place 1).
; HOW: StageDrawNumber152D with X 1, 3 and 5, X kept on the stack across them.
; Entry: nothing. Exit: X kept, N and Z from it; A, Y, C and V as StageDrawNumber152D left them.
StageDrawScore152D:
.a8
.i8
    phx
    lda <zScore0
    ldx #$01
    jsr StageDrawNumber152D
    lda <zScore1
    ldx #$03
    jsr StageDrawNumber152D
    lda <zScore2
    ldx #$05
    jsr StageDrawNumber152D
    plx
    rts


; @original StageDrawNumber152D 6B:8DFD
; WHAT IT DOES: Draws the two decimal digits of A at the places X and X + 1, the low digit first.
; HOW: StageDrawDigit152D with the low nibble, X and A kept on the stack; then a jump to it with the high nibble.
; Entry: A the number, X the place. Exit: as StageDrawDigit152D.
StageDrawNumber152D:
.a8
.i8
    phx
    pha
    and #$0F
    CALL StageDrawDigit152D
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    plx
    inx
    JUMP StageDrawDigit152D


; @original ClearBitRowsFour152D 6B:8E72
; WHAT IT DOES: Runs StageClearBitRows152D four times: three calls and the run into it.
; HOW: Three BSR and the bytes of StageClearBitRows152D after them.
; Entry, exit: as StageClearBitRows152D.
ClearBitRowsFour152D:
.a8
.i8
    CALL StageClearBitRows152D
    CALL StageClearBitRows152D
    CALL StageClearBitRows152D

    JUMP StageClearBitRows152D

; @original ContinueStep152D 6B:8EEA
; WHAT IT DOES: The continue screen's frame: the step zGameSubMode holds, from the four at $8EF1 (the start, the
; reveal, the menu's start, the menu).
; HOW: zGameSubMode doubled indexes the table, whose word is jumped through.
; Entry: nothing. Exit: as the step leaves them; it is entered with A and X twice zGameSubMode, N and Z from it, C its
; bit 7.
ContinueStep152D:
.a8
.i8
    lda <zGameSubMode
    asl a
    tax
    jmp (ContinueSteps152D,x)


; @original ContinueReveal152D 6B:8F5B
; WHAT IT DOES: The continue screen's reveal: Run pressed once the last row's count at $32CF is $11 ends it; else each
; row from 7 down steps (ContinueRowStep152D), and the last row's count is moved from $10 to $11.
; HOW: A pad bit and a compare; BSR in a loop down X.
; Entry: nothing. Exit: as the last piece that ran left them, X $FF after the rows; A the count, N, Z and C from its
; compare.
ContinueReveal152D:
.a8
.i8
    lda BiosJoyTrigger
    and #$08
    beq ContinueReveal152D_at0
    lda OBJ_HEALTH+39
    cmp #$11
    bne ContinueReveal152D_at0
    inc <zGameSubMode
    rts
ContinueReveal152D_at0:
    ldx #$07
ContinueReveal152D_at1:
    CALL ContinueRowStep152D
    dex
    bpl ContinueReveal152D_at1
    lda OBJ_HEALTH+39
    cmp #$10
    bne ContinueRowStep152D_at2__rts
    inc OBJ_HEALTH+39
    rts

ContinueRowStep152D_at2__rts:
    rts

; @original ContinueDeadFade152D 6B:8F7E
; WHAT IT DOES: The card's CD fade of type $0C. No code of the overlay reaches these bytes (they follow the RTS of
; ContinueReveal152D); the C is the bytes' own.
; HOW: A load and a jump to cd_fade.
; Entry: nothing. Exit: as cd_fade: A the nibble, N and Z from it; X, Y, C and V kept.
ContinueDeadFade152D:
.a8
.i8
    lda #$0C
    JUMP BiosCdFade


; @original ContinueMenuStart152D 6B:9042
; WHAT IT DOES: The continue menu's start: the kernel's piece at $4057, zField90, zField91, zRasterEffect and the
; scroll's X and Y cleared; the kernel's piece at $4054 for object 8 (its loop ends after one) and for $44 to $47;
; the next step; the kernel's pieces at $4012 (A $0E) and $400C (A $6C); the menu's objects (sprites 4 and 3, X $4F)
; and the choice ContinueChoice 0, the pointer placed.
; HOW: Stores; two loops of the kernel's piece; a branch into ContinueMenu152D's pointer code at $90B6.
; Entry: nothing. Exit: A the pointer's X, N and Z from it, X the choice; Y, C and V as $400C left them.
ContinueMenuStart152D:
.a8
.i8
    CALL VecClearEnemySlots
    stz <zField90
    stz <zField91
    stz <zRasterEffect
    stz ScrollX
    stz ScrollX+1
    stz ScrollY
    stz ScrollY+1
    ldx #$08
ContinueMenuStart152D_at0:
    CALL VecClearObject
    inx
    cpx #$10
    bpl ContinueMenuStart152D_at0
    ldx #$44
ContinueMenuStart152D_at1:
    CALL VecClearObject
    inx
    cpx #$48
    bne ContinueMenuStart152D_at1
    inc <zGameSubMode
    lda #$0E
    CALL VecStartScriptSlot0Kind1
    lda #$6C
    CALL VecStartListChannel0Kind2
    lda #$04
    sta OBJ_SPRITE_SET+80
    lda #$03
    sta OBJ_SPRITE_SET+8
    lda #$4F
    sta OBJ_X+33
    stz ContinueChoice
    bra ContinueMenu152D_at3


; @original ContinueMenu152D 6B:908B
; WHAT IT DOES: The continue menu: the cursor's blink; button I or Run takes the choice (sound $FF, zModeDone
; counted); up, down or Select moves ContinueChoice (the table at $90C8, two on for down), with the kernel's piece at
; $4012 for the choice's text and sound 1, and the pointer moved.
; HOW: ContinueBlink152D; pad bits; a table read and an add; the kernel and the sound hook.
; Entry: nothing. Exit: as the last instruction that ran left them.
ContinueMenu152D:
.a8
.i8
    jsr ContinueBlink152D
    lda BiosJoyTrigger
    and #$09
    bne ContinueMenu152D_at0
    lda BiosJoyTrigger
    and #$54
    beq ContinueMenu152D_at1
    ldx ContinueChoice
    and #$10
    bne ContinueMenu152D_at2
    inx
    inx
ContinueMenu152D_at2:
    lda ContinueChoiceMoves152D,x
    sta ContinueChoice
    clc
    adc #$0E
    CALL VecStartScriptSlot0Kind1
    lda #$01
    CALL VecSoundCommand
ContinueMenu152D_at3:
    ldx ContinueChoice
    lda ContinuePointerX152D,x
    sta OBJ_X_FRAC+56
    rts
ContinueMenu152D_at0:
    lda #$FF
    CALL VecSoundCommand
    inc <zModeDone
ContinueMenu152D_at1:
    rts


; @original ContinueBlink152D 6B:90D0
; WHAT IT DOES: Every fourth frame the kernel's piece at $4018 with X 0 and A the next of the ten blink colours at
; $90EE (the step at $32D0, back to 0 after 9).
; HOW: zFrameTick's low two bits; a table read; the kernel; an increment and a compare.
; Entry: nothing. Exit: A the step or zFrameTick's bits, N, Z and C from the last test; X and Y as $4018 left them.
ContinueBlink152D:
.a8
.i8
    lda <zFrameTick
    and #$03
    bne ContinueBlink152D_at0
    ldy OBJ_HEALTH+40
    lda ContinueBlinkColours152D,y
    CLX_KEEP
    CALL VecStartScriptSlotKind4
    inc OBJ_HEALTH+40
    lda OBJ_HEALTH+40
    cmp #$0A
    bcc ContinueBlink152D_at0
    stz OBJ_HEALTH+40
ContinueBlink152D_at0:
    rts


; @original StageSubModeTally152D 6B:90F8
; WHAT IT DOES: Sub-mode 6, the tally after the boss: the events step, the display, the overlays' frame, then the
; tally's step at zField80 from the eight at $9108 (the start, the board, the board's reveal, a pause, the health and
; hearts counted into the score, a wait, the stock bonus, the end).
; HOW: StageModeEventsStep152D, StageHudStep152D, StageOverlayFrame152D; zField80 doubled indexes the table, whose
; word is jumped through.
; Entry: nothing. Exit: as the step leaves them; it is entered with A and X twice zField80, N and Z from it, C its
; bit 7.
StageSubModeTally152D:
.a8
.i8
    jsr StageModeEventsStep152D
    jsr StageHudStep152D
    CALL StageOverlayFrame152D
    lda <zField80
    asl a
    tax
    jmp (TallySteps152D,x)


; @original TallyStart152D 6B:9118
; WHAT IT DOES: The tally's first step, after the wait: the kernel's piece at $4087, sound $32, and the next step
; (runs on into TallyNext152D).
; HOW: TallyWait152D; $4087; the sound hook.
; Entry: nothing. Exit: as TallyWait152D when it ends the step; else as TallyNext152D.
TallyStart152D:
.a8
.i8
    jsr TallyWait152D
    CALL VecStopSound
    lda #$32
    CALL VecSoundCommand


; @original TallyNext152D 6B:9123
; WHAT IT DOES: The tally's next step: zField80 counted.
; HOW: An increment.
; Entry: nothing. Exit: N and Z from the increment; A, X, Y, C and V kept.
TallyNext152D:
.a8
.i8
    inc <zField80
    rts


; @original TallyBoard152D 6B:9126
; WHAT IT DOES: The tally's board: the kernel's piece at $4012 (A $16), the display's pieces 5 to 7
; (StageDrawPiece152D), the hearts kept at $330D, the full-health mark ($2A9B $18 at zPlayerHealth $5C), three
; blocks of VRAM words cleared (StageClearWords152D: $0E at $5000, $0C at $5400, $0A at $5D80), the board's cells
; at $3980 from the 62 at $93B9; the next step (TallyNext152D), then runs on into TallyDigits152D.
; HOW: Calls; a copy loop.
; Entry: nothing. Exit: as TallyDigits152D.
TallyBoard152D:
.a8
.i8
    lda #$16
    CALL VecStartScriptSlot0Kind1
    ldx #$05
    jsr StageDrawPiece152D
    inx
    jsr StageDrawPiece152D
    inx
    jsr StageDrawPiece152D
    lda <zField94
    sta OBJ_WORK_B+13
    lda <zPlayerHealth
    cmp #$5C
    bne TallyBoard152D_at0
    lda #$18
    sta OBJ_FRAME+51
TallyBoard152D_at0:
    ldx #$00
    ldy #$50
    lda #$0E
    CALL StageClearWords152D
    ldx #$00
    ldy #$54
    lda #$0C
    CALL StageClearWords152D
    ldx #$80
    ldy #$5D
    lda #$0A
    CALL StageClearWords152D
    CLX_KEEP
TallyBoard152D_at1:
    lda TallyBoardCells152D,x
    sta OBJ_HITBOX_DX+80,x
    inx
    cpx #$3E
    bne TallyBoard152D_at1
    jsr TallyNext152D


; @original TallyDigits152D 6B:9170
; WHAT IT DOES: Puts the health and the hearts on the board as digits: zPlayerHealth's tens and units
; (StageSplitTens152D) at $3991 and $3992, zField94's two BCD digits at $39A1 and $39A2, each one more than the digit;
; a leading zero is left out.
; HOW: StageSplitTens152D; shifts and masks; stores.
; Entry: nothing. Exit: A the hearts' last cell, N and Z from its increment; X the health's tens cell; C from the
; compare, V from the split's add. Y kept.
TallyDigits152D:
.a8
.i8
    lda <zPlayerHealth
    jsr StageSplitTens152D
    inx
    cpx #$01
    beq TallyDigits152D_at0
    stx OBJ_HITBOX_HALF_W+9
TallyDigits152D_at0:
    inc a
    sta OBJ_HITBOX_HALF_W+10
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    cmp #$01
    beq TallyDigits152D_at1
    sta OBJ_HITBOX_HALF_W+25
TallyDigits152D_at1:
    lda <zField94
    and #$0F
    inc a
    sta OBJ_HITBOX_HALF_W+26
    rts


; @original TallyPause152D 6B:92B1
; WHAT IT DOES: A pause of the tally: after the wait, the next wait at $3310 set to $40 and the next step.
; HOW: TallyWait152D; a store; a jump to TallyNext152D.
; Entry: nothing. Exit: as TallyWait152D when it ends the step; else as TallyNext152D, A $40.
TallyPause152D:
.a8
.i8
    jsr TallyWait152D
    lda #$40
    sta OBJ_WORK_B+16
    jmp TallyNext152D


; @original TallyCount152D 6B:92BC
; WHAT IT DOES: The tally's count: the paused frame's menu step with zPaused's bit 0 set for it; while zPaused's bit 1
; is clear the health is counted into the score (zPlayerHealth down by one, its cells redrawn by TallyHealth152D, 1
; point by the kernel's piece at $408A), then after the wait the hearts (zField94 down by one in BCD, TallyHearts152D,
; $10 points); the score redrawn and sound 1 every fourth event. With both at 0 the tally goes on two steps, or, when
; the full-health mark at $2A9B is set, stays with zPaused's bit 1 set and the wait at $3310 $40.
; HOW: Bit changes; StagePausedFrame152D; decrements; $408A; StageDrawScore152D; the sound hook.
; Entry: nothing. Exit: as the last piece that ran left them.
TallyCount152D:
.a8
.i8
    SMB_KEEP 0, <zPaused
    jsr StagePausedFrame152D
    RMB_KEEP 0, <zPaused
    BBS_KEEP 1, <zPaused, TallyCell152D_at3__rts
    lda <zPlayerHealth
    beq TallyCount152D_at0
    dec <zPlayerHealth
    CALL TallyHealth152D
    lda #$01
    bra TallyCount152D_at1
TallyCount152D_at0:
    jsr TallyWait152D
    lda <zField94
    beq TallyCount152D_at2
    sed
    sec
    sbc #$01
    sta <zField94
    cld
    CALL TallyHearts152D
    lda #$10
TallyCount152D_at1:
    CALL VecAddScoreByte
    jsr StageDrawScore152D
    lda <zModeEvents
    and #$03
    bne TallyCount152D_at3
    lda #$01
    CALL VecSoundCommand
TallyCount152D_at3:
    rts
TallyCount152D_at2:
    dec OBJ_WORK_B+16
    inc <zField80
    inc <zField80
    lda OBJ_FRAME+51
    beq TallyCount152D_at4
    dec <zField80
    dec <zField80
    SMB_KEEP 1, <zPaused
    lda #$40
    sta OBJ_WORK_B+16
TallyCount152D_at4:
    jmp TallyNext152D

TallyCell152D_at3__rts:
    rts

; @original TallyWaitPress152D 6B:9312
; WHAT IT DOES: A wait of the tally: after the wait, the paused frame's menu step; once zPaused's bit 1 is clear the
; wait at $3310 is $20 and the next step.
; HOW: TallyWait152D; StagePausedFrame152D; a bit test; a store and a jump to TallyNext152D.
; Entry: nothing. Exit: as the last piece that ran left them.
TallyWaitPress152D:
.a8
.i8
    jsr TallyWait152D
    jsr StagePausedFrame152D
    BBR_KEEP 1, <zPaused, TallyWaitPress152D_at0
    rts
TallyWaitPress152D_at0:
    lda #$20
    sta OBJ_WORK_B+16
    jmp TallyNext152D


; @original TallyStockBonus152D 6B:9324
; WHAT IT DOES: The stock bonus: after the wait, zStock up by one in BCD (kept at 99), redrawn (StageDrawStock152D),
; sound $2A, the wait at $3310 one less and the next step.
; HOW: TallyWait152D; SED, ADC, CLD; StageDrawStock152D; the sound hook; a decrement; a jump to TallyNext152D.
; Entry: D clear, as the game keeps it. Exit: as TallyNext152D.
TallyStockBonus152D:
.a8
.i8
    jsr TallyWait152D
    sed
    lda <zStock
    clc
    adc #$01
    bcc TallyStockBonus152D_at0
    lda #$99
TallyStockBonus152D_at0:
    sta <zStock
    cld
    jsr StageDrawStock152D
    lda #$2A
    CALL VecSoundCommand
    dec OBJ_WORK_B+16
    jmp TallyNext152D


; @original TallyEnd152D 6B:9342
; WHAT IT DOES: The tally's end: after the wait, zField94 back from the hearts kept at $330D and zModeDone counted.
; HOW: TallyWait152D; a store; an increment.
; Entry: nothing. Exit: A the hearts, N and Z from zModeDone's increment.
TallyEnd152D:
.a8
.i8
    jsr TallyWait152D
    lda OBJ_WORK_B+13
    sta <zField94
    inc <zModeDone
    rts


; @original TallyWait152D 6B:934D
; WHAT IT DOES: The tally's wait: while the count at $3310 is not 0 it is counted down and the caller's step ends here,
; this routine dropping its caller's return address so its RTS ends the caller too.
; HOW: A test; a decrement; two PLA.
; Entry: nothing. Exit, count 0: A 0, N and Z from it, the rest kept. Else: the frame dropped, A the return address's
; high byte less one, N and Z from it.
TallyWait152D:
.a8
.i8
    lda OBJ_WORK_B+16
    beq TallyWait152D_at0
    dec OBJ_WORK_B+16
    pla
    pla
TallyWait152D_at0:
    rts


; @original TallyDigitCell152D 6B:93A0
; WHAT IT DOES: Draws the board's cell X at every shade from its value up: TallyCell152D for the cell, then the cell
; stepped by $40 until it carries.
; HOW: X kept on the stack across TallyCell152D; an add; a loop.
; Entry: X the cell. Exit: A the cell plus $40, C set, N and Z from it; X the cell; Y 8.
TallyDigitCell152D:
.a8
.i8
    phx
    lda OBJ_HITBOX_DX+80,x
    sta <zTemp00
    txa
    CALL TallyCell152D
    plx
    lda OBJ_HITBOX_DX+80,x
    clc
    adc #$40
    bcs TallyDigitCell152D_at0
    sta OBJ_HITBOX_DX+80,x
    bra TallyDigitCell152D
TallyDigitCell152D_at0:
    rts


; @original StageSplitTens152D 6B:940A
; WHAT IT DOES: Splits A into its tens (X) and its units (A) by repeated subtracts of ten.
; HOW: A loop of SBC #$0A, X counted; the last subtract undone.
; Entry: A the number. Exit: A the units, X the tens, N and Z from X's decrement; C and V from the add that undid the
; last subtract. Y kept.
StageSplitTens152D:
.a8
.i8
    CLX_KEEP
StageSplitTens152D_at0:
    inx
    sec
    sbc #$0A
    bcs StageSplitTens152D_at0
    adc #$0A
    dex
    rts


; @original StageDrawPiece152D 6B:9448
; WHAT IT DOES: Places one of the display's pieces, X from 0 to 7: the kernel's piece at $405D gives a slot for the
; object the table at $9468 names, and the slot takes its sprite, set, X and Y from the tables at $9470, $9478,
; $9480 and $9488.
; HOW: Table reads by X; $405D; stores by the slot in Y.
; Entry: X the piece. Exit: A the Y written, N and Z from it; X and Y as $405D left them; C and V as it left them.
StageDrawPiece152D:
.a8
.i8
    lda StagePieceObjects152D,x
    tay
    CALL VecClearObjectInY
    lda StagePieceSprites152D,x
    sta OBJ_SPRITE_SET+72,y
    lda StagePieceSets152D,x
    sta OBJ_SPRITE_SET,y
    lda StagePieceX152D,x
    STA_WORD_Y OBJ_X+17
    lda StagePieceY152D,x
    sta OBJ_X_FRAC+48,y
    rts


; @original StageObjectHits152D 6B:9490
; WHAT IT DOES: The objects' hits each frame: the hit boxes of slots 0 to 15 placed (StagePlaceHitBoxes152D), then
; for objects $47 down to $10 the test of each object that has an event against those boxes and the step of its hit
; timer; runs on into the loop's timer step at $949B for the first object without an event.
; HOW: X kept on the stack; StagePlaceHitBoxes152D; the loop (hit_loop), shared with StageHitTimer152D,
; StageHitNext152D and StageHitEvent152D, which are its entries the loop's branches and jumps reach.
; Entry: nothing. Exit: X kept, N and Z from it; C clear; A, Y and V as the last object's step left them.
StageObjectHits152D:
.a8
.i8
    phx
    jsr StagePlaceHitBoxes152D
    ldx #$47
StageObjectHits152D_at0:
    lda OBJ_EVENT_ID+56,x
    bne StageHitEvent152D


; @original StageHitTimer152D 6B:949B
; WHAT IT DOES: The hit loop's step of object X's hit timer at $3790 (while it runs, the object's state at $31F0 is
; cleared and the timer counted down), then the loop goes on (StageHitNext152D).
; HOW: A test, a store and a decrement in the hit loop.
; Entry: X the object, the loop's X on the stack. Exit: as StageObjectHits152D.
StageHitTimer152D:
.a8
.i8
    lda OBJ_WORK_L+24,x
    beq StageHitNext152D
    stz OBJ_HIT_STATUS+80,x
    dec OBJ_WORK_L+24,x


; @original StageHitNext152D 6B:94A6
; WHAT IT DOES: The hit loop's next object: X down by one; from $10 down the loop goes on, below it X comes back from
; the stack.
; HOW: DEX, CPX and the loop's branch; PLX.
; Entry: X the object, the loop's X on the stack. Exit: as StageObjectHits152D.
StageHitNext152D:
.a8
.i8
    dex
    cpx #$10
    bcs StageObjectHits152D_at0
    plx
    rts


; @original StagePlaceHitBoxes152D 6B:94AD
; WHAT IT DOES: Places the hit boxes of slots 0 to 15 (StagePlaceHitBox152D for each).
; HOW: A loop up X.
; Entry: nothing. Exit: X $10, N and Z from the compare (Z set), C set; A, Y and V as the last box left them.
StagePlaceHitBoxes152D:
.a8
.i8
    ldx #$00
StagePlaceHitBoxes152D_at0:
    jsr StagePlaceHitBox152D
    inx
    cpx #$10
    bcc StagePlaceHitBoxes152D_at0
    rts


; @original StagePlaceHitBox152D 6B:94B8
; WHAT IT DOES: Places slot X's hit box: with no event the box is off the page ($2733 1); else its X and Y (the
; slot's position moved by the signed offsets at $3670 and $3700) at $2713 and $2723, and the two high bytes ORed
; into $2733 (0 when the box is on the screen's page).
; HOW: 16-bit adds with the sign in zTemp00.
; Entry: X the slot. Exit: A the page byte, N and Z from the ORA; C and V from the last add. X and Y kept.
StagePlaceHitBox152D:
.a8
.i8
    lda OBJ_EVENT_ID+56,x
    bne StagePlaceHitBox152D_at0
    lda #$01
    sta HitboxHi+3,x
    rts
StagePlaceHitBox152D_at0:
    stz <zTemp00
    lda OBJ_WORK_I,x
    bpl StagePlaceHitBox152D_at1
    dec <zTemp00
StagePlaceHitBox152D_at1:
    LDA_WORD_X OBJ_X+17
    clc
    adc OBJ_WORK_I,x
    sta HitboxXLo+3,x
    lda OBJ_SPRITE_ATTR+24,x
    adc <zTemp00
    sta HitboxHi+3,x
    stz <zTemp00
    lda OBJ_WORK_J+56,x
    bpl StagePlaceHitBox152D_at2
    dec <zTemp00
StagePlaceHitBox152D_at2:
    lda OBJ_X_FRAC+48,x
    clc
    adc OBJ_WORK_J+56,x
    sta HitboxYLo+3,x
    LDA_WORD_X OBJ_X+128
    adc <zTemp00
    ora HitboxHi+3,x
    sta HitboxHi+3,x
    rts


; @original StageHitEvent152D 6B:94FD
; WHAT IT DOES: The hit loop's test of object X that has an event: its state at $31F0 cleared; its point (its X and Y
; moved by the signed offsets at $3670 and $3700) must be on the screen's page; then each hit box of slots 15 down to
; 0 that is on the page and within the two objects' reaches ($36B8 and $3748 added) is a hit: StageHitHandler152D runs
; and the object's hit timer steps. Then the loop goes on.
; HOW: 16-bit adds with the sign in zTemp00; the point in $2702-$2703, the reaches in $2704-$2705; distances as
; absolute differences; the loop.
; Entry: X the object, the loop's X on the stack. Exit: as StageObjectHits152D.
StageHitEvent152D:
.a8
.i8
    stz OBJ_HIT_STATUS+80,x
    stz <zTemp00
    lda OBJ_WORK_I,x
    bpl StageHitEvent152D_at0
    dec <zTemp00
StageHitEvent152D_at0:
    clc
    ADC_WORD_X OBJ_X+17
    sta StreamStepHi
    lda OBJ_SPRITE_ATTR+24,x
    adc <zTemp00
    beq StageHitEvent152D_at1
    jmp StageHitTimer152D
StageHitEvent152D_at1:
    stz <zTemp00
    lda OBJ_WORK_J+56,x
    bpl StageHitEvent152D_at2
    dec <zTemp00
StageHitEvent152D_at2:
    clc
    adc OBJ_X_FRAC+48,x
    sta StreamStepHi+1
    LDA_WORD_X OBJ_X+128
    adc <zTemp00
    beq StageHitEvent152D_at3
    jmp StageHitTimer152D
StageHitEvent152D_at3:
    ldy #$0F
StageHitEvent152D_at8:
    lda HitboxHi+3,y
    bne StageHitEvent152D_at4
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
    bcs StageHitEvent152D_at5
    eor #$FF
    inc a
StageHitEvent152D_at5:
    cmp StreamStepHi+2
    bcs StageHitEvent152D_at4
    lda StreamStepHi+1
    sec
    sbc HitboxYLo+3,y
    bcs StageHitEvent152D_at6
    eor #$FF
    inc a
StageHitEvent152D_at6:
    cmp StreamStepHi+3
    bcs StageHitEvent152D_at4
    jsr StageHitHandler152D
    lda OBJ_WORK_L+24,x
    bne StageHitEvent152D_at7
    jmp StageHitNext152D
StageHitEvent152D_at7:
    dec OBJ_WORK_L+24,x
    stz OBJ_HIT_STATUS+80,x
    jmp StageHitNext152D
StageHitEvent152D_at4:
    dey
    bpl StageHitEvent152D_at8
    jmp StageHitTimer152D


; @original StageHitHandler152D 6B:958B
; WHAT IT DOES: Object X hit slot Y's box: the object kept as the slot's hitter at $35E0, zHitSlot the slot; when the
; slot's hit kind at $3598 is not 0 its handler (the table of 15 at $95A9, kind 1 first) runs with Y the slot.
; HOW: Stores; a table read into zTemp00-01 and a jump through it. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: X the object, Y the slot. Exit: kind 0: A 0, N and Z from it. Else: as the handler leaves them; it is entered
; with A the handler's high byte and Y the slot.
StageHitHandler152D:
.a8
.i8
    txa
    sta OBJ_WORK_G+32,y
    sty <zHitSlot
    lda OBJ_WORK_F+48,y
    beq StageHitHandler152D_at0
    dec a
    asl a
    tay
    rep #$20
.a16
    lda StageHitHandlers152D,y
    sta <zTemp00
    sep #$20
.a8
    xba
    ldy <zHitSlot
    jmp (ZeroPage)
StageHitHandler152D_at0:
    rts


; @original HitKindSpawn152D 6B:95C7
; WHAT IT DOES: Hit kinds 1 to 4: the object's state at $31F0 takes the slot's kind; when the first object's state at
; $31F0 is 0 and the gate at $2748 is 0, the first object takes this object's bytes at $31A8 and $3160 (its state at
; $31F0 and its byte at $3118).
; HOW: Loads and stores; two tests.
; Entry: X the object, Y the slot. Exit: A the last byte loaded, N and Z from it. X, Y, C and V kept.
HitKindSpawn152D:
.a8
.i8
    lda OBJ_WORK_F+48,y
    sta OBJ_HIT_STATUS+80,x
    lda OBJ_HIT_STATUS+80
    bne HitKindSpawn152D_at0
    lda HitStoreGateB
    bne HitKindSpawn152D_at0
    lda OBJ_HIT_STATUS+8,x
    sta OBJ_HIT_STATUS+80
    lda OBJ_PACE+24,x
    sta OBJ_LOOP_FLAGS+40
HitKindSpawn152D_at0:
    rts


; @original HitKindFacing152D 6B:95E4
; WHAT IT DOES: Hit kind 6: the slot's side at $3628 from the object's facing (bit 0 of $2FF8, plus one); unless it is
; 2, runs on into HitKindState152D.
; HOW: A mask and an increment; a compare.
; Entry: X the object, Y the slot. Exit: side 2: A 2, Z set, C set. Else as HitKindState152D.
HitKindFacing152D:
.a8
.i8
    lda OBJ_SPRITE_FLIP+16,x
    and #$01
    inc a
    sta OBJ_WORK_H+16,y
HitKindFacing152D_at0:
    cmp #$02
    beq HitKindState152D_at0


; @original HitKindState152D 6B:95F1
; WHAT IT DOES: Hit kinds 5, 7 and 10 to 15: the object's state at $31F0 takes the slot's kind.
; HOW: A load and a store.
; Entry: X the object, Y the slot. Exit: A the kind, N and Z from it. X, Y, C and V kept.
HitKindState152D:
.a8
.i8
    lda OBJ_WORK_F+48,y
    sta OBJ_HIT_STATUS+80,x
HitKindState152D_at0:
    rts


; @original HitKindSide152D 6B:95F8
; WHAT IT DOES: Hit kind 9: the slot's side at $3628 from bit 1 of the object's $2FF8 (plus one); unless it is 2, the
; object takes the slot's kind. The compare and what follows are HitKindFacing152D's bytes at $95ED.
; HOW: A mask, a shift and an increment; a branch into HitKindFacing152D's bytes.
; Entry: X the object, Y the slot. Exit: as HitKindFacing152D.
HitKindSide152D:
.a8
.i8
    lda OBJ_SPRITE_FLIP+16,x
    and #$02
    lsr a
    inc a
    sta OBJ_WORK_H+16,y
    bra HitKindFacing152D_at0


; @original StageProbePoints152D 6B:9604
; WHAT IT DOES: Probes the map at an object's four points (the list the index in A names, from the table at $DB54:
; four offsets of X and Y a point from the object's position): for each, ProbeTile152D's answer at $26F6 and the
; tile's column and row at $26FA and $26FE.
; HOW: The list in zTemp0C-0D, the count in zTemp0A; the point into zTemp00-03; Y kept on the stack across.
; ProbeTile152D. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: A the list, X the object. Exit: A 4, Z set, C set; Y past the last point; X kept as ProbeTile152D keeps it.
; pointer each (StageProbePoints)
StageProbePoints152D:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda StageProbePointLists152D,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
StageProbePoints152D_at0:
    lda (<zTemp0C),y
    clc
    ADC_WORD_X OBJ_X+17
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
    ADC_WORD_X OBJ_X+128
    sta <zTemp03
    iny
    phy
    CALL ProbeTile152D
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
    bne StageProbePoints152D_at0
    rts


; @original StageProbeAgain152D 6B:9652
; WHAT IT DOES: Probes an object's four points (StageProbePoints152D), then each point whose answer has bit 0 set and
; bit 7 clear again 8 pixels higher; when the second probe's answer has bit 0 set the first answer keeps only bits 1
; to 6.
; HOW: A kept on the stack across StageProbePoints152D; the list again; for each point a test of its answer, the point.
; into zTemp00-03 and $FFF8 added to its Y, ProbeTile152D with Y kept on the stack. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: A the list, X the object. Exit: A 4, Z set, C set; Y past the last point.
StageProbeAgain152D:
.a8
.i8
    pha
    jsr StageProbePoints152D
    pla
    asl a
    tay
    rep #$20
.a16
    lda StageProbePointLists152D,y
    sta <zTemp0C
    sep #$20
.a8
    xba
    CLY_KEEP
    sty <zTemp0A
StageProbeAgain152D_at3:
    phy
    ldy <zTemp0A
    lda TileHit+3,y
    ply
    and #$81
    bmi StageProbeAgain152D_at0
    beq StageProbeAgain152D_at0
    lda (<zTemp0C),y
    clc
    ADC_WORD_X OBJ_X+17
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
    ADC_WORD_X OBJ_X+128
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
    CALL ProbeTile152D
    ldy <zTemp0A
    and #$01
    beq StageProbeAgain152D_at1
    ldy <zTemp0A
    lda TileHit+3,y
    and #$7E
    sta TileHit+3,y
StageProbeAgain152D_at1:
    ply
StageProbeAgain152D_at2:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne StageProbeAgain152D_at3
    rts
StageProbeAgain152D_at0:
    iny
    iny
    iny
    iny
    bra StageProbeAgain152D_at2


; @original GateObjectStep152D 6B:98EA
; WHAT IT DOES: An object handler for the stage's gate: its step at $2818 runs from the table of seven at $98FC (the
; start, the wait for the player, the wait for the cleared stage's step, the opening, the wait, the closing, nothing).
; No code of the overlay reaches it (another overlay's tables do); the census counts none of its bytes.
; HOW: The step doubled indexes the table; its word goes through zTemp00-01 and is jumped through. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: X the object. Exit: as the step leaves them; it is entered with A the word's high byte and Y the index.
GateObjectStep152D:
.a8
.i8
    lda OBJ_SUBSTATE+24,x
    asl a
    tay
    rep #$20
.a16
    lda GateSteps152D,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (ZeroPage)


; @original GateStart152D 6B:990A
; WHAT IT DOES: The gate's first step: the overlay at $A000's piece at $A36C, the gate's Y moved up by ScrollYLo, its
; sprite at $2A58 from the two at $9927 by bit 0 of its packed byte at $2F20; then the RTS at $9926 (the bytes of
; StageSubStepNone152D's kind, run on into).
; HOW: $A36C; a negate and an add; a table read.
; Entry: X the object. Exit: A the sprite, N and Z from it, Y the bit; C and V from the add.
GateStart152D:
.a8
.i8
    CALL StageOverlayWindow_36C
    lda ScrollY
    eor #$FF
    inc a
    clc
    adc OBJ_X_FRAC+48,x
    sta OBJ_X_FRAC+48,x
    lda OBJ_WORK_A+64,x
    and #$01
    tay
    lda GateSprites152D,y
    sta OBJ_SPRITE_SET+72,x


; @original GateWaitPlayer152D 6B:992B
; WHAT IT DOES: The gate waits for the player: with PlayerDoorReady set and the byte at $2746 clear, and the gate's
; state at $31F0 1 or 2, the stage is cleared through it (zField8C its packed byte's low nibble plus one, zSubStep 3),
; the gate goes on to its next step (its count 0, its timer 4); a packed byte's high nibble names a sound (raster
; effect and $3EA4 cleared, the kernel's piece at $400F with X 6 and A the nibble with bit 7).
; HOW: Tests; stores; shifts; X kept on the stack across the kernel.
; Entry: X the object. Exit: as the last test or the kernel left them; X kept.
GateWaitPlayer152D:
.a8
.i8
    lda LevelFullWalk+2
    eor #$01
    and PlayerDoorReady
    beq GateWaitPlayer152D_at0
    lda OBJ_HIT_STATUS+80,x
    beq GateWaitPlayer152D_at0
    cmp #$03
    bcs GateWaitPlayer152D_at0
    lda OBJ_WORK_A+64,x
    and #$0F
    inc a
    sta <zField8C
    lda #$03
    sta <zSubStep
    inc OBJ_SUBSTATE+24,x
    stz OBJ_WORK_B+16,x
    lda #$04
    sta OBJ_HEALTH+32,x
    lda OBJ_WORK_A+64,x
    and #$F0
    beq GateWaitPlayer152D_at0
    stz <zRasterEffect
    stz ScrollSpeedX+6
    lda OBJ_WORK_A+64,x
    and #$F0
    beq GateWaitPlayer152D_at0
    lsr a
    lsr a
    lsr a
    lsr a
    ora #$80
    phx
    ldx #$06
    CALL VecStartListChannelKind2
    plx
GateWaitPlayer152D_at0:
    rts


; @original GateWaitStep152D 6B:9976
; WHAT IT DOES: The gate waits for the cleared stage's step at $85 to reach 2, then goes on.
; HOW: A compare; an increment.
; Entry: X the object. Exit: A $85, N, Z and C from the compare, or N and Z from the step's increment.
GateWaitStep152D:
.a8
.i8
    lda <zField85
    cmp #$02
    bne GateWaitClear152D_at0
    inc OBJ_SUBSTATE+24,x
    rts


; @original GateOpen152D 6B:9980
; WHAT IT DOES: The gate opens: every fourth frame its count at $3310 steps up and its frame is drawn; at 4 it goes
; on, zField8C gets bit 7 and sound $3A is sent.
; HOW: A countdown at $32C8; a compare; gate_frame; the sound hook by a jump.
; Entry: X the object. Exit: as the last instruction, the sound hook or the kernel left them; X kept.
GateOpen152D:
.a8
.i8
    dec OBJ_HEALTH+32,x
    bne GateOpen152D_at0
    inc OBJ_WORK_B+16,x
    lda OBJ_WORK_B+16,x
    cmp #$04
    bne GateOpen152D_at1
    inc OBJ_SUBSTATE+24,x
    lda <zField8C
    ora #$80
    sta <zField8C
    lda #$3A
    JUMP VecSoundCommand
GateOpen152D_at1:
    lda #$04
    sta OBJ_HEALTH+32,x
    lda OBJ_WORK_A+64,x
    and #$01
    tay
    lda GateSprites152D,y
    clc
    adc OBJ_WORK_B+16,x
    sta OBJ_SPRITE_SET+72,x
    clc
    adc GateListAdds152D,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
GateOpen152D_at0:
    rts


; @original GateWaitClear152D 6B:99BE
; WHAT IT DOES: The gate waits until zField8C loses bit 7, then goes on with its timer 4.
; HOW: A test; stores.
; Entry: X the object. Exit: A zField8C, N and Z from it, or A 4.
GateWaitClear152D:
.a8
.i8
    lda <zField8C
    bmi GateWaitClear152D_at0
    inc OBJ_SUBSTATE+24,x
    lda #$04
    sta OBJ_HEALTH+32,x
GateWaitClear152D_at0:
    rts


; @original GateClose152D 6B:99CB
; WHAT IT DOES: The gate closes: every fourth frame its count at $3310 steps down and its frame is drawn; below 0 it
; goes on and sound $3A is sent.
; HOW: A countdown at $32C8; a decrement; gate_frame; the sound hook by a jump.
; Entry: X the object. Exit: as the last instruction, the sound hook or the kernel left them; X kept.
GateClose152D:
.a8
.i8
    dec OBJ_HEALTH+32,x
    bne GateClose152D_at0
    dec OBJ_WORK_B+16,x
    bpl GateClose152D_at1
    inc OBJ_SUBSTATE+24,x
    lda #$3A
    JUMP VecSoundCommand
GateClose152D_at1:
    lda #$04
    sta OBJ_HEALTH+32,x
    lda OBJ_WORK_A+64,x
    and #$01
    tay
    lda GateSprites152D,y
    clc
    adc OBJ_WORK_B+16,x
    sta OBJ_SPRITE_SET+72,x
    clc
    adc GateListAdds152D,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
GateClose152D_at0:
    rts


; ---- the overlay's tables, the disc's bytes of sectors 152D to 1530 (logical $8000 to $9FFF of bank $6B) ----

StageSubModes152D:                    ; 6B:8013
    .addr StageSubModeStart152D, StageSubModePlay152D, StageSubModeDeath152D, StageSubModeCleared152D, StageDeathByStep152D, StageSubModeOpening152D, StageSubModeTally152D
StagePlaySubSteps152D:                    ; 6B:8112
    .addr StageSubStepNone152D, StageSubStepNoneB152D, StageSubStepDeath152D, StageSubStepCleared152D, StageSubStepFadeOut152D, StageSubStepFadeOutB152D, StageSubStepBoss152D
StageDeathPhases152D:                    ; 6B:81E8
    .addr StageDeathRespawn152D, StageDeathRespawnB152D, StageDeathFallLeft152D, StageDeathFallRight152D
StageClearedTables152D:                    ; 6B:82BE
    .addr StageClearedNextStage152D, StageClearedWalkOut152D, StageClearedBossWalk152D, StageClearedLastWalk152D
StageClearedWalkOutSteps152D:                    ; 6B:8303
    .addr StageClearedWaitObjects152D, StageClearedWalk152D, StageClearedWaitScroll152D, StageClearedWalkBack152D, StageClearedWalkOn152D
StageBossWalkSteps152D:                    ; 6B:8440
    .addr StageBossScrollToDoor152D, StageBossWaitDoor152D, StageBossWalkOut152D
StageLastWalkSteps152D:                    ; 6B:84DF
    .addr StageClearedWaitObjects152D, StageClearedCount152D, StageClearedWaitScroll152D, StageClearedWalkOff152D
StageDeathSteps152D:                    ; 6B:8542
    .addr StageDeathLeapStart152D, StageDeathFall152D, StagePauseCdThenStock152D, NoCode85A1152D, EnterStageState152D, StageStockCheck152D, StageWaitThenStepTwo152D
ContinueSteps152D:                    ; 6B:8EF1
    .addr NEAR_ContinueStart152D, ContinueReveal152D, ContinueMenuStart152D, ContinueMenu152D
TallySteps152D:                    ; 6B:9108
    .addr TallyStart152D, TallyBoard152D, NEAR_TallyReveal152D, TallyPause152D, TallyCount152D, TallyWaitPress152D, TallyStockBonus152D, TallyEnd152D
StageHitHandlers152D:                    ; 6B:95A9
    .addr HitKindSpawn152D, HitKindSpawn152D, HitKindSpawn152D, HitKindSpawn152D, HitKindState152D, HitKindFacing152D, HitKindState152D, HitKindState152D, HitKindSide152D, HitKindState152D, HitKindState152D, HitKindState152D, HitKindState152D, HitKindState152D, HitKindState152D
GateSteps152D:                    ; 6B:98FC
    .addr GateStart152D, GateWaitPlayer152D, GateWaitStep152D, GateOpen152D, GateWaitClear152D, GateClose152D, NoCode9926152D
StageRespawnSteps152D:                    ; 6B:8209
    .byte $80, $20
StageWalkScrollSteps152D:                    ; 6B:82F0
    .byte $01, $FF
StageWalkXSteps152D:                    ; 6B:82F2
    .byte $FF, $01
StageWalkXEnds152D:                    ; 6B:82F4
    .byte $70, $90
StageWalkBackMarks152D:                    ; 6B:82F6
    .byte $B0, $50
StageWalkBackSteps152D:                    ; 6B:82F8
    .byte $20, $80
StageWalkOffMarks152D:                    ; 6B:82FA
    .byte $40, $C0
StageScreenXAdds152D:                    ; 6B:8730
    .byte $F8, $08, $08, $F8
StageItemFrames152D:                    ; 6B:8878
    .byte $00, $00, $0E, $11, $0F, $0D, $10, $13
    .byte $12
StageItemGlowColours152D:                    ; 6B:8891
    .byte $13, $14, $15, $16, $17, $16, $15, $14
StageBossBarPieces152D:                    ; 6B:8965
    .byte $00, $5E, $40, $5E, $80, $5E, $C0, $5E
    .byte $00, $5F, $40, $5F, $80, $5F, $C0, $5F
StageDigitAddresses152D:                    ; 6B:8A78
    .byte $48, $64, $08, $64, $48, $60, $08, $60
    .byte $46, $65, $06, $65
StagePausedItemOrder152D:                    ; 6B:8AC0
    .byte $02, $02, $02, $02, $03, $04, $05, $06
    .byte $07, $08, $06, $06
StagePausedMenuRows152D:                    ; 6B:8B70
    .byte $09, $12, $00, $01, $0A, $12, $00, $01
    .byte $0B, $12, $00, $01, $0C, $12, $00, $01
    .byte $0D, $12, $65, $01, $0D, $12, $61, $02
    .byte $0D, $12, $62, $02, $06, $0E, $63, $02
    .byte $06, $0E, $64, $01, $07, $0F, $00, $01
    .byte $08, $10, $00, $01, $09, $11, $00, $01
    .byte $09, $12, $00, $01
StageOpeningSpeeds152D:                    ; 6B:8C86
    .byte $1C, $04, $03, $02, $01, $00
StageOpeningCounts152D:                    ; 6B:8C8C
    .byte $00, $10, $10, $10, $10, $20, $3F
StageOpeningFadeGroups152D:                    ; 6B:8C93
    .byte $00, $6C, $05, $40, $40, $6D, $01, $40
    .byte $80, $6D, $05, $80, $C0, $6D, $05, $80
ContinueChoiceMoves152D:                    ; 6B:90C8
    .byte $02, $00, $01, $02, $00
ContinuePointerX152D:                    ; 6B:90CD
    .byte $88, $98, $A8
ContinueBlinkColours152D:                    ; 6B:90EE
    .byte $00, $01, $02, $03, $04, $05, $04, $03
    .byte $02, $01
TallyBoardCells152D:                    ; 6B:93B9
    .byte $01, $02, $03, $04, $05, $06, $07, $05
    .byte $03, $08, $14, $13, $10, $0F, $00, $00
    .byte $00, $00, $01, $00, $0B, $00, $00, $02
    .byte $01, $00, $12, $0F, $0C, $19, $1B, $00
    .byte $00, $00, $01, $00, $0B, $00, $02, $01
    .byte $01, $00, $16, $17, $00, $0E, $0C, $15
    .byte $0C, $11, $0F, $00, $0D, $17, $16, $1C
    .byte $1A, $00, $02, $1C, $18, $00
StagePieceObjects152D:                    ; 6B:9468
    .byte $47, $46, $45, $44, $45, $43, $44, $45
StagePieceSprites152D:                    ; 6B:9470
    .byte $01, $00, $15, $04, $03, $00, $16, $17
StagePieceSets152D:                    ; 6B:9478
    .byte $05, $03, $05, $05, $05, $05, $05, $05
StagePieceX152D:                    ; 6B:9480
    .byte $08, $1C, $FF, $70, $58, $80, $80, $80
StagePieceY152D:                    ; 6B:9488
    .byte $10, $24, $10, $60, $80, $60, $60, $60
GateSprites152D:                    ; 6B:9927
    .byte $05, $09
GateListAdds152D:                    ; 6B:9929
    .byte $61, $5D
StageRouteData152D:                    ; 6B:9A59 to 9B47: the route's numbers, lists, screen records and level records
StageRouteListNumbers152D = StageRouteData152D+$0
    .byte $80, $81, $82
StageRouteScriptNumbers152D = StageRouteData152D+$3
    .byte $89, $8A, $8B
StageRouteStages152D = StageRouteData152D+$6
    .byte $00, $01, $02
StageUnpackLists152D = StageRouteData152D+$9
    .byte $FE, $99, $25, $9A, $3E, $9A
StageRowMapLists152D = StageRouteData152D+$F
    .addr StageRouteData152D+$15, StageRouteData152D+$22, StageRouteData152D+$2C
    .byte $00, $01, $02, $03, $04, $85, $10, $01, $02, $03, $04, $05, $FF, $00, $06, $07
    .byte $08, $09, $0A, $0B, $0C, $0D, $FF, $00, $0C, $0D, $0E, $8F, $10, $10, $11, $12
    .byte $13, $FF
StageScreenRecords152D = StageRouteData152D+$37
    .addr StageRouteData152D+$49, StageRouteData152D+$57, StageRouteData152D+$65, StageRouteData152D+$73, StageRouteData152D+$81, StageRouteData152D+$8F, StageRouteData152D+$9D, StageRouteData152D+$AB, StageRouteData152D+$B9
    .byte $00, $00, $00, $00, $03, $08, $00, $04, $00, $00, $20, $AA, $03, $00, $00, $00
    .byte $00, $00, $04, $08, $00, $05, $00, $00, $20, $AA, $00, $00, $00, $00, $00, $00
    .byte $05, $08, $00, $03, $00, $00, $30, $AA, $00, $00, $00, $01, $00, $00, $00, $08
    .byte $00, $02, $00, $00, $80, $0A, $00, $01, $01, $00, $20, $00, $00, $08, $00, $03
    .byte $00, $00, $80, $CA, $00, $00, $02, $00, $9F, $00, $00, $08, $00, $03, $00, $00
    .byte $80, $CA, $00, $01, $01, $01, $BF, $00, $00, $08, $00, $02, $00, $00, $80, $0A
    .byte $00, $00, $03, $01, $00, $00, $00, $08, $03, $03, $00, $00, $10, $6A, $00, $00
    .byte $02, $01, $00, $00, $00, $08, $00, $02, $00, $00, $EF, $6A, $00, $01
StageLevelRecords152D = StageRouteData152D+$C7
    .byte $D5, $B0, $00, $01, $C5, $B1, $00, $01, $65, $B2, $00, $01, $55, $B3, $00, $00
    .byte $65, $B2, $00, $00, $65, $B2, $00, $00, $55, $B3, $00, $00, $27, $B4, $00, $00
    .byte $55, $B3, $00, $00, $FF, $FF, $FF, $FF

; @original (the 120 bytes cleared at ScrollBgyLo by StageResetScroll152D and StageClearedWalkOn152D: TAI from KernelZeros)
; WHAT IT DOES: Clears the band scroll and camera state the block transfer cleared: the bands' Y scroll, the layer entries' column
; blocks, steps, screens and speeds, the camera's screen bytes and mode, the level's Y word, the Y offset, the water line,
; the camera's wave phase and the X limits. The state is laid out by name here, not in the original's order, so each name is cleared whole.
; HOW: One loop per name; A, X, Y and the flags are kept as the transfer kept them.
StageClearScrollState152D:
.a8
.i8
    php
    phx
    CLEAR_ORIG_3E54_120
    plx
    plp
    rts

; The original's table word $85A1 names no routine: the bytes after a routine's RTS, never code the game runs; a halt here.
NoCode85A1152D:
    stp
; The original's table word $9926 names no routine: the bytes after a routine's RTS, never code the game runs; a halt here.
NoCode9926152D:
    stp


; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; StageProbePointLists152D (probe lists of the program at sector 152D)
; @disc load raw 153D 71 12
; @disc bytes StageProbePointLists152D 71:DB54 32
