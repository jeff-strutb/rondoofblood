# The front end's routines the unit harness cannot run (stage 5 front end, n-menu)

A routine the harness cannot run is checked by reading against the record and by playing the native game (the headless and
Linux runs of the opening, the story and the title, n-verify's shots and modes files). For each, what it reaches outside
(the harness traps these and reports them with the routine's name):

| Routine (record) | Native form | What it reaches outside |
|---|---|---|
| `TitleStep` and its sub-modes `TitleScrollIn`, `TitleBlink`, `TitleWipe`, `TitleLogoFade`, `TitleCycle`, `TitleLogoStart`, `TitleLastScript`, `TitleEnd`, `TitleWait`, `TitleSetUp` | `title_frame`, `title.c` | the colour encoder's ports (`TitlePaletteRotate`, `TitleCycle`), the video controller's data port (`TitleTileRows`, `TitleTileWrite`), the sound driver's command (`TitleLogoStart`), the card (`BackupRead`, `ex_scrsiz` in `TitleSetUp`); `TitleEnd`, `TitleWait` and `TitleLastScript` alone touch plain memory plus a script slot start, and are small enough to read |
| `TitleScreenStep`, `TitleScreenBegin`, `TitleSoundBegin`, `StageSelectStep`, `StageSelectMove`, `StageSelectStage` | `title_screen_frame` | `ClearScreenState` (the interrupt wait and the video ports), the sound driver's command, the card's pad byte read, `DrawGlyphText` (not converted) |
| `AttractStep` and `AttractBegin`, `AttractWaitStart`, `AttractStartCheck`, `AttractRestart`, `AttractEndCountdown`, `AttractBlink` | `attract_frame` | the interrupt wait through `ResetGameState`; the sound driver (`AttractStartCheck`), the card's `cd_fade` (`AttractWaitStart`); the script commands the units do not stage |
| `ScriptStep`, `ScriptAdvance` and the sixteen commands | `script_step`, `script_command` | the overlay's script bytes at an address of the overlay (the record reads `rd8` of the overlay as resident: its sectors are two banks the residency table cannot place), the sound driver, the card's ADPCM and CD calls, `ClearScreenState` |
| `DispatchSceneObject`, `StepSceneObjects` | `scene_objects_step` | the table of kinds at an address of the overlay and original code for kinds 1 and 20 |
| the scene objects `PlayFrameListOnce`, `SlideForCount`, `AnimateAndCueSeven`, `AnimateList1AndCueSeven`, `AnimateAndCueNine`, `AnimateList9AndCueNine`, `BreakApartOnFrame`, `IntroSceneObject`, `RiseAndFallObject`, `DriftAndClearObject`, `SplitScreenObject`, `FlingObjectRight`, `FlingObjectLeft`, `ScatterDebris` | `scene_objects.c` | the overlay's frame lists (`FRAME_LISTS`) and debris table, read as resident bytes the residency table cannot place (the overlay is two banks read as one 16 KB block; `harness.h`'s residency spec cannot name that); `SplitScreenObject` also writes the raster effect (g only: could run once the overlay can be made resident) |
| `MirrorVramBlock` | `kind_4` | the video controller's read and write ports |
| `GlyphObjectByState`, `ClearVramBlock`, `GlyphRevealNext`, `GlyphPassByStep`, `OverlayGlyphPass(Both)`, `OverlayGlyphRows(Both)`, `OrBufferIntoVramLow`, `ShiftGlyphBufferRight`, `SetGlyphVramPlace`, `GlideObjectUp`, `WaitThenStartGlide`, `GlideObjectDown` | `glyph_objects.c` | the video controller's ports, the card's font (`ex_getfnt`), the tables of the overlay's last bank |
| `EffectStep00C5` and its kinds (`EffectList`, `EffectFade`, `EffectShade`, `EffectColour`, `EffectFlash`, `EffectVceSave`, `EffectVceRestore`), `LoadPackedPaletteB` | `effects_frame`, `effects.c` | the colour encoder's ports (address and data) and the overlay's lists |
| `RunListChannels00C5`, `RunListChannel00C5` | `list_channels_frame` | the video controller's ports, the VRAM list routines (`VramListFromIndex`) and the overlay's tables; `AddToListWord` alone is plain memory |
| `FileMenuFrame`, `FileMenuLeaveStep`, `FileMenuCharacterPage`'s start item, `SlotToWorkArea` (the stand-in `file_menu_standin.c`) | `stage_load_frame` | `ResetGameState` (the vertical blank wait, the colour encoder and video ports, the interrupt wait), the card's `BackupWrite` and `cd_fade`; `SlotToWorkArea` alone is plain memory (could be a unit once the stand-in is wired) |
| `LoadSceneScript` calls of the overlay | `scene_overlay_entries`, `scene_overlay_call` | the mapper and the overlay's code |

What the harness can run, and does (cases/menu/menu.cases): `ClearObject`, `ApplyVelocity`, `StepObjectFrames`, and the scene
objects `NudgeScrollIn`, `BlinkScrollFlag`, `FallAndClear` and `DropAndShakeScreen` (staged in RAM, no table read). Each case
must pass; the counts are what `unit_check` prints (edges, then the seeded cases above); none is computed here.
Not built or run by the writer: the first build may need fixes, which are the writer's.
