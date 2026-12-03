; The first boss's frame routines (snes/game/enemies_*.s): what they call that is not converted yet.

; the kernel's vectors (asm/rondo/system/vectors.s) to routines of the object system, not converted
PENDING VecFindFreeSlotFrom30, "the kernel's vector to the free slot search from $30, not converted yet"
PENDING VecFindFreeSlotFrom20, "the kernel's vector to the free slot search from $20, not converted yet"
PENDING VecLoadObjectRecord, "the kernel's vector to the object record load, not converted yet"
PENDING VecPlayerDistanceSum, "the kernel's vector to the player distance, not converted yet"

; snes/game/enemies_l8_st11.s, enemies_l8_st12.s: the routines of the files Stage 0 never runs, or that touch the hardware
PENDING StartBossWhenStageC0OrLoad, "enemies_l8_st11.s: Stage 0 never runs it"
PENDING StepScrollThenMoveOrFadeOut, "enemies_l8_st11.s: the CD fade (BiosCdFade) is the PC Engine's hardware"
PENDING StartPieceAtTopLeft, "enemies_l8_st12.s, state 0 of the table at $B557: Stage 0 never runs it"

; the handlers of snes/game/enemies_l6_tables.s's table at $B557

; the handlers of snes/game/enemies_l6_tables.s's table at $B87A, which JumpByPhaseTable025C068 jumps to
PENDING StageDropStart, "stage_pickups.s ($025C:092): the drop's start; not converted yet"
PENDING StageDropFly, "stage_pickups.s ($025C:0D8): the drop's flight; not converted yet"
