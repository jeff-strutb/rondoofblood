; asm/rondo/system/stage_start_stages.s: StageStart of more stage overlays converted for the SA-1
; Conventions: snes/game/player_input.s head; snes/game/huc.inc. Each overlay's tables are read from its disc image
; (the @disc lines: scene 5, character 0, then the stage's two scenes).

.p816
.include "state.inc"
.include "huc.inc"

.export StageStart050D, StageStart07CD, StageStart092D, StageStart0A8D, StageStart0BED, StageStart0D4D

.segment "CODE"
.a8
.i8

; @disc load scene 5 0 19 21
; @disc bytes StageStart050DOrder 6B:9C20 8

; @original StageStart050D 6B:802D
; WHAT IT DOES: A stage's start (Stage 02), as StageStart with this overlay's section order table at $9C20.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart050D:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsB
    CALL ExpandStageVramRunsB
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsB
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart050DOrder,y
    sta <zField86
    CALL ResetStageVariables050D
    BBR_KEEP 0, <zField8E, StageStart050D_to_StageStartPlain
    lda <zStage
    bmi StageStart050D_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart050D_to_StageStartMusicKeep
    cmp #$10
    beq StageStart050D_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart050D_to_StageStartPlain:
    JUMP StageStartPlain
StageStart050D_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart050D_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart050D_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 28 30
; @disc bytes StageStart07CDOrder 6B:9CD6 8

; @original StageStart07CD 6B:802D
; WHAT IT DOES: A stage's start (Stage 04), as StageStart with this overlay's section order table at $9CD6.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart07CD:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsE
    CALL ExpandStageVramRunsE
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsE
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart07CDOrder,y
    sta <zField86
    CALL ResetStageVariables07CD
    BBR_KEEP 0, <zField8E, StageStart07CD_to_StageStartPlain
    lda <zStage
    bmi StageStart07CD_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart07CD_to_StageStartMusicKeep
    cmp #$10
    beq StageStart07CD_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart07CD_to_StageStartPlain:
    JUMP StageStartPlain
StageStart07CD_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart07CD_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart07CD_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 34 36
; @disc bytes StageStart092DOrder 6B:9CD1 8

; @original StageStart092D 6B:802D
; WHAT IT DOES: A stage's start (Stage 05), as StageStart with this overlay's section order table at $9CD1.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart092D:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsG
    CALL ExpandStageVramRunsG
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsG
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart092DOrder,y
    sta <zField86
    CALL ResetStageVariables092D
    BBR_KEEP 0, <zField8E, StageStart092D_to_StageStartPlain
    lda <zStage
    bmi StageStart092D_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart092D_to_StageStartMusicKeep
    cmp #$10
    beq StageStart092D_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart092D_to_StageStartPlain:
    JUMP StageStartPlain
StageStart092D_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart092D_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart092D_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 40 42
; @disc bytes StageStart0A8DOrder 6B:9CAC 8

; @original StageStart0A8D 6B:802D
; WHAT IT DOES: A stage's start (Stage 06), as StageStart with this overlay's section order table at $9CAC.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart0A8D:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsI
    CALL ExpandStageVramRunsI
    CALL InitStageB
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsI
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart0A8DOrder,y
    sta <zField86
    CALL ResetStageVariables0A8D
    BBR_KEEP 0, <zField8E, StageStart0A8D_to_StageStartPlain
    lda <zStage
    bmi StageStart0A8D_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart0A8D_to_StageStartMusicKeep
    cmp #$10
    beq StageStart0A8D_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart0A8D_to_StageStartPlain:
    JUMP StageStartPlain
StageStart0A8D_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart0A8D_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart0A8D_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 46 48
; @disc bytes StageStart0BEDOrder 6B:9CC4 8

; @original StageStart0BED 6B:802D
; WHAT IT DOES: A stage's start (Stage 07), as StageStart with this overlay's section order table at $9CC4.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart0BED:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsK
    CALL ExpandStageVramRunsK
    CALL InitStageB
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsK
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart0BEDOrder,y
    sta <zField86
    CALL ResetStageVariables0BED
    BBR_KEEP 0, <zField8E, StageStart0BED_to_StageStartPlain
    lda <zStage
    bmi StageStart0BED_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart0BED_to_StageStartMusicKeep
    cmp #$10
    beq StageStart0BED_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart0BED_to_StageStartPlain:
    JUMP StageStartPlain
StageStart0BED_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart0BED_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart0BED_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 52 54
; @disc bytes StageStart0D4DOrder 6B:9CE7 8

; @original StageStart0D4D 6B:802D
; WHAT IT DOES: A stage's start (Stage 08), as StageStart with this overlay's section order table at $9CE7.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart0D4D:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsM
    CALL ExpandStageVramRunsM
    CALL InitStageB
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsM
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart0D4DOrder,y
    sta <zField86
    CALL ResetStageVariables0D4D
    BBR_KEEP 0, <zField8E, StageStart0D4D_to_StageStartPlain
    lda <zStage
    bmi StageStart0D4D_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart0D4D_to_StageStartMusicKeep
    cmp #$10
    beq StageStart0D4D_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart0D4D_to_StageStartPlain:
    JUMP StageStartPlain
StageStart0D4D_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart0D4D_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart0D4D_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss
