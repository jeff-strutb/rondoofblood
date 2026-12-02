# Hand-over: Richter conversion, area "state" (richter_state.c)

Files (worktree `agent-a89b267895cd21fdd`, branch `worktree-agent-a89b267895cd21fdd`), all in `native/rondo/src/player/`:
`player_state.h`, `player_state.c` (frame, hit gate, invincibility, dying), `player_start.c` (start, leap, clear others, move and push),
`player_stand.c` (stand, walk, crouch states, attacks), `player_moves.c` (changes of state, speeds, climb start, crash end).
Caveat: this worktree's branch predates the native tree (no `native/` here), so the files were written against the headers of
`claude/vigorous-franklin-ce1ada` (`player_internal.h`, `player.h`, `data/player_tables.h`, `system/state.h`, `system/channels.h`,
`audio/audio.h`). Nothing was built. The includes resolve only after merging with that branch.

## 1. Converted (record routine -> native function, file)
player_state.c: RichterFrame -> `player_frame`; RichterHitWhilePushed -> static `hit_while_pushed`; RichterSpikeBelow -> static
`spike_below`; RichterStateFrame -> static `state_frame` (+ the state dispatch `run_state_handler`, replacing the table
PlayerStateHandlers); RichterOutOfHealth -> static `out_of_health`; RichterHitReact -> static `hit_react`; RichterStartHitScript ->
`player_start_hit_script`; RichterAnimationSound -> `player_animation_sound`; RichterDyingStep -> static `dying_step`; RichterDie ->
static `die`; RichterDeathSound -> static `death_sound`; RichterInvincibleTick -> static `invincible_tick`.
player_start.c: RichterStart/StartNew/StartHealth/StartClear/StartStand -> `player_start` (one body, the four runs-on as conditions);
RichterClearWork -> static `clear_work`; RichterClearKeepPlace -> static `clear_keep_place`; RichterLeapClearingOthers ->
`player_leap_clearing_others`; RichterClearOthersKeepWhip -> `player_clear_others_keep_whip`; RichterApplyMoveAndPush (+ GoTo at 01B9:027)
-> `player_apply_move_and_push`.
player_stand.c: RichterStateStand (+ RichterStepIndex) -> `player_state_stand`; RichterStandStep0/1/2 -> static `stand_step_still/_attack/_crash`;
RichterStandStep2Timer -> `player_stand_step2_timer`; RichterStateWalk -> `player_state_walk`; RichterStateCrouch -> `player_state_crouch`;
RichterCrouchStep0/1/3/4 -> static `crouch_step_down/_attack/_end/_rise`; RichterCrouchAttack -> `player_crouch_attack`; RichterAttack ->
`player_attack`; RichterAttackWithAnimation -> `player_attack_with_animation`; RichterStartWalk -> `player_start_walk`;
RichterTurnOnPress -> `player_turn_on_press`; RichterClearWhip -> `player_clear_whip`.
player_moves.c: RichterStand -> `player_stand`; RichterCrouch -> `player_crouch`; RichterToFall -> `player_to_fall`; RichterToAir ->
`player_to_air`; RichterKnockBack -> `player_knock_back`; RichterJumpSpeed/LiftThree -> `player_jump_speed`/`player_lift_three`;
RichterSpeedWalk/Jump/Backstep -> `player_speed_walk/_jump/_backstep`; RichterStopMoving/StopX/PadOverridesOff -> `player_stop_moving/
_stop_x/_pad_overrides_off`; RichterToHurtAir -> `player_to_hurt_air`; RichterReactFillD/FillB/E/10/11/12/13 -> static
`hurt_air_reaction` (+ `react_fill_slots`); RichterItemCrashFive -> `player_item_crash_five`; RichterLedgeHurtA/B ->
`player_ledge_hurt_a/_b`; RichterNudgeA/B/NudgeBJump -> `player_nudge_a/_b/_nudge_b_jump`; RichterUpWhipLeft/Right ->
`player_up_whip_left/_right`; RichterClimbStart -> `player_climb_start`; RichterEndItemCrash -> `player_end_item_crash`;
RichterCrashFrame -> `player_crash_frame`; RichterMoveStopped -> `player_move_stopped`; RichterFallGravity -> `player_fall_gravity`;
RichterOnMarkedFloor -> `player_on_marked_floor`.
Count: 76 of the 90 non-Maria routines of the file are converted (several merged: Start x5 -> 1, Reacts x7 -> 1).

## 2. Not converted
- The 13 vector stubs 01B9:000..024 (RichterVec*): one jump each; a native call is a C call. The entries the stage needs are
  `player_frame` (player.h), `player_start`, `player_leap_clearing_others`, `player_clear_others_keep_whip`, `player_animation_sound`,
  `player_apply_move_and_push` (here); the others belong to their areas (objects, terrain, input).
- RichterOrphanClearWhipAir (01B9:351): the record says nothing calls it.
- All `Maria*` routines and the Maria vector stubs (stage 7). `RichterStepIndex` is only a switch on `SUBSTATE` now.
- The `Exit`/`abi_*`/`*_exit_shim` ceremony, the flag results (nothing branches on flags beyond what is returned as bool).

## 3. API
Exported (declared in `player_state.h`): see the header; each carries its `@routine` tag. Calls the others use: `player_stand`, `player_to_fall`,
`player_to_air`, `player_knock_back`, `player_to_hurt_air`, `player_item_crash_five`, `player_ledge_hurt_a/_b`, `player_up_whip_left/_right`,
`player_attack_with_animation(uint8_t)`, `player_end_item_crash`, `player_crash_frame` (returns the frame), `player_move_stopped(uint8_t)`
(returns his facing), `player_fall_gravity`, `player_on_marked_floor` (bool), `player_stand_step2_timer`, `player_start_hit_script`,
`player_stop_moving/_x`, `player_pad_overrides_off`, `player_jump_speed`, `player_lift_three`, `player_speed_*`, `player_set_state` (inline).
WANTED from others (declared under `/* wanted */` in `player_state.h`, same names as the record in snake_case):
- air/climb/hurt areas: `player_state_air`, `player_state_fall`, `player_state_land_crouch`, `player_state_climb_low`, `player_state_climb_high`,
  `player_state_hurt` (all void; called by the frame's dispatch), `player_fall_attacking` (RichterFallAttacking, void),
  `bool player_try_item_crash(void)` (true when the crash started), `bool player_use_item(void)` (true on a use press: an attack starts,
  with g.attack_kind 0 for the whip). The record's `RichterUseItem` C flag is set for every press, also when not held or too few
  hearts (then the whip): a bool of "press" is what the stand/walk/crouch test.
- terrain area: `player_read_columns`, `bool player_has_no_footing`, `bool player_floor_check` (true = floor found), `player_land_on_floor`,
  `bool player_jump_pressed`, `bool player_up_held`, `bool player_ledge_check(PlayerLedge *)` (struct defined in my header: `high`,
  `column`, `x` = for the low ledge the pixel across its tile that the blocked column's read leaves in zTemp00), `bool player_ladder_check`,
  `uint8_t player_column_offset(unsigned column)` (by his facing), `uint8_t player_read_below(uint8_t x, uint8_t row, bool past)` and
  `uint8_t player_read_above(uint8_t x, uint8_t row, bool on_the_map)` (the attribute; 0 when past / not on the map: the record's carry
  conventions are opposite for the two, kept), `player_lift_by_column(uint8_t)`.
- objects (n-object): `object_clear(unsigned slot)`.
- system: `fade_and_stop_sound(void)` (FadeAndStopSound 0045:587: CD fade out unless the stage's track goes on, then sound stop;
  BOOT.md maps it to `sound_fade_music` + `sound_stop_all`, but the keep-track test of zField8E is not in audio.h).

## 4. Fields/tables needed
No new field: every field is in state.h (`stage_start`, `raft_rider`, `kept_raster_stage`, `stage_hit_report`, `jump_start_y`, `push_x/y`, ...).
`clear_work` zeroes, by name, the fields of the original's two blocks ($3BC0-$3BFF and $20C0-$20D8); unnamed bytes in them
($3BC0-$3BC2, $3BE5-$3BE7, $3BEC-$3BEE spare, $3BF3... , $20C3, $20C5, $20C7, $20C8, $20D4, $20D6-$20D8) have no field: the integrator should
say if any of them are used by someone. No table beyond `data/player_tables.h`: the dispatch tables (PlayerStateHandlers,
PlayerStandHandlers, RichterCrouchHandlers, PlayerStartHandlers, HitReactionHandlers) are switches.

## 5. Harness-runnable (pure memory)
`player_lift_three` (y_lo/y_hi), `player_fall_gravity` (vy), `player_crash_frame` (state, attack_kind), `player_end_item_crash` (state),
`player_move_stopped`, `player_on_marked_floor` (y_lo, column_hit[0], pad_held), `player_speed_*` (facing), `player_stop_*`, `player_nudge_*`,
`player_stand/_crouch/_to_fall/_to_air/_knock_back/_to_hurt_air/_item_crash_five/_ledge_hurt_*` (need the animation and `player_table*`; sound),
`player_turn_on_press` (facing, pad_pressed), `player_attack_with_animation` (attack_kind, slots 5/8/11, item), `player_clear_others_keep_whip`,
`player_apply_move_and_push` (with a stub `player_read_columns`/`player_lift_by_column`: column_hit, player_push, player_field_ca), `player_start`
(stage_start 0..3), and the frame's gate through `player_frame` with `g.dying`, y, `hit_taken`, `health`, `held`, `invincible_timer` staged and
the terrain/state handlers stubbed.

## 6. Unclear in the record
- Dying timer: the loop that ends the dying returns with an object still live and leaves the timer at 0, which wraps to $FF next frame
  (256 more frames). Kept exactly (`dying_step`).
- Invincibility: the original asks for the second sound (timer $10) of what the first sound call leaves in A (a bank number), not of the
  timer; I take that as never $10, so the second sound plays only on its own timer value. Not settled from the record (the bank value).
- `hit_while_pushed` sets the state to stand without clearing the step (as the record does).
- `ClearWork` also clears `raft_rider` ($20D5): in the original's block, a stage-9 field.
- `RichterStandStep0`/walk/crouch: the record passes X and Y registers on to the sounds only; dropped.
- Pad naming: the record's PAD_JUMP 2 / PAD_ATTACK 1 are `PAD_ATTACK_BIT`/`PAD_JUMP_BIT` of player_internal.h (button II / I); the look frame
  test uses bit 4 and the crouch bit 6; per system/pad.h (hardware) bit 4 is up and bit 6 down. Left as the code reads them.
- `player_start` for `stage_start` of 3 or more runs only the clear (as the record's C does; the original's table sends it elsewhere).
