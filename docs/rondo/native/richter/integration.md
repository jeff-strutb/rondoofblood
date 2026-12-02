# Richter integration (stage 6): what the integrator changed

Nothing was built or run. Everything below was found by reading and by grep/regex scans (names, signatures, includes).

## Changed (owner's definition won each time)
- terrain: callers now use `TerrainPoint{answer,across,down}` from player_read_above/_below/_on_screen/_under_feet
  (player_state.c spike_below, player_moves.c player_climb_start, player_air.c mark_beside and player_on_marked_under_feet,
  player_leaves.c player_read_at_offset). The callers' own row-add/carry arithmetic is gone: terrain adds Y itself.
  `player_floor_check(uint8_t *column)` (NULL allowed) everywhere (stand, hurt, air). `player_solid_under_column` is a bool,
  true = solid (a floor column that is solid $0E below means no footing); air/hurt tests flipped to `!solid` (same polarity as
  before: the old "answer 0" meant not solid). `player_land_on_floor` returns bool (callers ignore it).
  `player_ledge_check()` returns `Ledge{kind,column,edge_x}`: stand/walk use `.kind != LEDGE_NONE`; `player_climb_start(const Ledge *)`
  (LEDGE_LOW/HIGH, `edge_x`); `PlayerLedge` is deleted. `player_lift_by_column(unsigned)`.
- camera: its own `PlayerWallProbe` (field `answer`) deleted; uses terrain's (`barred`): the second test is `wall || barred`
  (new static `wall_stops_him` in player_camera_move.c). player_camera.h includes player_terrain.h and player_objects.h.
  `player_stop_x` was defined twice (player_moves.c RichterStopX, player_camera_move.c StopPlayerX, same body): the state copy is
  deleted, the camera's carries both @routine tags, declared once in player_camera.h.
- air: `player_on_marked_under_feet(uint8_t *row)` / `player_land_on_marked_feet(uint8_t row)` / `player_land_on_column(uint8_t)` kept;
  hurt's calls adapted (hurt_knocked passes the row). `player_move_stopped` returns uint8_t (state's).
- hurt: `player_knock_speed_x(unsigned)`, `player_read_at_offset(unsigned)`, `player_set_velocity_x/y_from_table(unsigned, unsigned)`,
  `player_move_object_up_by_signed(unsigned, int8_t)` declared only in player_hurt.h; the objects/air/state copies deleted.
- objects: `player_death_objects` is `void` (player_objects.h, player_death.c); `player_death_sound` moved to player_state.h (its owner);
  `stage_tile_read(x,y)` is terrain's TerrainPoint version (companion kind 1 uses `.answer`; `player_object_probe` returns `.answer`
  and gives `.down` as the depth). The slot version is `player_object_move_by_velocity(unsigned slot)`; `player_object_apply_velocity(void)`
  (slot 0, in player.h) is the new wrapper in player_object_util.c.
- headers: every area's "wanted" blocks for another player/ area are removed; callers include the owner's header
  (player_state.h includes player_air.h, player_hurt.h, player_terrain.h; player_objects_internal.h includes player_state.h).
  The `#include "object/object.h"` lines of the objects files and player_hurt.c/player_leaves.c are removed (no such header in the tree);
  what they took from it is declared once in player_internal.h.

## Final wanted list (declared exactly once, `/* wanted */`)
- n-object (player_internal.h): `void object_clear(unsigned)`, `object_apply_velocity_x/_y(unsigned)`, `object_negate_velocity_x/_y(unsigned)`,
  `int object_find_free(unsigned first, unsigned end)` (-1 when none; signature inferred from player_crashes.c), `void start_debris_burst(unsigned slot, unsigned timer)`.
  When object/object.h arrives, delete this block if its prototypes match (object_clear matches menu/menu_internal.h's too).
- n-object (player_terrain.h): `TerrainPoint stage_tile_read(uint16_t x, uint16_t y)`.
- n-data (player_terrain.h): `stage_tile_block_page(unsigned)`, `stage_tile_attribute(uint8_t page, uint8_t index)`.
- core (player_state.h): `void fade_and_stop_sound(void)` (system; core's FadeAndStopSound).
- core (player_camera.h): `scroll_x_advance(unsigned)` (the camera says layers.h has it, not in tree), `scroll_speeds_clear`, `scroll_speeds_from_bands`,
  `scroll_y_from_level_word`, `stage_camera_mode_other(unsigned)`.
- core (player_objects.h): `uint8_t stage_clear_bit_rows(uint16_t address, uint8_t progress)`.
- Note: `system/layers.h` (player_stage_camera.c includes it) does not exist in this tree either.

## Re-scan result
No remaining signature mismatch between declarations/definitions in player/*.h/.c (the only name appearing with differing text is
`die`, a static in player_state.c against data.c's global: not declared together; consider renaming). No player function is called
without a prototype in its transitive includes. Entry points declared twice with identical signatures (player_start, player_leap_clearing_others,
player_animation_sound, player_clear_others_keep_whip in player.h and player_state.h; player_objects/player_death_objects in player.h
and player_objects.h) are compatible. Items I could not settle: the exact n-object signatures above; whether the weak stand-ins in system/standins.c
(player_frame, player_objects, player_camera_frame, player_stage_start) are removed when these link.
