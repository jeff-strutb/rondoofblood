; asm/rondo/system/stage_main.s converted for the SA-1. Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc; snes/game/CONVENTIONS.md.

.p816
.include "state.inc"
.include "huc.inc"

.export RunStageFrame

.segment "CODE"
.a8
.i8

; @original RunStageFrame 6B:8851
; WHAT IT DOES: One frame of a stage: counts the wave, ticks the stage (StepStageFrame), runs the
; player and the camera and the objects, and steps the ending effect; when the ending is done it
; puts the game in mode 1 and sets the object timer by the stage.
; HOW: Calls in turn StepStageFrame, the overlay's two common pieces at $80AB and $80BF (StagePlayerFrame,
; StageCameraStep), PlayerAndCameraFrame, StepScrollAndRunObjects and StepStageEnding.
; Every stage overlay holds the same code here.
; Entry: X and Y as the tick takes them. Exit: as the last piece left it.
RunStageFrame:
.a8
.i8
    inc <zWaveCounter
    CALL StepStageFrame
    CALL StagePlayerFrame
    CALL VecPlayerAndCameraFrame
    CALL StageCameraStep
    CALL StepScrollAndRunObjects
    CALL StepStageEnding
    BBR_KEEP 0, <zField8E, RunStageFrame_at0
    stz TimeSlowMode
    lda #$01
    sta <zGameSubMode
    lda <zStage
    bne RunStageFrame_at1
    lda #$10
    sta OBJ_WORK_E
    rts
RunStageFrame_at1:
    lda #$01
    sta OBJ_WORK_E
    stz PlayerStartPose
RunStageFrame_at0:
    rts
