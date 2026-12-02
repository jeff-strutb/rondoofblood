# Richter hand-over: terrain (worker "terrain", 2026-11-30)

Branch `worktree-agent-adad5ae2019a83c69`, worktree `.../.claude/worktrees/agent-adad5ae2019a83c69`. Files, all new, in `native/rondo/src/player/`:
`player_terrain.h`, `player_terrain.c`, `player_probe_boxes.c`, `player_tile_probe.c`. Nothing built or run. That worktree is cut from
main, which has no `native/` tree, so the files include `player/player_internal.h`, `data/player_tables.h`, `system/state.h`,
`video/video.h` as they are on the `native` line (read from vigorous-franklin); they will compile only once merged there.

## (1) What was converted (record routine -> native function)

27 Richter routines of `player_terrain.c` + 26 of `player_probe_boxes.c` + 1 of `player_tile_probe.c` = 54 of 54 (the 29 Maria twins skipped).

| record | native | file |
|---|---|---|
| RichterReadBelow / ReadAbove / ReadOnScreen | `player_read_below/_above/_on_screen(x, dy)` | player_terrain.c |
| RichterReadIfOnPage | `read_if_on_page` (static, the wall's read) | player_terrain.c |
| RichterColumnOffset | `player_column_offset(column)` | player_terrain.c |
| RichterReadUnderFeet | `player_read_under_feet()` | player_terrain.c |
| RichterReadColumns / ReadColumnsHigh (dead: no caller) | `player_read_columns()` / `player_read_columns_high()` | player_terrain.c |
| RichterWall + RichterWallPushed | `player_wall(side)` -> `PlayerWallProbe` | player_terrain.c |
| RichterFloorCheck + RichterFloorOddScreen | `player_floor_check(&column)` | player_terrain.c |
| RichterFloor | `player_floor()` | player_terrain.c |
| RichterSolidUnderColumn | `player_solid_under_column(column)` | player_terrain.c |
| RichterHasNoFooting | `player_has_no_footing()` | player_terrain.c |
| RichterLiftByColumn / RichterLandOnFloor | `player_lift_by_column(column)` / `player_land_on_floor()` | player_terrain.c |
| RichterUpHeld / RichterJumpPressed / RichterJumpOrClimb | `player_up_held()` / `player_jump_pressed()` / `player_jump_or_climb()` | player_terrain.c |
| RichterLadderCheck + RichterLadderPoint | `player_ladder_check()` | player_terrain.c |
| RichterColumnsBlocked, RichterLowColumnsBlocked, RichterLedgeLow, RichterLedgeHigh, RichterLedgeCheck | `player_ledge_check()` -> `Ledge` (the first four are static helpers, tagged) | player_terrain.c |
| ProbeBoxes{05C0..18D0} (13) | `terrain_probe_boxes(probes, probe, object)` | player_probe_boxes.c |
| ProbeBoxesFlagged{...} (13) | `terrain_probe_boxes_flagged(probes, probe, object)` | player_probe_boxes.c |
| ProbeTileRead9991 | `probe_tile_read(x, y)` | player_tile_probe.c |

## (2) Not converted
- The 29 `Maria*` twins (stage 7). `PlayerWall/PlayerFloor/PlayerMoved` (pt:2309-2345, camera dispatchers choosing Richter or Maria by the resident overlay, no `@routine`
  tag): ceremony; natively the camera calls the character's `player_wall/player_floor/player_read_columns` (the integrator picks the character).
- The tile handlers the record left to the overlay's own code (attributes $80-$86, $8B, $90-$93; no script ran them) ARE converted, inside `probe_tile_read` (see 6).

## (3) API
Exported (`player_terrain.h`):
- Camera contract. `PlayerWallProbe player_wall(uint8_t side)` (side 0 right, 1 left; fields `wall`, `barred`, `depth`). Camera: first test `.wall`, depth = `.depth`
  (it read zTemp00 for it; for a found wall it is how far into the tile the wall's point read, for a push it is `g.player_push_depth`). After it pushes him back from a
  wall it tests "A != 0" = `.wall || .barred` (barred = `g.may_leave_top == 1`: the record answers A=1). `bool player_floor(void)`: true = on a floor and not pushed up
  (the camera's `floor_answer != 0`); it lifts him itself. `void player_read_columns(void)`: PlayerMoved, no result used.
- State handlers' checks: `player_read_columns`, `bool player_has_no_footing()` (call after read_columns; true = falls), `bool player_floor_check(uint8_t *column)`,
  `bool player_solid_under_column(column)`, `player_lift_by_column(column)`, `bool player_land_on_floor()`, `Ledge player_ledge_check()` (`kind` NONE/LOW/HIGH, `column`,
  `edge_x`: pass these to RichterClimbStart: its X = column, its zTemp01 = kind, its zTemp00 = edge_x (low ledge only; the high ledge reads `g.column_x[column]` as before)),
  `bool player_ladder_check()` (was C; the record's `ladder.c` / `ladder_found`), `bool player_jump_or_climb()` (pressed and, with up held, a ladder way: was `pressed && (!up_held || ladder.c)`),
  `player_up_held()`, `player_jump_pressed()`, `player_column_offset(column)`.
- Reads for others: `TerrainPoint player_read_below(x, dy)` / `_above(x, dy)` / `_on_screen(x, dy)` / `player_read_under_feet()`. They add `dy` to his `y_lo` themselves;
  callers used to pass `row` and the add's carry. `TerrainPoint` = `{answer, across, down}`: `answer` is `tile_answer(read)` (0 when nothing read), `across`/`down` are zTemp00/zTemp02 after the read.
  Callers: RichterSpikeBelow (state: `player_read_above(x, table byte)`), RichterClimbStart and climb_mark_below (`player_read_below(x, const)`), RichterReadAtOffset (hurt, player_leaves.c: `player_read_on_screen`),
  RichterOnMarkedUnderFeet (`player_read_under_feet`).
- Stage side: `terrain_probe_boxes(const ProbeBox *probes, unsigned probe, unsigned object)` and `_flagged`; `ProbeBox` = 4 `ProbeColumn {present, dx, dy}` (16-bit offsets, two's complement);
  the stage owner builds the typed array from its table (the record's: words pointing at 16 bytes, per column X lo, X hi (`$80` = absent), Y lo, Y hi). Results in `g.tile_hit/tile_depth_x/tile_depth_y`.
  `TerrainPoint probe_tile_read(uint16_t x, uint16_t y)`.

WANTED from others (declared in `player_terrain.h`):
- **n-object** `TerrainPoint stage_tile_read(uint16_t x, uint16_t y)` = StageTileRead: map at the screen-relative 16-bit point (scroll added inside). `answer` = A on return (0 empty page, `$81` handled, else the
  attribute); `across` = zTemp00 after; `down` = zTemp02 after (the row after the tile's handler). It is what `TerrainTileRead` ($967F) / `probe_tile_read` do; for the 05BF group `probe_tile_read` is it.
  Suggest n-object's `TerrainLookup/Alt` share the typed-table form of `terrain_probe_boxes` (same body, read function the only difference).
- **n-data** `uint8_t stage_tile_block_page(unsigned block)` (SaveBuffer[block]: the page, bit 7 set = none) and `uint8_t stage_tile_attribute(uint8_t page, uint8_t index)` (RAM at ($7D+page)*256+index).
  Used only by `probe_tile_read`. `vram_read(addr)` (video.h, exists) gives the 64-wide map entry.

## (4) Fields / tables
Fields used, all already in state.h: `g.column_hit/column_row/column_x`, `g.player_push`, `g.player_field_ca`, `g.player_push_depth`, `g.push_y` (high byte = zPushYHi), `g.may_leave_top`,
`g.pad_held/pad_pressed`, `g.forced_press_b`, `g.camera_mode`, `g.tile_hit/tile_depth_x/tile_depth_y`, `g.scroll_x_lo/hi[0]`, `g.scroll_y_lo/hi[0]`. Tables from player_tables.h:
`PT_COLUMN_OFFSETS, PT_WALL_REACH, PT_WALL_LIFT, PT_WALL_LIFT_HIGH, PT_WALL_PUSH_BITS` (all present). No new field, no new table file (the slope tables turned out to be plain sums, see 6).

## (5) Unit harness candidates (pure memory; stub `stage_tile_read` with a map array)
`player_read_columns` (stage x_lo, y_lo, facing; stub map -> `column_hit/row/x`; also y_lo+0x16 > 255 -> answer 0, across = x, row = low byte);
`player_floor_check` (stage `column_hit`, `x_hi` odd/even, `player_push` bits 0/5, `player_field_ca`, `push_y` -> bool, column, push bits, column_row[0]);
`player_has_no_footing`, `player_solid_under_column`; `player_lift_by_column` and the lift in `player_floor` (stage `column_row` signed, `y_hi:y_lo` incl. the 2 at the top);
`player_ledge_check` (column_hit, pad_held, player_push, stub map); `player_ladder_check` (camera_mode, y, stub map); `player_wall` (state, push, stub map, y wrap into y_hi != 0);
`terrain_probe_boxes(_flagged)` with a stub `probe_tile_read` or a stub map; `probe_tile_read` with `vram_read`/page stubs and a scroll (all 28 handler attributes x 64 row/column pairs).

## (6) Unclear / decisions
- **Slope handlers.** The 13 overlays' table at $9A2C (identical bytes, checked on the disc in all 13) maps attributes $80-$9B to 28 handlers; the record converts 11 variants and calls the other 12 attributes' code
  "the original's own" (untraced). I read their bytes from the disc (overlay 05C0, $9A64-$9CC3 and their tables) and checked that every handler is a plain sum of row and column for all 64 row/column pairs, so
  `slope_row` in player_tile_probe.c is arithmetic, no tables. The untraced ones are marked in the code. player_leaves.c (hurt) holds the same traced handlers (TileNudgeAt9C82, TileLift7..1, TileHalfStepA/B):
  they are the same table; the integrator should keep one (this one) and drop theirs. Also: those handlers' stage-specific readers for the other group (`TerrainTileRead` of terrain.c) are n-object's.
- **RichterHasNoFooting.** True when the column where the floor was found is *solid* ($0E below him, bit 0, not bit 7). The record's header says "not solid"; the asm (BEQ -> CLC) and the C agree on solid = no footing.
  I kept the behaviour and the sense, and the doc comment says what it does.
- The read "nothing" cases keep the record's side effect: `column_row` = the low byte of his Y plus the offset, `column_x` = the point's own X (a read past the screen leaves zTemp02/zTemp00 raw).
- `RichterFloor` lifts without clearing the column's depth (RichterLiftByColumn clears it): both kept as the record has them.
- `terrain_probe_boxes_flagged`: the second look's Y keeps the original's quirk (Y low byte less 8 or 9, the high byte unchanged); explained in the comment.
- `player_wall`'s `.depth` for a found wall is `across` of that point's read, as zTemp00 was in the record.
- ReadColumnsHigh and RichterReadIfOnPage (as a routine of its own) have no caller in the record outside the wall probe; both kept.
