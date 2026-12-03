; asm/rondo/system/stage_sequence.s converted for the SA-1 (the routines Stage 0 runs). Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export StepStageSequence
.import BlendStageScoreAddRows, BlendStageScoreRows, BlendStageStockRows, ClearStageStateBytes, VecStartListChannelKind2, VecStartScriptSlotKind4

.import StepStageSequenceValues2, StepStageSequenceValues, StepStageSequenceTables2, StepStageSequenceTables

.segment "CODE"
.a8
.i8

; @original StepStageSequence 6B:8EED
; WHAT IT DOES: Steps the stage's opening sequence one count: at the last count ($1A) it
; starts again with the blend flag toggled; on an even count it starts the count's two script
; slots, sets a sprite frame and starts the count's list; at count $11 it starts the score
; blends.
; HOW: The count is StageVar350F (the second slot of the blend column). The tables of
; scripts, frames and lists are at $8F64, $8F71, $8F7E and $8F8B, a byte each, by half the count.
; An odd count other than $11 does nothing.
; Every stage overlay holds the same code here.
; Entry: X and Y as the blends take them. Exit: as the last step left it.
StepStageSequence:
.a8
.i8
    lda OBJ_WORK_D+87
    sta <zTemp00
    cmp #$1A
    bne StepStageSequence_at0
    RMB_KEEP 1, <zPaused
    stz OBJ_WORK_D+87
    lda OBJ_WORK_F+87
    eor #$01
    sta OBJ_WORK_F+87
    beq StepStageSequence_at1
    RMB_KEEP 0, <zPaused
StepStageSequence_at1:
    rts
StepStageSequence_at0:
    inc OBJ_WORK_D+87
    BBS_KEEP 0, <zTemp00, StepStageSequence_at2
    lsr <zTemp00
    ldx <zTemp00
    lda StepStageSequenceValues,x
    ldx #$02
    CALL VecStartScriptSlotKind4
    ldx <zTemp00
    lda StepStageSequenceTables,x
    ldx #$0B
    CALL VecStartScriptSlotKind4
    ldx <zTemp00
    lda StepStageSequenceTables2,x
    sta OBJ_FRAME+87
    ldx <zTemp00
    lda StepStageSequenceValues2,x
    beq StepStageSequence_at1
    bmi StepStageSequence_at3
    ldx #$02
    JUMP VecStartListChannelKind2
StepStageSequence_at3:
    lda #$64
    clc
    adc OBJ_WORK_F+87
    ldx #$02
    JUMP VecStartListChannelKind2
StepStageSequence_at2:
    lda <zTemp00
    cmp #$11
    bne StepStageSequence_at1
    lda OBJ_WORK_F+87
    bne StepStageSequence_at4
    lda #$01
    sta OBJ_WORK_H+87
    CALL ClearStageStateBytes
    JUMP BlendStageScoreRows
StepStageSequence_at4:
    stz OBJ_WORK_H+87
    CALL BlendStageStockRows
    JUMP BlendStageScoreAddRows
