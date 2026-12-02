# Richter hand-over: area hurt

Files (all in `native/rondo/src/`, branch `worktree-agent-ac790354653deb9f4`, uncompiled, nothing run):
`player/player_hurt.c`, `player/player_leaves.c`, `player/player_stage_start.c`, header `player/player_hurt.h`, tables
`data/player_hurt_tables.{c,h}` (my own; `player_tables.*` untouched).
Note: this worktree did not hold the `native/` tree (it branches from an older commit), so the exemplar and `object.h` were read from
`vigorous-franklin-ce1ada` (player/, data/player_tables.*, system/state.h) and `laughing-raman-3b963c` (object/object.h). The files include
`player/player_internal.h`, `data/player_tables.h`, `object/object.h`, `audio/audio.h` as those trees have them.

## (1) Converted: record routine -> native function

player_hurt.c (29 of 29 routines of richter_hurt.c):
- RichterStateHurt -> `player_state_hurt` (exported)
- RichterReplaceSlotsOneTwo -> `player_replace_slots_one_two` (exported; richter_fall.c calls it)
- RichterKnockSpeedX -> `player_knock_speed_x(side)` (exported; richter_fall.c calls it)
- RichterClearSlotKindFour, RichterHurtLandSound, RichterKnockSpeedXFromHit, RichterHurtToCrouch, RichterHitEffects,
  RichterHitSoundAndEffects, RichterHurtResume, RichterHurtKnockUp, RichterHurtDown, RichterHurtFromStand, RichterHurtFromCrouch,
  RichterHurtInAir, RichterHurtClimbKindFive, RichterHurtWhileClimbing, RichterHurtKindThree, RichterHurtKindFour,
  RichterHurtStart, RichterHurtThrown, RichterHurtThrownLanded, RichterHurtSlide, RichterHurtSlideStart, RichterHurtHoldFrame,
  RichterHurtDownStep, RichterHurtLandOnMarked, RichterHurtLandOnMarkedFeet, RichterHurtKnocked -> static functions of the same
  names in snake_case (`hurt_start`, `hurt_knocked`, ...), each with its `@routine` tag.

player_leaves.c (11 of 36 routines of player_leaves.c, the ones that are Richter's overlay code):
- RichterReadAtOffset -> `player_read_at_offset(offset)` returns the tile answer
- RichterTurnOnPad -> `player_turn_on_pad`; CountDownThenStand -> `player_count_down_then_stand`
- RichterStateDoubled -> `player_state_doubled`; RichterFlagsAgainstFour -> `player_flags_against_four` (bool: step == 4)
- SetVelocityYFromTable / SetVelocityXFromTable -> `set_velocity_y_from_table(slot, entry)` / `set_velocity_x_from_table`
- NegateVelocityXIfFacingLeft -> `negate_velocity_x_if_facing_left`; ClearObjectIfOffRange -> `clear_object_if_off_range`
- ClearObjectInYAndCopyPlace -> `clear_object_in_y_and_copy_place(source, target)`; MoveObjectUpBySigned -> `move_object_up_by_signed(slot, int8_t up)`
These last six and the two below are the object helpers Richter's objects (richter_objects.c, worker "objects") call; I put them
in my header under the record names.

player_states.c (2 of 6): ObjectTouchesPlayerBox -> `object_touches_player_box` (true = touching; the original answered 0 for in);
NudgeAngleByVelocityAndScroll -> `nudge_angle_by_velocity_and_scroll` (its three small tables are the sign extension of the step; checked
against the disc: $40/$C0, $00/$FF, $00/$FF).

player_stage_start.c (23 of 23): all `ResetStageVariables*` -> ONE `player_stage_start_reset(program)`; all 23 tags are on it. The pointer of each
copy is read through `player_stage_demo_record(program)` in `data/player_hurt_tables.c` (23 addresses, the values of the copies' immediates,
checked against the survey's list). `program` is the position in the tag order (024D = 0, 050D = 1, ... 18CD = 22); the integrator maps a stage
to its program (the record picks by which overlay is loaded).

Totals: 65 of 94 routines converted (29 + 11 + 2 + 23). The other 29 (25 in player_leaves.c, 4 in player_states.c) are the stage's or Maria's or the bank maps, listed next.

## (2) Not converted, and why

Not Richter's, owner stage (the stage overlay's own code that was parked in these files; all `@run 6B/70`):
- player_leaves.c: EmptyHandler823B, EmptyHandler9CFC (empty tile/object handlers); TileNudgeAt9C82, TileLift7At9C87 .. TileLift1At9CC3 (8),
  TileHalfStepAAt9A93, TileHalfStepBAt9AA7 (tile handlers, owner: stage terrain / n-object's stage tile table); StepStageTable9C20 (stage field 82/83);
  LoadRecordThenRecordEvent, LoadRecordThenFrameByKind (stage object starts, owner: n-object `object_load_record` and the stage's kinds);
  StoreHitFromTable, ReportHitToStage, ReportHitUnlessTwo, HitKindFromBit1, HitKindFromBit7 (a stage's hit handlers, owner: n-object `object/stage_hits.c`).
- player_states.c: WaitForField85Two, StepFlashTimer, NextStateByKindBits, StepFlashTimerDown (the stage's screen-flash object, owner: stage).
- MapOverlayBank7, MapOverlayBanks5And6 (024D, bank mapping of the overlay): no native meaning (MPR banks), dropped, nothing calls them natively.
- MariaStateDoubled, MariaSetVelocityYFromTable, MariaSetVelocityXFromTable: Maria's twins, stage 7.

## (3) API exported (player/player_hurt.h)
```
void player_state_hurt(void);                 void player_replace_slots_one_two(void);   void player_knock_speed_x(unsigned side);
uint8_t player_read_at_offset(unsigned);      void player_turn_on_pad(void);             void player_count_down_then_stand(void);
uint8_t player_state_doubled(void);           bool player_flags_against_four(void);
void set_velocity_y_from_table(unsigned slot, unsigned entry);  void set_velocity_x_from_table(unsigned slot, unsigned entry);
void negate_velocity_x_if_facing_left(unsigned slot);           void clear_object_if_off_range(unsigned slot);
void clear_object_in_y_and_copy_place(unsigned source, unsigned target);   void move_object_up_by_signed(unsigned slot, int8_t up);
bool object_touches_player_box(unsigned slot);                  void nudge_angle_by_velocity_and_scroll(unsigned slot);
void player_stage_start_reset(unsigned program);
```
API WANTED (declared under "wanted" in player_hurt.h; the owner's header should replace them):
- state: `player_stop_moving()`, `player_pad_overrides_off()`, `player_lift_three()`, `player_nudge_a()`, `player_nudge_b()`, `player_end_item_crash()`,
  `player_fall_gravity()`, `player_stand()`, `player_to_fall()`, `player_start_hit_script(uint8_t script)` (script_slot_start(7, 1, script)),
  `bool player_on_marked_floor()` (true = marked: how MARKED or MARKED_DOWN)
- air: `bool player_on_marked_under_feet()`, `player_land_on_column(unsigned column)`, `player_land_on_marked()`, `player_land_on_marked_feet()`,
  `player_debris_on_marked_columns()`
- terrain: `player_read_columns()`, `int player_floor_check()` (column with a floor, 0 when only a push carries him, -1 none),
  `uint8_t player_solid_under_column(column)` (1 solid, 0 not or bit 7), `player_land_on_floor()` (lifts him out of a floor under him, nothing
  without), `uint8_t player_read_on_screen(uint8_t x, uint8_t row, bool carry)` (the tile answer; RichterReadOnScreen)
- others used as they are: `object_clear`, `object_negate_velocity_x` (object/object.h), `sound_play` (audio/audio.h), `player_animation_*`,
  `player_animation_wait` (player_internal.h), `player_table8/16` (data/player_tables.h).
Callers that other areas should switch to my names: richter_fall.c uses RichterReplaceSlotsOneTwo and RichterKnockSpeedX; richter_climb.c uses
RichterReadAtOffset, RichterTurnOnPad, CountDownThenStand; richter_objects.c uses all the object helpers above; the state machine's dispatch
for state 9 calls `player_state_hurt`.

## (4) Fields and tables to add
- State: `uint16_t demo_record_pointer` ($207E, 2 bytes, low byte first; zScriptPtr, "the pointer the demo's record is read through"). I write it in
  player_stage_start_reset; the demo reader (StageDemoPadPlay/Record, stage area) reads it. Not in state.h today: the integrator adds it (and its
  row in native/checks/state_fields.csv).
- `g.held`, `g.held_count`, `g.slow_timer_lo/hi`, `g.jump_kind`, `g.attack_kind`, `g.may_leave_top`, `g.column_row`, `g.random`, `g.game_running`,
  `g.wave_counter`, `g.frame_tick`, `g.demo_pad_*`, `g.speed_x` already exist.
- Tables: none added to player_tables.*. My own `data/player_hurt_tables.{c,h}` reads the overlay image through `player_overlay_image(&base)`:
  `player_hurt_reaction(state)` (RichterHurtByState $B2C1, 13 words -> enum), `player_hurt_step_kind(step)` (RichterHurtSteps $B22D, 12 words ->
  enum), `player_stage_demo_record(program)` (23 constants). I checked these two dispatch tables and the other tables I read (ClimbStepsHurtAsStanding,
  HurtFromAirStates, throw/land/knock speeds, resume frames, climb back states) against the disc image. Verified contents:
  steps 0 start, 1 slide-start, 2/4/5 knocked, 3 resume, 6 down, 7/9 thrown, 8/10 thrown-landed, 11 slide; by state 0-1 stand, 2 crouch, 3-4 air,
  5-8 climbing, 9 air, 10 crouch, 11-12 air.
- The tables read from player_tables.h: PT_KNOCK_SPEEDS_X, PT_THROW_SPEEDS_X, PT_THROWN_LAND_SPEEDS_X, PT_HURT_FROM_AIR_STATES,
  PT_CLIMB_STEPS_HURT_AS_STANDING, PT_HURT_RESUME_FRAMES, PT_PROBE_OFFSETS, PT_CLIMB_BACK_STATES, PT_OBJECT_SPEEDS_Y/X (all exist).

## (5) Pure-memory routines a unit harness could run
(inputs to stage in `g`; none touches the terrain except where said)
- `player_knock_speed_x(side)`: side 0/1 -> vx FF00 / 0100.
- `player_replace_slots_one_two`: slot kinds in 1, 2 (1 or 2 kept, others become 4) with object_clear.
- `player_hurt_resume`'s logic through `player_state_hurt` with substate 3: STATE_BEFORE_HIT 5..8, HIT_FRAMES 1 and >1.
- `player_state_hurt` step 0 with kind 3 / 4 hits (needs floor_check and read_columns stand-ins for the floor part; the throw itself is memory only):
  hit_taken 3, STATE_BEFORE_HIT in/out of the air set, KNOCK_RIGHT by hit_by_slot's x_hi/x_lo vs his x_lo.
- hit effects (via step 0 with kinds from the stand/crouch reactions): hit_taken bits 4/5/6 -> slots 1,2, g.held, slow timer.
- `set_velocity_*_from_table`, `negate_velocity_x_if_facing_left`, `clear_object_if_off_range` (y_hi, x_hi, x_lo cases), `clear_object_in_y_and_copy_place`,
  `move_object_up_by_signed` (positive and negative, with y_lo borrow), `object_touches_player_box` (edges: x_lo difference -8 and +7 in, -9 and +8 out;
  y difference -$14..+$13), `nudge_angle_by_velocity_and_scroll` (vx sign, speed_x[0] sign, carries between work_h/f/g),
  `player_state_doubled`, `player_flags_against_four`, `player_turn_on_pad` (facing, pad_held 0x80/0x20, state 5..8), `player_count_down_then_stand` (timer 1 -> stand).
- `player_stage_start_reset(program)`: game_running 0 changes nothing; nonzero clears random/wave/tick/demo pad and sets demo_record_pointer.

## (6) Unclear in the record
- `RichterHurtLandOnMarked` and `...Feet`, held case: the record's C sounds the landing twice (once as a call, once as the tail; two copies in the
  assembly at $B556/$B560). I kept both calls (each replaces slots 1 and 2 and plays $4A). If the harness shows once, one of the two is a tail the C
  double counted.
- `RichterFloorCheck` from-push result: the column is 0 and its row is zFieldCA (written to RichterColumnRow[0]); `hurt_thrown` takes `g.column_row[column]` as
  the row, so the terrain owner must keep that write.
- `player_read_at_offset` with no tile read (point off screen): the record's read may return "nothing"; the callers test bit `CLIMB_MARK` of the answer,
  so the terrain owner returns 0 for no read.
- The step 3 resume table `RichterHurtResumeFrames` has 4 bytes and is indexed by (state - 5) >> 1, which is only 0 or 1 for states 5-8 (the only states
  that reach step 3).
- `RichterReadAtOffset`: the carry of the X add is ignored (as the record), the Y add's carry goes to the read's Y high.
