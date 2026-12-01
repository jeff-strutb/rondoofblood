# Stage 1 playable: the routine list (stage 6)

Written 2026-11-30 by the stage 5/6 core session from `src/rondo` and `docs/rondo/native/{overlays,overlay_sectors,
merges,waits}.csv`, with the packaged assets' `stages.csv` and `manifest.csv` (`native/rondo/assets/`, read only);
nothing was built or run. Paths are from the repository root. "Waits" is the routine's `WAITS:` header; how a wait
converts is `FRAME.md`. Owners (master, 2026-11-30): **core** (this session), **n-data** (object system core and stage 1's
kinds), **n-front** (Richter). Merges (decision 7) follow `merges.csv`: one native function for each set of copies.

## 0. What stage 1 is on the disc

`stages.csv`: stage 0 (the game's `zStage` 0, "stage 1") has `scene_first_base` 16, `scene_second` 18, ADPCM base 10, CD
track 7. `StageLoad` (`system/stage_load.c:176`) loads, for the Richter character (zCharacter 0):

| What | Scene | Reads (sector, count: `manifest.csv`) | Holds |
|---|---|---|---|
| Common scene | 5 | 0x59 x 8 | the stage's shared graphics and tables (also loaded by the demo path) |
| The character's code and data | 0 (Richter) / 1 (Maria) | 0x1B9 x 8, 0x1C1 x 2, 0x1C3 x 2, 0x1C5 x 12 ... | the player's code: `richter_*`, `player_*` (sectors 0x1B9 to 0x1E4) |
| Stage graphics | 16 (+ the character) | 0x201 x 8 (Richter), 0x209 x 8 (Maria) | tiles and palettes |
| Stage overlay and data | 18 | 0x231, 0x23D, 0x211, 0x21D, 0x229, 0x249, 0x255, 0x261, 0x265 (reads 0 to 8, 8 to 12 sectors each) | the stage's code (sectors **0x24D to 0x25D**), its map and its object streams |

So the code of stage 1 is the record's files whose sector ranges lie in **0x24D to 0x25D** (the stage overlay, section 2),
plus the shared kernel (sectors 0x43 to 0x4A, already core's) and the player's code (0x1B9 to 0x1E4, section 4).

## 1. The call graph, from Run on the title

| Step | Routine | File:line | Waits | Owner |
|---|---|---|---|---|
| Run on the title (mode 2) sets the next mode | `AttractBegin` etc. (title) | `menu/attract.c`, `title_steps.c` | per header | n-front (landed) |
| Mode 1 (`ModeLogo`) then mode 4 | `ModeLogo`, `SetGameMode` | `system/game_mode.c:351` | no | core (converted) |
| Mode 4: the menu overlay's frame, then the events | `ModeStageLoad` | `game_mode.c:687` | no, but through what it calls | core |
| First stage: common scene, enter | `LoadSceneScript(5)`, `StageEnterNext` | `game_mode.c:569`, `disc_load.c:1064` | yes (drive, blank) | core |
| The stage is started | `StageEnter` | `stage_load.c:75` | yes, through `ResetGameState` and `StageLoad` | core |
| The stage's scenes and sound | `StageLoad`, `AdpcmLoad`, `CdPlay*` | `stage_load.c:176`, `disc_load.c:370,714` | yes (drive) | core (scenes), sound (landed) |
| Mode 5: a stage's frame | `ModeStage` | `game_mode.c:970` | no | core |
| The frame of the stage | `RunStageFrame` | `system/stage_main.c:127` (024E:051) | where a handler waits | core |
| One tick | `StepStageFrame`, `StepScrollAndRunObjects` | `stage_tick.c:394`, `stage_frame.c:27` | no | core |
| The camera and scroll | `StageCameraStep`, `PlayerAndCameraFrame`, `Camera*`, `stage_camera.c` | `stage_flow.c:516`, `object/camera.c:724`, `system/stage_camera.c` | no | core |
| The objects | `RunObjects`, `ObjectLoop` and the dispatch | `object/object_loop.c`, `object_dispatch.c` | no | n-data |
| The player | `StagePlayerFrame`, `StagePlayerObjects` into the player program | `stage_play.c:84,112` | where the frame waits | n-front |
| Stage sub-steps (start, play, death, fade, tally) | `StageStart`, `StageSubStep*` | `stage_flow.c:1191,...` | where InitStage waits | core |
| The boss | the boss's kinds in the stage overlay, `stage_boss_flash.c`, `stage_gauge.c` | `object/stage00_objects_a.c`, `stage_boss_flash.c`, `stage_gauge.c` | no | n-data (kinds), core (gauge, HUD) |
| The clear and the next stage | `ModeStageCleared`, `StageClearedNext`, `StageClearBit`, `SaveProgress`, `SaveScore` | `game_mode.c:1224,1161,1252,753,820` | no | core |
| Mode 8 or the title again, mode 7 (death) | `ModeDead`, `ModeGameOverWait` | `game_mode.c:1342,1486` | no | core |

## 2. The stage overlay (sectors 0x24D to 0x25D): what is in it, and by whom

From `overlays.csv` (files whose sectors lie in that range). A routine count is the file's `@routine` tags; copies
(`...Long`, `B`, `C`: other stage groups' versions) are merged by `merges.csv`.

| File | Routines | Sectors | Holds | Owner |
|---|---:|---|---|---|
| `system/stage_flow.c`, `stage_flow_c.c` | 34 + 19 | 24D to 24E | stage sub-steps, pause, fade, fall, clear | core |
| `system/stage_play.c` | 10 | 24D to 24E | the player's frame calls, demo pad, paused frame | core |
| `system/stage_steps.c` | 9 | 24D to 24E | stock take, wait, walk out, leave by route | core |
| `system/stage_state_start.c`, `stage_main.c`, `stage_frame.c`, `stage_sequence.c`, `stage_mode.c`, `stage_tick.c`, `stage_init.c`, `stage_spawn.c` | 1+1+1+1+2+6+4+4 | 24E | the stage's state start, frame, tick, init and first spawns | core |
| `system/stage_vram_runs.c`, `stage_start.c`, `stage_entry.c`, `stage_scroll.c`, `stage_objects.c`, `stage_lists.c` | 22+23+23+23+23+22 | 24E to 18CE | the per-stage tables (23 stage copies: one native function with a stage's table) | core |
| `system/stage_mask.c`, `stage_blend_steps.c`, `stage_setup.c`, `stage_clear_bits.c`, `stage_vram_mask.c` | 2+4+9+3+2 | 24F | the stage's masks, blends and set-up | core |
| `system/map_draw.c`, `stage_tile_rows.c` | 8 + 3 | 24E to 24F | tile rows and map writes | core |
| `system/stage_script_slots.c`, `list_channels_stages.c` | 5 + 5 | 251 (bank 6C) | the stage's script slots and list channel runner | core |
| `system/stage_camera.c`, `layer_columns.c`, `stage_setup_scroll.c` | 49 + 15 + 2 | 255 to 256 (bank 6F) | the camera, the block columns and rows, scroll set-up | core |
| `system/stock_display.c` | 2 | 519 to 5BF | the stock on screen | core |
| `object/stage_gauge.c`, `stage_boss_flash.c`, `stage_ending.c` | 11 + 2 + 2 | 24E | the gauge, the boss flash, the ending | core (gauge, flash, HUD), n-data (ending) |
| `object/player_stage_start.c` | 23 | 24D | the player at the stage's start | n-front |
| `object/terrain.c`, `hit_test.c`, `hitbox_position.c`, `stage_attack.c` | 44 + 9 + 2 + 5 | 24F | terrain lookup, hit test, hitboxes, the player's attack's hit | n-data |
| `object/stage00_objects_a.c`, `stage_pickups.c` | 7 + 17 | 250 to 25C | the gate and boss dispatchers, the fly-in, pickups | n-data |
| `object/object_loop.c`, `object_dispatch.c`, `hit_handling.c`, `enemies_common_temp.c` | 18+37+3+28 | 259 | the object loop, dispatch, hit handling, common enemies | n-data |
| `object/stage_reveal_c.c`, `stage_unreached_c.c`, `enemies_stage06_temp.c`, `enemies_l8_st11..14.c`, `enemies_l6_tables.c`, `enemies_l8_st24.c`, `enemies_l8_st27.c`, `tile_piece_hit_c.c` | 168+62+82+11+22+31+2+38+8+7+7 | 25A to 25D | enemy and item kinds of the overlay (which are stage 1's is in its object stream, on the disc) | n-data |

Which kinds stage 1 actually spawns is in the stage's object stream (scene 18's reads), not in the record: the first
extraction of `stream` data by n-data decides which of the 168 + 62 + 82 + ... kind routines stage 1 needs; the rest are
stage 2's and later's and are listed, not converted yet.

## 3. Core's routines, by unit of behaviour

| Unit | Routines | Files (record) | Waits |
|---|---|---|---|
| Stage load and entry | `StageEnter`, `StageLoad`, `SaveVramToRam`, `ModeStageLoad`, `StageEnterNext`, `ModeStageLoadContinue`, `ModeStageLoadScreens` | `stage_load.c`, `game_mode.c` | yes: `ResetGameState`, the loads (become explicit states) |
| Stage modes | `ModeStage`, `ModeStageDone`, `ModeStageCleared`, `StageClearedNext`, `StageClearBit`, `ModeDead`, `ModeBackToTitle`, `SaveProgress`, `SaveScore`, `ModeGameOverWait`, `ModeScreen`, `ModeEnding` | `game_mode.c` | no (through what they call) |
| Stage frame | `RunStageFrame`, `StepStageFrame`, `StepScrollAndRunObjects`, `StageScriptByWave`, `EnterStageState`, `InitStage`, `StageStart`, the sub-steps, pause, fade, fall, tally, walk-out | `stage_*.c` | where `InitStage`'s callees wait |
| Layers, maps, scroll, camera | `stage_camera*.c`, `layers.c`, `layer_columns.c`, `map_draw.c`, `vram_update.c` (block routines), `stage_tile_rows.c`, `object/camera.c` | see files | no |
| Raster | effects 3 to 31 (the stage's own effects first; effect 18 is the stage 5 leftover) | `raster.c` | no |
| HUD | `SetHealthBarAddress`, `stock_display.c`, `stage_gauge.c`, `stage_boss_flash.c` | files | no |
| Video | `tile_script.c`, `WriteObjectSprites` (done), the tile block copies | `tile_script.c`, `vram_update.c` | no |

## 4. n-data's and n-front's parts

- **n-data:** the object system core (`object_loop.c`, `object_dispatch.c`, `lifecycle.c`, `motion.c`, `spawn.c`,
  `sensing.c`, `stream.c`, `hit_*.c`, `terrain.c`, `state_countdown.c`, `stage_pickups.c`, the common enemies) and stage 1's
  kinds (`stage00_objects_a.c` and the others of 0x250 to 0x25D that its stream uses), the boss, the items.
  Several of these are in the kernel (sectors 0x45 to 0x47: `ClearObject`, `ApplyVelocity`, `StepObjectFrames` ... `n-front`
  already converted a few as `static` helpers in `menu/object.c`: n-data merges them).
- **n-front:** Richter: `richter_state.c`, `richter_climb.c`, `richter_fall.c`, `richter_hurt.c`, `richter_objects.c`,
  `player_input.c`, `player_terrain.c`, `player_leaves.c`, `player_states.c`, `player_probe_boxes.c`, `player_tile_probe.c`,
  `player_stage_start.c` (sectors 0x1B9 to 0x1E4 and 0x24D). Maria's files (`maria_*.c`) are stage 7's.

## 5. What cannot be settled from the record, and what is not known

- Which of the stage overlay's enemy and item kinds stage 1 uses: the stream is on the disc (n-data's first task).
- The scene bank numbers of scene 18's reads against the banks the lists name (core, `BOOT.md` section 8): settled when
  the first stage-1 load runs.
- The timing of the stage's opening sequence (`StepStageSequence`, its 0x1A counts) and the fades: counted in updates as
  the record counts frames.
- Which stage-1 raster effects: effect numbers come from each area's record (`stage_*` set-up byte 12, per
  `raster.c` header); read when the stage's tables are read.

## 6. Order of core's work

1. The stage start (`StageEnter`, `StageLoad`, `InitStage`, the scene loads) so a stage loads and the screen fills.
2. The stage frame (`RunStageFrame`, the tick, sub-steps) calling `wanted` object and player entries (stand-ins).
3. Camera, scroll, layers and the tile block drawing, so the map scrolls.
4. HUD, the stock, the gauge; raster effects the stage uses.
5. The clear and the exit to stage 2.

## 7. Owners as the master settled them (2026-11-30), replacing sections 1 to 4 where they differ

| Unit | Owner |
|---|---|
| Stage load and entry, the modes, the stage overlay's sub-modes (start, play, death, fall, forced walk, fade, tally, clear), the pause screen (`stage_sequence.c`), `SpawnStageObject` and the stage's spawn rows (`stage_setup.c`), the layers: blocks, columns, rows, scroll steps (`layers.c`), raster effects, the integration | **core** |
| The camera and the player's movement: `object/camera.c` (`PlayerAndCameraFrame`, `CameraMode*`, `MovePlayer*`, `PlayerWall*`, `StageCameraStep`, `StagePlayerToCentre`), with Richter | **n-front** |
| The stage tick `StepStageFrame` (`stage_tick.c`), the HUD (`SetHealthBarAddress`, the stock and score blends, `stock_display.c`, `stage_gauge.c`, `stage_boss_flash.c`) and its `map_draw.c` helpers (`AndVramData`, `OrVramData`, `SetVramAddresses`...), the demo pad (`StageDemoPad*`) | **n-sound** |
| The object system and stage 1's kinds, the boss, the items; `StepStageEnding` (`stage_ending.c`) goes to core with the stage frame | **n-object** (the object core) |

Names between them (all `WaitRun f(void)` unless said): n-front defines `player_frame`, `player_objects`, `player_move`,
`player_camera_frame`, `stage_camera_step`, `stage_player_to_centre`, `void player_stage_start(void)`; n-sound defines
`stage_tick`, `void stage_demo_pad_step(void)`; n-object defines `objects_run`, `objects_hit_tests`, `object_clear_enemies`,
`object_stream_full_walk`, `object_stream_scroll_step`, `objects_stage_bind`; core defines the layers (`system/layers.h`),
`stage_at`, the sub-steps, `object_spawn_stage_row` and `stage_ending_step`, which the object core calls or is called by.
