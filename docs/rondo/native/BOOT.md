# Boot to title: the routine list (stage 5)

Written 2026-11-30 by the stage 5 core session (`n-core`) from reading `src/rondo` at `062e2384`; nothing was built or run.
Paths are from the repository root. Owners: **core** (this session: `native/rondo/src/system/`, `src/video/`), **front**
(`n-front`: `native/rondo/src/menu/`), **object** (no session yet; stage 6), **sound** (landed: `audio/audio.h`), **data**
(landed: `data/data.h`). "Waits" is the routine's `WAITS:` header; how each wait converts is `FRAME.md`.

## 0. How the original gets from power-on to the title

1. The card reads sectors 0 and 1; `ipl.c` (`IplStart`) checks the signature and reads sector 2, the boot program.
   `boot_program.c` (`BootStart` :136, `LoadBootBlocks` :237; the 02B1 build's copies `boot_program_02b1.c:26,48`) clears
   VRAM, asks the card's version and reads the kernel (sectors $43 to $4A at $4000) and the three blocks that go to $8000.
   **Not converted, never brought over** (PLAN section 9): the loader, the information block, the old-card program
   (`old_card.c`, 3,113 lines, decision in PLAN section 3), the card version check. The native game's `init` does what
   they left: `data_load()`, then `KernelStart`'s work below. Listed with the reason in `DEPARTURES.md` (the master's).
2. `KernelStart` (`interrupt.c:363`) zeroes RAM, sets the display, starts the sound driver, loads two scenes and the menu
   ADPCM, installs the vertical blank's handler and idles. **Everything after that runs from the vertical blank**
   (`FrameInterrupt`, `interrupt.c:288`): video first, then the sound tick, the pad, `FrameModeDispatch`, a second call of
   the overlay, and the sprite table's copy.
3. `FrameModeDispatch` (`game_mode.c:239`) runs the handler of `zGameMode` once a frame. At power-on the mode is 0
   (`ModeBoot`, the boot overlay: the opening scene's frame), then 2 (`ModeAttract`, the title and its demo loop), through
   `SetGameMode`. Mode 1 (`ModeLogo`) is the logo's second entry; mode 3 onwards is stage loading and play (stage 6).

The scene overlay (loaded by `LoadSceneScript` at $8000, sector $C1 to $C5 in the record) is the front end's code: its
entries `OverlayEntry0` ($8000), `1` ($8003), `2` ($8006), `3` ($8009) are what `full_frame` and the handlers call
(`ram.h:269,270,387,390`). They are front's.

## 1. The kernel: power-on, interrupts, the frame (core)

| Routine | File:line | Owner | Waits | Native form |
|---|---|---|---|---|
| `KernelStart` | `system/interrupt.c:363` | core | no (idles into `KernelIdle`) | `game_start()` called once from `init` (`system/start.c`): clears `g`, sets the display, the two scenes, the menu ADPCM |
| `KernelIdle` | `interrupt.c:443` | core | forever, for an interrupt | gone: `update` is the interrupt |
| `FrameInterrupt` | `interrupt.c:288` | core | no (the original code it calls) | the order of `update` (FRAME.md) |
| `full_frame` (static, in `FrameInterrupt`) | `interrupt.c:148` | core | no | `update`'s body; the dropped-frame test `zFrameBusy` is gone (the native game does not drop frames) |
| `LateFrame` | `interrupt.c:113` | core | no | gone: only runs when the logic overran a frame; the native `update` never does (FRAME.md, "slowdown") |
| `FrameInterruptExit` | `interrupt.c:246` | core | no | gone: saved registers and mapper |
| `IgnoredInterrupt` | `interrupt.c:352` | core | no | gone |
| `FrameModeDispatch` | `game_mode.c:239` | core | no (the handler's wait) | `frame_mode_run()`: a switch on `g.game_mode` to the mode functions below |
| `SetGameMode`, `NextGameMode`, `NextSubMode` | `game_mode.c:1724,1701,1745` | core | no | `mode_set`, `mode_next`, `sub_mode_next` |
| `ResetScoreCounters` | `game_mode.c:1764` | core | no | `score_reset` |
| `ModeBoot` | `game_mode.c:298` | core | yes: `WaitVblankDisplayOff` | explicit state: runs the overlay's frame until `mode_done`, then one wait (display off), then `mode_set(TITLE)` |
| `ModeLogo` | `game_mode.c:351` | core | no | runs front's second entry, then `mode_set(STAGE_LOAD)` |
| `ModeAttract` | `game_mode.c:379` | core | no, but `ResetGameState` and the loads it calls | the title mode: front's `OverlayEntry2`, then by its answer the title's scenes or the demo (stage 6's load) |
| `ModeAttractPlay` | `game_mode.c:506` | core | no | the demo's frame (needs stage play: stage 6; stub prints once) |
| `ModeStageLoad`, `StageEnterNext`, `ModeStageLoadScreens`, `ModeStageLoadContinue`, `ModeStageDone`, `ModeStage`, `ModeStageCleared`, `StageClearedNext`, `StageClearBit`, `ModeDead`, `ModeBackToTitle`, `SaveProgress`, `SaveScore`, `ModeGameOverWait`, `ModeScreen`, `ModeEnding` | `game_mode.c:687,569,607,640,864,970,1224,1161,1252,1342,1295,753,820,1486,1536,1650` | core (the modes), stage 6 for what they call | per header | **not on the way to the title**: each a `/* wanted */` entry in `system/mode.h` with a stand-in that prints its name once. `ModeBackToTitle` and `SaveProgress` return to the title from play: converted with the stage flow in stage 6 |
| `FadeAndStopSound`, `StopSound` | `game_mode.c:1789,1827` | core | no | `sound_fade_music`, `sound_stop_all` (audio.h) |

The vectors table (`vectors.c`, 1,071 lines, `VecKernelStart` ... 94 entries at $4000) is a jump table for the overlays:
never brought over (a native call is a C call). `overlay_vectors.c`, `vram_vectors.c`, `old_card.c`, `ipl.c`,
`boot_program*.c`: not brought over.

## 2. The video controller, the colour encoder, the sprite table (core: `src/video/`)

What each stands for is in `video/video.h` (FRAME.md section 4). `SelectVdc*`/`SelectVram*` have no native form: an
address is a parameter of the write.

| Routine | File:line | Owner | Waits | Native form |
|---|---|---|---|---|
| `SelectVdcRegister` | `system/video.c:17` | core | no | none (register select) |
| `SelectVdcControl` | `video.c:36` | core | no | none |
| `SelectVramWriteAddress` | `video.c:55` | core | no | the `addr` argument of `vram_write*` |
| `SelectVramReadAddress` | `video.c:73` | core | no | the `addr` of `vram_read` |
| `SelectVramData` | `video.c:92` | core | no | none |
| `ClearVdcControlHigh` | `video.c:111` | core | no | none (control high byte: the interrupt enable, no meaning) |
| `WaitVblankDisplayOff` | `video.c:139` | core | **yes**, until the next vertical blank | `display_off()` sets `g`'s wanted display off now; the native game has no blank to wait for, so the wait is **one update** (the picture shows blank from the next `draw`): a wait state in the caller |
| `WriteVdcControl` | `video.c:175` | core | no | `video_control_apply()` (draw reads the layer and sprite enables) |
| `ResetDisplayControl` | `video.c:203` | core | no | `display_reset()`: control $C8 (sprites and background wanted on), scroll 0, no raster effect, delay 4 |
| `WriteBandScroll` | `video.c:238` | core | no | band 0's scroll read by `draw` |
| `WriteScreenTiming` | `video.c:273` | core | no | `screen_timing_set()`: `npce_screen` width and borders from `g.video_mode` |
| `ClearScreenState` | `video.c:354` | core | **yes** (`WaitVblankDisplayOff`) | `screen_clear()` (state) with the one-update wait |
| `ResetGameState` | `video.c:407` | core | **yes** (same) | `game_reset()`: the same, and zeroes game state (`g`) |
| `WriteVramList` | `video_unrun.c:17` | core | unreached | listed dead (`unreachable.csv`) |
| `VramListRun`, `VramListFromIndex`, `VramListFromTableA`..`W` (the 00C5 copy first) | `vram_update.c:1473,1436,917...` | core | no | `vram_list_run(list)`: the list's writes as typed `vram_write` calls |
| `VramCommandsFetch`, `Next`, `Repeat`, `Pairs`, `AddressAdd`, `Address` | `vram_update.c:1495,1522,1540,1560,1579,1598` | core | no | the interpreter's cases in `vram_list_run` |
| `CopyWordsToVdc` | `layers.c:451` | core | no | `vram_write(addr, words, n)` |
| `LoadPackedPalette` (and `B`, `C`: the overlays' copies) | `vram_update.c:1680,1700,1718` | core | no | `palette_load_packed()` into the palette shadow |
| `WriteObjectSprites`, `EmitObjectSprites` | `system/layer_draw.c:296,24` | core (sprite table) | no | `satb_clear`, `satb_add`: the sprite list `draw` sends with `npce_sprites_set` |
| `CopyTileBlockToVram`, `SelectBlockTables*`, `DrawBlockColumn/Row`, `ScreenMapAt` and the scroll files (`layers.c`, `layer_columns.c`, `map_draw.c`, `stage_vram_runs.c`) | per file | core, **stage 6** | no | the stage's tile and map drawing: not on the way to the title; later |

## 3. Raster splits (core)

The title and the opening use at most the effects `RasterEffect2..` of `raster.c`; `title.c:318` clears `zRasterEffect`
and `scene_engine_b.c:975` sets it for some scenes (front reports which). All are converted by the same method: the
handler's per-band writes become a per-line array, filled where the original set up its raster tables
(`RasterStart` `raster.c:2059`, the `CopyBands*` routines `:1953-2047`), sent in `draw` with `npce_lines` (line = compare
less 64). The 32 effects (`RasterEffect2` :522 to `RasterEffect31` :1783, `RasterEffect8Step*`, `RasterSetNextLine` :479,
`RasterBandThenLine` :500, `RasterEndBand1` :423, `RasterDone` :409, `RasterEndWorkBand` :444, `RasterInterrupt` :1855) are
**core's, converted in order of use**: first the ones the title uses, then stage 6's. None waits (their `WAITS:` says no).

## 4. The loads (core: `system/disc_load.c`, through `data/`)

| Routine | File:line | Owner | Waits | Native form |
|---|---|---|---|---|
| `LoadSceneScript` | `disc_load.c:1064` | core | yes, on the drive and overlay calls | `scene_load(scene)`: no wait for the drive; the scene's steps (`data.h`) run in order and **its overlay calls are front's**: each `SCENE_STEP_CALL_*` calls the function front registers for the scene |
| `SceneReadSectors` | `disc_load.c:1035` | core | yes (drive) | a `SCENE_STEP_READ`: `scene_read()` into the scene's block of its destination |
| `SceneCallOverlay` | `disc_load.c:850` | core | by the overlay | the call of front's scene function |
| `AdpcmLoad`, `AdpcmLoadFixed`, `AdpcmPlayFromDisc` | `disc_load.c:370,442,492` | sound (landed) | yes (drive) | `adpcm_load`, `adpcm_load_fixed`, `voice_play` (`audio/audio.h`): core calls them |
| `CdPlayOnce/Again/Repeat`, `CdSearchTrack` | `disc_load.c:714,733,753,771` | sound (landed) | yes (drive) | `music_track`, `music_track_again`, `music_track_select` |
| `BackupRead`, `BackupWrite`, `BackupFormat`, `BackupFailed` | `disc_load.c:32,71,131,163` | core | `BackupFormat`/`Failed` on failure only | `save_read()`, `save_write()` over `npce_save_*`; format and failed: gone (a refused write is reported, the game goes on) |
| `StageEnter`, `StageLoad`, `SaveVramToRam` | `system/stage_load.c:75,176,304` | core, **stage 6** | per header | later |

## 5. Kernel services the front end calls (who converts them)

| Routine(s) | File:line | Owner | Waits | Note |
|---|---|---|---|---|
| `ClearListChannels`, `StartListChannel0Kind1/Kind1/0Kind2/Kind2/Kind3`, `ClearScriptSlot`, `StartScriptSlot0Kind1/Kind1/0Kind2/Kind2/0Kind3/Kind3/Kind4/Kind6/Kind7`, `SetScriptSlotKindAndScript`, `StartSoleScriptSlot` | `system/channels.c:30-415` (18) | core | no | typed `g.list_channels` / `g.script_slots` starts: `system/channels.c`, in this session's first pieces (the title calls `StartScriptSlot0Kind1/2`, `StartListChannel0Kind2`) |
| `RunListChannel00C5` and the six copies | `system/list_channels.c:15-142` | **front** (they are the scene overlay's per-frame channel runner) | no | front converts; core supplies the VRAM list call (section 2) |
| `AddToListWord` | `layers.c:201` | front | no | scene overlay helper |
| `DrawTileScript`, `RunTileScript`, `WriteTile*`, `SetVramFromScript`, `NextVramLine`, `TileOp*` | `system/tile_script.c:47-526` | core | no | writes tiles through `vram_write`; converted when a caller needs it (the title's `title.c` writes tiles directly) |
| `AddScoreByte/Word`, `BitOfIndex`, `RecordEvent`, `RecordObjectEvent` | `system/progress.c:60-206` | core | no | stage 6 |
| `SoundCommand`, `SoundStopAll`, `SoundFrameTick` | `audio/sound_calls.c:140,31,85` | sound | no | `sound_play`, `sound_stop_all`; the frame tick is the driver's own thread (`audio.h`) |
| `NextRandom`, the maths | `math/trig.c` | data/math (landed) | no | `native/rondo/src/math` |

### Needs an owner (the master)

The title and the opening call object-kernel routines that are in `src/rondo/object/`, which no native session owns yet:
`ClearObject` (`object/lifecycle.c:39`), `ClearObjectInY` (`:68`), `ApplyVelocity`, `ApplyVelocityX/Y` (`object/motion.c:122,84,104`),
`StepObjectFrames` (`object/spawn.c:170`), `ClearEnemySlots`. They do not wait and are a few lines each. Until the
master names an owner, **front converts what its files call into `menu/`** (as typed helpers, `static` where one file
uses them) or lists them `/* wanted */` in `native/rondo/src/object/object.h` (a header only, no stand-ins); core will
not edit `object/`.

## 6. The opening and the title (front)

By file, from the record (`src/rondo/menu`); every routine there is front's, with its own `WAITS:`:

| File | Routines | First | Boot-path part |
|---|---|---|---|
| `menu/attract.c` | 45 | `AttractFrameTick 00C1:7CC` (:15) | mode 0 and 2's frames: `AttractBegin :109`, `AttractRestart :145`, `AttractEndCountdown :40` (waits through `ResetGameState`), `ModeDoneAdd :181`, `AttractHoldBeforeEnd :800` |
| `menu/attract_objects.c` | 5 | `DispatchSceneObject 00C2:17A` (:42), entries `TitleScreenEntry :201`, `AttractEntry :219`, `SceneObjectsEntry :237` | the overlay's entry vectors |
| `menu/title.c` | 12 | `TitlePaletteRotate :22` | `TitleScrollIn :229`, `TitleBlink :270`, `TitleWipe :314`, `TitleLogoStart :359`, `TitleLogoFade :396`, `TitleCycle :488` |
| `menu/title_steps.c` | 14 | `TitleSetUp :107` | `TitleEntry :531`, `TitleStep :460`, `TitleScreenBegin :162`, `TitleScreenStep :550`, `TitleSoundBegin :205`, the stage select `:251-460` (a debug path, front decides) |
| `menu/glyph_text.c`, `glyph_reveal.c` | 3 + 2 | `DrawGlyphText 00C1:4AC` | the title's text; uses `ex_getfnt` (decision 5) |
| `menu/scene_engine.c`, `scene_engine_b.c`, `scene_copies.c`, `effect_slots_*.c`, `list_channels_census.c` | untagged / 28+152+33 | `EffectStep` etc. | the scene object engine the opening runs |
| `menu/scene_02.c` ... `scene_5c.c`, `ending.c`, `continue_screen.c`, `file_*.c`, `name_entry.c` | — | — | **not boot-to-title**: later stages |

Core provides to front: `scene_load` (4), the VRAM write and list calls and the palette (2), the screen and layer
controls (2), `mode_set`/`mode_done` (1), the pad (`g.pad_held`, `g.pad_pressed`), `save_read`/`save_write` (4), and
`sound_play`, `music_track` (audio). Front provides to core: the scene overlay's entry functions
(`scene_overlay_frame(entry)`, `OverlayEntry0..3`) in `menu/menu.h`, which `ModeBoot`, `ModeLogo`, `ModeAttract` and the
scene loader call. Names to be agreed in the message that goes with this list.

## 7. Counts

Core: 7 kernel routines + 23 mode and dispatch routines (12 of them stage 6's) + 13 video routines + 11 VRAM list and
palette + 2 sprite + 32 raster + 14 load routines + 18 channel starts + 20 tile script: **about 140 routines, of
which about 60 are on the way to the title**. Front: about 190 routines in the files above (about 60 on the way).

## 8. Status of core's pieces (written, nothing built or run; branch `claude/fervent-golick-acf71f`)

| Piece | State |
|---|---|
| Frame, waits, pad, soft reset (`system/frame.c`, `wait.h`, `pad.c`) | written |
| `KernelStart` (`system/start.c`), `ResetGameState`, `ClearScreenState` (`system/reset.c`) | written |
| Mode dispatch, `ModeBoot`, `ModeLogo`, `ModeAttract`, `ModeAttractPlay`, the mode and score setters (`system/mode.c`, `mode_state.c`) | written; the demo path calls stage 6's `StageEnter` (stand-in) |
| Modes 4 to 10 (stage load, stage, cleared, dead, game over, screen, ending) | stand-ins, print once (stages 6, 7) |
| `LoadSceneScript` and its steps, scene banks and windows (`system/scene.c`) | written; the overlay calls are front's (`scene_overlay_call`, stand-in) |
| Channel starts (`system/channels.c`), saves (`system/save.c`) | written |
| Video: memory, palette, sprite list, screen, draw (`video/video.c`), VRAM lists (`vram_list.c`), packed palette | written |
| Raster: band copies (`raster_bands.c`), effects 0 to 2 (`raster.c`) | written; effects 3 to 31 are stand-ins that print once |
| Not started | `WriteObjectSprites`/`EmitObjectSprites` (its caller is the stage overlay's entry 0: stage 6), tile script (`tile_script.c`), the block and scroll drawing (`layers.c`, `layer_columns.c`, `map_draw.c`: stage 6), `StageEnter`/`StageLoad` (stage 6), the 30 raster effects |
| Open (needs the disc's bytes, cannot be settled by reading) | the scene bank numbers the VRAM lists name against the banks the scripts' reads fill (`vram_list.c`, `scene.c`): if they differ the graphics read empty; op $81's destination bank (`scene.c`); the display height: `KernelStart` writes $E0 to the display height register after `ex_scrmod`'s 240, the native screen takes the register's value plus one (225 lines) |
