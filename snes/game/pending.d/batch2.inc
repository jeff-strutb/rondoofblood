; The routines that snes/game/spawn.s, sensing.s, stream.s, stage00_objects_a.s, stage_pickups.s, stage_ending.s,
; player_leaves.s and enemies_l8_st13.s call and that are not converted yet.

; the kernel's vectors (asm/rondo/system/vectors.s), each a jump to a routine another file holds
PENDING VecStepObjectFrames, "system/vectors.s, a jump to StepObjectFrames (snes/game/spawn.s)"
PENDING VecStartObjectAtPlace, "system/vectors.s, a jump to StartObjectAtPlace (snes/game/spawn.s)"
PENDING VecCopyObjectPlaceBack, "system/vectors.s, a jump to CopyObjectPlaceBack (snes/game/spawn.s)"
PENDING VecApplyGravityUnlimited, "system/vectors.s, a jump to ApplyGravityUnlimited (snes/game/sensing.s)"
PENDING VecCdPlayAgain, "system/vectors.s, the CD track (audio hardware): Stage 0 never runs it from the ending"

; snes/game/stream.s: the stream's walks at the screen edge Stage 0's scroll reaches
PENDING StreamEdgeRight, "stream.s: not converted yet"
PENDING StreamEdgeLeft, "stream.s: not converted yet"
PENDING StreamEdgeDown, "stream.s: not converted yet"
PENDING StreamEdgeUp, "stream.s: not converted yet"

; snes/game/stage_ending.s: the fade's mask of VRAM rows (the video chip)
PENDING MaskVramRowsRandom, "system/stage_vram_mask.s: writes the PC Engine's VRAM"

; the handlers of the three dispatch routines (stage00_objects_a.s) that other files hold
PENDING StageFlyerSlow, "stage_pickups.s: not converted yet"
PENDING StepListSlowSideways, "enemies_l8_st13.s: Stage 0 never runs it"
PENDING ResetStageVariables024D, "player_stage_start.s: the pointer it sets (zScriptPtr, $C20D) is an address of the original's memory; Stage 0 never enters it"
