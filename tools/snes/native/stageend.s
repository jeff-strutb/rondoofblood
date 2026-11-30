; stageend.s -- the end of stage 0 on this cart (Jeff's ruling, docs/rondo/snes/ANALYSIS-STAGE0.md 1.5: "the
; stage's end restarts stage 0").
;
; On the PC Engine, a stage whose overlay answers positively goes through ModeStageDone to mode 6, ModeStageCleared
; (0045:2FE): the stage marked visited, then StageClearedNext enters the next stage (StageEnter: zStage 2 after the
; prologue), marks it reached, saves, and goes to mode 5. This cart holds stage 0 only, so mode 6 is hand-ported here:
; the stage is marked visited as the original marks it (StageClearBit into StagesVisited), then stage 0 starts again
; by the way the cart's boot enters it (frame.s, Native_KernelStart): zStage $40 (stage 0, a new run), Richter's
; scene to be loaded again (zCharacterLoaded $FF), and what ModeEnding does when its frame is over (ModeEnding_at0:
; ResetGameState, scene 5, StageEnter, ResetScoreCounters, mode 5). Run in mode 6's frame, as the original's mode
; handler is.

.p816
.smart -

.include "native.inc"
.include "ram.inc"

.export Native_ModeStageCleared, Native_StageClearedNext

.segment "GAME"
.a8
.i8

; ModeStageCleared (0045:2FE), with StageClearedNext (0045:306) in its place the restart of stage 0.
; Exit: as ModeEnding_at0 leaves them (mode 5 set).
Native_ModeStageCleared:
    jsr R_StageClearBit__6A6Bxxxx
    ora a:StagesVisited,x
    sta a:StagesVisited,x
; StageClearedNext (0045:306): also ModeScreen's way on after the bonus stage (not reached in stage 0); here the
; restart of stage 0 as well.
Native_StageClearedNext:
    lda #$40                    ; stage 0, a new run (the boot's)
    sta z:zStage
    lda #$FF
    sta z:zCharacterLoaded
    jmp L_ModeEnding_at0__6A6Bxxxx
