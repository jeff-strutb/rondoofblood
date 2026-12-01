# The video and the kernel routines the unit harness cannot run (stage 5 core)

A routine the harness cannot run is checked by reading against the record and by playing the native game. For each, what it
reaches outside (the harness traps these and reports them with the routine's name):

| Routine (record) | Native form | What it reaches outside |
|---|---|---|
| `SelectVdcRegister`, `SelectVdcControl`, `SelectVramWriteAddress`, `SelectVramReadAddress`, `SelectVramData`, `ClearVdcControlHigh` | none (an address is an argument) | the video controller's ports (address, data) |
| `WaitVblankDisplayOff`, `ClearScreenState`, `ResetGameState` | `display_off`, `screen_clear`, `game_reset` | the video controller's status and ports, the colour encoder's ports, the interrupt wait (`wait_interrupt`); the native waits are explicit states, which the harness has no way to run from wait to wait yet (README, "Not done") |
| `WriteVdcControl`, `ResetDisplayControl`, `WriteBandScroll`, `WriteScreenTiming` | `display_*`, `screen_*`, `video_frame_start` | the video controller's ports |
| `RasterInterrupt`, `RasterEffect2`..`31`, `RasterSetNextLine`, `RasterBandThenLine`, `RasterEndBand1`, `RasterEndWorkBand`, `RasterDone` | `raster_plan_begin` | the video controller's ports (the compare line and the scroll) and the frame interrupt's exit (`call_orig`) |
| `FrameInterrupt`, `LateFrame`, `FrameInterruptExit`, `KernelStart`, `KernelIdle` | `frame_update`, `game_start` | the mapper, the video controller, the card's pad, display and vector entries (`ex_joysns`, `ex_scrmod`, `ex_setvec`...), the overlay's code (original code), the interrupt wait |
| `FrameModeDispatch`, `ModeBoot`, `ModeLogo`, `ModeAttract`, `ModeAttractPlay` | `mode_run` and the `mode_*` handlers | the scene overlay's entries (original code at the overlay's addresses), and what they wait on |
| `LoadSceneScript`, `SceneReadSectors`, `SceneCallOverlay` | `scene_load` | the card's `cd_read`, the mapper, the overlay's entry (original code) |
| `BackupRead`, `BackupWrite`, `BackupFormat`, `BackupFailed` | `save_read`, `save_write` | the card's `bm_*` entries |
| `VramListRun` and the command routines, `LoadPackedPalette*`, `CopyWordsToVdc`, `WriteObjectSprites` | (not yet converted) | the video controller's data port, the colour encoder's ports |

What the harness can run, and does (cases/system/system.cases, cases/video/video.cases): `SetGameMode`, `NextGameMode`,
`NextSubMode`, `ResetScoreCounters`, `ClearListChannels`, `ClearScriptSlot`, `StartListChannel*`, `StartScriptSlot*`,
`SetScriptSlotKindAndScript`, `StartSoleScriptSlot`, `RasterStart`.
