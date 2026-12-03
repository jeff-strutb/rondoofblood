; Pending for the batch of snes/game/game_mode.s, layers.s, progress.s, overlay_vectors.s, map_draw.s,
; effect_slots_census.s, scene_text_c.s, ending.s (names as tools/snes/logic/scope.py gives them).

; snes/game/game_mode.s: the game modes' handlers Stage 0 never runs (the dispatch table lists them)
PENDING ModeBoot, "game_mode.s, mode 0: Stage 0 never runs it"
PENDING ModeLogo, "game_mode.s, mode 1: Stage 0 never runs it"
PENDING ModeAttract, "game_mode.s, mode 2: Stage 0 never runs it"
PENDING ModeAttractPlay, "game_mode.s, mode 3: Stage 0 never runs it"
PENDING ModeStageLoad, "game_mode.s, mode 4: Stage 0 never runs it"
PENDING ModeStageCleared, "game_mode.s, mode 6: its one call in Stage 0 was cut into by an interrupt, so no case is recorded"
PENDING StageClearedNext, "game_mode.s: as ModeStageCleared, which runs into it"
PENDING ModeDead, "game_mode.s, mode 7 (maps a bank with TAM): Stage 0 never runs it"
PENDING ModeGameOverWait, "game_mode.s, mode 8: Stage 0 never runs it"
PENDING ModeScreen, "game_mode.s, mode 9: Stage 0 never runs it"
PENDING ModeEnding, "game_mode.s, mode 10: Stage 0 never runs it"
; what the converted modes call
PENDING LoadSceneScript, "disc_load.s: reads the disc and runs scene programs (the drive, VDC, VCE)"
PENDING AdpcmLoad, "disc_load.s: ADPCM (hardware)"
PENDING SaveProgress, "game_mode.s: Stage 0 never runs it; the backup memory"
PENDING SaveScore, "game_mode.s: Stage 0 never runs it; the backup memory"
PENDING VecResetGameState, "video.s ResetGameState (VDC, VCE, block fills): hardware"
PENDING VecSoundStopAll, "the sound driver (audio)"
PENDING BitOfIndex, "progress.s: Stage 0 never runs it"

; snes/game/video.s, map_draw.s, vram_update.s, interrupt.s, list_channels_census.s: the PC Engine's VDC
PENDING SetVramAddresses, "map_draw.s: the VDC's address registers (hardware)"
PENDING RunListChannel0251, "list_channels_stages.s: runs one list channel (VDC lists): hardware"
PENDING RunListChannels00C5, "effect_slots_census.s: 52 of its 69 recorded calls are marked abnormal by the recorder (the VDC list code under it uses RTS as a jump), and prove.py fails an abnormal case"
PENDING LoadPackedPalette, "vram_update.s: the VCE's palette (hardware)"
PENDING SelectVramData, "video.s: ends in SelectVdcRegister, the VDC's register select (hardware, run inline by a branch)"
PENDING SelectVramReadAddress, "video.s: as SelectVramData"
PENDING SelectVramWriteAddress, "video.s: as SelectVramData"
PENDING SelectVdcControl, "video.s: as SelectVramData"
PENDING VramListFromTableC, "vram_update.s: runs on, by a branch, into VramListRun, the VDC's list copier (hardware)"
PENDING VramListFromIndex1531, "list_channels_census.s: runs on, by a branch, into VramListRun (hardware)"
PENDING VramCommandsNext1531, "list_channels_census.s: runs on, by a branch, into VramCommandsFetch (hardware)"
PENDING KernelIdle, "interrupt.s: a jump to itself; no call of it ever ends, so no case is recorded"
PENDING IgnoredInterrupt, "interrupt.s: an RTI; an interrupt's frame is dropped from the recording, so no case is recorded"
