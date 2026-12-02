# Hand-over: area air (richter_fall.c, richter_climb.c, item routines of player_input.c)

Files (worktree agent-aa29306707782ed0f, `native/rondo/src/player/`): `player_air.c`, `player_climb.c`, `player_items.c`,
`player_air.h`. Syntax-checked only (gcc -fsyntax-only -Wall -Wextra, clean) against the exemplar tree's `state.h`,
`player_internal.h`, `player_tables.h`, with a stub `audio/audio.h`; nothing built or run.
NOTE: this worktree's branch has no `native/` tree; the exemplar and state.h were read from the vigorous-franklin worktree.

## (1) Converted: record routine -> native function (46 of 46 routines)
player_air.c (22 of rf's 22):
- RichterStateAir -> player_state_air; RichterAirStep0/1/2/3 -> static air_step0/1/2/3 (+ static knock_back_pressed, air_floor)
- RichterStateFall -> player_state_fall; RichterStateLandCrouch -> player_state_land_crouch
- RichterFallAttacking -> player_fall_attacking; RichterAirAttack -> player_air_attack
- RichterAirControl -> player_air_control; RichterAirTurnSpeed / AirTurnFacingLeft / AirTurnStill -> static air_turn_speed / air_turn_facing_left / air_turn_still
- RichterLand -> player_land; RichterLandOnColumn -> player_land_on_column; RichterLandHard -> player_land_hard; RichterLandAttacking -> player_land_attacking
- RichterLandOnMarked -> player_land_on_marked; RichterLandOnMarkedFeet -> player_land_on_marked_feet(row) (shared static land_on_mark, climb_land_*)
- RichterOnMarkedUnderFeet -> player_on_marked_under_feet(&row); RichterDebrisOnMarkedColumns -> player_debris_on_marked_columns
- RichterDownOnFirstColumnFloor -> player_down_on_first_column_floor (no caller in the record; kept, tagged)

player_climb.c (13 of rc's 13): RichterStateClimbLow/High -> player_state_climb_low/high; RichterClimbLowStep0 / HighStep0 / Step1 / Reach / PullUp / StandTimer / Back / On / Pad / StepSpeed -> statics; RichterClimbAttack -> player_climb_attack.

player_items.c (11 Richter item routines of player_input.c 760-1370): RichterTryItemCrash -> player_try_item_crash; RichterUseItem -> player_use_item; RichterUseItemPaid -> player_use_item_paid; RichterUseItemOrUpPress -> player_use_item_or_up_press; RichterUseThrownItem / ItemSix / ItemSeven / ItemEight -> statics; RichterFindItemOut -> player_find_item_out; RichterLatchBits / RichterLatchButtons -> player_latch_bits / player_latch_buttons.

## (2) Not converted
- `richter_exits.c`: confirmed it holds no `@routine` (it is the C's own register-exit log): nothing to convert.
- Maria twins (MariaTryItemCrash, MariaUseItem ... and everything from player_input.c line 1371 on): stage 7.
- Abi wrappers, `*_exit_shim`, the ItemUse / ItemCrash / ItemScan / UpPressUse structs, the register log: dropped as the brief says.

## (3) API
Exported (player_air.h): player_state_air, player_state_fall, player_state_land_crouch, player_fall_attacking, player_air_attack, player_air_control, player_land_on_column(column), player_land, player_land_hard, player_land_attacking, player_land_on_marked, player_land_on_marked_feet(row), player_debris_on_marked_columns, player_on_marked_under_feet(uint8_t *row), player_down_on_first_column_floor, player_state_climb_low, player_state_climb_high, player_climb_attack, player_try_item_crash (bool: started), player_use_item (bool: attacks; g.attack_kind says with what), player_use_item_paid (void), player_use_item_or_up_press (bool), player_find_item_out (bool), player_latch_bits(buttons), player_latch_buttons.

What callers branch on: player_try_item_crash true = the record's CRASH_STARTED; player_use_item / player_use_item_or_up_press true = "how != USE_NO_PRESS" (C set). Every press attacks: when the item is not used (use direction not held, too few hearts, item out, slots full) he attacks with the whip and g.attack_kind is 0. The state area's callers: `if (player_try_item_crash()) {...hurt air...} else if (player_use_item()) {...attack...}`.

WANTED (declared under "wanted" at the end of player_air.h, named as the record names them; identical prototypes in the owner's header are harmless; the hurt note's names already agree):
- state: player_stop_moving, player_stop_x, player_pad_overrides_off, player_fall_gravity (+$38, cap $0700), player_to_fall, player_to_air, player_stand, player_knock_back, player_attack_with_animation(uint8_t), player_move_stopped(uint8_t move) (x_lo += move; animation stopped; step 0; the facing is read from the object afterwards), player_end_item_crash, uint8_t player_crash_frame(void), player_stand_step2_timer, player_ledge_hurt_a/b, player_up_whip_left/right, player_speed_walk, player_start_hit_script(uint8_t).
- hurt: player_replace_slots_one_two, player_knock_speed_x(uint8_t side), player_turn_on_pad, player_count_down_then_stand, uint8_t player_read_at_offset(uint8_t offset) (the tile answer). Hurt's note declares `unsigned` parameters for two of them: compatible after the integrator picks one.
- terrain: player_read_columns, bool player_floor_check(uint8_t *column), uint8_t player_solid_under_column(uint8_t column) (the answer, 0 = solid to stand on), bool player_on_marked_floor, uint8_t player_read_under_feet(uint8_t *row) (the answer, 0 off the map; *row = the read's row in its tile, which the record keeps in zTemp02), uint8_t player_read_below(uint8_t x, uint8_t row) (answer at the point on the first screen down; the caller drops a row whose add overflowed), player_lift_by_column(column), player_land_on_floor, bool player_ledge_check, bool player_has_no_footing, bool player_jump_pressed, bool player_jump_or_climb (jump pressed and he may act: with up held only if a ladder is found).
- object: object_clear(slot), start_debris_burst(slot, timer) (the record's StartDebrisBurst / its Richter copy; called with slot 0, timer 0).
- audio / channels (exist): sound_play, list_channel_start(channel, 2, list), script_slot_start(slot, 1, script).

## (4) Fields and tables needed
- No new fields. Fields used from state.h: pad_held, pad_pressed, forced_press, forced_press_b, pad_overrides[4], player_field_c4, player_field_c6, player_push, jump_kind, climb_reach, climb_land_facing, may_leave_top, attack_kind, item_first_use, whip_struck, column_hit/row/x, stage_field_93 (as ITEM_IN_HAND), hearts, g.objects[0..15].
- Tables: all exist in player_tables.h (PT_AIR_*, PT_LAND_*, PT_CLIMB_*, PT_ITEM_*, PT_FALL_DRIFT_SPEEDS, PT_AIR_TURN_SPEEDS). I made none.
- The step-handler tables (RichterAirSteps, RichterClimbLowSteps, RichterClimbHighSteps) are not read: the dispatch is a switch on the step (see 6).

## (5) Routines the unit harness could run (pure memory)
- player_try_item_crash: g.pad_pressed=4, slots 3..15 kind 0, g.stage_field_93, g.hearts; expect hearts less the cost (BCD), slots cleared, item_first_use 0, true. With a kind in slot 7: false, forced_press 0. Too few hearts: false, slots cleared.
- player_use_item: pad_pressed 2, pad_held 0x10, items 2..8, hearts, objects in slots 5/8/11; expect attack_kind = PT_ITEM_ATTACKS[item], hearts less PT_ITEM_USE_COSTS[item], channel and script starts (needs the channel stubs).
- player_use_item_or_up_press, player_latch_buttons, player_find_item_out: trivial.
- player_air_control: stage vx, facing, pad_held, substate; check facing, g.player_field_c6, vx.
- player_state_air steps 2 and 3, player_state_fall: need the wanted calls stubbed (player_read_columns, player_floor_check returning no floor; player_fall_gravity).
- climb: player_state_climb_low at substate 2 or 3 with the wanted calls stubbed.

## (6) Unclear in the record / things to know
- Debris loop quirk (kept, commented): after the first kind-1 object it clears from slot 2 or 1, the original's slot count stands at 7, so it goes on from slot 6 down to 1 and also clears a kind-1 object in slots 6..3 (the whip's slot 3 is kind 1).
- The third probe of land_on_mark reads on the left side, deeper (offset $F8, $1E below) but goes into the climb through the right-side routine: as the record's branch goes. The facing is kept in g.climb_land_facing, and the right-side routine lands normally when that is not 0.
- Step handler tables: the record's switch gives handlers by address, not which step holds which. I used: low (states 5, 6): 0 LowStep0, 1 ClimbStep1, 2 Reach, 3 PullUp, 4 CountDownThenStand, 5 StandTimer. High (7, 8): 0 HighStep0, 1 Step1, 2 Reach, 3 StandTimer (the record's own header: "steps 5 (and 3 of states 7 and 8)"), 4 CountDownThenStand, 5 StandTimer. Air: 0..3 in order (the survey's step list). The harness could check these against the overlay bytes at $AF5A, $B1BC, $ABC3.
- RichterClimbStepSpeed kept the animation step in zRichterObject ($20D9) as a scratch; here a local (RichterObjects rewrites $20D9 every frame).
- RichterLandOnMarkedFeet used the zTemp02 the read left (the row inside its tile); it is `row`, filled by player_on_marked_under_feet from player_read_under_feet. If the terrain owner's read does not return that row, the landing is wrong.
- Air step 0's knock-back test uses bit 2 of OBJ_VX_HI (after the record's two shifts) against the facing (a leftward speed has the high bits set); kept as the record has it, commented.
- Air steps 2 and 3 count in OBJ_HURT_TIMER (ANIMATION_TIMER), though the record's header says "animation timer": the code writes hurt_timer and the native does too.
- The record's `RichterUseItemPaid` compares hearts and costs as plain bytes (BCD, so the order holds); kept.
