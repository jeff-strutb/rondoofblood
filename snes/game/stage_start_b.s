; asm/rondo/system/stage_start_b.s: StageStart of the secret stages converted for the SA-1
; Conventions: snes/game/player_input.s head; snes/game/huc.inc. Each overlay's tables are read from its disc image
; (the @disc lines: scene 5, character 0, then the stage's two scenes).

.p816
.include "state.inc"
.include "huc.inc"

.export StageStart05BD, StageStart071D, StageStart087D, StageStart09DD, StageStart0B3D, StageStart0C9D
.export StageStart0DFD, StageStart0EAD, StageStart0F5D, StageStart100D, StageStart10BD, StageStart116D, StageStart13ED
.export StageStart12CD, StageStart160D, StageStart16BD, StageStart18CD

.segment "CODE"
.a8
.i8

; @disc load scene 5 0 22 24
; @disc bytes StageStart05BDOrder 6B:9E77 8

; @original StageStart05BD 6B:802D
; WHAT IT DOES: A stage's start (Secret stage 02), as StageStart with this overlay's section order table at $9E77.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart05BD:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsC
    CALL ExpandStageVramRunsC
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsC
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart05BDOrder,y
    sta <zField86
    CALL ResetStageVariables05BD
    BBR_KEEP 0, <zField8E, StageStart05BD_to_StageStartPlain
    lda <zStage
    bmi StageStart05BD_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart05BD_to_StageStartMusicKeep
    cmp #$10
    beq StageStart05BD_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart05BD_to_StageStartPlain:
    JUMP StageStartPlain
StageStart05BD_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart05BD_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart05BD_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 25 27
; @disc bytes StageStart071DOrder 6B:9F3B 8

; @original StageStart071D 6B:802D
; WHAT IT DOES: A stage's start (Secret stage 03), as StageStart with this overlay's section order table at $9F3B.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart071D:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsD
    CALL ExpandStageVramRunsD
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsD
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart071DOrder,y
    sta <zField86
    CALL ResetStageVariables071D
    BBR_KEEP 0, <zField8E, StageStart071D_to_StageStartPlain
    lda <zStage
    bmi StageStart071D_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart071D_to_StageStartMusicKeep
    cmp #$10
    beq StageStart071D_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart071D_to_StageStartPlain:
    JUMP StageStartPlain
StageStart071D_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart071D_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart071D_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 31 33
; @disc bytes StageStart087DOrder 6B:9E64 8

; @original StageStart087D 6B:802D
; WHAT IT DOES: A stage's start (Secret stage 04), as StageStart with this overlay's section order table at $9E64.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart087D:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsF
    CALL ExpandStageVramRunsF
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsF
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart087DOrder,y
    sta <zField86
    CALL ResetStageVariables087D
    BBR_KEEP 0, <zField8E, StageStart087D_to_StageStartPlain
    lda <zStage
    bmi StageStart087D_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart087D_to_StageStartMusicKeep
    cmp #$10
    beq StageStart087D_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart087D_to_StageStartPlain:
    JUMP StageStartPlain
StageStart087D_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart087D_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart087D_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 37 39
; @disc bytes StageStart09DDOrder 6B:9EAB 8

; @original StageStart09DD 6B:802D
; WHAT IT DOES: A stage's start (Secret stage 05), as StageStart with this overlay's section order table at $9EAB.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart09DD:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsH
    CALL ExpandStageVramRunsH
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsH
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart09DDOrder,y
    sta <zField86
    CALL ResetStageVariables09DD
    BBR_KEEP 0, <zField8E, StageStart09DD_to_StageStartPlain
    lda <zStage
    bmi StageStart09DD_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart09DD_to_StageStartMusicKeep
    cmp #$10
    beq StageStart09DD_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart09DD_to_StageStartPlain:
    JUMP StageStartPlain
StageStart09DD_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart09DD_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart09DD_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 43 45
; @disc bytes StageStart0B3DOrder 6B:9E76 8

; @original StageStart0B3D 6B:802D
; WHAT IT DOES: A stage's start (Secret stage 06), as StageStart with this overlay's section order table at $9E76.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart0B3D:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsJ
    CALL ExpandStageVramRunsJ
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsJ
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart0B3DOrder,y
    sta <zField86
    CALL ResetStageVariables0B3D
    BBR_KEEP 0, <zField8E, StageStart0B3D_to_StageStartPlain
    lda <zStage
    bmi StageStart0B3D_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart0B3D_to_StageStartMusicKeep
    cmp #$10
    beq StageStart0B3D_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart0B3D_to_StageStartPlain:
    JUMP StageStartPlain
StageStart0B3D_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart0B3D_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart0B3D_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 49 51
; @disc bytes StageStart0C9DOrder 6B:9E79 8

; @original StageStart0C9D 6B:802D
; WHAT IT DOES: A stage's start (Secret stage 07), as StageStart with this overlay's section order table at $9E79.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart0C9D:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsL
    CALL ExpandStageVramRunsL
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsL
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart0C9DOrder,y
    sta <zField86
    CALL ResetStageVariables0C9D
    BBR_KEEP 0, <zField8E, StageStart0C9D_to_StageStartPlain
    lda <zStage
    bmi StageStart0C9D_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart0C9D_to_StageStartMusicKeep
    cmp #$10
    beq StageStart0C9D_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart0C9D_to_StageStartPlain:
    JUMP StageStartPlain
StageStart0C9D_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart0C9D_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart0C9D_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 55 57
; @disc bytes StageStart0DFDOrder 6B:9EA7 8

; @original StageStart0DFD 6B:802D
; WHAT IT DOES: A stage's start (Secret stage 08), as StageStart with this overlay's section order table at $9EA7.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart0DFD:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsN
    CALL ExpandStageVramRunsN
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsN
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart0DFDOrder,y
    sta <zField86
    CALL ResetStageVariables0DFD
    BBR_KEEP 0, <zField8E, StageStart0DFD_to_StageStartPlain
    lda <zStage
    bmi StageStart0DFD_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart0DFD_to_StageStartMusicKeep
    cmp #$10
    beq StageStart0DFD_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart0DFD_to_StageStartPlain:
    JUMP StageStartPlain
StageStart0DFD_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart0DFD_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart0DFD_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 58 60
; @disc bytes StageStart0EADOrder 6B:9DF6 8

; @original StageStart0EAD 6B:802D
; WHAT IT DOES: A stage's start (Stage 09), as StageStart with this overlay's section order table at $9DF6.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart0EAD:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsO
    CALL ExpandStageVramRunsO
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01
    CALL SpawnStageObjectsRows34
    CALL SetUpStageObjectsO
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart0EADOrder,y
    sta <zField86
    CALL ResetStageVariables0EAD
    BBR_KEEP 0, <zField8E, StageStart0EAD_to_StageStartPlain
    lda <zStage
    bmi StageStart0EAD_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart0EAD_to_StageStartMusicKeep
    cmp #$10
    beq StageStart0EAD_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart0EAD_to_StageStartPlain:
    JUMP StageStartPlain
StageStart0EAD_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart0EAD_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart0EAD_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 61 63
; @disc bytes StageStart0F5DOrder 6B:9F1C 8

; @original StageStart0F5D 6B:802D
; WHAT IT DOES: A stage's start (Secret stage 09), as StageStart with this overlay's section order table at $9F1C.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart0F5D:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsP
    CALL ExpandStageVramRunsP
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsP
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart0F5DOrder,y
    sta <zField86
    CALL ResetStageVariables0F5D
    BBR_KEEP 0, <zField8E, StageStart0F5D_to_StageStartPlain
    lda <zStage
    bmi StageStart0F5D_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart0F5D_to_StageStartMusicKeep
    cmp #$10
    beq StageStart0F5D_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart0F5D_to_StageStartPlain:
    JUMP StageStartPlain
StageStart0F5D_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart0F5D_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart0F5D_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 64 66
; @disc bytes StageStart100DOrder 6B:9C75 8

; @original StageStart100D 6B:802D
; WHAT IT DOES: A stage's start (Stage 0A), as StageStart with this overlay's section order table at $9C75.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart100D:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsQ
    CALL ExpandStageVramRunsQ
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01
    CALL SpawnStageObjectsRows34
    CALL SetUpStageObjectsQ
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart100DOrder,y
    sta <zField86
    CALL ResetStageVariables100D
    BBR_KEEP 0, <zField8E, StageStart100D_to_StageStartPlain
    lda <zStage
    bmi StageStart100D_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart100D_to_StageStartMusicKeep
    cmp #$10
    beq StageStart100D_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart100D_to_StageStartPlain:
    JUMP StageStartPlain
StageStart100D_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart100D_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart100D_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 67 69
; @disc bytes StageStart10BDOrder 6B:9F06 8

; @original StageStart10BD 6B:802D
; WHAT IT DOES: A stage's start (Secret stage 0A), as StageStart with this overlay's section order table at $9F06.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart10BD:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsR
    CALL ExpandStageVramRunsR
    CALL InitStageB
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsR
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart10BDOrder,y
    sta <zField86
    CALL ResetStageVariables10BD
    BBR_KEEP 0, <zField8E, StageStart10BD_to_StageStartPlain
    lda <zStage
    bmi StageStart10BD_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart10BD_to_StageStartMusicKeep
    cmp #$10
    beq StageStart10BD_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart10BD_to_StageStartPlain:
    JUMP StageStartPlain
StageStart10BD_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart10BD_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart10BD_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 70 72
; @disc bytes StageStart116DOrder 6B:9C77 8

; @original StageStart116D 6B:802D
; WHAT IT DOES: A stage's start (Stage 0B), as StageStart with this overlay's section order table at $9C77.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart116D:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsS
    CALL ExpandStageVramRunsS
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01
    CALL SpawnStageObjectsRows34
    CALL SetUpStageObjectsS
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart116DOrder,y
    sta <zField86
    CALL ResetStageVariables116D
    BBR_KEEP 0, <zField8E, StageStart116D_to_StageStartPlain
    lda <zStage
    bmi StageStart116D_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart116D_to_StageStartMusicKeep
    cmp #$10
    beq StageStart116D_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart116D_to_StageStartPlain:
    JUMP StageStartPlain
StageStart116D_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart116D_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart116D_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 73 75
; @disc bytes StageStart12CDOrder 6B:9F35 8

; @original StageStart12CD 6B:802D
; WHAT IT DOES: A stage's start (Stage 0C), as StageStart with this overlay's section order table at $9F35.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart12CD:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsT
    CALL ExpandStageVramRunsT
    CALL InitStageC
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsT
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart12CDOrder,y
    sta <zField86
    CALL ResetStageVariables12CD
    BBR_KEEP 0, <zField8E, StageStart12CD_to_StageStartPlain
    lda <zStage
    bmi StageStart12CD_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart12CD_to_StageStartMusicKeep
    cmp #$10
    beq StageStart12CD_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart12CD_to_StageStartPlain:
    JUMP StageStartPlain
StageStart12CD_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart12CD_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart12CD_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load stage 29
; @disc bytes StageStart13EDOrder 6B:9F35 8

; StageStart of program 13ED (secret stage 0C) 6B:802D. The original's 13ED program holds StageStart at $802D with the same bytes as 12CD's
; (the two programs differ in 28 bytes: the calls into the $A000 bank, which in 13ED has the first family's layout, the variables reset's
; demo-pad pointer, the object set-up's bank byte and data at $98C0-$992B). Its tables at $9E09-$9F7F are 12CD's bytes, so the lists,
; VRAM runs and objects are 12CD's copies; InitStage is the first family's (its set-up at $A94C, 13ED's $A000 bank); the variables reset
; is 13ED's own (ResetKernelWords13ED, its demo pads).
StageStart13ED:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsT
    CALL ExpandStageVramRunsT
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsT
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart13EDOrder,y
    sta <zField86
    CALL ResetKernelWords13ED
    BBR_KEEP 0, <zField8E, StageStart13ED_to_StageStartPlain
    lda <zStage
    bmi StageStart13ED_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart13ED_to_StageStartMusicKeep
    cmp #$10
    beq StageStart13ED_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart13ED_to_StageStartPlain:
    JUMP StageStartPlain
StageStart13ED_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart13ED_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart13ED_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 79 81
; @disc bytes StageStart160DOrder 6B:9CA5 8

; @original StageStart160D 6B:802D
; WHAT IT DOES: A stage's start (Stage 0E), as StageStart with this overlay's section order table at $9CA5.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart160D:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsU
    CALL ExpandStageVramRunsU
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01
    CALL SpawnStageObjectsRows34
    CALL SetUpStageObjectsU
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart160DOrder,y
    sta <zField86
    CALL ResetStageVariables160D
    BBR_KEEP 0, <zField8E, StageStart160D_to_StageStartPlain
    lda <zStage
    bmi StageStart160D_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart160D_to_StageStartMusicKeep
    cmp #$10
    beq StageStart160D_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart160D_to_StageStartPlain:
    JUMP StageStartPlain
StageStart160D_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart160D_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart160D_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 82 84
; @disc bytes StageStart16BDOrder 6B:9F42 8

; @original StageStart16BD 6B:802D
; WHAT IT DOES: A stage's start (Secret stage 0E), as StageStart with this overlay's section order table at $9F42.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart16BD:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsV
    CALL ExpandStageVramRuns16BD    ; 16BD's own copy at $8882 (its table $9F45); the decompilation's label ExpandStageVramRunsT is 12CD's
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsV
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart16BDOrder,y
    sta <zField86
    CALL ResetStageVariables16BD
    BBR_KEEP 0, <zField8E, StageStart16BD_to_StageStartPlain
    lda <zStage
    bmi StageStart16BD_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart16BD_to_StageStartMusicKeep
    cmp #$10
    beq StageStart16BD_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart16BD_to_StageStartPlain:
    JUMP StageStartPlain
StageStart16BD_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart16BD_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart16BD_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss

; @disc load scene 5 0 85 87
; @disc bytes StageStart18CDOrder 6B:9EA3 8

; @original StageStart18CD 6B:802D
; WHAT IT DOES: A stage's start (Stage 10), as StageStart with this overlay's section order table at $9EA3.
; HOW: StageStartAt.
; Entry: nothing. Exit: as StageStart.
StageStart18CD:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageListsW
    CALL ExpandStageVramRunsV
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01Long
    CALL SpawnStageObjectsRows34Long
    CALL SetUpStageObjectsW
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda StageStart18CDOrder,y
    sta <zField86
    CALL ResetStageVariables18CD
    BBR_KEEP 0, <zField8E, StageStart18CD_to_StageStartPlain
    lda <zStage
    bmi StageStart18CD_to_StageStartMusicByStage
    cmp #$0C
    beq StageStart18CD_to_StageStartMusicKeep
    cmp #$10
    beq StageStart18CD_to_StageStartMusicBoss
    JUMP VecCdPlayAgain
StageStart18CD_to_StageStartPlain:
    JUMP StageStartPlain
StageStart18CD_to_StageStartMusicByStage:
    JUMP StageStartMusicByStage
StageStart18CD_to_StageStartMusicKeep:
    JUMP StageStartMusicKeep
StageStart18CD_to_StageStartMusicBoss:
    JUMP StageStartMusicBoss
