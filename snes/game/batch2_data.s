; The stage 0 overlay's constant tables the converted object routines read (animation lists, object records,
; byte tables, handler tables, the head of the object stream), read from the user's disc at build time by
; tools/snes/logic/gamedata_b2.py (build/snes/logic/gen/batch2_data.inc), under the original's names.

.p816
.segment "CODE"
.import CountdownThenNextState, CountdownThenSpawnPieces, HoldScrollStepThenNextState, SpawnRowsWhenScrollAtZero
.import StartBossWhenStageC0OrLoad, StartChannel81OnceThenStepScrollTable, NextStateThenStepScrollTable
.import StepScrollThenMoveOrFadeOut, CountdownThenStartScript80, StageScrollTableVector
.import LoadRecordAimAtPlayer, StepListThenCountdownNextState, StepListThenSound43AtZero, SeekObject19ThenHitAndClear
.import JumpByPhaseTable025C40D, StageFlyerSlow, LoadRecordWithSound1C, FollowObject19ThenLaunch
.import StepListThenSpawnUntilHurt, StepListSlowSideways
.include "batch2_data.inc"
