# Richter conversion: objects (hand-over)

Branch `worktree-agent-a3970e309902dc844`, commit `9f6c0c23`. Written, never built or run (n-verify builds). The worktree has no
`native/` tree of its own: I read the exemplar (`player_input.c`, `player_internal.h`, `player.h`, `data/player_tables.*`,
`system/state.h`, `channels.h`, `audio.h`, `math/math.h`) from the `vigorous-franklin-ce1ada` worktree and `object/object.h` from
`laughing-raman-3b963c`, so the new files sit in a branch that does not yet contain those; they only compile once merged with them.

## (1) Converted: record routine -> native function

Source: `src/rondo/object/richter_objects.c` (170 `@routine` tags; 23 are Maria's twins, 147 are Richter's). 145 of the 147 tags are
in the new files as the tag of a function; the other two are folded and tagged on the function that absorbed them (see the last
row). Files in `native/rondo/src/player/` unless noted.

| file | native functions (record routines) |
|---|---|
| `player_object_util.c` | `player_object_mark_on` (RichterObjectMarkOn, RichterKind18Mark), `_mark_off`, `_take_flip` (Take2FE8), `_from_player`, `_mark_then_from_player`, `_next_state`, `_quicken`, `_flash`, `_charge`, `_at_player`, `_at_player_place`, `_to_point`, `_add_x` (AddXLow+AddXHigh), `_fall` (Fall, FallSlow, SetFall), `_fall_capped`, `_stop_x/_y/stop`, `_hitbox_off/_from/_by_frame/_on`, `_apply_velocity`, `_scroll_and_move`, `_probe`, `_probe_below`, `_hit_and_move`, `player_angle_to_object`, `_animation_set` (AnimationList+SetAnimation), `_animation_tick`, `_animation_ended_after_tick` (Running), `_animation_wait`, `_start_animation`, `player_object_empty` (RichterObjectSlot + RichterObjectSlotLast) |
| `player_objects.c` | `player_objects` (RichterObjects), static `companions` (RichterCompanions), `player_companion_by_kind`, static `companion_kind1/3/4`, `companion_at_player`, static `object_by_kind` (RichterObjectByKind) |
| `player_whip.c` | `player_whip_frame`, static `whip_spark`, `whip_strike`, `player_kind22_frame`, `player_kind7_frame`, static `kind7_end`, `player_claim_kind3_slot` |
| `player_items_objects.c` | kinds 2, 3, 4, 5, 9, 10, 12: `player_kind2_frame` ... with their states as statics (kind2_fly, kind3_trail/count/move/out/back/drop/rise/start, kind4_*, kind5_start, `player_kind5_throw/fly/stuck`, `player_object_fall38`, kind12_start) |
| `player_crashes.c` | kinds 6, 8, 11, 13, 14, 15, 16, 17, 18, 19, 20 (frames exported, states static), `find_target` (RichterFindTarget), `kind13_pieces/place/at_player`, `kind15_shot`, kind 18 pair/end/points |
| `player_death.c` | `player_death_objects` (RichterDeathObjects), static `death_frame`, `piece_*`, `death_point_row`, exported `player_death_points` (RichterDeathPointStep; also used by kind $12) |
| `data/player_object_tables.{c,h}` | readers for the 28 tables of the objects not in `player_tables.h`, plus the animation lists of the objects (`$DA99`) and kind $0D's piece lists (`$DD48`) |

The 13 switches that read a state table (`RichterKind3Frame` etc.) are `switch` on the state; I read the table words from the disc
overlay (`s001B9_08.bin`) to check each case-to-state order: kind 3: start, rise, out, back, drop; kind 5 and $0C: start, fly,
stuck, fall38; kind 6: start, circle, hold, count, wait, gather, fade; kind 4: start, fall, landed, splash, burn, drop; kind $0A:
burn, drop; kind $10: start, circle (kind 6's), hold (kind 6's), aim, fly, gather, fade; kind $12: start, fly, hold, rise, rise,
fade, points (states 3 and 4 are both the rise); kind $13: start, fly, hold, swing; kinds $0B: start, fly; death pieces: start,
fly, fall, end; companions by kind: 0 none, 1 and 2 flash, 3, 4.

## (2) Not converted

* The 23 `Maria*` routines in this file (stage 7).
* `abi_*` wrappers, `*_exit_shim`, `Exit`/`Sum`/`ObjArm`-style values, `jsr_push`, the `switch (handler)` re-dispatch of the
  state words, `RichterStateDoubled` (one `switch` on the state does it; the routine itself is in `player_leaves.c`, hurt's).
* `RichterObjectSlot` / `RichterObjectSlotLast` have no code: `player_object_empty` is the "do nothing" handler of kinds 0 and $15.
* Kinds above $16 and states past a kind's table: nothing runs (the original would jump through the bytes after the table);
  unreachable by the game.

## (3) API

Exported (`player_objects.h`):
```c
WaitRun player_objects(void);        /* RichterObjects, $A009: slots 1..15 for one frame; never waits */
WaitRun player_death_objects(void);  /* RichterDeathObjects, $A00F; never waits */
```
Shared inside the area (`player_objects_internal.h`): the `player_object_*` helpers above, `player_death_points`, the kind frames.
`player_object_animation_wait(slot)` is the idiom: **true = the caller goes on** (animation ended, or the frame shown is 0, which
is what the record's zero flag tests); false = the caller returns at once. Callers: death piece fly, kind 4 splash, kind 6
hold/wait/fade, kind 9, kind $12 fly, companion kind 1.

Wanted from others (declared in `player_objects.h` under `wanted`; names are the record's, snake_case, prefix `player_`):

| signature | owner | record |
|---|---|---|
| `void player_start_hit_script(uint8_t script)` | state | RichterStartHitScript 01B9:2D7 |
| `void player_death_sound(void)` | state | RichterDeathSound 01B9:1B6 |
| `bool player_flags_against_four(void)` (his OBJ_ANIMATION_AT == 4) | hurt (player_leaves) | RichterFlagsAgainstFour 01BD:01B |
| `void player_set_velocity_x_from_table(unsigned slot, uint8_t entry)`, `..._y_...` | hurt | SetVelocityX/YFromTable (PT_OBJECT_SPEEDS_X/Y, words by entry) |
| `void player_negate_velocity_x_if_facing_left(unsigned slot)` | hurt | NegateVelocityXIfFacingLeft |
| `void player_clear_object_if_off_range(unsigned slot)` | hurt | ClearObjectIfOffRange |
| `void player_clear_object_in_y_and_copy_place(unsigned source, unsigned target)` | hurt | ClearObjectInYAndCopyPlace (copies X and Y low and high bytes, not the fractions) |
| `void player_move_object_up_by_signed(unsigned slot, uint8_t amount)` | hurt | MoveObjectUpBySigned (amount = zTemp02, the tile read's depth) |
| `void player_nudge_angle_by_velocity_and_scroll(unsigned slot)` | hurt | NudgeAngleByVelocityAndScroll |
| `bool player_object_touches_player_box(unsigned slot)` (true = inside; the record answers 0 for in) | hurt | ObjectTouchesPlayerBox |
| `uint8_t stage_tile_read(uint16_t x, uint16_t y, uint8_t *depth)` | n-object / terrain | StageTileRead ($8006): attribute, and `*depth` = zTemp02 after the read (row into the tile, as the slope handlers leave it) |
| `uint8_t stage_clear_bit_rows(uint16_t address, uint8_t progress)` (returns what the stage leaves in zTemp0F) | stage | the stage overlay's $8009 (ClearStageBitRowsFour and copies) |

From `object.h` (n-object): `object_clear`, `object_apply_velocity_x/_y`, `object_negate_velocity_x/_y`, `object_find_free`. From
`math.h`: `velocity_from_angle`, `angle_between`, `scale_by_sine/cosine`. From `channels.h`: `script_slot_start_sole(3, script)`.
From `audio.h`: `sound_play`. From `player_internal.h`: `player_animation_ended_after_tick`, `player_table8/16`, `richter()`.

## (4) Fields and tables

* No new field of `g` is needed. `g.richter_object` ($20D9) is written for each slot run (the record sets it; the stage's
  StartSixAt0EBF reads it).
* One `static` file-local buffer: kind 8's path (`kind8_path[256]` in `player_crashes.c`, the original's memory at $D1DE inside the
  overlay image; nothing else uses it, so it is not a table). Zero at start, as the overlay's bytes there were not read before the lead wrote them.
* Tables: `data/player_object_tables.{c,h}` as listed; the rest (death-piece speeds/offsets, companion places, whip animations,
  charge pads, flash flags, frame and object hitboxes, object speeds) are read through the existing `PT_*` entries of
  `data/player_tables.h`. If the integrator wants `PT_*` homes for mine, the addresses are in `player_object_tables.c`.

## (5) What the unit harness could run (pure memory, no stage)

Stage `g.objects[slot]` and `g.objects[0]`, call the frame, compare `g.objects[slot]`:
* `player_death_objects`: object 0 kind 1, state 0, an animation about to end; pieces appear with timers 4x slot (needs `stage_clear_bit_rows` and `player_death_sound` as stubs).
* `player_kind19_frame` / `player_kind20_frame` / `player_kind17_frame` (state 0 with `animation_at` of slot 0 = 2): positions, frames, links.
* `player_kind14_frame` (drops: needs `g.wave_counter`, slot 6 free, the speeds stubs), `player_kind15_frame`.
* `player_whip_frame` (state 0 then later frames with his state, `substate` 1) and `player_kind22_frame`.
* `player_kind2/3/5/9_frame` with `player_set_velocity_*` stubs; `player_kind6/16_frame` (lead slot 5, state 0 makes slots 4..15).
Stubs needed everywhere: `stage_tile_read`, `player_clear_object_*`, `player_nudge_angle...`, `player_start_hit_script`.

## (6) Where the record is unclear, and what I did

1. **Kind 6 and kind $10 lead slot.** The headers say "the first (slot 4)", but the C tests `(slot - 4) << 2 == 4`, i.e. slot 5,
   and the crash creates the object in slot 5 (first free from 5). I followed the C (lead = slot 5).
2. **Kind $0B flight (`RichterKind11Fly`).** The header says the wobble count unmarks it while it runs; the C (and the bytes at
   `$CF6F`, which I decoded) decrement the count and do the unmark and the script only when it reaches 0, then grow the speed. Followed the C/bytes.
3. **Death point rows.** Each point of a row is given the same `progress` (his work_k, or kind $12's work_e); what the stage leaves
   after the last point is kept (the C reloads zTemp0F from work_k at every point). Written as such (`player_death_points`).
4. **Object animation wait** continues also when the frame just shown is 0 (the record's `nz == 0`); the player's own
   `player_animation_wait` (exemplar) only checks ended. Kept as the record has it.
5. **Kind $0D pieces:** a hitbox byte of 0 takes the table's first hitbox, not "none" (the record's comment says so; `player_object_hitbox_from` is called without the none test).
6. **`RichterObjectAtPlayer` / the tile probe** sign-extend their offsets and negate the X offset when the object faces left; Y not mirrored.
7. **Whip animation 0xFF at state 0** (a state with no whip): the record starts animation $FF anyway; `player_object_animation_list(0xFF)`
   then reads a pointer outside the animation table and the reader would stop the program with "a read outside the player overlay". The game does not make the whip in such states; if the unit harness does, give it a valid state.
8. **Companion kind 1** writes only `x_lo` of its place (its `x_hi` is left as the slot had it); kept.
9. `RichterDeathFrame`'s "animation ended" assumes `player_animation_ended_after_tick()` is true when ended, as the exemplar says.
10. The `WHAT IT DOES` headers of the record are sometimes inexact (see 1 and 2); every function here follows the C body.
