; The calls the converted routines of snes/game/raster.s and snes/game/stage_*.s make to routines not converted yet, and the routines of those files that cannot be proved.

; raster.s: the raster interrupt's handlers. Every recorded call ends in the frame interrupt's exit (an interrupt is taken inside it, the trace marks the call abnormal), so no case exists; the port's raster is HDMA
PENDING RasterInterrupt, "raster.s: no case can be recorded (the handler ends in the frame interrupt's exit)"
PENDING RasterEndBand1, "raster.s: no case can be recorded (the handler ends in the frame interrupt's exit)"
PENDING RasterDone, "raster.s: no case can be recorded (the handler ends in the frame interrupt's exit)"
PENDING RasterEndWorkBand, "raster.s: no case can be recorded (the handler ends in the frame interrupt's exit)"

; stage_main.s, stage_load.s: every recorded call has an interrupt in it, so no case exists
PENDING RunStageFrame, "stage_main.s: run by the frame interrupt; every recorded call has an interrupt in it"
PENDING StageEnter, "stage_load.s: its one recorded call waits for the vertical blank; an interrupt is in it"

; hardware routines the stage's frame calls (bank mapping TAM/TMA, the VDC, the CD)
PENDING MapOverlayBanks5And6, "bank mapping (TAM)"
PENDING MapOverlayBank7, "bank mapping (TAM)"
PENDING MapStageBanks, "stage_setup.s: bank mapping (TAM)"
PENDING SaveAndMapStageBanks, "stage_setup.s: bank mapping (TMA, TAM)"
PENDING RestoreStageBanks, "stage_setup.s: bank mapping (TAM)"
PENDING StepScrollAndRunObjects, "stage_frame.s: bank mapping (TAM), then the objects"
PENDING StageDemoPadStep, "stage_play.s: bank mapping (TAM)"
PENDING StageFadeTimer, "stage_flow.s: the CD fade (BIOS)"
PENDING BlendStageTileRows, "stage_tile_rows.s: writes the VDC's VRAM"
PENDING AndVramData, "the VDC's VRAM data"
PENDING OrVramData, "the VDC's VRAM data"

; routines of other files, not converted yet
PENDING ScatterDebris, "the stage's debris: another batch"
PENDING RunStageGaugeFromFrameB, "a stage overlay's gauge: another batch"
PENDING StagePauseSet, "stage_flow.s: Stage 0 never runs it"
PENDING StagePausedStep, "stage_play.s: Stage 0 never runs it"
PENDING StagePlayerToCentre, "stage_play.s: Stage 0 never runs it"
PENDING StageNextSectionAfterWalk, "stage_flow_c.s: Stage 0 never runs it"
PENDING StageRestartInPlace, "stage_flow_c.s: Stage 0 never runs it"
PENDING StageClearedWalkByStep, "stage_flow_c.s: Stage 0 never runs it"
PENDING StageClearedFinishByStep, "stage_flow_c.s: Stage 0 never runs it"
PENDING StageClearedDoorByStep, "stage_flow_c.s: Stage 0 never runs it"
PENDING StageSubStepDeath, "stage_flow.s: Stage 0 never runs it"
PENDING StageSubStepFadeOut, "stage_flow.s: Stage 0 never runs it"
PENDING StageSubStepFadeOutLate, "stage_flow.s: Stage 0 never runs it"
PENDING StageSubStepTally, "stage_flow.s: Stage 0 never runs it"
PENDING StageStart, "stage_flow.s: Stage 0 never runs it"
PENDING StageEntranceStep, "stage_flow_c.s: Stage 0 never runs it"
PENDING StageDeathByStep, "stage_flow_c.s: Stage 0 never runs it"

; stage_script_slots.s: the script slots' walk. Every case ends in a step reached by an indirect jump (JMP (ZeroPage)) into the effects system's
; handlers (hardware routines, EffectFade0251 and EffectColour0251 among them); the trace records a call only at a direct JSR or JMP, so the handler's
; effects are inside each case and no stub can replay them: nothing but the handlers converted too proves these
PENDING RunScriptSlotsByPause, "stage_script_slots.s: the step it jumps to is a hardware effect handler, reached by an indirect jump the trace does not record"
PENDING RunAllScriptSlots, "stage_script_slots.s: the step it jumps to is a hardware effect handler, reached by an indirect jump the trace does not record"
PENDING RunScriptSlotByKind, "stage_script_slots.s: the step it jumps to is a hardware effect handler, reached by an indirect jump the trace does not record"

; the camera modes Stage 0 never runs (stage_camera.s)
PENDING CameraMode00, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode01, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode02, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode03, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode04, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode06, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode07, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode08, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode09, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode0A, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode0B, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode0C, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode0D, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode0E, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode10, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode11, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode12, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode13, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode14, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode15, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode16, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode17, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode19, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode1A, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode1B, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode1C, "stage_camera.s: Stage 0 never runs it"
PENDING CameraMode1D, "stage_camera.s: Stage 0 never runs it"
