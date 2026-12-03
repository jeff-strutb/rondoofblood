; asm/rondo/system/stage_programs_census.s converted for the SA-1: the 031D, 043D, 064D, 10DD and 122D programs. These programs are loaded by no scene (codemap.unloaded_programs),
; so nothing reaches them yet; they are converted with the rest of the listing. The tables each routine reads are the disc's bytes of the
; program's own four sectors, written here as data (the build's @disc cannot read sectors no scene loads), their pointers made native.
; Conventions: snes/game/CONVENTIONS.md; snes/game/player_input.s head; snes/game/huc.inc; snes/game/slot.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export StageVecTileRead031D, StageVecClearStageBitRows031D, StageVecTerrainLookup031D, StageVecTerrainLookupAlt031D
.export StageStart031D, ResetStageVariables031D, StagePauseToggle031D, StageSubStepPlay031D
.export StageSectionNext031D, StageSubModeOpening031E, ExpandStageVramRuns031E, StartStageLists031E
.export SetHealthBarAddress031E, RunStageGaugeB031E, RunStageGaugeFromFrameB031E, GaugeTimerCheckB031E
.export GaugeStepB031E, GaugeStepUpB031E, SetGaugeAddressB031E, BossFlashMaskCell031E
.export SetStageTileVramAddress031E, StagePausedIdle031E, StagePausedStep031E, StepStageSequence031E
.export SpawnStageObjectsRows34031E, StepStageEnding031E, StepStageEndingFade031F, MaskStageRowCopy031F
.export MaskStageRow031F, BlendStageStockRows031F, BlendStageScoreAddRows031F, BlendStageScoreRows031F
.export BlendStageRowChanges031F, BlendStageRowPair031F, ExpandStageLists031F, ClearStageBitRowsFour031F
.export SpawnStageObject031F, HitTestAllObjects031F, HitTestObject031F, TerrainLookup0320
.export TerrainLookupAlt0320, TileStepC0320, TileRowA0320, TileRowB0320
.export TileHalfStepA0320, TileHalfStepB0320, TileStepD0320, TileRowC0320
.export TileRowD0320, TileStepTwice0320, TileRowOffset0320, TileStepOffset0320
.export TileRowE0320, StageGateByState0320, StageGateShow0320, StageDoorTouched0320
.export StageGateRise0320, StageGateFall0320, StageStart043D, ResetStageVariables043D
.export StageSectionNext043D, ExpandStageVramRuns043E, StartStageLists043E, ExpandStageLists043F
.export TerrainLookup0440, TerrainLookupAlt0440, StageStart064D, ResetStageVariables064D
.export StageSectionNext064D, ExpandStageVramRuns064E, StartStageLists064E, ExpandStageLists064F
.export TerrainLookup064F, TerrainLookupAlt064F, StageStart10DD, ResetStageVariables10DD
.export StageSectionNext10DD, ExpandStageVramRuns10DE, StartStageLists10DE, ExpandStageLists10DF
.export TerrainLookup10E0, TerrainLookupAlt10E0, StageStart122D, ResetStageVariables122D
.export StageSectionNext122D, ExpandStageVramRuns122E, StartStageLists122E, ExpandStageLists122F
.export TerrainLookup122F, TerrainLookupAlt122F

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

; @entry HitStoreRts031F 6B:97FE
; a RTS of the program (a sub-step's handler that does nothing)
HitStoreRts031F:
.a8
.i8
    rts

; @entry ProgramRts8224_31D 6B:8224
; a RTS of the program (a sub-step's handler that does nothing)
ProgramRts8224_31D:
.a8
.i8
    rts

; @entry ProgramRts8225_31D 6B:8225
; a RTS of the program (a sub-step's handler that does nothing)
ProgramRts8225_31D:
.a8
.i8
    rts

; @original StageVecTileRead031D 6B:8006
; WHAT IT DOES: The program's entry at $8006: goes to TerrainTileRead0320. The programs at 043D and 10DD hold the same table. Nothing found calls it.
; HOW: One jump, no frame of its own.
; Entry, exit: as TerrainTileRead0320.
StageVecTileRead031D:
.a8
.i8
    JUMP TerrainTileRead0320

; @original StageVecClearStageBitRows031D 6B:8009
; WHAT IT DOES: The program's entry at $8009: goes to ClearStageBitRowsFour031F. The programs at 043D and 10DD hold the same table. Nothing found calls it.
; HOW: One jump, no frame of its own.
; Entry, exit: as ClearStageBitRowsFour031F.
StageVecClearStageBitRows031D:
.a8
.i8
    jmp ClearStageBitRowsFour031F

; @original StageVecTerrainLookup031D 6B:800C
; WHAT IT DOES: The program's entry at $800C: goes to TerrainLookup0320. The programs at 043D and 10DD hold the same table. Nothing found calls it.
; HOW: One jump, no frame of its own.
; Entry, exit: as TerrainLookup0320.
StageVecTerrainLookup031D:
.a8
.i8
    jmp TerrainLookup0320

; @original StageVecTerrainLookupAlt031D 6B:800F
; WHAT IT DOES: The program's entry at $800F: goes to TerrainLookupAlt0320. The programs at 043D and 10DD hold the same table. Nothing found calls it.
; HOW: One jump, no frame of its own.
; Entry, exit: as TerrainLookupAlt0320.
StageVecTerrainLookupAlt031D:
.a8
.i8
    jmp TerrainLookupAlt0320

; @original StageStart031D 6B:802D
; WHAT IT DOES: StageStart026D's code in the program at 031D: its section order table at $9E09, its rows 3 and 4 spawner at $8F4E.
; HOW: StageStartOrderAt (the body of 026D:02D) with those two. The music and plain ends after it are the bytes of StageStartMusic026D and StageStartPlain026D at the same addresses, which serve here.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageStart031D:
.a8
.i8
    CALL VecResetGameState
    jsr StartStageLists031E
    jsr ExpandStageVramRuns031E
    CALL InitStage031E
    CALL MapOverlayBanks5And6
    CALL PlayerProgramStart
    CALL SpawnStageObjectsRows01031E
    jsr SpawnStageObjectsRows34031E
    CALL SetUpStageObjects031E
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda SectionOrder031D,y
    sta <zField86
    jsr ResetStageVariables031D
    BBS_KEEP 0, <zField8E, :+
    JUMP StageStartPlain026D
:
    lda <zStage
    bpl :+
    JUMP StageStartMusic026D
:
    cmp #$0C
    bne :+
    JUMP StageStartMusic026D
:
    JUMP VecCdPlayAgain

; @original ResetStageVariables031D 6B:80B4
; WHAT IT DOES: While the game runs, clears the random bytes, zWaveCounter, zFrameTick and $207C-$207D, and points $207E at $BF1E.
; HOW: reset_stage_variables (player_stage_start.c), the body of 024D:0CB, with this program's pointer.
; 16-bit: zScriptPtr as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $BF and N set. X, Y, C, V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ResetStageVariables031D:
.a8
.i8
    lda <zGameRunning
    beq ResetStageVariables031D_at0
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad031D
    sta zScriptPtrBank
    rep #$20
.a16
    lda #.loword(DemoPad031D)
    sta <zScriptPtr
    sep #$20
.a8
ResetStageVariables031D_at0:
    rts

; @original StagePauseToggle031D 6B:818B
; WHAT IT DOES: Pauses the stage when RUN is pressed, unless the fade is running, the display is still off, or
; zPaused's bit 1 holds the pause (as StagePauseToggle, 024D:1A2). Programs 043D and 10DD hold the same bytes.
; HOW: zFadeActive XOR 1 must not be zero; BiosJoyTrigger's bit 3; zDisplayDelay zero; BBS1 of zPaused (a read);
; StagePauseSet's bytes at $8E8A.
; Entry: nothing. Exit: A the last value loaded or computed, N and Z from it; or as StagePauseSet. X, Y, C and V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StagePauseToggle031D:
.a8
.i8
    lda <zFadeActive
    eor #$01
    beq StagePauseToggle031D_at0
    lda BiosJoyTrigger
    and #$08
    beq StagePauseToggle031D_at0
    lda <zDisplayDelay
    bne StagePauseToggle031D_at0
    BBS_KEEP 1, <zPaused, StagePauseToggle031D_at0
    CALL StagePauseSet
StagePauseToggle031D_at0:
    rts

; @original StageSubStepPlay031D 6B:81A3
; WHAT IT DOES: StageSubStepPlay026D's code in the program at 031D: its paused step at $8EA0 and its hit tests at $9697.
; HOW: StageSubStepPlay's code with this program's routines and table.
; 16-bit: PlayerSlowTimer, ScrollStepX, ScrollStepY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: as StageSubStepPlay.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSubStepPlay031D:
.a8
.i8
    CALL StageDemoPadStep
    CALL StageFadeTimer
    jsr StagePauseToggle031D
    BBR_KEEP 0, <zPaused, StageSubStepPlay031D_run
    jmp StagePausedStep031E
StageSubStepPlay031D_run:
    inc <zWaveCounter
    rep #$20
.a16
    lda PlayerSlowTimer
    sep #$20
.a8
    beq StageSubStepPlay031D_at0
    dec PlayerSlowTimer
    bne StageSubStepPlay031D_at1
    dec PlayerSlowTimer+1
    bne StageSubStepPlay031D_at1
    lda #$09
    ldx #$07
    CALL VecStartScriptSlotKind1
StageSubStepPlay031D_at1:
    rep #$20
.a16
    stz ScrollStepX
    stz ScrollStepY
    sep #$20
.a8
    TST_KEEP $01, PlayerSlowTimer+0
    bne StageSubStepPlay031D_at2
StageSubStepPlay031D_at0:
    CALL StagePlayerFrame026D
    lda <zSubStep
    bne StageSubStepPlay031D_next
    CALL VecPlayerAndCameraFrame
StageSubStepPlay031D_at2:
    lda <zField8E
    bpl StageSubStepPlay031D_at3
    CALL StagePlayerToCentre026D
    bra StageSubStepPlay031D_at4
StageSubStepPlay031D_at3:
    CALL StageCameraStep026D
    TST_KEEP $01, PlayerSlowTimer+0
    bne StageSubStepPlay031D_at4
    CALL StagePlayerFrameB026D
StageSubStepPlay031D_at4:
    CALL StepScrollAndRunObjects026E
    jsr HitTestAllObjects031F
    CALL StepStageFrame026E
    CALL MapOverlayBanks5And6At
    CALL PlayerProgramMoveAndPush
StageSubStepPlay031D_next:
    lda <zSubStep
    stz <zSubStep
    asl a
    tax
    jmp (StagePlayHandlers031D,x)

; @original StageSectionNext031D 6B:8634
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83 set from this program's section order by it.
; HOW: As StageSectionNext (024D:66A), with this program's table.
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSectionNext031D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda SectionOrder031D,y
    sta <zField83
    rts

; @original StageSubModeOpening031E 6B:8818
; WHAT IT DOES: Sub-mode 5, the opening, in the program at 031D: the wave counter, the stage frame, the player's frame, camera, scroll and objects and the ending's step; once zField8E's bit 0 is set TimeSlowMode and the start pose are cleared and the stage goes into play with one frame of forced pad.
; HOW: As the C.
; Entry: nothing. Exit: A 1, N and Z from it when the stage goes into play; else as the ending's step left them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSubModeOpening031E:
.a8
.i8
    inc <zWaveCounter
    CALL StepStageFrame031E
    CALL StagePlayerFrame026D
    CALL VecPlayerAndCameraFrame
    CALL StageCameraStep026D
    CALL StepScrollAndRunObjects026E
    jsr StepStageEnding031E
    BBR_KEEP 0, <zField8E, StageSubModeOpening031E_at0
    stz TimeSlowMode
    lda #$01
    sta <zGameSubMode
    sta OBJ_PAD_FORCE_FRAMES
    stz PlayerStartPose
StageSubModeOpening031E_at0:
    rts

; @original ExpandStageVramRuns031E 6B:883D
; WHAT IT DOES: Clears the stage's VRAM copy buffer and fills the runs of the current section's list, from this program's table of lists at $9E19.
; HOW: expand_vram_runs (stage_vram_runs.c), the body of 024E:082, with this program's table.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list position, N 0, Z 1, C 1. Clobbers zTemp00-02.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageVramRuns031E:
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
    lda StageVramRunTable031E,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
ExpandStageVramRuns031E_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRuns031E_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRuns031E_at0
    rts
ExpandStageVramRuns031E_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRuns031E_at1
    bra ExpandStageVramRuns031E_at2

; @original StartStageLists031E 6B:886C
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage lists, and the section's script for the character in script slot 7.
; HOW: As StartStageLists (024E:0B1), with this program's tables, ExpandStageLists031F, script slot 7 (the loaded routine: 6) and its return addresses.
; Entry: nothing. Exit: as StartScriptSlotKind1, X 7; C and V from the script index's add. Y as the list expansion left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StartStageLists031E:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListNumbers031E,x
    CALL VecStartListChannel0Kind2
    jsr ExpandStageLists031F
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptNumbers031E,x
    ldx #$07
    JUMP VecStartScriptSlotKind1

; @original SetHealthBarAddress031E 6B:8BF9
; WHAT IT DOES: While zField99 is not 0, sets the VRAM address of the bar at the cell $5E less it counts.
; HOW: The address is one 16-bit sum (the cell's nibble, its high nibble times eight, $6500), X and Y its low and high bytes. As SetHealthBarAddress (024E:443), calling the setter loaded at its JSR's address (several programs hold these bytes).
; Entry: nothing. Exit, zField99 0: A 0, Z set. Else: A 2, X and Y the address, C and V from the last add.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
SetHealthBarAddress031E:
.a8
.i8
    lda <zField99
    beq SetHealthBarAddress031E_at0
    lda #$5E
    sec
    sbc <zField99
    pha
    rep #$20
.a16
    and #$000F
    sta <zTemp00
    sep #$20
.a8
    pla
    rep #$20
.a16
    and #$00F0
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    adc #$6500
    sep #$20
.a8
    tax
    xba
    tay
    CALL SetVramAddresses031F
SetHealthBarAddress031E_at0:
    rts

; @original RunStageGaugeB031E 6B:8C22
; WHAT IT DOES: The gauge object's frame, as RunStageGaugeB (024E:46C) with this program's spawn (SpawnStageObject031F).
; Programs 043E and 10DE hold the same bytes.
; HOW: SpawnStageObject031F for row 2, the gauge value cleared, running into RunStageGaugeFromFrameB031E.
; Entry: nothing. Exit: as the step the timer check took.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
RunStageGaugeB031E:
.a8
.i8
    ldx #$02
    jsr SpawnStageObject031F
    stz BossGaugeShown

; @original RunStageGaugeFromFrameB031E 6B:8C2A
; WHAT IT DOES: The gauge's frame where StepStageFrame031E enters it (as RunStageGaugeFromFrameB, 024E:474):
; without the object's frame, RunStageGaugeB031E; else its X low byte one down unless it is $D8, and the timer
; check (GaugeTimerCheckB031E). Programs 043E and 10DE hold the same bytes.
; HOW: A test of the frame, a compare and a DEC, running into GaugeTimerCheckB031E.
; Entry: nothing. Exit: as the step the timer check took.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
RunStageGaugeFromFrameB031E:
.a8
.i8
    lda OBJ_FRAME+85
    beq RunStageGaugeB031E
    lda OBJ_X+170
    cmp #$D8
    beq GaugeTimerCheckB031E
    dec OBJ_X+170

; @original GaugeTimerCheckB031E 6B:8C39
; WHAT IT DOES: While the life timer of slot 85 is zero, the gauge steps (GaugeStepB031E); else the boss gauge's flash
; at $8CDB (as GaugeTimerCheckB, 024E:483). Programs 043E and 10DE hold the same bytes.
; HOW: LDA and the two jumps.
; Entry: nothing. Exit: as the step or the flash taken.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
GaugeTimerCheckB031E:
.a8
.i8
    lda BossGaugeEnding
    beq GaugeStepB031E
    JUMP BossGaugeFlash026E

; @original GaugeStepB031E 6B:8C41
; WHAT IT DOES: Moves the gauge one step towards its target, as GaugeStep with this program's VRAM routines (024E:48B). Programs 043E and 10DE hold the same bytes.
; HOW: As GaugeStepB, the VRAM routines at $961C, $9631 and $9640.
; Entry: nothing. Exit: as GaugeStep.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
GaugeStepB031E:
.a8
.i8
    lda OBJ_HEALTH+16
    bmi GaugeStepB031E_at0
    cmp BossGaugeShown
    beq GaugeStepUpB031E_at0
    bcs GaugeStepUpB031E
    jsr SetGaugeAddressB031E
    ldx #$0F
    ldy #$FF
    CALL AndVramData
    dec BossGaugeShown
    rts
GaugeStepB031E_at0:
    pha
    stz OBJ_HEALTH+16
    jsr GaugeTimerCheckB031E
    pla
    sta OBJ_HEALTH+16
    ldy BossGaugeShown
    bne GaugeStepUpB031E_at0
    sta BossGaugeEnding
    rts

; @original GaugeStepUpB031E 6B:8C6D
; WHAT IT DOES: Grows the gauge one, as GaugeStepUp with this program's VRAM routines (024E:4B7). Programs 043E and 10DE hold the same bytes.
; HOW: As GaugeStepUpB, the VRAM routines at $961C, $9631 and $9640.
; Entry: nothing. Exit: as GaugeStepUp.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
GaugeStepUpB031E:
.a8
.i8
    inc BossGaugeShown
    jsr SetGaugeAddressB031E
    ldx #$F0
    ldy #$00
    CALL OrVramData
GaugeStepUpB031E_at0:
    rts

; @original SetGaugeAddressB031E 6B:8C7A
; WHAT IT DOES: Points the VDC at the gauge's cell for its value, as SetGaugeAddress with this program's VRAM routine (024E:4C4). Programs 043E and 10DE hold the same bytes.
; HOW: As SetGaugeAddressB, the VRAM routines at $961C, $9631 and $9640.
; 16-bit: zTemp08, zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: nothing. Exit: as SetGaugeAddress.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
SetGaugeAddressB031E:
.a8
.i8
    lda BossGaugeShown
    beq GaugeStepUpB031E_at0
    cmp #$3F
    rep #$20
.a16
    stz <zTemp08
    sep #$20
.a8
    bcc SetGaugeAddressB031E_at0
    rep #$20
.a16
    lda #$01C0
    sta <zTemp08
    sep #$20
.a8
SetGaugeAddressB031E_at0:
    lda #$5E
    sec
    sbc BossGaugeShown
    pha
    rep #$20
.a16
    and #$000F
    clc
    adc #$0040
    sta <zTemp00
    sep #$20
.a8
    pla
    rep #$20
.a16
    and #$00F0
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    adc #$7D00
    sta <zTemp00
    clc
    lda <zTemp08
    adc <zTemp00
    sep #$20
.a8
    tax
    xba
    tay
    CALL SetVramAddresses031F
SetGaugeAddressB031E_ret:
    rts

; @original BossFlashMaskCell031E 6B:8D1A
; WHAT IT DOES: Masks one cell of VRAM, $40 words, with random bits and a pattern by the flash's step (as BossFlashMaskCell,
; 024E:564). Programs 043E and 10DE hold the same bytes.
; HOW: The VRAM address from X and Y (SetVramAddresses031F); for each word, BossFlashMasks026E by the step's low three bits OR a
; random byte OR zRandom2 OR zRandom1 is both masks of AndVramData, X kept on the stack.
; Entry: X and Y the address. Exit: X 0, N 0, Z 1; A, Y, C and V as the last AndVramData left them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
BossFlashMaskCell031E:
.a8
.i8
    CALL SetVramAddresses031F
    ldx #$40
BossFlashMaskCell031E_at0:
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
    bne BossFlashMaskCell031E_at0
    rts

; @original SetStageTileVramAddress031E 6B:8E3D
; WHAT IT DOES: Sets the VRAM address of the tile pair zTemp04 names, from this program's table of addresses.
; HOW: As SetStageTileVramAddress (024E:687): zTemp04 less bit 0 indexes the table; a tail JMP to the setter loaded at that address (several programs hold these bytes).
; Entry: zTemp04. Exit: A 2, N and Z from it, X the address low, Y the high.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
SetStageTileVramAddress031E:
.a8
.i8
    lda <zTemp04
    and #$FE
    tax
    lda StageTileVramAddress031E,x
    ldy StageTileVramAddress031E+1,x
    tax
    JUMP SetVramAddresses031F

; @original StagePausedIdle031E 6B:8E64
; WHAT IT DOES: Nothing: the return the paused step goes to while the pause screen is not up. Programs 043E and 10DE hold the same bytes.
; HOW: RTS.
; Entry, exit: all kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StagePausedIdle031E:
.a8
.i8
    rts

; @original StagePausedStep031E 6B:8EA0
; WHAT IT DOES: The paused game's frame, as StagePausedStep (024E:6EA): until the pause screen is up (zPaused bit 1) StagePausedIdle031E, then the sequence. Programs 043E and 10DE hold the same bytes.
; HOW: BBR1 of zPaused to StagePausedIdle031E at $8E64; else on into StepStageSequence031E.
; Entry: X and Y the caller's. Exit: as StagePausedIdle031E or StepStageSequence031E leaves them.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StagePausedStep031E:
.a8
.i8
    BBR_KEEP 1, <zPaused, StagePausedIdle031E

; @original StepStageSequence031E 6B:8EA3
; WHAT IT DOES: Steps the stage's opening sequence one count (as StepStageSequence, 024E:6ED), with this program's
; tables, blends and list channel 4 for 2. Programs 043E and 10DE hold the same bytes.
; HOW: As StepStageSequence: the count is StageVar350F; the tables of scripts, frames and lists are at $8F1A, $8F27,
; $8F34 and $8F41, a byte each, by half the count; the list starts on channel 4.
; Entry: X and Y as the blends take them. Exit: as the last step left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StepStageSequence031E:
.a8
.i8
    lda OBJ_FALL_DRIFT_DELAY+86+1
    sta <zTemp00
    cmp #$1A
    bne StepStageSequence031E_at0
    RMB_KEEP 1, <zPaused
    stz OBJ_FALL_DRIFT_DELAY+86+1
    lda OBJ_PAD_FORCED+86+1
    eor #$01
    sta OBJ_PAD_FORCED+86+1
    beq StepStageSequence031E_at1
    RMB_KEEP 0, <zPaused
StepStageSequence031E_at1:
    rts
StepStageSequence031E_at0:
    inc OBJ_FALL_DRIFT_DELAY+86+1
    BBS_KEEP 0, <zTemp00, StepStageSequence031E_at2
    lsr <zTemp00
    ldx <zTemp00
    lda StepStageSequence031EValues,x
    ldx #$02
    CALL VecStartScriptSlotKind4
    ldx <zTemp00
    lda StepStageSequence031ETables,x
    ldx #$0B
    CALL VecStartScriptSlotKind4
    ldx <zTemp00
    lda StepStageSequence031ETables2,x
    sta OBJ_FRAME+87
    ldx <zTemp00
    lda StepStageSequence031EValues2,x
    beq StepStageSequence031E_at1
    bmi StepStageSequence031E_at3
    ldx #$04
    JUMP VecStartListChannelKind2
StepStageSequence031E_at3:
    lda #$64
    clc
    adc OBJ_PAD_FORCED+86+1
    ldx #$04
    JUMP VecStartListChannelKind2
StepStageSequence031E_at2:
    lda <zTemp00
    cmp #$11
    bne StepStageSequence031E_at1
    lda OBJ_PAD_FORCED+86+1
    bne StepStageSequence031E_at4
    lda #$01
    sta StageBlendOn+1
    CALL ClearStageStateBytes
    jmp BlendStageScoreRows031F
StepStageSequence031E_at4:
    stz StageBlendOn+1
    jsr BlendStageStockRows031F
    jmp BlendStageScoreAddRows031F

; @original SpawnStageObjectsRows34031E 6B:8F4E
; WHAT IT DOES: Unless zField8E bit 0 is set, spawns rows 3 and 4 and sets up the two anchor objects and the player byte.
; HOW: SpawnSecondPairBody (stage_spawn.c), the body of 024E:798, spawning with the row spawn loaded at its JSR's address (several programs hold these bytes), with this copy's return addresses.
; Entry: nothing. Exit when it spawned: A 2, X 4, Y the second slot, N and Z from A; else as entered.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
SpawnStageObjectsRows34031E:
.a8
.i8
    BBR_KEEP 0, <zField8E, SpawnStageObjectsRows34031E_at0
    rts
SpawnStageObjectsRows34031E_at0:
    ldx #$03
    jsr SpawnStageObject031F
    inx
    jsr SpawnStageObject031F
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

; @original StepStageEnding031E 6B:8F7A
; WHAT IT DOES: StepStageEnding's code in the program at 031D, but for no stage $10 test, with this program's tables and fade.
; HOW: StepStageEnding's code at this address.
; 16-bit: OBJ_VY, OBJ_VX as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: as StepStageEnding. Exit: as the last step left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StepStageEnding031E:
.a8
.i8
    lda OBJ_STATE_BEFORE_HIT+84
    bne StepStageEnding031E_at0
    lda <zStage
    beq StepStageEnding031E_at1
    cmp #$0C
    beq StepStageEnding031E_at1
    CALL VecCdPlayAgain
StepStageEnding031E_at1:
    inc OBJ_STATE_BEFORE_HIT+84
StepStageEnding031E_at0:
    dec OBJ_FLING_WAIT+85
    bne StepStageEnding031E_at2
    inc OBJ_DISSOLVE_CLOCK_D+85
    ldy OBJ_DISSOLVE_CLOCK_D+85
    cpy #$07
    bne StepStageEnding031E_at3
    stz OBJ_FRAME+85
    SMB_KEEP 0, <zField8E
    rts
StepStageEnding031E_at3:
    lda StageEndingSpeeds031E,y
    xba
    lda #$00
    rep #$20
.a16
    lsr a
    sta OBJ_VY+170
    sep #$20
.a8
    lda StageEndingTimers031E,y
    sta OBJ_FLING_WAIT+85
StepStageEnding031E_at2:
    lda OBJ_DISSOLVE_CLOCK_D+85
    cmp #$06
    bne StepStageEnding031E_at4
    lda OBJ_FLING_WAIT+85
    cmp #$1F
    bne StepStageEnding031E_at5
    stz OBJ_FRAME+84
StepStageEnding031E_at5:
    sta OBJ_CHILD_ORDER+84
StepStageEnding031E_at4:
    ldx #$55
    CALL VecApplyVelocityY
    dec OBJ_FLING_WAIT+84
    bne StepStageEnding031E_at6
    inc OBJ_DISSOLVE_CLOCK_D+84
    ldy OBJ_DISSOLVE_CLOCK_D+84
    lda StageEndingSpeeds031E,y
    xba
    lda #$00
    rep #$20
.a16
    lsr a
    sta OBJ_VX+168
    sep #$20
.a8
    lda StageEndingTimers031E,y
    sta OBJ_FLING_WAIT+84
StepStageEnding031E_at6:
    ldx #$54
    CALL VecApplyVelocityX
    lda OBJ_DISSOLVE_CLOCK_D+84
    cmp #$06
    beq StepStageEnding031E_at7
    rts
StepStageEnding031E_at7:
    lda OBJ_CHILD_ORDER+84
    bra StepStageEndingFade031F

; @original StepStageEndingFade031F 6B:9018
; WHAT IT DOES: StepStageEndingFade's code in the program at 031D, with its rows at $9008 and its own mask routine.
; HOW: StepStageEndingFade's code at this address.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: A the pick. Exit: as the last column left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StepStageEndingFade031F:
.a8
.i8
    sta <SpritesLeft
    cmp #$20
    bcc StepStageEndingFade031F_at11
    and #$1F
    lsr a
    bcc StepStageEndingFade031F_at12
    clc
    adc #$10
StepStageEndingFade031F_at12:
    adc #$20
StepStageEndingFade031F_at11:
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
    lda StageEndingFadeRows031E,x
    sta <zTemp10
    sep #$20
.a8
    lda StageEndingFadeRows031E+2,x
    sta <zTemp12
    lda StageEndingFadeRows031E+3,x
    sta <zProduct0
StepStageEndingFade031F_at14:
    CALL VecNextRandom
    CALL MaskVramRowsRandom031F
    lda <zProduct0
    rep #$20
.a16
    and #$00FF
    clc
    adc <zTemp10
    sta <zTemp10
    sep #$20
.a8
    dec <zTemp12
    bne StepStageEndingFade031F_at14
    rts

; @original MaskStageRowCopy031F 6B:90C5
; WHAT IT DOES: Masks one row of the stage's mask buffer from the cells two on: each of the row's eight cells ANDed with the mask in zTemp00.
; HOW: As MaskStageRowCopy (024F:113), with this program's offset table.
; Entry: X the row's base offset, zTemp00 the mask, Y kept for the caller. Exit: A the last cell written, N and Z from X, C and V from the last offset add. X and Y kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
MaskStageRowCopy031F:
.a8
.i8
    stx <zTemp08
    phx
    phy
    ldx #$07
MaskStageRowCopy031F_at0:
    lda StageMaskOffsets031F,x
    clc
    adc <zTemp08
    tay
    lda StageMaskBuffer+2,y
    and <zTemp00
    sta StageMaskBuffer,y
    dex
    bpl MaskStageRowCopy031F_at0
    ply
    plx
    rts

; @original MaskStageRow031F 6B:90E0
; WHAT IT DOES: Masks one row of the stage's mask buffer from the cells in place: each of the row's eight cells ANDed with the mask in zTemp00.
; HOW: As MaskStageRow (024F:12E), with this program's offset table.
; Entry: X the row's base offset, zTemp00 the mask, Y kept for the caller. Exit: A the last cell written, N and Z from X, C and V from the last offset add. X and Y kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
MaskStageRow031F:
.a8
.i8
    stx <zTemp08
    phx
    phy
    ldx #$07
MaskStageRow031F_at0:
    lda StageMaskOffsets031F,x
    clc
    adc <zTemp08
    tay
    lda StageMaskBuffer,y
    and <zTemp00
    sta StageMaskBuffer,y
    dex
    bpl MaskStageRow031F_at0
    ply
    plx
    rts

; @original BlendStageStockRows031F 6B:9103
; WHAT IT DOES: Shows the player's stock on the stage's tile rows when it changed (as BlendStageStockRows, 024F:151). Programs 043F and 10DF hold the same bytes.
; HOW: SaveAndMapStageBanks' bytes, BlendStageRowPair031F, a tail jump into RestoreStageBanks' bytes.
; Entry: X and Y the caller's. Exit: as BlendStageStockRows.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
BlendStageStockRows031F:
.a8
.i8
    CALL SaveAndMapStageBanks
    lda StageBlendOn+1
    beq BlendStageStockRows031F_at0
    lda StageShownStock
    cmp <zStock
    beq BlendStageStockRows031F_at1
    lda <zGameSubMode
    cmp #$01
    bne BlendStageStockRows031F_at1
    SMB_KEEP 1, <zPaused
    lda #$C0
    sta StageSequenceDelay
    JUMP RestoreStageBanks
BlendStageStockRows031F_at0:
    phx
    stz StageBlendOn
    lda <zStock
    sta StageShownStock
    CLX_KEEP
    jsr BlendStageRowPair031F
    plx
BlendStageStockRows031F_at1:
    JUMP RestoreStageBanks

; @original BlendStageScoreAddRows031F 6B:9133
; WHAT IT DOES: Shows the score being added on the stage's tile rows while the blend is off (as BlendStageScoreAddRows,
; 024F:181). Programs 043F and 10DF hold the same bytes.
; HOW: SaveAndMapStageBanks' bytes, BlendStageRowPair031F twice, a tail jump into RestoreStageBanks' bytes.
; Entry: X and Y the caller's. Exit: as BlendStageScoreAddRows.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
BlendStageScoreAddRows031F:
.a8
.i8
    CALL SaveAndMapStageBanks
    lda StageBlendOn+1
    bne BlendStageStockRows031F_at1
    phx
    stz StageBlendOn
    lda <zScoreAddLo
    ldx #$03
    jsr BlendStageRowPair031F
    lda <zScoreAddHi
    ldx #$05
    jsr BlendStageRowPair031F
    plx
    JUMP RestoreStageBanks

; @original BlendStageScoreRows031F 6B:915E
; WHAT IT DOES: Shows the score on the stage's tile rows, a row of changes a step, when it changed (as BlendStageScoreRows,
; 024F:1AC). Programs 043F and 10DF hold the same bytes.
; HOW: SaveAndMapStageBanks' bytes, BlendStageRowChanges031F for the score's three bytes, a tail jump into
; RestoreStageBanks' bytes.
; Entry: X the caller's. Exit: as BlendStageScoreRows.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
BlendStageScoreRows031F:
.a8
.i8
    CALL SaveAndMapStageBanks
    lda StageBlendOn+1
    bne :+
    jmp BlendStageScoreRows031F_at0
:
    sta StageBlendOn
    lda StageBlendStep
    bne BlendStageScoreRows031F_at1
    lda <zGameSubMode
    cmp #$06
    beq BlendStageScoreRows031F_at2
    BBR_KEEP 1, <zPaused, BlendStageScoreRows031F_at3
BlendStageScoreRows031F_at2:
    lda #$05
    sta StageBlendStep
BlendStageScoreRows031F_at3:
    lda OBJ_WORK_D+86
    cmp <zScore0
    bne BlendStageScoreRows031F_at1
    lda OBJ_WORK_E+86
    cmp <zScore1
    bne BlendStageScoreRows031F_at1
    lda OBJ_WORK_F+86
    cmp <zScore2
    beq BlendStageScoreRows031F_at0
    inc StageBlendStep
    lda <zScore0
    sta OBJ_WORK_J+86
    lda <zScore1
    sta OBJ_WORK_K+86
    lda <zScore2
    sta OBJ_WORK_L+86
BlendStageScoreRows031F_at1:
    phx
    lda OBJ_WORK_D+86
    sta <zBiosAl
    lda <zScore0
    ldx #$01
    jsr BlendStageRowChanges031F
    lda OBJ_WORK_E+86
    sta <zBiosAl
    lda <zScore1
    ldx #$03
    jsr BlendStageRowChanges031F
    lda OBJ_WORK_F+86
    sta <zBiosAl
    lda <zScore2
    ldx #$05
    jsr BlendStageRowChanges031F
    plx
    inc StageBlendStep
    lda StageBlendStep
    cmp #$06
    bne BlendStageScoreRows031F_at0
    stz StageBlendStep
    lda <zScore0
    sta OBJ_WORK_D+86
    lda <zScore1
    sta OBJ_WORK_E+86
    lda <zScore2
    sta OBJ_WORK_F+86
BlendStageScoreRows031F_at0:
    JUMP RestoreStageBanks

; @original BlendStageRowChanges031F 6B:91E8
; WHAT IT DOES: Blends the rows a byte changed: for each nibble of the old byte (zBiosAl) that differs from the new (A), the old
; nibble's row is blended in at the step X or the step after (as BlendStageRowChanges, 024F:236). Programs 043F and 10DF hold the same bytes; these are 026F:1F4's at $91E8, filed again
; because the JSRs' return addresses are their own.
; HOW: The low nibbles compared, BlendStageTileRows026E called when they differ; then the high nibbles one step on.
; Entry: A the new byte, zBiosAl the old, X the step. Exit: as BlendStageRowChanges.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
BlendStageRowChanges031F:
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
    beq BlendStageRowChanges031F_at0
    ldy <zBiosAh
    CALL BlendStageTileRows026E
BlendStageRowChanges031F_at0:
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
    beq BlendStageRowChanges031F_at1
    ldy <zBiosAh
    CALL BlendStageTileRows026E
BlendStageRowChanges031F_at1:
    rts

; @original BlendStageRowPair031F 6B:9218
; WHAT IT DOES: Blends the two rows a byte names: its low nibble's row at the step X, its high nibble's row at the step after
; (as BlendStageRowPair, 024F:266). Programs 043F and 10DF hold the same bytes; these are 026F:224's at $9218, filed again
; because the JSR's return address is its own.
; HOW: BlendStageTileRows026E for the low nibble, called, then the same for the high nibble with the step one on, a
; tail jump.
; Entry: A the byte, X the step, Y the second row of the first blend. Exit: as BlendStageTileRows026E.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
BlendStageRowPair031F:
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

; @original ExpandStageLists031F 6B:9229
; WHAT IT DOES: Builds the stage's list buffer ($7D00, $300 bytes) from the current section's record, from this program's table of records at $9E11.
; HOW: expand_stage_lists (stage_lists.c), the body of 024F:277, with this program's table.
; 16-bit: zTemp00, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place; Y the last index used; X 0 if a run was stored, else kept. Clobbers zTemp00-04.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageLists031F:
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
    lda StageListTable031F,y
    sta <zTemp00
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
    rep #$20
.a16
    lda (<zTemp00),y
    sta <zTemp02
    sep #$20
.a8
    iny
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
    rep #$20
.a16
    and #$00FF
    clc
    adc <zTemp02
    sta <zTemp02
    sep #$20
.a8
    lda #$02
@at1:
    rep #$20
.a16
    and #$00FF
    clc
    adc <zTemp00
    sta <zTemp00
    sep #$20
.a8
    bra @at7

; @original ClearStageBitRowsFour031F 6B:928B
; WHAT IT DOES: Clears the stage's bit in four rows of VRAM words, four times over (as ClearStageBitRowsFour, 024F:2D9). Programs 043F and 10DF hold the same bytes.
; HOW: Three BSRs to ClearStageBitRows031F and the fall into it.
; Entry: as ClearStageBitRows031F. Exit: as the last ClearStageBitRows031F.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ClearStageBitRowsFour031F:
.a8
.i8
    CALL ClearStageBitRows031F
    CALL ClearStageBitRows031F
    CALL ClearStageBitRows031F
    JUMP ClearStageBitRows031F    ; the original runs on into ClearStageBitRows (a video routine, not converted)

; @original SpawnStageObject031F 6B:964F
; WHAT IT DOES: Puts a new object in the slot a row of this program's spawn tables names, with the row's frame, sprite set and X and Y low bytes.
; HOW: As SpawnStageObject (024F:3B0), with this program's tables and return address.
; Entry: X the row. Exit: A the Y low byte, N and Z from it, Y the slot. X kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
SpawnStageObject031F:
.a8
.i8
    lda StageSpawnSlot031F,x
    tay
    CALL VecClearObjectInY
    lda StageSpawnFrame031F,x
    sta OBJ_FRAME,y
    lda StageSpawnKind031F,x
    sta OBJ_SPRITE_SET,y
    lda StageSpawnXLo031F,x
    phx
    xba
    tya
    asl a
    tax
    xba
    sta OBJ_X,x
    plx
    lda StageSpawnYLo031F,x
    phx
    xba
    tya
    asl a
    tax
    xba
    sta OBJ_Y,x
    plx
    ora #$00                    ; N and Z from the Y low byte again (PLX took them)
    rts

; @original HitTestAllObjects031F 6B:9697
; WHAT IT DOES: One frame of hit testing in programs 031F, 043F and 10DF (as HitTestAllObjects, 024F:3F8).
; HOW: A JSR to ComputeHitboxPositions' bytes at $96B2, then HitTestObject031F for each object.
; Entry, exit: as HitTestAllObjects026F.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
HitTestAllObjects031F:
.a8
.i8
    phx
    CALL ComputeHitboxPositions
    ldx #$57
HitTestAllObjects031F_at1:
    jsr HitTestObject031F
    lda OBJ_INVULN_TIMER,x
    beq HitTestAllObjects031F_at0
    stz OBJ_HIT_TAKEN,x
    dec OBJ_INVULN_TIMER,x
HitTestAllObjects031F_at0:
    dex
    cpx #$10
    bcs HitTestAllObjects031F_at1
    plx
    rts

; @original HitTestObject031F 6B:9705
; WHAT IT DOES: The hit test of programs 031F, 043F and 10DF (as HitTestObject, 024F:466), with the table at $97C4.
; HOW: HitTestObject's code with this program's table; with no handler for the kind it returns through the RTS of the
; store handler's bytes at $97E2 (HitStoreHandler026F's).
; 16-bit: OBJ_X, OBJ_Y, zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry, exit: as HitTestObject026F.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
HitTestObject031F:
.a8
.i8
    stz OBJ_HIT_TAKEN,x
    lda OBJ_HITBOX_ON,x
    bne HitTestObject031F_at0
    jmp HitTestObject031F_at1
HitTestObject031F_at0:
    lda OBJ_HITBOX_HALF_W,x
    ora OBJ_HITBOX_HALF_H,x
    bne HitTestObject031F_at2
    jmp HitTestObject031F_at1
HitTestObject031F_at2:
    lda OBJ_HITBOX_DX,x
    sta <zTemp01
    lda OBJ_FACING_LEFT,x
    beq HitTestObject031F_at3
    lda <zTemp01
    eor #$FF
    inc a
    sta <zTemp01
HitTestObject031F_at3:
    SLOT2F
    lda <zTemp01
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc :+
    ora #$FF00
:
    clc
    adc OBJ_X,y
    sep #$20
.a8
    sta WorkByteA
    xba
    YKEEP
    beq :+
    jmp HitTestObject031F_at1
:
    SLOT2F
    lda OBJ_HITBOX_DY,x
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc :+
    ora #$FF00
:
    clc
    adc OBJ_Y,y
    sep #$20
.a8
    sta WorkByteB
    xba
    YKEEP
    bne HitTestObject031F_at1
    lda OBJ_HITBOX_ON,x
    bpl HitTestObject031F_at6
    CLY_KEEP
    bra HitTestObject031F_at7
HitTestObject031F_at6:
    ldy #$0F
HitTestObject031F_at7:
    lda OBJ_HITBOX_ON,y
    beq HitTestObject031F_at8
    lda HitboxHi,y
    bne HitTestObject031F_at8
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
    bcs HitTestObject031F_at9
    eor #$FF
    inc a
HitTestObject031F_at9:
    cmp StreamStepLo
    bcs HitTestObject031F_at8
    lda WorkByteB
    sec
    sbc HitboxYLo,y
    bcs HitTestObject031F_at10
    eor #$FF
    inc a
HitTestObject031F_at10:
    cmp StreamStepHi
    bcc HitTestObject031F_at11
HitTestObject031F_at8:
    dey
    bpl HitTestObject031F_at7
HitTestObject031F_at1:
    rts
HitTestObject031F_at11:
    txa
    sta OBJ_WORK_O,y
    sty <zHitSlot
    lda OBJ_WORK_N,y
    bne :+
    jmp HitStoreRts031F
:
    dec a
    asl a
    tay
    rep #$20
.a16
    lda HitHandlers031F,y
    sta <zTemp00
    sep #$20
.a8
    ldy <zHitSlot
    jmp (zTemp00)

; @original TerrainLookup0320 6B:984F
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object (as TerrainLookupB, 024F:5AB), from
; this program's probe table at $BDF5.
; HOW: TerrainLookupB's code with this program's table, reading with the read at $9923.
; 16-bit: zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: A probe, X object. Exit: as TerrainLookupB.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookup0320:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable0320,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookup0320_at1:
    iny
    lda (<zTemp0C),y
    cmp #$80
    beq TerrainLookup0320_at0
    dey
    SLOT2X
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    sep #$20
.a8
    XKEEP
    iny
    iny
    phy
    CALL TerrainTileRead0320
TerrainLookup0320_at2:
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
    jmp TerrainLookup0320_at1
:
    rts
TerrainLookup0320_at0:
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    CLA_KEEP
    bra TerrainLookup0320_at2

; @original TerrainLookupAlt0320 6B:98AF
; WHAT IT DOES: TerrainLookup0320, then a second look at each column that found floor (as TerrainLookupAltB, 024F:60B).
; HOW: TerrainLookupAltB's code with this program's table.
; 16-bit: zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry and exit: as TerrainLookup0320.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookupAlt0320:
.a8
.i8
    pha
    jsr TerrainLookup0320
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable0320,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookupAlt0320_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bpl :+
    jmp TerrainLookupAlt0320_at0
:
    bne :+
    jmp TerrainLookupAlt0320_at0
:
    SLOT2X
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    sep #$20
.a8
    XKEEP
    iny
    iny
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL TerrainTileRead0320
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAlt0320_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAlt0320_at1:
    ply
TerrainLookupAlt0320_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp TerrainLookupAlt0320_at2
:
    rts
TerrainLookupAlt0320_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAlt0320_at3

; @original TileStepC0320 6B:99F6
; WHAT IT DOES: A slope tile: moves the point's row by the table at $9A91 on its column (as TileStepC, 050F:752).
; HOW: TileStepC's code with this program's table.
; Entry and exit: as TileStepC.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileStepC0320:
.a8
.i8
    ldy <zTemp00
    lda TileStepsC0320,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileRowA0320 6B:9A03
; WHAT IT DOES: A slope tile: the point's new row from the eight by eight table at $9A99 on its row and column (as TileRowA, 050F:75F).
; HOW: TileRowA's code with this program's table.
; Entry and exit: as TileRowA.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileRowA0320:
.a8
.i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowsA0320,y
    sta <zTemp02
    lda #$81
    rts

; @original TileRowB0320 6B:9A14
; WHAT IT DOES: As TileRowB (050F:770), with the table at $9AD9.
; HOW: TileRowB's code with this program's table.
; Entry and exit: as TileRowB.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileRowB0320:
.a8
.i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowsB0320,y
    sta <zTemp02
    lda #$81
    rts

; @original TileHalfStepA0320 6B:9A25
; WHAT IT DOES: The tiles $87-$8A: a step from the pairs at $9A81 that differs between the tile's halves (as TileHalfStepA, 050F:781).
; HOW: TileHalfStepA's code with this program's table.
; Entry and exit: as TileHalfStepA.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileHalfStepA0320:
.a8
.i8
    sec
    sbc #$83
    asl a
    tay
    BBR_KEEP 2, <zTemp00, TileHalfStepA0320_at0
    iny
TileHalfStepA0320_at0:
    lda TileHalfStepsA0320,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileHalfStepB0320 6B:9A39
; WHAT IT DOES: The tiles $8C-$8F: a step from the pairs at $9A89 that differs between the tile's halves (as TileHalfStepB, 050F:795).
; HOW: TileHalfStepB's code with this program's table.
; Entry and exit: as TileHalfStepB.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileHalfStepB0320:
.a8
.i8
    sec
    sbc #$8C
    asl a
    tay
    BBS_KEEP 2, <zTemp00, TileHalfStepB0320_at0
    iny
TileHalfStepB0320_at0:
    lda TileHalfStepsB0320,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileStepD0320 6B:9A52
; WHAT IT DOES: As TileStepD (050F:7AE), with the table at $9B19.
; HOW: TileStepD's code with this program's table.
; Entry and exit: as TileStepD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileStepD0320:
.a8
.i8
    ldy <zTemp00
    lda TileStepsD0320,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileRowC0320 6B:9A5F
; WHAT IT DOES: As TileRowC (050F:7BB), with the table at $9B21.
; HOW: TileRowC's code with this program's table.
; Entry and exit: as TileRowC.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileRowC0320:
.a8
.i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowsC0320,y
    sta <zTemp02
    lda #$81
    rts

; @original TileRowD0320 6B:9A70
; WHAT IT DOES: As TileRowD (050F:7CC), with the table at $9B61.
; HOW: TileRowD's code with this program's table.
; Entry and exit: as TileRowD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileRowD0320:
.a8
.i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowsD0320,y
    sta <zTemp02
    lda #$81
    rts

; @original TileStepTwice0320 6B:9BA1
; WHAT IT DOES: As TileStepTwice (0510:0FD), with this program's tables.
; HOW: TileStepTwice's code, entering TileStepOffset0320 past its LDY.
; Entry: as TileStepTwice.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileStepTwice0320:
.a8
.i8
    ldy <zTemp00
    lda TileRowOffsets0320,y
    inc a
    tay
    bra TileStepOffset0320_at0

; @original TileRowOffset0320 6B:9BAA
; WHAT IT DOES: As TileRowOffset (0510:106), with this program's tables.
; HOW: TileRowOffset's code, entering TileRowE0320 at its TAY.
; Entry: as TileRowOffset.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileRowOffset0320:
.a8
.i8
    lda <zTemp02
    asl a
    asl a
    asl a
    ldy <zTemp00
    clc
    adc TileRowOffsets0320,y
    inc a
    bra TileRowE0320_at0

; @original TileStepOffset0320 6B:9BB8
; WHAT IT DOES: As TileStepOffset (0510:114), with this program's tables.
; HOW: TileStepOffset's code, storing through TileRowE0320's end.
; Entry: as TileStepOffset.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileStepOffset0320:
.a8
.i8
    ldy <zTemp00
TileStepOffset0320_at0:
    lda <zTemp02
    clc
    adc TileRowOffsets0320,y
    inc a
    bra TileRowE0320_at1

; @original TileRowE0320 6B:9BC3
; WHAT IT DOES: As TileRowE (0510:11F), with this program's tables.
; HOW: TileRowE's code with this program's table.
; Entry: as TileRowE.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TileRowE0320:
.a8
.i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
TileRowE0320_at0:
    tay
    lda TileRowsE0320,y
TileRowE0320_at1:
    sta <zTemp02
    lda #$81
    rts

; @original StageGateByState0320 6B:9C5F
; WHAT IT DOES: StageGateByState (0250:1BB) in this program.
; HOW: The same code with its own table of handlers at $9C71. The programs at 0440 and 10E0 hold the same bytes.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry, exit: as StageGateByState.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageGateByState0320:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda StageGateHandlers0320,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original StageGateShow0320 6B:9C7F
; WHAT IT DOES: StageGateShow (0250:1DB) in this program.
; HOW: The same code with its own frames at $9C8F and its own return address. The programs at 0440 and 10E0 hold the same bytes.
; Entry, exit: as StageGateShow.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageGateShow0320:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda StageGateFrames0320,y
    sta OBJ_FRAME,x
; @entry Entry9C8E_31D 6B:9C8E
Entry9C8E_31D:
.a8
.i8
    rts

; @original StageDoorTouched0320 6B:9C93
; WHAT IT DOES: StageDoorTouched (0250:1EF) in this program.
; HOW: The same code with its own return address. The programs at 0440 and 10E0 hold the same bytes.
; Entry, exit: as StageDoorTouched.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageDoorTouched0320:
.a8
.i8
    lda StageDoorHeld
    eor #$01
    and PlayerDoorReady
    beq StageDoorTouched0320_at2
    lda OBJ_HIT_TAKEN,x
    beq StageDoorTouched0320_at2
    cmp #$03
    bcs StageDoorTouched0320_at2
    lda OBJ_START_ARG,x
    and #$0F
    inc a
    sta <zField8C
    lda CameraMode
    cmp #$01
    beq StageDoorTouched0320_at0
    cmp #$18
    bne StageDoorTouched0320_at1
StageDoorTouched0320_at0:
    stz CameraMode
StageDoorTouched0320_at1:
    lda #$03
    sta <zSubStep
    inc OBJ_STATE,x
    stz OBJ_GATE_STEP,x
    lda #$04
    sta OBJ_GATE_WAIT,x
    lda OBJ_START_ARG,x
    and #$F0
    beq StageDoorTouched0320_at3
    stz <zRasterEffect
    stz CameraMode
    cmp #$F0
    beq StageDoorTouched0320_at2
    lsr a
    lsr a
    lsr a
    lsr a
    ora #$80
    phx
    ldx #$06
    CALL VecStartListChannelKind2
    plx
StageDoorTouched0320_at2:
    rts
StageDoorTouched0320_at3:
    lda OBJ_START_ARG,x
    cmp #$02
    bcc StageDoorTouched0320_at2
    cmp #$06
    bcs StageDoorTouched0320_at2
    lda #$0C
    JUMP BiosCdFade

; @original StageGateRise0320 6B:9D03
; WHAT IT DOES: StageGateRise (0250:25F) in this program.
; HOW: The same code with its own frames at $9C8F, return address and sound $66. The programs at 0440 and 10E0 hold the same bytes.
; Entry, exit: as StageGateRise.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageGateRise0320:
.a8
.i8
    dec OBJ_GATE_WAIT,x
    bne StageGateRise0320_at1
    inc OBJ_GATE_STEP,x
    lda OBJ_GATE_STEP,x
    cmp #$04
    bne StageGateRise0320_at0
    inc OBJ_STATE,x
    lda <zField8C
    ora #$80
    sta <zField8C
    lda #$66
    JUMP VecSoundCommand
StageGateRise0320_at0:
    lda #$04
    sta OBJ_GATE_WAIT,x
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda StageGateFrames0320,y
    clc
    adc OBJ_GATE_STEP,x
    sta OBJ_FRAME,x
    clc
    adc StageGateLists0320,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
StageGateRise0320_at1:
    rts

; @original StageGateFall0320 6B:9D68
; WHAT IT DOES: StageGateFall (0250:2C4) in this program.
; HOW: The same code with its own frames at $9C8F, return address and sound $66. The programs at 0440 and 10E0 hold the same bytes.
; Entry, exit: as StageGateFall.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageGateFall0320:
.a8
.i8
    dec OBJ_GATE_WAIT,x
    bne StageGateFall0320_at1
    dec OBJ_GATE_STEP,x
    bpl StageGateFall0320_at0
    inc OBJ_STATE,x
    lda #$66
    JUMP VecSoundCommand
StageGateFall0320_at0:
    lda #$04
    sta OBJ_GATE_WAIT,x
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda StageGateFrames0320,y
    clc
    adc OBJ_GATE_STEP,x
    sta OBJ_FRAME,x
    clc
    adc StageGateLists0320,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
StageGateFall0320_at1:
    rts

; @original StageStart043D 6B:802D
; WHAT IT DOES: StageStart026D's code in the program at 043D: its section order table at $9ECD, its rows 3 and 4 spawner at $8F4E.
; HOW: StageStartOrderAt (the body of 026D:02D) with those two. The music and plain ends after it are the bytes of StageStartMusic026D and StageStartPlain026D at the same addresses, which serve here.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageStart043D:
.a8
.i8
    CALL VecResetGameState
    jsr StartStageLists043E
    jsr ExpandStageVramRuns043E
    CALL InitStage043E
    CALL MapOverlayBanks5And6
    CALL PlayerProgramStart
    CALL SpawnStageObjectsRows01043E
    CALL SpawnStageObjectsRows34031E
    CALL SetUpStageObjects043E
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda SectionOrder043D,y
    sta <zField86
    jsr ResetStageVariables043D
    BBS_KEEP 0, <zField8E, :+
    JUMP StageStartPlain026D
:
    lda <zStage
    bpl :+
    JUMP StageStartMusic026D
:
    cmp #$0C
    bne :+
    JUMP StageStartMusic026D
:
    JUMP VecCdPlayAgain

; @original ResetStageVariables043D 6B:80B4
; WHAT IT DOES: While the game runs, clears the random bytes, zWaveCounter, zFrameTick and $207C-$207D, and points $207E at $C340.
; HOW: reset_stage_variables (player_stage_start.c), the body of 024D:0CB, with this program's pointer.
; 16-bit: zScriptPtr as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $C3 and N set. X, Y, C, V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ResetStageVariables043D:
.a8
.i8
    lda <zGameRunning
    beq ResetStageVariables043D_at0
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad043D
    sta zScriptPtrBank
    rep #$20
.a16
    lda #.loword(DemoPad043D)
    sta <zScriptPtr
    sep #$20
.a8
ResetStageVariables043D_at0:
    rts

; @original StageSectionNext043D 6B:8634
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83 set from this program's section order by it.
; HOW: As StageSectionNext (024D:66A), with this program's table.
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSectionNext043D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda SectionOrder043D,y
    sta <zField83
    rts

; @original ExpandStageVramRuns043E 6B:883D
; WHAT IT DOES: Clears the stage's VRAM copy buffer and fills the runs of the current section's list, from this program's table of lists at $9EDD.
; HOW: expand_vram_runs (stage_vram_runs.c), the body of 024E:082, with this program's table.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list position, N 0, Z 1, C 1. Clobbers zTemp00-02.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageVramRuns043E:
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
    lda StageVramRunTable043E,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
ExpandStageVramRuns043E_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRuns043E_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRuns043E_at0
    rts
ExpandStageVramRuns043E_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRuns043E_at1
    bra ExpandStageVramRuns043E_at2

; @original StartStageLists043E 6B:886C
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage lists, and the section's script for the character in script slot 7.
; HOW: As StartStageLists (024E:0B1), with this program's tables, ExpandStageLists043F, script slot 7 (the loaded routine: 6) and its return addresses.
; Entry: nothing. Exit: as StartScriptSlotKind1, X 7; C and V from the script index's add. Y as the list expansion left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StartStageLists043E:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListNumbers043E,x
    CALL VecStartListChannel0Kind2
    jsr ExpandStageLists043F
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptNumbers043E,x
    ldx #$07
    JUMP VecStartScriptSlotKind1

; @original ExpandStageLists043F 6B:9229
; WHAT IT DOES: Builds the stage's list buffer ($7D00, $300 bytes) from the current section's record, from this program's table of records at $9ED5.
; HOW: expand_stage_lists (stage_lists.c), the body of 024F:277, with this program's table.
; 16-bit: zTemp00, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place; Y the last index used; X 0 if a run was stored, else kept. Clobbers zTemp00-04.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageLists043F:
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
    lda StageListTable043F,y
    sta <zTemp00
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
    rep #$20
.a16
    lda (<zTemp00),y
    sta <zTemp02
    sep #$20
.a8
    iny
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
    rep #$20
.a16
    and #$00FF
    clc
    adc <zTemp02
    sta <zTemp02
    sep #$20
.a8
    lda #$02
@at1:
    rep #$20
.a16
    and #$00FF
    clc
    adc <zTemp00
    sta <zTemp00
    sep #$20
.a8
    bra @at7

; @original TerrainLookup0440 6B:984F
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object (as TerrainLookupB, 024F:5AB), from
; this program's probe table at $C1C6.
; HOW: TerrainLookupB's code with this program's table, reading with the read at $9923.
; 16-bit: zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: A probe, X object. Exit: as TerrainLookupB.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookup0440:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable0440,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookup0440_at1:
    iny
    lda (<zTemp0C),y
    cmp #$80
    beq TerrainLookup0440_at0
    dey
    SLOT2X
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    sep #$20
.a8
    XKEEP
    iny
    iny
    phy
    CALL TerrainTileRead0320
TerrainLookup0440_at2:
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
    jmp TerrainLookup0440_at1
:
    rts
TerrainLookup0440_at0:
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    CLA_KEEP
    bra TerrainLookup0440_at2

; @original TerrainLookupAlt0440 6B:98AF
; WHAT IT DOES: TerrainLookup0440, then a second look at each column that found floor (as TerrainLookupAltB, 024F:60B).
; HOW: TerrainLookupAltB's code with this program's table.
; 16-bit: zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry and exit: as TerrainLookup0440.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookupAlt0440:
.a8
.i8
    pha
    jsr TerrainLookup0440
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable0440,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookupAlt0440_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bpl :+
    jmp TerrainLookupAlt0440_at0
:
    bne :+
    jmp TerrainLookupAlt0440_at0
:
    SLOT2X
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    sep #$20
.a8
    XKEEP
    iny
    iny
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL TerrainTileRead0320
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAlt0440_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAlt0440_at1:
    ply
TerrainLookupAlt0440_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp TerrainLookupAlt0440_at2
:
    rts
TerrainLookupAlt0440_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAlt0440_at3

; @original StageStart064D 6B:802D
; WHAT IT DOES: StageStart026D's code in the program at 064D: its section order table at $9CF3, its rows 3 and 4 spawner at $8F5A.
; HOW: StageStartOrderAt (the body of 026D:02D) with those two. The music and plain ends after it are the bytes of StageStartMusic026D and StageStartPlain026D at the same addresses, which serve here.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageStart064D:
.a8
.i8
    CALL VecResetGameState
    jsr StartStageLists064E
    jsr ExpandStageVramRuns064E
    CALL InitStage064E
    CALL MapOverlayBanks5And6
    CALL PlayerProgramStart
    CALL SpawnStageObjectsRows01064E
    CALL SpawnStageObjectsRows34026E
    CALL SetUpStageObjects064E
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda SectionOrder064D,y
    sta <zField86
    jsr ResetStageVariables064D
    BBS_KEEP 0, <zField8E, :+
    JUMP StageStartPlain026D
:
    lda <zStage
    bpl :+
    JUMP StageStartMusic026D
:
    cmp #$0C
    bne :+
    JUMP StageStartMusic026D
:
    JUMP VecCdPlayAgain

; @original ResetStageVariables064D 6B:80B4
; WHAT IT DOES: While the game runs, clears the random bytes, zWaveCounter, zFrameTick and $207C-$207D, and points $207E at $DC6A.
; HOW: reset_stage_variables (player_stage_start.c), the body of 024D:0CB, with this program's pointer.
; 16-bit: zScriptPtr as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $DC and N set. X, Y, C, V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ResetStageVariables064D:
.a8
.i8
    lda <zGameRunning
    beq ResetStageVariables064D_at0
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad064D
    sta zScriptPtrBank
    rep #$20
.a16
    lda #.loword(DemoPad064D)
    sta <zScriptPtr
    sep #$20
.a8
ResetStageVariables064D_at0:
    rts

; @original StageSectionNext064D 6B:8634
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83 set from this program's section order by it.
; HOW: As StageSectionNext (024D:66A), with this program's table.
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSectionNext064D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda SectionOrder064D,y
    sta <zField83
    rts

; @original ExpandStageVramRuns064E 6B:883D
; WHAT IT DOES: Clears the stage's VRAM copy buffer and fills the runs of the current section's list, from this program's table of lists at $9D01.
; HOW: expand_vram_runs (stage_vram_runs.c), the body of 024E:082, with this program's table.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list position, N 0, Z 1, C 1. Clobbers zTemp00-02.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageVramRuns064E:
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
    lda StageVramRunTable064E,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
ExpandStageVramRuns064E_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRuns064E_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRuns064E_at0
    rts
ExpandStageVramRuns064E_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRuns064E_at1
    bra ExpandStageVramRuns064E_at2

; @original StartStageLists064E 6B:886C
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage lists, and the section's script for the character in script slot 7.
; HOW: As StartStageLists (024E:0B1), with this program's tables, ExpandStageLists064F, script slot 7 (the loaded routine: 6) and its return addresses.
; Entry: nothing. Exit: as StartScriptSlotKind1, X 7; C and V from the script index's add. Y as the list expansion left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StartStageLists064E:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListNumbers064E,x
    CALL VecStartListChannel0Kind2
    jsr ExpandStageLists064F
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptNumbers064E,x
    ldx #$07
    JUMP VecStartScriptSlotKind1

; @original ExpandStageLists064F 6B:9235
; WHAT IT DOES: Builds the stage's list buffer ($7D00, $300 bytes) from the current section's record, from this program's table of records at $9CFB.
; HOW: expand_stage_lists (stage_lists.c), the body of 024F:277, with this program's table.
; 16-bit: zTemp00, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place; Y the last index used; X 0 if a run was stored, else kept. Clobbers zTemp00-04.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageLists064F:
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
    lda StageListTable064F,y
    sta <zTemp00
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
    rep #$20
.a16
    lda (<zTemp00),y
    sta <zTemp02
    sep #$20
.a8
    iny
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
    rep #$20
.a16
    and #$00FF
    clc
    adc <zTemp02
    sta <zTemp02
    sep #$20
.a8
    lda #$02
@at1:
    rep #$20
.a16
    and #$00FF
    clc
    adc <zTemp00
    sta <zTemp00
    sep #$20
.a8
    bra @at7

; @original TerrainLookup064F 6B:95CD
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object (as TerrainLookupB, 024F:5AB), from
; this program's probe table at $B63B.
; HOW: TerrainLookupB's code with this program's table, reading with the read at $96A1.
; 16-bit: zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: A probe, X object. Exit: as TerrainLookupB.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookup064F:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable064F,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookup064F_at1:
    iny
    lda (<zTemp0C),y
    cmp #$80
    beq TerrainLookup064F_at0
    dey
    SLOT2X
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    sep #$20
.a8
    XKEEP
    iny
    iny
    phy
    CALL TerrainTileRead026F
TerrainLookup064F_at2:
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
    jmp TerrainLookup064F_at1
:
    rts
TerrainLookup064F_at0:
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    CLA_KEEP
    bra TerrainLookup064F_at2

; @original TerrainLookupAlt064F 6B:962D
; WHAT IT DOES: TerrainLookup064F, then a second look at each column that found floor (as TerrainLookupAltB, 024F:60B).
; HOW: TerrainLookupAltB's code with this program's table.
; 16-bit: zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry and exit: as TerrainLookup064F.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookupAlt064F:
.a8
.i8
    pha
    jsr TerrainLookup064F
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable064F,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookupAlt064F_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bpl :+
    jmp TerrainLookupAlt064F_at0
:
    bne :+
    jmp TerrainLookupAlt064F_at0
:
    SLOT2X
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    sep #$20
.a8
    XKEEP
    iny
    iny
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
    beq TerrainLookupAlt064F_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAlt064F_at1:
    ply
TerrainLookupAlt064F_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp TerrainLookupAlt064F_at2
:
    rts
TerrainLookupAlt064F_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAlt064F_at3

; @original StageStart10DD 6B:802D
; WHAT IT DOES: StageStart026D's code in the program at 10DD: its section order table at $9EC7, its rows 3 and 4 spawner at $8F4E.
; HOW: StageStartOrderAt (the body of 026D:02D) with those two. The music and plain ends after it are the bytes of StageStartMusic026D and StageStartPlain026D at the same addresses, which serve here.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageStart10DD:
.a8
.i8
    CALL VecResetGameState
    jsr StartStageLists10DE
    jsr ExpandStageVramRuns10DE
    CALL InitStage10DE
    CALL MapOverlayBanks5And6
    CALL PlayerProgramStart
    CALL SpawnStageObjectsRows0110DE
    CALL SpawnStageObjectsRows34031E
    CALL SetUpStageObjects10DE
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda SectionOrder10DD,y
    sta <zField86
    jsr ResetStageVariables10DD
    BBS_KEEP 0, <zField8E, :+
    JUMP StageStartPlain026D
:
    lda <zStage
    bpl :+
    JUMP StageStartMusic026D
:
    cmp #$0C
    bne :+
    JUMP StageStartMusic026D
:
    JUMP VecCdPlayAgain

; @original ResetStageVariables10DD 6B:80B4
; WHAT IT DOES: While the game runs, clears the random bytes, zWaveCounter, zFrameTick and $207C-$207D, and points $207E at $C6F1.
; HOW: reset_stage_variables (player_stage_start.c), the body of 024D:0CB, with this program's pointer.
; 16-bit: zScriptPtr as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $C6 and N set. X, Y, C, V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ResetStageVariables10DD:
.a8
.i8
    lda <zGameRunning
    beq ResetStageVariables10DD_at0
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad10DD
    sta zScriptPtrBank
    rep #$20
.a16
    lda #.loword(DemoPad10DD)
    sta <zScriptPtr
    sep #$20
.a8
ResetStageVariables10DD_at0:
    rts

; @original StageSectionNext10DD 6B:8634
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83 set from this program's section order by it.
; HOW: As StageSectionNext (024D:66A), with this program's table.
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSectionNext10DD:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda SectionOrder10DD,y
    sta <zField83
    rts

; @original ExpandStageVramRuns10DE 6B:883D
; WHAT IT DOES: Clears the stage's VRAM copy buffer and fills the runs of the current section's list, from this program's table of lists at $9ED7.
; HOW: expand_vram_runs (stage_vram_runs.c), the body of 024E:082, with this program's table.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list position, N 0, Z 1, C 1. Clobbers zTemp00-02.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageVramRuns10DE:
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
    lda StageVramRunTable10DE,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
ExpandStageVramRuns10DE_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRuns10DE_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRuns10DE_at0
    rts
ExpandStageVramRuns10DE_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRuns10DE_at1
    bra ExpandStageVramRuns10DE_at2

; @original StartStageLists10DE 6B:886C
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage lists, and the section's script for the character in script slot 7.
; HOW: As StartStageLists (024E:0B1), with this program's tables, ExpandStageLists10DF, script slot 7 (the loaded routine: 6) and its return addresses.
; Entry: nothing. Exit: as StartScriptSlotKind1, X 7; C and V from the script index's add. Y as the list expansion left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StartStageLists10DE:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListNumbers10DE,x
    CALL VecStartListChannel0Kind2
    jsr ExpandStageLists10DF
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptNumbers10DE,x
    ldx #$07
    JUMP VecStartScriptSlotKind1

; @original ExpandStageLists10DF 6B:9229
; WHAT IT DOES: Builds the stage's list buffer ($7D00, $300 bytes) from the current section's record, from this program's table of records at $9ECF.
; HOW: expand_stage_lists (stage_lists.c), the body of 024F:277, with this program's table.
; 16-bit: zTemp00, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place; Y the last index used; X 0 if a run was stored, else kept. Clobbers zTemp00-04.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageLists10DF:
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
    lda StageListTable10DF,y
    sta <zTemp00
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
    rep #$20
.a16
    lda (<zTemp00),y
    sta <zTemp02
    sep #$20
.a8
    iny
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
    rep #$20
.a16
    and #$00FF
    clc
    adc <zTemp02
    sta <zTemp02
    sep #$20
.a8
    lda #$02
@at1:
    rep #$20
.a16
    and #$00FF
    clc
    adc <zTemp00
    sta <zTemp00
    sep #$20
.a8
    bra @at7

; @original TerrainLookup10E0 6B:984F
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object (as TerrainLookupB, 024F:5AB), from
; this program's probe table at $C55F.
; HOW: TerrainLookupB's code with this program's table, reading with the read at $9923.
; 16-bit: zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: A probe, X object. Exit: as TerrainLookupB.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookup10E0:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable10E0,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookup10E0_at1:
    iny
    lda (<zTemp0C),y
    cmp #$80
    beq TerrainLookup10E0_at0
    dey
    SLOT2X
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    sep #$20
.a8
    XKEEP
    iny
    iny
    phy
    CALL TerrainTileRead0320
TerrainLookup10E0_at2:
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
    jmp TerrainLookup10E0_at1
:
    rts
TerrainLookup10E0_at0:
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    CLA_KEEP
    bra TerrainLookup10E0_at2

; @original TerrainLookupAlt10E0 6B:98AF
; WHAT IT DOES: TerrainLookup10E0, then a second look at each column that found floor (as TerrainLookupAltB, 024F:60B).
; HOW: TerrainLookupAltB's code with this program's table.
; 16-bit: zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry and exit: as TerrainLookup10E0.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookupAlt10E0:
.a8
.i8
    pha
    jsr TerrainLookup10E0
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable10E0,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookupAlt10E0_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bpl :+
    jmp TerrainLookupAlt10E0_at0
:
    bne :+
    jmp TerrainLookupAlt10E0_at0
:
    SLOT2X
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    sep #$20
.a8
    XKEEP
    iny
    iny
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL TerrainTileRead0320
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAlt10E0_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAlt10E0_at1:
    ply
TerrainLookupAlt10E0_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp TerrainLookupAlt10E0_at2
:
    rts
TerrainLookupAlt10E0_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAlt10E0_at3

; @original StageStart122D 6B:802D
; WHAT IT DOES: StageStart026D's code in the program at 122D: its section order table at $9CC7, its rows 3 and 4 spawner at $8F5A.
; HOW: StageStartOrderAt (the body of 026D:02D) with those two. The music and plain ends after it are the bytes of StageStartMusic026D and StageStartPlain026D at the same addresses, which serve here.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageStart122D:
.a8
.i8
    CALL VecResetGameState
    jsr StartStageLists122E
    jsr ExpandStageVramRuns122E
    CALL InitStage122E
    CALL MapOverlayBanks5And6
    CALL PlayerProgramStart
    CALL SpawnStageObjectsRows01122E
    CALL SpawnStageObjectsRows34026E
    CALL SetUpStageObjects122E
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda SectionOrder122D,y
    sta <zField86
    jsr ResetStageVariables122D
    BBS_KEEP 0, <zField8E, :+
    JUMP StageStartPlain026D
:
    lda <zStage
    bpl :+
    JUMP StageStartMusic026D
:
    cmp #$0C
    bne :+
    JUMP StageStartMusic026D
:
    JUMP VecCdPlayAgain

; @original ResetStageVariables122D 6B:80B4
; WHAT IT DOES: While the game runs, clears the random bytes, zWaveCounter, zFrameTick and $207C-$207D, and points $207E at $D712.
; HOW: reset_stage_variables (player_stage_start.c), the body of 024D:0CB, with this program's pointer.
; 16-bit: zScriptPtr as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $D7 and N set. X, Y, C, V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ResetStageVariables122D:
.a8
.i8
    lda <zGameRunning
    beq ResetStageVariables122D_at0
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad122D
    sta zScriptPtrBank
    rep #$20
.a16
    lda #.loword(DemoPad122D)
    sta <zScriptPtr
    sep #$20
.a8
ResetStageVariables122D_at0:
    rts

; @original StageSectionNext122D 6B:8634
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83 set from this program's section order by it.
; HOW: As StageSectionNext (024D:66A), with this program's table.
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSectionNext122D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda SectionOrder122D,y
    sta <zField83
    rts

; @original ExpandStageVramRuns122E 6B:883D
; WHAT IT DOES: Clears the stage's VRAM copy buffer and fills the runs of the current section's list, from this program's table of lists at $9CD0.
; HOW: expand_vram_runs (stage_vram_runs.c), the body of 024E:082, with this program's table.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list position, N 0, Z 1, C 1. Clobbers zTemp00-02.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageVramRuns122E:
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
    lda StageVramRunTable122E,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
ExpandStageVramRuns122E_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRuns122E_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRuns122E_at0
    rts
ExpandStageVramRuns122E_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRuns122E_at1
    bra ExpandStageVramRuns122E_at2

; @original StartStageLists122E 6B:886C
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage lists, and the section's script for the character in script slot 7.
; HOW: As StartStageLists (024E:0B1), with this program's tables, ExpandStageLists122F, script slot 7 (the loaded routine: 6) and its return addresses.
; Entry: nothing. Exit: as StartScriptSlotKind1, X 7; C and V from the script index's add. Y as the list expansion left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StartStageLists122E:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListNumbers122E,x
    CALL VecStartListChannel0Kind2
    jsr ExpandStageLists122F
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptNumbers122E,x
    ldx #$07
    JUMP VecStartScriptSlotKind1

; @original ExpandStageLists122F 6B:9235
; WHAT IT DOES: Builds the stage's list buffer ($7D00, $300 bytes) from the current section's record, from this program's table of records at $9CCA.
; HOW: expand_stage_lists (stage_lists.c), the body of 024F:277, with this program's table.
; 16-bit: zTemp00, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place; Y the last index used; X 0 if a run was stored, else kept. Clobbers zTemp00-04.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageLists122F:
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
    lda StageListTable122F,y
    sta <zTemp00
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
    rep #$20
.a16
    lda (<zTemp00),y
    sta <zTemp02
    sep #$20
.a8
    iny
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
    rep #$20
.a16
    and #$00FF
    clc
    adc <zTemp02
    sta <zTemp02
    sep #$20
.a8
    lda #$02
@at1:
    rep #$20
.a16
    and #$00FF
    clc
    adc <zTemp00
    sta <zTemp00
    sep #$20
.a8
    bra @at7

; @original TerrainLookup122F 6B:95CD
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object (as TerrainLookupB, 024F:5AB), from
; this program's probe table at $D4C4.
; HOW: TerrainLookupB's code with this program's table, reading with the read at $96A1.
; 16-bit: zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: A probe, X object. Exit: as TerrainLookupB.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookup122F:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable122F,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookup122F_at1:
    iny
    lda (<zTemp0C),y
    cmp #$80
    beq TerrainLookup122F_at0
    dey
    SLOT2X
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    sep #$20
.a8
    XKEEP
    iny
    iny
    phy
    CALL TerrainTileRead026F
TerrainLookup122F_at2:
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
    jmp TerrainLookup122F_at1
:
    rts
TerrainLookup122F_at0:
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    CLA_KEEP
    bra TerrainLookup122F_at2

; @original TerrainLookupAlt122F 6B:962D
; WHAT IT DOES: TerrainLookup122F, then a second look at each column that found floor (as TerrainLookupAltB, 024F:60B).
; HOW: TerrainLookupAltB's code with this program's table.
; 16-bit: zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry and exit: as TerrainLookup122F.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookupAlt122F:
.a8
.i8
    pha
    jsr TerrainLookup122F
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable122F,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookupAlt122F_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bpl :+
    jmp TerrainLookupAlt122F_at0
:
    bne :+
    jmp TerrainLookupAlt122F_at0
:
    SLOT2X
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    sep #$20
.a8
    XKEEP
    iny
    iny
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
    beq TerrainLookupAlt122F_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAlt122F_at1:
    ply
TerrainLookupAlt122F_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp TerrainLookupAlt122F_at2
:
    rts
TerrainLookupAlt122F_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAlt122F_at3

; ---- the tables ----
; the disc's bytes at $8216 of the program at 031D: the play sub-step's next sub-steps by zSubStep
StagePlayHandlers031D:
    .addr ProgramRts8224_31D
    .addr ProgramRts8225_31D
    .addr 0 ; $8226: no routine of the listing begins there
    .addr 0 ; $8249: no routine of the listing begins there
    .addr 0 ; $828B: no routine of the listing begins there
    .addr 0 ; $8296: no routine of the listing begins there
    .addr 0 ; $82A3: no routine of the listing begins there
; the disc's bytes at $8E4C of the program at 031D: VRAM addresses of the stage's tile pairs, a word each
StageTileVramAddress031E:
    .byte $48, $64, $08, $64, $48, $60, $08, $60, $46, $65, $06, $65, $02, $02, $02, $02
; the disc's bytes at $8F1A of the program at 031D: table StepStageSequence031E reads
StepStageSequence031EValues:
    .byte $09, $0A, $0B, $0C, $0D, $0D, $0D, $06, $06, $07, $08, $09, $09
; the disc's bytes at $8F27 of the program at 031D: table StepStageSequence031E reads
StepStageSequence031ETables:
    .byte $12, $12, $12, $12, $12, $12, $12, $0E, $0E, $0F, $10, $11, $12
; the disc's bytes at $8F34 of the program at 031D: table StepStageSequence031E reads
StepStageSequence031ETables2:
    .byte $01, $01, $01, $01, $01, $02, $02, $02, $01, $01, $01, $01, $01
; the disc's bytes at $8F41 of the program at 031D: table StepStageSequence031E reads
StepStageSequence031EValues2:
    .byte $00, $00, $00, $00, $00, $61, $62, $63, $80, $00, $00, $00, $00
; the disc's bytes at $8FFB of the program at 031D: a step's speed by step, from 1
StageEndingSpeeds031E:
    .byte $1C, $04, $03, $02, $01, $00
; the disc's bytes at $9001 of the program at 031D: a step's timer by step, from 1
StageEndingTimers031E:
    .byte $00, $10, $10, $10, $10, $20, $3F
; the disc's bytes at $9008 of the program at 031D: four bytes a row: the VRAM address, the columns, the address step
StageEndingFadeRows031E:
    .byte $00, $6C, $05, $40, $40, $6D, $01, $40, $80, $6D, $05, $80, $C0, $6D, $05, $80
    .byte $85, $17, $C9, $20, $90, $0A, $29, $1F, $4A, $90, $03, $18, $69, $10, $69, $20
; the disc's bytes at $90FB of the program at 031D: the eight offsets of the mask buffer's cells one step touches
StageMaskOffsets031F:
    .byte $00, $01, $20, $21, $40, $41, $60, $61
; the disc's bytes at $92D9 of the program at 031D: the low byte of the stage's bit in the cleared word, by stage index, in the 031D programs
StageClearBitLo031F:
    .byte $7F, $BF, $DF, $EF, $F7, $FB, $FD, $FE
; the disc's bytes at $92E1 of the program at 031D: and its high byte
StageClearBitHi031F:
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
; the disc's bytes at $966F of the program at 031D: by spawn row
StageSpawnSlot031F:
    .byte $57, $56, $55, $54, $55, $53, $54, $55
; the disc's bytes at $9677 of the program at 031D: by spawn row
StageSpawnFrame031F:
    .byte $01, $00, $15, $04, $03, $00, $16, $17
; the disc's bytes at $967F of the program at 031D: by spawn row
StageSpawnKind031F:
    .byte $05, $03, $05, $05, $05, $05, $05, $05
; the disc's bytes at $9687 of the program at 031D: by spawn row
StageSpawnXLo031F:
    .byte $08, $1C, $FF, $70, $58, $80, $80, $80
; the disc's bytes at $968F of the program at 031D: by spawn row
StageSpawnYLo031F:
    .byte $10, $24, $10, $60, $80, $60, $60, $60
; the disc's bytes at $97C4 of the program at 031D: the hit handler of each kind from 1, a word each
HitHandlers031F:
    .addr NEAR_HitStoreHandler
    .addr NEAR_HitStoreHandler
    .addr NEAR_HitStoreHandler
    .addr NEAR_HitStoreHandler
    .addr NEAR_HitReportHandler
    .addr NEAR_StageHitReportLow
    .addr 0 ; $9824: no routine of the listing begins there
    .addr NEAR_StageHitReportTop
    .addr NEAR_StageHitReportHigh
    .addr NEAR_HitReportHandler
    .addr NEAR_HitReportHandler
    .addr 0 ; $9824: no routine of the listing begins there
    .addr NEAR_HitReportHandler
    .addr NEAR_HitReportHandler
    .addr NEAR_HitReportHandler
; the disc's bytes at $99BE of the program at 031D: the handlers for attributes $80-$9B, a word each
TileHandlers0320:
    .addr TileStepC0320
    .addr TileRowA0320
    .addr TileRowB0320
    .addr TileStepD0320
    .addr TileRowC0320
    .addr TileRowD0320
    .addr 0 ; $9A4D: no routine of the listing begins there
    .addr TileHalfStepA0320
    .addr TileHalfStepA0320
    .addr TileHalfStepA0320
    .addr TileHalfStepA0320
    .addr 0 ; $9A4D: no routine of the listing begins there
    .addr TileHalfStepB0320
    .addr TileHalfStepB0320
    .addr TileHalfStepB0320
    .addr TileHalfStepB0320
    .addr TileRowE0320
    .addr TileStepOffset0320
    .addr TileRowOffset0320
    .addr TileStepTwice0320
    .addr 0 ; $9C14: no routine of the listing begins there
    .addr 0 ; $9C19: no routine of the listing begins there
    .addr 0 ; $9C23: no routine of the listing begins there
    .addr 0 ; $9C2D: no routine of the listing begins there
    .addr 0 ; $9C37: no routine of the listing begins there
    .addr 0 ; $9C41: no routine of the listing begins there
    .addr 0 ; $9C4B: no routine of the listing begins there
    .addr 0 ; $9C55: no routine of the listing begins there
; the disc's bytes at $9A81 of the program at 031D: the tile's table in this program
TileHalfStepsA0320:
    .byte $00, $FF, $FE, $FD, $FC, $FB, $FA, $F9
; the disc's bytes at $9A89 of the program at 031D: the tile's table in this program
TileHalfStepsB0320:
    .byte $F9, $FA, $FB, $FC, $FD, $FE, $FF, $00
; the disc's bytes at $9A91 of the program at 031D: the tile's table in this program
TileStepsC0320:
    .byte $00, $00, $01, $01, $02, $02, $03, $03
; the disc's bytes at $9A99 of the program at 031D: the tile's table in this program
TileRowsA0320:
    .byte $F8, $F8, $F9, $F9, $FA, $FA, $FB, $FB, $F9, $F9, $FA, $FA, $FB, $FB, $FC, $FC
    .byte $FA, $FA, $FB, $FB, $FC, $FC, $FD, $FD, $FB, $FB, $FC, $FC, $FD, $FD, $FE, $FE
    .byte $FC, $FC, $FD, $FD, $FE, $FE, $FF, $FF, $FD, $FD, $FE, $FE, $FF, $FF, $00, $00
    .byte $FE, $FE, $FF, $FF, $00, $00, $01, $01, $FF, $FF, $00, $00, $01, $01, $02, $02
; the disc's bytes at $9AD9 of the program at 031D: the tile's table in this program
TileRowsB0320:
    .byte $FC, $FC, $FD, $FD, $FE, $FE, $FF, $FF, $FD, $FD, $FE, $FE, $FF, $FF, $00, $00
    .byte $FE, $FE, $FF, $FF, $00, $00, $01, $01, $FF, $FF, $00, $00, $01, $01, $02, $02
    .byte $00, $00, $01, $01, $02, $02, $03, $03, $01, $01, $02, $02, $03, $03, $04, $04
    .byte $02, $02, $03, $03, $04, $04, $05, $05, $03, $03, $04, $04, $05, $05, $06, $06
; the disc's bytes at $9B19 of the program at 031D: the tile's table in this program
TileStepsD0320:
    .byte $03, $03, $02, $02, $01, $01, $00, $00
; the disc's bytes at $9B21 of the program at 031D: the tile's table in this program
TileRowsC0320:
    .byte $FB, $FB, $FA, $FA, $F9, $F9, $F8, $F8, $FC, $FC, $FB, $FB, $FA, $FA, $F9, $F9
    .byte $FD, $FD, $FC, $FC, $FB, $FB, $FA, $FA, $FE, $FE, $FD, $FD, $FC, $FC, $FB, $FB
    .byte $FF, $FF, $FE, $FE, $FD, $FD, $FC, $FC, $00, $00, $FF, $FF, $FE, $FE, $FD, $FD
    .byte $01, $01, $00, $00, $FF, $FF, $FE, $FE, $02, $02, $01, $01, $00, $00, $FF, $FF
; the disc's bytes at $9B61 of the program at 031D: the tile's table in this program
TileRowsD0320:
    .byte $FF, $FF, $FE, $FE, $FD, $FD, $FC, $FC, $00, $00, $FF, $FF, $FE, $FE, $FD, $FD
    .byte $01, $01, $00, $00, $FF, $FF, $FE, $FE, $02, $02, $01, $01, $00, $00, $FF, $FF
    .byte $03, $03, $02, $02, $01, $01, $00, $00, $04, $04, $03, $03, $02, $02, $01, $01
    .byte $05, $05, $04, $04, $03, $03, $02, $02, $06, $06, $05, $05, $04, $04, $03, $03
; the disc's bytes at $9BD4 of the program at 031D: this program's new rows by row and column
TileRowsE0320:
    .byte $FF, $FE, $FD, $FC, $FB, $FA, $F9, $F8, $00, $FF, $FE, $FD, $FC, $FB, $FA, $F9
    .byte $01, $00, $FF, $FE, $FD, $FC, $FB, $FA, $02, $01, $00, $FF, $FE, $FD, $FC, $FB
    .byte $03, $02, $01, $00, $FF, $FE, $FD, $FC, $04, $03, $02, $01, $00, $FF, $FE, $FD
    .byte $05, $04, $03, $02, $01, $00, $FF, $FE
; the disc's bytes at $9C0C of the program at 031D: this program's offsets by column
TileRowOffsets0320:
    .byte $06, $05, $04, $03, $02, $01, $00, $FF
; the disc's bytes at $9C71 of the program at 031D: a handler per state
StageGateHandlers0320:
    .addr StageGateShow0320
    .addr StageDoorTouched0320
    .addr 0 ; $9CF9: no routine of the listing begins there
    .addr StageGateRise0320
    .addr 0 ; $9D41: no routine of the listing begins there
    .addr StageGateFall0320
    .addr Entry9C8E_31D
; the disc's bytes at $9C8F of the program at 031D: a gate's first frame by side
StageGateFrames0320:
    .byte $05, $09
; the disc's bytes at $9C91 of the program at 031D: added to a gate's frame to give its list by side
StageGateLists0320:
    .byte $61, $5D
; the disc's bytes at $9DFF of the program at 031D: the list channel's list by section
StageListNumbers031E:
    .byte $80, $81, $82, $00, $00, $00, $00, $00
; the disc's bytes at $9E07 of the program at 031D: the script by section and character
StageScriptNumbers031E:
    .byte $80, $81, $00, $01, $02, $00
; the disc's bytes at $9E09 of the program at 031D: the section record by the step through the stage
SectionOrder031D:
    .byte $00, $01, $02, $00, $00, $00, $00, $00
; the disc's bytes at $9E11 of the program at 031D: the program's list record of each section, a word per section
StageListTable031F:
    .addr StageListData31D+$0
    .addr StageListData31D+$E
    .addr StageListData31D+$E
    .addr StageListData31D+$0
; the disc's bytes at $9E19 of the program at 031D: the program's run list of each section, a word per section
StageVramRunTable031E:
    .addr StageRunData31D+$0
    .addr StageRunData31D+$8
    .addr StageRunData31D+$11
    .addr StageRunData31D+$0
; the disc's bytes $9D9B-$9DFE of the program at 031D (the lists the section tables above point to)
StageListData31D:
    .byte $FF, $00, $FF, $FF, $FF, $FF, $FF, $FF, $00, $11, $7D, $08, $03, $FF, $B9, $9D
    .byte $DC, $9D, $B9, $9D, $DC, $9D, $B9, $9D, $DC, $9D, $B9, $9D, $DC, $9D, $83, $5A
    .byte $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43
    .byte $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $BE
    .byte $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83
    .byte $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83
    .byte $85, $82, $E6, $00
; the disc's bytes $9E21-$9F20 of the program at 031D (the lists the section tables above point to)
StageRunData31D:
    .byte $00, $01, $02, $83, $10, $01, $02, $FF, $00, $89, $10, $8A, $20, $8B, $30, $0C
    .byte $FF, $01, $0F, $10, $11, $91, $11, $11, $10, $11, $90, $21, $12, $FF, $41, $9E
    .byte $00, $00, $00, $00, $10, $08, $00, $02, $00, $00, $20, $BA, $0D, $00, $E1, $AA
    .byte $00, $01, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
; the disc's bytes at $9EC3 of the program at 043D: the list channel's list by section
StageListNumbers043E:
    .byte $80, $81, $82, $00, $00, $00, $00, $00
; the disc's bytes at $9ECB of the program at 043D: the script by section and character
StageScriptNumbers043E:
    .byte $80, $81, $00, $01, $02, $00
; the disc's bytes at $9ECD of the program at 043D: the section record by the step through the stage
SectionOrder043D:
    .byte $00, $01, $02, $00, $00, $00, $00, $00
; the disc's bytes at $9ED5 of the program at 043D: the program's list record of each section, a word per section
StageListTable043F:
    .addr StageListData43D+$0
    .addr StageListData43D+$26
    .addr StageListData43D+$26
    .addr StageListData43D+$0
; the disc's bytes at $9EDD of the program at 043D: the program's run list of each section, a word per section
StageVramRunTable043E:
    .addr StageRunData43D+$0
    .addr StageRunData43D+$7
    .addr StageRunData43D+$10
    .addr StageRunData43D+$0
; the disc's bytes $9D9B-$9EC2 of the program at 043D (the lists the section tables above point to)
StageListData43D:
    .byte $FF, $00, $FF, $FF, $FF, $FF, $FF, $FF, $00, $18, $7D, $0C, $03, $00, $26, $7D
    .byte $02, $01, $0C, $03, $00, $35, $7D, $07, $03, $00, $3E, $7D, $02, $03, $07, $08
    .byte $00, $A5, $7D, $03, $03, $FF, $F1, $9D, $14, $9E, $F1, $9D, $14, $9E, $F1, $9D
    .byte $14, $9E, $F1, $9D, $14, $9E, $37, $9E, $5A, $9E, $37, $9E, $5A, $9E, $37, $9E
    .byte $5A, $9E, $37, $9E, $5A, $9E, $7D, $9E, $A0, $9E, $7D, $9E, $A0, $9E, $7D, $9E
    .byte $A0, $9E, $7D, $9E, $A0, $9E, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C
    .byte $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89
    .byte $83, $62, $83, $56, $83, $85, $82, $BE, $00, $83, $5A, $83, $8C, $83, $4E, $83
    .byte $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83
    .byte $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $E6, $00, $83, $5A, $83, $8C
    .byte $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65
    .byte $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $BE, $00, $83
    .byte $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83
    .byte $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82
    .byte $E6, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5
    .byte $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56
    .byte $83, $85, $82, $BE, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81
    .byte $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83
    .byte $62, $83, $56, $83, $85, $82, $E6, $00
; the disc's bytes $9EE5-$9FE4 of the program at 043D (the lists the section tables above point to)
StageRunData43D:
    .byte $00, $01, $03, $84, $10, $02, $FF, $00, $89, $10, $8A, $20, $8B, $30, $0C, $FF
    .byte $01, $0F, $10, $11, $91, $11, $11, $10, $11, $90, $21, $12, $FF, $06, $9F, $14
    .byte $9F, $00, $01, $00, $00, $01, $10, $00, $00, $00, $01, $20, $9A, $00, $00, $01
    .byte $00, $00, $00, $11, $08, $01, $02, $00, $00, $20, $9A, $11, $00, $29, $AB, $01
    .byte $01, $37, $AC, $00, $01, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
; the disc's bytes at $9CE5 of the program at 064D: the list channel's list by section
StageListNumbers064E:
    .byte $80, $81, $82, $00, $00, $00, $00, $00
; the disc's bytes at $9CED of the program at 064D: the script by section and character
StageScriptNumbers064E:
    .byte $80, $83, $81, $84, $82, $85
; the disc's bytes at $9CF3 of the program at 064D: the section record by the step through the stage
SectionOrder064D:
    .byte $00, $01, $04, $00, $00, $00, $00, $00
; the disc's bytes at $9CFB of the program at 064D: the program's list record of each section, a word per section
StageListTable064F:
    .addr StageListData64D+$0
    .addr StageListData64D+$0
    .addr StageListData64D+$2B
; the disc's bytes at $9D01 of the program at 064D: the program's run list of each section, a word per section
StageVramRunTable064E:
    .addr StageRunData64D+$0
    .addr StageRunData64D+$1F
    .addr StageRunData64D+$67
; the disc's bytes $9B19-$9CE4 of the program at 064D (the lists the section tables above point to)
StageListData64D:
    .byte $FF, $00, $01, $FF, $FF, $FF, $FF, $FF, $00, $11, $7D, $07, $03, $00, $45, $7D
    .byte $07, $03, $00, $70, $7D, $06, $03, $00, $D7, $7D, $35, $08, $08, $03, $01, $05
    .byte $00, $16, $7E, $01, $04, $00, $18, $7E, $06, $08, $FF, $FF, $00, $01, $02, $FF
    .byte $FF, $FF, $FF, $00, $11, $7D, $07, $03, $01, $05, $03, $03, $00, $1D, $7D, $02
    .byte $03, $01, $04, $01, $03, $00, $25, $7D, $02, $03, $00, $28, $7D, $0B, $03, $00
    .byte $34, $7D, $0C, $03, $00, $42, $7D, $01, $03, $00, $44, $7D, $0D, $03, $00, $52
    .byte $7D, $15, $03, $00, $6F, $7D, $03, $03, $00, $04, $7E, $01, $03, $00, $0C, $7E
    .byte $08, $03, $00, $65, $7E, $06, $03, $00, $76, $7E, $21, $03, $00, $98, $7E, $0D
    .byte $03, $00, $1B, $7F, $01, $03, $00, $1D, $7F, $01, $08, $04, $03, $00, $40, $7F
    .byte $05, $03, $00, $48, $7F, $01, $03, $00, $60, $7F, $05, $08, $0B, $03, $04, $08
    .byte $0F, $03, $00, $86, $7F, $01, $03, $FF, $F1, $9B, $14, $9C, $F1, $9B, $14, $9C
    .byte $F1, $9B, $14, $9C, $F1, $9B, $14, $9C, $37, $9C, $6B, $9C, $37, $9C, $6B, $9C
    .byte $37, $9C, $6B, $9C, $48, $9C, $6B, $9C, $8E, $9C, $C2, $9C, $8E, $9C, $C2, $9C
    .byte $8E, $9C, $C2, $9C, $AD, $9C, $C2, $9C, $83, $5A, $83, $8C, $83, $4E, $83, $67
    .byte $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E
    .byte $83, $89, $83, $62, $83, $56, $83, $85, $82, $BE, $00, $83, $5A, $83, $8C, $83
    .byte $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83
    .byte $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $E6, $00, $93, $F7
    .byte $82, $F0, $8E, $E6, $82, $E8, $96, $59, $82, $EA, $82, $E9, $82, $C8, $00, $82
    .byte $B1, $82, $CC, $96, $CA, $82, $C9, $82, $CD, $91, $E5, $82, $AB, $82, $C8, $94
    .byte $E9, $96, $A7, $82, $AA, $89, $42, $82, $B3, $82, $EA, $82, $C4, $82, $A2, $82
    .byte $E9, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5
    .byte $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56
    .byte $83, $85, $82, $E6, $00, $83, $4F, $83, $8C, $81, $5B, $83, $67, $83, $41, $81
    .byte $5B, $83, $7D, $81, $5B, $82, $C9, $82, $CD, $90, $B9, $90, $85, $82, $F0, $8E
    .byte $67, $82, $A6, $00, $82, $50, $82, $95, $82, $90, $82, $F0, $8E, $E6, $82, $E8
    .byte $96, $59, $82, $EA, $82, $E9, $82, $C8, $00, $83, $5A, $83, $8C, $83, $4E, $83
    .byte $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83
    .byte $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $E6, $00
; the disc's bytes $9D07-$9E06 of the program at 064D (the lists the section tables above point to)
StageRunData64D:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $08, $89, $20, $12, $12, $12, $12, $12
    .byte $12, $12, $12, $92, $30, $19, $1A, $19, $1A, $19, $1A, $19, $1A, $19, $FF, $00
    .byte $09, $0A, $0B, $0C, $0D, $0E, $0F, $10, $8F, $10, $17, $98, $16, $17, $18, $97
    .byte $20, $12, $12, $13, $14, $12, $12, $15, $16, $95, $30, $19, $1A, $19, $1A, $19
    .byte $1A, $19, $1A, $99, $40, $12, $12, $12, $12, $12, $12, $12, $12, $12, $12, $12
    .byte $12, $12, $12, $12, $92, $50, $19, $19, $19, $19, $19, $19, $19, $19, $19, $19
    .byte $19, $19, $19, $19, $19, $19, $FF, $00, $1B, $1C, $1D, $1E, $1F, $20, $21, $A2
    .byte $10, $17, $98, $20, $23, $24, $25, $26, $27, $28, $29, $AA, $30, $19, $1A, $19
    .byte $1A, $19, $1A, $19, $1A, $19, $FF, $A4, $9D, $B2, $9D, $C0, $9D, $CE, $9D, $DC
    .byte $9D, $EA, $9D, $F8, $9D, $06, $9E, $06, $9E, $06, $9E, $14, $9E, $00, $00, $00
    .byte $00, $0A, $08, $00, $07, $00, $00, $20, $5A, $06, $00, $00, $00, $00, $00, $0B
    .byte $08, $00, $07, $00, $00, $20, $5A, $07, $00, $06, $02, $D0, $00, $0C, $08, $00
    .byte $07, $02, $02, $80, $0A, $08, $01, $06, $00, $F0, $00, $0B, $08, $00, $07, $00
    .byte $00, $80, $CA, $07, $00, $00, $02, $00, $00, $0C, $08, $00, $07, $02, $02, $20
    .byte $5A, $08, $00, $00, $00, $1F, $00, $0B, $08, $00, $07, $00, $00, $80, $CA, $07
    .byte $01, $00, $02, $3F, $00, $0C, $08, $00, $07, $02, $02, $80, $0A, $08, $00, $00
; the disc's bytes at $9EB9 of the program at 10DD: the list channel's list by section
StageListNumbers10DE:
    .byte $80, $81, $82, $00, $00, $00, $00, $00
; the disc's bytes at $9EC1 of the program at 10DD: the script by section and character
StageScriptNumbers10DE:
    .byte $80, $83, $81, $84, $82, $85
; the disc's bytes at $9EC7 of the program at 10DD: the section record by the step through the stage
SectionOrder10DD:
    .byte $00, $01, $02, $00, $00, $00, $00, $00
; the disc's bytes at $9ECF of the program at 10DD: the program's list record of each section, a word per section
StageListTable10DF:
    .addr StageListData10DD+$0
    .addr StageListData10DD+$0
    .addr StageListData10DD+$0
    .addr StageListData10DD+$0
; the disc's bytes at $9ED7 of the program at 10DD: the program's run list of each section, a word per section
StageVramRunTable10DE:
    .addr StageRunData10DD+$0
    .addr StageRunData10DD+$7
    .addr StageRunData10DD+$D
    .addr StageRunData10DD+$0
; the disc's bytes $9D9B-$9EB8 of the program at 10DD (the lists the section tables above point to)
StageListData10DD:
    .byte $FF, $00, $01, $FF, $FF, $FF, $FF, $FF, $00, $11, $7D, $1B, $03, $08, $01, $00
    .byte $37, $7D, $01, $05, $01, $04, $00, $B4, $7E, $01, $08, $FF, $E7, $9D, $0A, $9E
    .byte $E7, $9D, $0A, $9E, $E7, $9D, $0A, $9E, $E7, $9D, $0A, $9E, $2D, $9E, $50, $9E
    .byte $2D, $9E, $50, $9E, $2D, $9E, $50, $9E, $2D, $9E, $50, $9E, $73, $9E, $96, $9E
    .byte $73, $9E, $96, $9E, $73, $9E, $96, $9E, $73, $9E, $96, $9E, $83, $5A, $83, $8C
    .byte $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65
    .byte $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $BE, $00, $83
    .byte $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83
    .byte $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82
    .byte $E6, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5
    .byte $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56
    .byte $83, $85, $82, $BE, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81
    .byte $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83
    .byte $62, $83, $56, $83, $85, $82, $E6, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67
    .byte $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E
    .byte $83, $89, $83, $62, $83, $56, $83, $85, $82, $BE, $00, $83, $5A, $83, $8C, $83
    .byte $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83
    .byte $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $E6, $00
; the disc's bytes $9EDF-$9FDE of the program at 10DD (the lists the section tables above point to)
StageRunData10DD:
    .byte $00, $01, $02, $03, $04, $05, $FF, $00, $03, $04, $05, $06, $FF, $00, $05, $06
    .byte $FF, $F4, $9E, $02, $9F, $00, $00, $00, $00, $00, $08, $00, $02, $00, $00, $20
    .byte $BA, $00, $00, $03, $00, $00, $00, $0D, $08, $03, $04, $00, $00, $20, $B2, $00
    .byte $00, $A8, $AE, $00, $01, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
; the disc's bytes at $9CBE of the program at 122D: the list channel's list by section
StageListNumbers122E:
    .byte $80, $81, $82, $80, $83, $81, $84, $82
; the disc's bytes at $9CC1 of the program at 122D: the script by section and character
StageScriptNumbers122E:
    .byte $80, $83, $81, $84, $82, $85
; the disc's bytes at $9CC7 of the program at 122D: the section record by the step through the stage
SectionOrder122D:
    .byte $00, $01, $0A, $19, $9B, $7E, $9B, $4A
; the disc's bytes at $9CCA of the program at 122D: the program's list record of each section, a word per section
StageListTable122F:
    .addr StageListData122D+$0
    .addr StageListData122D+$65
    .addr StageListData122D+$31
; the disc's bytes at $9CD0 of the program at 122D: the program's run list of each section, a word per section
StageVramRunTable122E:
    .addr StageRunData122D+$0
    .addr StageRunData122D+$E
    .addr StageRunData122D+$21
; the disc's bytes $9B19-$9CBD of the program at 122D (the lists the section tables above point to)
StageListData122D:
    .byte $FF, $00, $FF, $FF, $FF, $FF, $FF, $FF, $00, $11, $7D, $0D, $03, $02, $08, $0E
    .byte $03, $02, $08, $0E, $03, $02, $08, $0E, $03, $00, $50, $7D, $10, $03, $03, $04
    .byte $02, $05, $04, $01, $06, $03, $00, $70, $7D, $04, $10, $00, $78, $7D, $04, $10
    .byte $FF, $FF, $00, $FF, $FF, $FF, $FF, $FF, $FF, $00, $11, $7D, $0D, $03, $00, $20
    .byte $7D, $0E, $03, $00, $30, $7D, $0E, $03, $00, $40, $7D, $0E, $03, $00, $50, $7D
    .byte $10, $03, $03, $04, $02, $05, $04, $01, $00, $6E, $7D, $01, $03, $00, $91, $7D
    .byte $04, $03, $03, $01, $FF, $FF, $00, $FF, $FF, $FF, $FF, $FF, $FF, $00, $11, $7D
    .byte $0D, $03, $02, $08, $0E, $03, $02, $08, $0E, $03, $02, $08, $0E, $03, $00, $50
    .byte $7D, $10, $03, $03, $04, $02, $05, $04, $01, $00, $6A, $7D, $01, $03, $00, $6E
    .byte $7D, $01, $03, $00, $70, $7D, $04, $10, $00, $78, $7D, $04, $10, $00, $D8, $7D
    .byte $08, $03, $FF, $EC, $9B, $0F, $9C, $EC, $9B, $0F, $9C, $EC, $9B, $0F, $9C, $EC
    .byte $9B, $0F, $9C, $32, $9C, $55, $9C, $32, $9C, $55, $9C, $32, $9C, $55, $9C, $32
    .byte $9C, $55, $9C, $78, $9C, $9B, $9C, $78, $9C, $9B, $9C, $78, $9C, $9B, $9C, $78
    .byte $9C, $9B, $9C, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82
    .byte $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83
    .byte $56, $83, $85, $82, $BE, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C
    .byte $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89
    .byte $83, $62, $83, $56, $83, $85, $82, $E6, $00, $83, $5A, $83, $8C, $83, $4E, $83
    .byte $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83
    .byte $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $BE, $00, $83, $5A, $83, $8C
    .byte $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65
    .byte $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $E6, $00, $83
    .byte $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83
    .byte $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82
    .byte $BE, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5
    .byte $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56
    .byte $83, $85, $82, $E6, $00
; the disc's bytes $9CD6-$9DD5 of the program at 122D (the lists the section tables above point to)
StageRunData122D:
    .byte $00, $02, $01, $02, $03, $03, $03, $03, $03, $03, $04, $05, $04, $FF, $10, $17
    .byte $18, $87, $22, $08, $0B, $0E, $91, $32, $09, $0C, $8F, $41, $06, $0A, $0D, $10
    .byte $FF, $11, $12, $13, $14, $15, $16, $17, $98, $21, $19, $1A, $1B, $1C, $1D, $1E
    .byte $1F, $FF, $30, $9D, $3E, $9D, $4C, $9D, $5A, $9D, $68, $9D, $76, $9D, $84, $9D
    .byte $92, $9D, $A0, $9D, $AE, $9D, $BC, $9D, $CA, $9D, $D8, $9D, $E6, $9D, $F4, $9D
    .byte $02, $9E, $10, $9E, $1E, $9E, $2C, $9E, $3A, $9E, $0A, $00, $00, $00, $19, $08
    .byte $01, $0A, $00, $00, $E0, $8A, $10, $01, $04, $04, $00, $00, $18, $08, $04, $04
    .byte $02, $04, $E0, $6A, $00, $01, $05, $02, $00, $00, $18, $08, $05, $05, $02, $02
    .byte $10, $6A, $00, $00, $01, $01, $00, $00, $00, $08, $01, $01, $01, $01, $E0, $AA
    .byte $00, $01, $03, $02, $00, $00, $18, $08, $03, $03, $02, $04, $F0, $5A, $00, $01
    .byte $04, $02, $00, $00, $18, $08, $04, $04, $02, $04, $10, $5A, $00, $00, $02, $04
    .byte $00, $00, $18, $8E, $02, $02, $01, $04, $F0, $8A, $00, $01, $01, $04, $00, $00
    .byte $18, $08, $01, $01, $04, $04, $F0, $8A, $00, $01, $02, $04, $00, $00, $18, $8E
    .byte $02, $02, $01, $04, $18, $8A, $00, $00, $03, $04, $00, $00, $18, $08, $03, $03
    .byte $02, $04, $10, $8A, $00, $00, $07, $01, $00, $00, $00, $08, $05, $07, $01, $01
    .byte $E0, $6A, $00, $01, $07, $02, $00, $00, $00, $08, $01, $07, $02, $02, $80, $0A
; the disc's bytes at $8CD3 of the program at 026D: the boss gauge flash's mask patterns, read by name by this program's BossFlashMaskCell031E (the same bytes)
BossFlashMasks026E:
    .byte $7E, $18, $00, $00, $7E, $3C, $00, $00


; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; ProbeTable0320 (probe lists of the program at sector 031D)
; @disc load raw 0329 71 12
; @disc ptrs ProbeTable0320 71:BDF5 14
; @disc bytes ProbeTable0320Lists 71:BE11 208

; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; ProbeTable0440 (probe lists of the program at sector 043D)
; @disc load raw 044D 71 12
; @disc ptrs ProbeTable0440 71:C1C6 14
; @disc bytes ProbeTable0440Lists 71:C1E2 208

; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; ProbeTable064F (probe lists of the program at sector 064D)
; @disc load raw 0659 71 12
; @disc ptrs ProbeTable064F 71:B63B 12
; @disc bytes ProbeTable064FLists 71:B653 176

; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; ProbeTable10E0 (probe lists of the program at sector 10DD)
; @disc load raw 10ED 71 12
; @disc bytes ProbeTable10E0 71:C55F 32

; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; ProbeTable122F (probe lists of the program at sector 122D)
; @disc load raw 123D 71 12
; @disc ptrs ProbeTable122F 71:D4C4 14
; @disc bytes ProbeTable122FLists 71:D4E0 208
