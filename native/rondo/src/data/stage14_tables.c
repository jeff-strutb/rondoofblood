/*
 * stage14_tables.c: the readers of zStage 14's objects' tables (stage14_tables.h), over the tables as the game holds them
 * (stage14_data.h, written by tools/tablegen). Each table has the entries the original's layout gives it (stage14_data.h names each
 * count): an index the table has no entry for is a fault (system/fault.h), and the reader reads the table's first entry.
 */
#include "data/stage14_data.h"
#include "data/stage14_tables.h"
#include "system/fault.h"

FrameList stage14_list(Stage14List which)
{
    return stage14_data.lists[which];
}

FrameList stage14_lift_list(unsigned arg)
{
    return stage14_data.lift_lists[fault_index("stage14_lift_list", "index", arg, STAGE14_LIFT_LISTS)];
}

uint16_t stage14_point_x(unsigned point) { return stage14_data.points[fault_index("stage14_point_x", "index", point, STAGE14_POINTS)].x; }
uint16_t stage14_point_y(unsigned point) { return stage14_data.points[fault_index("stage14_point_y", "index", point, STAGE14_POINTS)].y; }
int16_t stage14_scatter_step(unsigned facing) { return stage14_data.scatter_steps[fault_index("stage14_scatter_step", "index", facing, STAGE14_PAIR)]; }
uint8_t stage14_scatter_angle(unsigned facing) { return stage14_data.scatter_angles[fault_index("stage14_scatter_angle", "index", facing, STAGE14_PAIR)]; }
uint8_t stage14_scatter_heading(unsigned facing) { return stage14_data.scatter_headings[fault_index("stage14_scatter_heading", "index", facing, STAGE14_PAIR)]; }
int16_t stage14_piece_vx(unsigned pick) { return stage14_data.piece_speeds[fault_index("stage14_piece_vx", "index", pick, STAGE14_PIECE_PICKS)].vx; }
int16_t stage14_piece_vy(unsigned pick) { return stage14_data.piece_speeds[fault_index("stage14_piece_vy", "index", pick, STAGE14_PIECE_PICKS)].vy; }

/* The pointer table's entry of the crawler's list number: 0 to 3. */
FrameList stage14_face_list(unsigned index)
{
    return stage14_data.face_lists[fault_index("stage14_face_list", "index", index, STAGE14_FACE_LISTS)];
}

int16_t stage14_drift_speed(unsigned side) { return stage14_data.drift_speeds[fault_index("stage14_drift_speed", "index", side, STAGE14_PAIR)]; }
uint8_t stage14_throw_wait(unsigned count) { return stage14_data.throw_waits[fault_index("stage14_throw_wait", "index", count, STAGE14_THROW_WAITS)]; }
int16_t stage14_leap_across_speed(unsigned index) { return stage14_data.leap_across_speeds[fault_index("stage14_leap_across_speed", "index", index, STAGE14_PAIR)]; }

Stage14Fragment stage14_fragment(unsigned piece)
{
    return stage14_data.fragments[fault_index("stage14_fragment", "index", piece, STAGE14_FRAGMENTS)];
}

int16_t stage14_leap_vx(unsigned pick) { return stage14_data.leap_speeds[fault_index("stage14_leap_vx", "index", pick, STAGE14_LEAP_PICKS)]; }

FrameList stage14_toss_list(unsigned index)
{
    return stage14_data.toss_lists[fault_index("stage14_toss_list", "index", index, STAGE14_TOSS_LISTS)];
}

int16_t stage14_pace_speed(unsigned facing) { return stage14_data.pace_speeds[fault_index("stage14_pace_speed", "index", facing, STAGE14_PAIR)]; }
int16_t stage14_walk_speed(unsigned side) { return stage14_data.walk_speeds[fault_index("stage14_walk_speed", "index", side, STAGE14_PAIR)]; }

FrameList stage14_walk_list(unsigned index)
{
    return stage14_data.walk_lists[fault_index("stage14_walk_list", "index", index, STAGE14_WALK_LISTS)];
}

uint8_t stage14_walker_sound(unsigned pick) { return stage14_data.walker_sounds[fault_index("stage14_walker_sound", "index", pick, STAGE14_PAIR)]; }
uint8_t stage14_walker_health(unsigned pick) { return stage14_data.walker_healths[fault_index("stage14_walker_health", "index", pick, STAGE14_WALKER_HEALTHS)]; }

Stage14Row stage14_row(unsigned pick)
{
    return stage14_data.rows[fault_index("stage14_row", "index", pick, STAGE14_PAIR)];
}

Stage14Box stage14_partner_box(unsigned frame_less_10)
{
    return stage14_data.partner_boxes[fault_index("stage14_partner_box", "index", frame_less_10, STAGE14_PARTNER_FRAMES)];
}

int16_t stage14_hop_step(unsigned facing) { return stage14_data.hop_steps[fault_index("stage14_hop_step", "index", facing, STAGE14_PAIR)]; }
int16_t stage14_hop_vx(unsigned pick) { return stage14_data.hop_speeds[fault_index("stage14_hop_vx", "index", pick, STAGE14_HOP_PICKS)]; }
int16_t stage14_shard_vx(unsigned arg) { return stage14_data.shard_speeds[fault_index("stage14_shard_vx", "index", arg, STAGE14_SHARDS)].vx; }
int16_t stage14_shard_vy(unsigned arg) { return stage14_data.shard_speeds[fault_index("stage14_shard_vy", "index", arg, STAGE14_SHARDS)].vy; }
int16_t stage14_shed_vx(unsigned arg) { return stage14_data.shed_speeds[fault_index("stage14_shed_vx", "index", arg, STAGE14_SHARDS)].vx; }
int16_t stage14_shed_vy(unsigned arg) { return stage14_data.shed_speeds[fault_index("stage14_shed_vy", "index", arg, STAGE14_SHARDS)].vy; }

uint8_t stage14_dragon_facing(unsigned index) { return stage14_data.dragon_facings[fault_index("stage14_dragon_facing", "index", index, STAGE14_PAIR)]; }
uint8_t stage14_dragon_aim_spread(unsigned index) { return stage14_data.dragon_aim_spreads[fault_index("stage14_dragon_aim_spread", "index", index, STAGE14_PAIR)]; }
bool stage14_dragon_hit_allowed(unsigned index) { return stage14_data.dragon_hit_alloweds[fault_index("stage14_dragon_hit_allowed", "index", index, STAGE14_DRAGON_STATES)]; }
bool stage14_dragon_side_allowed(unsigned index) { return stage14_data.dragon_side_alloweds[fault_index("stage14_dragon_side_allowed", "index", index, STAGE14_DRAGON_STATES)]; }
uint8_t stage14_bat_heading(unsigned index) { return stage14_data.bat_headings[fault_index("stage14_bat_heading", "index", index, STAGE14_BAT_SLOTS)]; }
uint8_t stage14_bat_turn(unsigned index) { return stage14_data.bat_turns[fault_index("stage14_bat_turn", "index", index, STAGE14_PAIR)]; }
int8_t stage14_hold_target(unsigned index) { return stage14_data.hold_targets[fault_index("stage14_hold_target", "index", index, STAGE14_HOLD_TARGETS)]; }
int8_t stage14_hold_step(unsigned index) { return stage14_data.hold_steps[fault_index("stage14_hold_step", "index", index, STAGE14_PAIR)]; }
bool stage14_brute_face_state(unsigned index) { return stage14_data.brute_face_states[fault_index("stage14_brute_face_state", "index", index, STAGE14_BRUTE_STATES)]; }
uint8_t stage14_brute_count(unsigned index) { return stage14_data.brute_counts[fault_index("stage14_brute_count", "index", index, STAGE14_BRUTE_COUNTS)]; }
uint8_t stage14_brute_substate(unsigned index) { return stage14_data.brute_substates[fault_index("stage14_brute_substate", "index", index, STAGE14_BRUTE_SUBSTATES)]; }
uint8_t stage14_block_height(unsigned index) { return stage14_data.block_heights[fault_index("stage14_block_height", "index", index, STAGE14_BLOCK_HEIGHTS)]; }
uint8_t stage14_column_first(unsigned index) { return stage14_data.column_firsts[fault_index("stage14_column_first", "index", index, STAGE14_COLUMN_FIRSTS)]; }
uint8_t stage14_column_row(unsigned index) { return stage14_data.column_rows[fault_index("stage14_column_row", "index", index, STAGE14_COLUMN_ROWS)]; }
uint8_t stage14_column_tile_kind(unsigned index) { return stage14_data.column_tile_kinds[fault_index("stage14_column_tile_kind", "index", index, STAGE14_COLUMN_TILES)]; }
uint8_t stage14_blank_entry_kind(void) { return stage14_data.blank_entry_kind; }
uint8_t stage14_crystal_entry_kind(void) { return stage14_data.crystal_entry_kind; }
uint8_t stage14_column_tile(unsigned index) { return stage14_data.column_tiles[fault_index("stage14_column_tile", "index", index, STAGE14_COLUMN_TILES)]; }
int8_t stage14_lift_push_x(unsigned index) { return stage14_data.lift_push_xs[fault_index("stage14_lift_push_x", "index", index, STAGE14_PAIR)]; }
uint8_t stage14_lift_reach(unsigned index) { return stage14_data.lift_reachs[fault_index("stage14_lift_reach", "index", index, STAGE14_LIFT_REACHS)]; }

/* The picks are 0 to 3 (the start argument's bit and the side of the player: calls_b33.c:289); the table ($CF6B) holds two bytes and
   the original's picks 2 and 3 read the two bytes after it, the first word of the push table ($CF6D): conveyor_reach_past. */
uint8_t stage14_conveyor_reach(unsigned index)
{
    if (index >= STAGE14_PAIR)
        return stage14_data.conveyor_reach_past[fault_index("stage14_conveyor_reach", "index", index - STAGE14_PAIR, STAGE14_CONVEYOR_PAST)];
    return stage14_data.conveyor_reachs[index];
}

uint8_t stage14_delay_wait(unsigned index) { return stage14_data.delay_waits[fault_index("stage14_delay_wait", "index", index, STAGE14_DELAY_WAITS)]; }
uint8_t stage14_chain_height(unsigned index) { return stage14_data.chain_heights[fault_index("stage14_chain_height", "index", index, STAGE14_CHAIN_HEIGHTS)]; }
uint8_t stage14_lift_height(unsigned index) { return stage14_data.lift_heights[fault_index("stage14_lift_height", "index", index, STAGE14_LIFT_HEIGHTS)]; }

Stage14Point stage14_dragon_point(unsigned start_arg) { return stage14_data.dragon_points[fault_index("stage14_dragon_point", "index", start_arg, STAGE14_PAIR)]; }
int16_t stage14_dragon_toss_vx(unsigned start_arg) { return stage14_data.dragon_toss_vxs[fault_index("stage14_dragon_toss_vx", "index", start_arg, STAGE14_PAIR)]; }
int16_t stage14_brute_walk_vx(unsigned direction) { return stage14_data.brute_walk_vxs[fault_index("stage14_brute_walk_vx", "index", direction, STAGE14_PAIR)]; }
int16_t stage14_brute_lunge_vx(unsigned facing) { return stage14_data.brute_lunge_vxs[fault_index("stage14_brute_lunge_vx", "index", facing, STAGE14_PAIR)]; }
int16_t stage14_brute_slide_vx(unsigned facing) { return stage14_data.brute_slide_vxs[fault_index("stage14_brute_slide_vx", "index", facing, STAGE14_PAIR)]; }
int16_t stage14_brute_slide_ease(unsigned facing) { return stage14_data.brute_slide_eases[fault_index("stage14_brute_slide_ease", "index", facing, STAGE14_PAIR)]; }
MapPlace stage14_crystal_place(unsigned step) { return stage14_data.crystal_places[fault_index("stage14_crystal_place", "index", step, STAGE14_CRYSTAL_CELLS)]; }
int16_t stage14_lift_vy(unsigned direction) { return stage14_data.lift_vys[fault_index("stage14_lift_vy", "index", direction, STAGE14_PAIR)]; }

/* The side is 1 or 2 (its place 0 over 2): the table's two words, the first word at $CF6D being the reach table's past bytes. */
int16_t stage14_conveyor_push(unsigned side)
{
    return stage14_data.conveyor_pushes[fault_index("stage14_conveyor_push", "index", side - 1u, STAGE14_PAIR)];
}

/* The word at start argument + 2 for the far half (the original added 4 to the byte place of twice the argument). */
int16_t stage14_lift_push(unsigned start_arg, bool far_half)
{
    return stage14_data.lift_pushes[fault_index("stage14_lift_push", "index", start_arg + (far_half ? 2u : 0u), STAGE14_LIFT_PUSHES)];
}

Stage14BlockBox stage14_block_partner_box(unsigned frame_less_57)
{
    return stage14_data.block_partner_boxes[fault_index("stage14_block_partner_box", "index", frame_less_57, STAGE14_BLOCK_PARTNERS)];
}

Stage14Speed stage14_fall_offset(unsigned start_arg)
{
    return stage14_data.fall_offsets[fault_index("stage14_fall_offset", "index", start_arg, STAGE14_FALL_OFFSETS)];
}

uint8_t stage14_copy_frame(unsigned step)
{
    return stage14_data.copy_steps[fault_index("stage14_copy_frame", "index", step, STAGE14_COPY_STEPS)].frame;
}

uint8_t stage14_copy_hold(unsigned step)
{
    if (step == STAGE14_COPY_STEPS)             /* the end pair: its hold is 0 */
        return 0;
    return stage14_data.copy_steps[fault_index("stage14_copy_hold", "index", step, STAGE14_COPY_STEPS)].hold;
}
