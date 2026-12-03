; asm/rondo/system/stage_blend_long.s converted for the SA-1: the stage-overlay group 05BF's copy of the score-rows blend.
; Conventions: snes/game/CONVENTIONS.md; snes/game/stage_blend_steps.s for the stage's blend bytes (slot 86's work bytes).

.p816
.include "state.inc"
.include "huc.inc"

.export BlendStageRowsOfPlayer

.segment "CODE"
.a8
.i8

; @original BlendStageRowsOfPlayer 6B:9181
; WHAT IT DOES: Maps the stage's banks and, unless the blend flag (StageBlendOn+1, OBJ_WORK_H+87) is set, clears the blend step
; (StageBlendOn, OBJ_WORK_H+86) and blends the two row pairs the bytes zScoreAddLo and zScoreAddHi name (steps 3 and 5); then puts the banks back.
; HOW: SaveAndMapStageBanksLong, BlendStageRowPair twice with X pushed around them, a tail jump into RestoreStageBanksLong. The original's
; branch to BlendStockRows+$2D is the instruction it names: the jump into RestoreStageBanksLong, the local label @restore.
; Entry: X kept, Y the second row of the first blend. Exit: A the bank restored, N and Z from it; C and V as the last blend or the bank add left them.
BlendStageRowsOfPlayer:
.a8
.i8
    CALL SaveAndMapStageBanksLong
    lda OBJ_WORK_H+87
    bne @restore
    phx
    stz OBJ_WORK_H+86
    lda zScoreAddLo
    ldx #$03
    CALL BlendStageRowPair
    lda zScoreAddLo+1
    ldx #$05
    CALL BlendStageRowPair
    plx
@restore:
    JUMP RestoreStageBanksLong
