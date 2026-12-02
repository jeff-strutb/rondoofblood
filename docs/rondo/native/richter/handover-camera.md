# Richter conversion: camera (hand-over)

Branch `worktree-agent-afc54b24936a48448`, commit `0c27d5a9`, worktree `.claude/worktrees/agent-afc54b24936a48448`.
Nothing built or run. The branch's base has no `native/` tree: the files include `player/player_internal.h` (richter(), PAD_FORCE_FRAMES,
PAD_FORCED, STATE_AIR, STATE_CROUCH, PAD_RIGHT_BIT), `system/state.h`, `system/wait.h` from branch claude/vigorous-franklin-ce1ada, and
`system/layers.h`, `data/system_tables.h` (kernel_bytes) from claude/fervent-golick-acf71f. They were read from those branches.

## (1) Converted: record routine -> native

All in `native/rondo/src/player/` unless noted. Every function has its `@routine` tags, WHAT IT DOES and WAITS (all "no": the three exports return WAIT_DONE).

| record (camera.c unless noted) | native |
|---|---|
| PlayerAndCameraFrame 0047:608, VecPlayerAndCameraFrame 0043:0D8 | `player_camera_frame` (player_camera.c) |
| CameraModeDispatch 0047:681 | `camera_mode_run` (static), table reader `camera_mode_kind` |
| CameraModeFollow 0047:78E | `camera_mode_follow` (stage 1: mode $0F is Follow) |
| CameraModeVertical 0048:20F | `camera_mode_vertical` (camera modes 1 and $18) |
| CameraModeLeftWall 0047:722, CheckPlayerAtLevelEnd 0047:701 | `camera_mode_left_wall`, `check_player_at_level_end` (camera mode 4) |
| CameraModeCarried 0047:6C5 | `camera_mode_carried` (camera mode $17) |
| MovePlayerRight 0048:017 (+ NextPastMiddle 0048:0B8, PlayerXPastMiddle 0048:0C9, NextPastMiddleAmount 0048:0DC, CompareScrollWithRightLimit 0048:0EA, PlayerXFromNext 0048:00C) | `player_move_right` + static `move_forward` (player_camera_move.c) |
| MovePlayerDown 0048:298 (+ PlayerYFromNextWord 0048:288, PlayerYPastMiddle 0048:33D, CompareScrollWithBottomLimit 0048:350) | `player_move_down`, same `move_forward` |
| MovePlayerLeft 0048:15A (+ PlayerXFromNextAlt 0048:14F) | `player_move_left` + static `move_backward` |
| MovePlayerUp 0048:370 (+ PlayerYFromNext 0048:365) | `player_move_up`, same `move_backward` |
| MovePlayerRightOrWall 0048:003 / MovePlayerLeftOrWall 0048:146 | `player_move_right_or_wall` / `player_move_left_or_wall` |
| PlayerWallRight 0047:7BB / PlayerWallLeft 0048:0F5 | `player_wall_right` / `player_wall_left` (true = a wall stops him) |
| PlayerXOnScreen 0048:249 | `player_x_on_screen`, `player_x_way` (the speed-or-push choice the modes share) |
| MovePlayerY 0047:5B3, MovePlayerYIfMoving 0047:5F4, MovePlayerYIfMovingGoTo 0048:239 | `player_move_y` (static), `player_move_y_if_moving` |
| PlayerNextX 0047:6EF | `player_next_x` |
| PlayerAtRightEdge 0048:0AF, PlayerStopAtRightEdge 0048:23C | `player_at_right_edge` |
| PlayerAtLeftEdge 0048:206, PlayerStopAtLeftEdge 0048:245 | `player_at_left_edge` |
| PlayerAtTop 0048:35B | `player_at_top` (static) |
| StopPlayerX 0047:598 | `player_stop_x` |
| StageCameraStep 024D:0BF (copies 026D:0A8, 12CD:0BF) = CameraStep 0255:08D, StageCameraModeDispatch 0255:0DB | `stage_camera_step`, `stage_camera_mode` (player_stage_camera.c) |
| CameraMode0F 0255:3C5, CameraMode0D 0255:3EB, CameraMode11 0255:38D | `camera_mode_parallax_fixed` (stage 1), `camera_mode_level_y`, `camera_mode_parallax` |
| CameraParallaxAdvance 0255:685, CameraParallaxSteps 0255:644, ScrollStepXHalf 0255:132 / HalfOf0 :131 / HalfOf0To1 :12F | `camera_parallax_advance`, `camera_parallax_steps`, `scroll_step_x_half` |
| StagePlayerToCentre 024D:72C (copy 026D:6F6) (record in system/stage_play.c) | `stage_player_to_centre` (player_centre.c) |
| data: the kernel's CameraModeHandlers (30 words) and WallLeftPush (8 bytes) | `data/player_camera_tables.{c,h}`: `camera_mode_kind`, `wall_left_push` |

camera.c has 41 `@routine` tags: 36 are converted (many folded into one native function, as above); 5 are not (section 2). The stage camera adds 2 exports and
10 routines of stage_camera.c (0255).

## (2) Not converted

* PlayerDistanceSum 0047:557, SoundIfOnFirstScreen 0047:589: they sit in camera.c but are enemy/object utilities (callers: enemies_*, hit_*, calls_b*); their meaning
  (the sum "is not known yet") and the sound call belong to the object area. Not mine to guess.
* MovePlayerX 0047:59F, ScrollStepXFromPlayer 0047:5E7, NextFractionSet 0048:0C2: no caller anywhere in src/ or asm/ (the first two are not even reached through a
  vector; the third says so in its header). Dead.
* The stage overlay's camera modes other than $0D, $0F, $11 (record system/stage_camera.c, 0255: modes 00-0C, $0E, $10, $12-$1D and their helpers ColumnDue, DrawBlock calls,
  CameraWaterWave, ScrollY* ...): stage 1 does not use them (the lead named $0F). `stage_camera_mode_other(mode)` is declared wanted for them.
  The 10C5 and 12D5 programs' CameraStep copies (stage_camera_copies.c) have their own module and mode table: not converted.
* Maria's twin of the wall/floor entry (PlayerWall dispatch by character): the terrain worker's `player_wall` decides which character; camera.c has no Maria code of its own.

## (3) API

Exported (`player_camera.h`): `WaitRun player_camera_frame(void)`, `WaitRun stage_camera_step(void)`, `WaitRun stage_player_to_centre(void)`; and one extra,
`void player_stop_x(void)` (StopPlayerX, which the state/air/hurt areas call in many places: keep it or move it into player_internal.h, the integrator's call).

Wanted (declared `/* wanted */` in `player_camera.h`):
* terrain: `typedef struct PlayerWallProbe { bool wall; bool answer; uint8_t depth; } PlayerWallProbe; PlayerWallProbe player_wall(unsigned side)`; side 0 right, 1 left
  (RichterWall). `wall` = the Z flag callers branch on: a wall is there. `answer` = the A value returned is not zero: true at a wall AND true when `g.may_leave_top == 1`
  (then `wall` is false: the record's wall_probe returns "barred" with A 1 but Z set). PlayerWallRight/Left test `wall` for the first question and `answer` for the second
  (the push back out of the wall: a second wall on the other side leaves him where he was). `depth` = zTemp00, read only when `wall`; it indexes WallLeftPush (0 to 7).
* terrain: `bool player_floor(void)`: RichterFloor; true when A is not zero (landed or off the top = the record's floor_answer != 0). The camera tests it only in CameraModeVertical;
  everywhere else it is called for its effect.
* terrain: `void player_read_columns(void)` (RichterReadColumns, "PlayerMoved"): called last in player_camera_frame, nothing tested.
* objects: `void player_objects(void)` (RichterObjects, vector $A009): called by the walk to the centre (StagePlayerObjects).
* core layers: `scroll_x_advance(entry)` exists in system/layers.h and is included. Not there and wanted: `void scroll_speeds_clear(void)` (ClearScrollSpeeds 0255:067,
  record layers.c: g.speed_x[0..7] and g.speed_y[0..7] zero), `void scroll_speeds_from_bands(void)` (ScrollSpeedsFromBands 0255:073: g.speed_x[e] = g.scroll_x_lo[e] - g.band_bgx_lo[e],
  g.speed_y[e] = g.scroll_y_lo[e] - g.band_bgy_lo[e], bytes, all 8 entries), `void scroll_y_from_level_word(void)` (0255:122: g.scroll_y_lo[0] / g.scroll_y_hi[0] = low / high of
  g.level_y_word).
* stage camera area: `void stage_camera_mode_other(unsigned mode)` (see section 2).
* `data/player_camera_tables.c` calls `kernel_bytes(address, out, max)` from `data/system_tables.h` (core, fervent branch) for both tables; all addresses are in that file only.

## (4) Fields and tables

No new fields: everything the camera uses is in state.h (g.scroll_*, step_*, x_hi_screen, y_hi_screen, speed_x/y, scroll_x_max/y_max (logical value, high byte = screen: native/checks says "be"),
scroll_x_min_hi, scroll_y_min_hi, camera_mode, scroll_y_offset, level_y_word, player_push, player_field_ca, player_push_depth, push_x, push_y, anchor_object, may_leave_top, start_pose,
stage_flags_8e (zField8E), objects[].x_lo/x_frac/y_hi/y_lo/y_frac/vx/vy/state/substate, work_e/work_f through PAD_FORCE_FRAMES/PAD_FORCED).
Tables: the two kernel tables above, read in `data/player_camera_tables.c`. I read their bytes from assets/data/boot_resident_a.bin (kernel $4000 up):
CameraModeHandlers at $6689 = modes 0..29: Follow $678E except mode 1 and 24 Vertical $6A0F, mode 4 LeftWall $6722, mode 23 Carried $66C5. WallLeftPush at $693E (8 bytes by gap to the next routine) = 7,6,5,4,3,2,1,0.
The stage overlay's mode table at $A0E6 is NOT read: I took modes $0D/$0F/$11 to run the routines named CameraMode0D/0F/11 ("named by their number in the table", stage_camera.c header). I did not
confirm that table's bytes against the disc.

## (5) Harness-runnable (pure memory, no terrain call)

* `player_move_right/left/down/up` need `player_wall/floor`: the cases use stubs, or call `move_forward/move_backward` through player_move_* with speed set and
  walls off. Inputs: object 0 x_lo/x_frac, vx_hi/vx_lo, scroll_x_frac/lo[0], x_hi_screen[0], scroll_x_min_hi, scroll_x_max, step_x[0]. Cases: before the middle (x $60, speed $0100: x moves, step 0);
  past the middle ($90: step = speed, x unchanged); crossing the middle ($7F.80 + $0100: x $80.00, step = excess); at the limit; into the limit (scroll takes the remainder to the limit, player the rest);
  left at the edge ($10); left with the scroll at its start (x moves); left with the scroll away from its start. Same for Y with y_hi.
* `stage_camera_step` with mode $0F: g.step_x_lo/hi[0] set, check the scroll of entries 0-6 (needs scroll_x_advance) and step_x_lo[2] = $40, step_x_hi[3..6] = 1, 4, 8, $0A; and modes 4, 5, 7, 9, $0D, ...:
  y += -speed_y[0] with sign.
* `camera_parallax_steps` (mode $11): step[1] = step[0]/2 (arith), step[4] = step[1] + $40, etc.
* `stage_player_to_centre`: x_lo $60 state 0 substate 0: +4 a frame, step_x_hi[0] = $FC, ends at x $7E..$85 after the step (mask).
* `player_camera_frame` with push bits: needs player_read_columns stub; the push is added to the speed and put back, the seven push bytes cleared.

## (6) Unclear in the record / quirks kept as the record has them

* Y going back to the scroll's start (`MovePlayerUp`, step "BOTH") adds the STEP to the player's Y; X (`MovePlayerLeft`) adds the overshoot (zTemp02/03). Verified in the asm (camera.s MovePlayerUp_at5 / MovePlayerLeft_at7). Kept (`Axis.back_adds_step`); it may be a bug of the original, I did not change it.
* `MovePlayerDown`'s "both" and "step" paths leave y_hi alone; only the player path writes it (the carried screen).
* PlayerXOnScreen clamps `< $10` to the left edge, MovePlayerLeft clamps `<= $10` (kept).
* `player_wall` barred case (above): the first question sees "no wall", the second sees "a wall". Needs the terrain worker to carry both.
* `g.scroll_x_max` / `scroll_y_max`: I use the logical word (high = screen number, low = limit's low byte), as the layout comment and checks (`be`) say.
* The camera mode number >= 30 is not in the table: `camera_mode_kind` returns UNKNOWN and the frame moves nothing (the record read whatever bytes followed the table). Bit 7 of the mode is ignored by the kernel dispatch (the doubled mode loses it); the stage dispatch instead does nothing for mode >= $80.
* The level-end forced pad (CheckPlayerAtLevelEnd, mode 4 only): work_e = $FF, work_f = $20, which the survey names PAD_FORCE_FRAMES / PAD_FORCED; the record calls $20 "LEVEL_END_TIMER".
* ScrollSpeedsFromBands in the record subtracts with carry set (a plain subtract); the wanted description says so.
