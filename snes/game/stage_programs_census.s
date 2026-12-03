; asm/rondo/system/stage_programs_census.s converted for the SA-1 (the routines Stage 0 runs). Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export StageModeStep026D
.import StageStart, StageSubStepPlay, StageEntranceStep, StageClearedByKind, StageDeathByStep, RunStageFrame
.import StageSubModeSix


.segment "CODE"
.a8
.i8

; @original StageModeStep026D 6B:8018
; WHAT IT DOES: Goes to the sub-mode's routine by zGameSubMode, through this program's table at $801F.
; HOW: LDA, ASL, TAX, a jump through the table.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageModeStep026D:
.a8
.i8
    lda zGameSubMode
    asl a
    tax
    jmp (StageModeSteps026D,x)

; The sub-modes' routines by zGameSubMode, as the disc's table at $801F holds them (gamedata.py checks its words).
StageModeSteps026D:
    .addr NEAR_StageStart, NEAR_StageSubStepPlay, NEAR_StageEntranceStep, NEAR_StageClearedByKind, NEAR_StageDeathByStep, NEAR_RunStageFrame
    .addr NEAR_StageSubModeSix      ; the word $933F: in the first family's programs SaveAndMapStageBanks, in the second's StageSubModeTally12CF
                                    ; (the second family's programs have the tally's $312 bytes at $933F); stage_program_dispatch.s chooses
