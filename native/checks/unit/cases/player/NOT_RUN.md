# Richter's routines the unit harness does not run (n-front)

Only the pad routines above are units (cases/player/player.cases). The rest of Richter is checked by reading against the record and by
playing stage 1 (n-verify's headless and Linux runs). What each reaches outside, so that a later unit can be written:

| Routine (record) | Native | What it needs beyond plain memory |
|---|---|---|
| `RichterAnimationTick`, `RichterSetAnimation`, `RichterAnimationRunning/Wait`, `RichterAnimationPoint` | `player_animation_*` | the overlay's animation lists (`AnimationLists` at $BC1B, bytes of the 8-sector player overlay): the record reads them through resident sectors 01B9-01C0 (two banks, which the residency spec cannot place together), the native side through `data/player_tables` (scene 0's first read from the disc) |
| `RichterCheckTurnWindow`, `RichterCheckItemHearts`, the item routines | `player_check_turn_window`, `player_check_item_hearts`, `player_items.c` | the same overlay's tables (turn states, item costs, crash lists), `StartListChannelKind2`, `StartScriptSlotKind1` (plain memory) |
| `RichterFrame`, the state handlers, hurt, climb, fall, objects | `player_frame`, `player_*` | the animation lists and speed tables, the stage's map (`stage_tile_read`: n-object), sound commands, `ClearObject` and the object core; most are plain memory once the overlay and the map are resident in the harness |
| `RichterWall`, `RichterFloor`, `RichterReadColumns`, `ProbeBoxes*` | `player_wall`, `player_floor`, `player_read_columns`, `terrain_probe_boxes` | the stage overlay's probe table and the map: the harness has no stage resident |
| `PlayerAndCameraFrame`, the camera modes | `player_camera_*` | the stage overlay's and the camera overlay's tables, the layers' drawing (video memory) |
| `ResetStageVariables*` | `player_stage_start_reset` | the demo reader (`demo_pad_start`: the demo's banks) |
