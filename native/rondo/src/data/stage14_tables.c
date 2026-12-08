/*
 * stage14_tables.c: the readers of zStage 14's objects' tables (stage14_tables.h), over the tables as the game holds them
 * (stage14_data.h, written by tools/tablegen). Each table has the entries the original's layout gives it (stage14_data.h names each
 * count): an index the table has no entry for stops the run, naming the reader, the index and the count.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage14_data.h"
#include "data/stage14_tables.h"

/* An index a table has no entry for: one the game does not give (tools/tablegen gen_stage14.c names the picks each list is written for). */
static unsigned within(unsigned index, unsigned count, const char *reader)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

FrameList stage14_list(Stage14List which)
{
    return stage14_data.lists[which];
}

FrameList stage14_lift_list(unsigned arg)
{
    return stage14_data.lift_lists[within(arg, STAGE14_LIFT_LISTS, "stage14_lift_list")];
}

uint16_t stage14_point_x(unsigned point) { return stage14_data.points[within(point, STAGE14_POINTS, "stage14_point_x")].x; }
uint16_t stage14_point_y(unsigned point) { return stage14_data.points[within(point, STAGE14_POINTS, "stage14_point_y")].y; }
int16_t stage14_scatter_step(unsigned facing) { return stage14_data.scatter_steps[within(facing, STAGE14_PAIR, "stage14_scatter_step")]; }
uint8_t stage14_scatter_angle(unsigned facing) { return stage14_data.scatter_angles[within(facing, STAGE14_PAIR, "stage14_scatter_angle")]; }
uint8_t stage14_scatter_heading(unsigned facing) { return stage14_data.scatter_headings[within(facing, STAGE14_PAIR, "stage14_scatter_heading")]; }
int16_t stage14_piece_vx(unsigned pick) { return stage14_data.piece_speeds[within(pick, STAGE14_PIECE_PICKS, "stage14_piece_vx")].vx; }
int16_t stage14_piece_vy(unsigned pick) { return stage14_data.piece_speeds[within(pick, STAGE14_PIECE_PICKS, "stage14_piece_vy")].vy; }

/* The pointer table's entry of the crawler's list number: 0 to 3. */
FrameList stage14_face_list(unsigned index)
{
    return stage14_data.face_lists[within(index, STAGE14_FACE_LISTS, "stage14_face_list")];
}

int16_t stage14_drift_speed(unsigned side) { return stage14_data.drift_speeds[within(side, STAGE14_PAIR, "stage14_drift_speed")]; }
uint8_t stage14_throw_wait(unsigned count) { return stage14_data.throw_waits[within(count, STAGE14_THROW_WAITS, "stage14_throw_wait")]; }
int16_t stage14_leap_across_speed(unsigned index) { return stage14_data.leap_across_speeds[within(index, STAGE14_PAIR, "stage14_leap_across_speed")]; }

Stage14Fragment stage14_fragment(unsigned piece)
{
    return stage14_data.fragments[within(piece, STAGE14_FRAGMENTS, "stage14_fragment")];
}

int16_t stage14_leap_vx(unsigned pick) { return stage14_data.leap_speeds[within(pick, STAGE14_LEAP_PICKS, "stage14_leap_vx")]; }

FrameList stage14_toss_list(unsigned index)
{
    return stage14_data.toss_lists[within(index, STAGE14_TOSS_LISTS, "stage14_toss_list")];
}

int16_t stage14_pace_speed(unsigned facing) { return stage14_data.pace_speeds[within(facing, STAGE14_PAIR, "stage14_pace_speed")]; }
int16_t stage14_walk_speed(unsigned side) { return stage14_data.walk_speeds[within(side, STAGE14_PAIR, "stage14_walk_speed")]; }

FrameList stage14_walk_list(unsigned index)
{
    return stage14_data.walk_lists[within(index, STAGE14_WALK_LISTS, "stage14_walk_list")];
}

uint8_t stage14_walker_sound(unsigned pick) { return stage14_data.walker_sounds[within(pick, STAGE14_PAIR, "stage14_walker_sound")]; }
uint8_t stage14_walker_health(unsigned pick) { return stage14_data.walker_healths[within(pick, STAGE14_WALKER_HEALTHS, "stage14_walker_health")]; }

Stage14Row stage14_row(unsigned pick)
{
    return stage14_data.rows[within(pick, STAGE14_PAIR, "stage14_row")];
}

Stage14Box stage14_partner_box(unsigned frame_less_10)
{
    return stage14_data.partner_boxes[within(frame_less_10, STAGE14_PARTNER_FRAMES, "stage14_partner_box")];
}

int16_t stage14_hop_step(unsigned facing) { return stage14_data.hop_steps[within(facing, STAGE14_PAIR, "stage14_hop_step")]; }
int16_t stage14_hop_vx(unsigned pick) { return stage14_data.hop_speeds[within(pick, STAGE14_HOP_PICKS, "stage14_hop_vx")]; }
int16_t stage14_shard_vx(unsigned arg) { return stage14_data.shard_speeds[within(arg, STAGE14_SHARDS, "stage14_shard_vx")].vx; }
int16_t stage14_shard_vy(unsigned arg) { return stage14_data.shard_speeds[within(arg, STAGE14_SHARDS, "stage14_shard_vy")].vy; }
int16_t stage14_shed_vx(unsigned arg) { return stage14_data.shed_speeds[within(arg, STAGE14_SHARDS, "stage14_shed_vx")].vx; }
int16_t stage14_shed_vy(unsigned arg) { return stage14_data.shed_speeds[within(arg, STAGE14_SHARDS, "stage14_shed_vy")].vy; }

uint8_t stage14_dragon_facing(unsigned index) { return stage14_data.dragon_facings[within(index, STAGE14_PAIR, "stage14_dragon_facing")]; }
uint8_t stage14_dragon_aim_spread(unsigned index) { return stage14_data.dragon_aim_spreads[within(index, STAGE14_PAIR, "stage14_dragon_aim_spread")]; }
bool stage14_dragon_hit_allowed(unsigned index) { return stage14_data.dragon_hit_alloweds[within(index, STAGE14_DRAGON_STATES, "stage14_dragon_hit_allowed")]; }
bool stage14_dragon_side_allowed(unsigned index) { return stage14_data.dragon_side_alloweds[within(index, STAGE14_DRAGON_STATES, "stage14_dragon_side_allowed")]; }
uint8_t stage14_bat_heading(unsigned index) { return stage14_data.bat_headings[within(index, STAGE14_BAT_SLOTS, "stage14_bat_heading")]; }
uint8_t stage14_bat_turn(unsigned index) { return stage14_data.bat_turns[within(index, STAGE14_PAIR, "stage14_bat_turn")]; }
int8_t stage14_hold_target(unsigned index) { return stage14_data.hold_targets[within(index, STAGE14_HOLD_TARGETS, "stage14_hold_target")]; }
int8_t stage14_hold_step(unsigned index) { return stage14_data.hold_steps[within(index, STAGE14_PAIR, "stage14_hold_step")]; }
bool stage14_brute_face_state(unsigned index) { return stage14_data.brute_face_states[within(index, STAGE14_BRUTE_STATES, "stage14_brute_face_state")]; }
uint8_t stage14_brute_count(unsigned index) { return stage14_data.brute_counts[within(index, STAGE14_BRUTE_COUNTS, "stage14_brute_count")]; }
uint8_t stage14_brute_substate(unsigned index) { return stage14_data.brute_substates[within(index, STAGE14_BRUTE_SUBSTATES, "stage14_brute_substate")]; }
uint8_t stage14_block_height(unsigned index) { return stage14_data.block_heights[within(index, STAGE14_BLOCK_HEIGHTS, "stage14_block_height")]; }
uint8_t stage14_column_first(unsigned index) { return stage14_data.column_firsts[within(index, STAGE14_COLUMN_FIRSTS, "stage14_column_first")]; }
uint8_t stage14_column_row(unsigned index) { return stage14_data.column_rows[within(index, STAGE14_COLUMN_ROWS, "stage14_column_row")]; }
uint8_t stage14_column_tile_kind(unsigned index) { return stage14_data.column_tile_kinds[within(index, STAGE14_COLUMN_TILES, "stage14_column_tile_kind")]; }
uint8_t stage14_blank_entry_kind(void) { return stage14_data.blank_entry_kind; }
uint8_t stage14_crystal_entry_kind(void) { return stage14_data.crystal_entry_kind; }
uint8_t stage14_column_tile(unsigned index) { return stage14_data.column_tiles[within(index, STAGE14_COLUMN_TILES, "stage14_column_tile")]; }
int8_t stage14_lift_push_x(unsigned index) { return stage14_data.lift_push_xs[within(index, STAGE14_PAIR, "stage14_lift_push_x")]; }
uint8_t stage14_lift_reach(unsigned index) { return stage14_data.lift_reachs[within(index, STAGE14_LIFT_REACHS, "stage14_lift_reach")]; }

/* The picks are 0 to 3 (the start argument's bit and the side of the player: calls_b33.c:289); the table ($CF6B) holds two bytes and
   the original's picks 2 and 3 read the two bytes after it, the first word of the push table ($CF6D): conveyor_reach_past. */
uint8_t stage14_conveyor_reach(unsigned index)
{
    if (index >= STAGE14_PAIR)
        return stage14_data.conveyor_reach_past[within(index - STAGE14_PAIR, STAGE14_CONVEYOR_PAST, "stage14_conveyor_reach")];
    return stage14_data.conveyor_reachs[index];
}

uint8_t stage14_delay_wait(unsigned index) { return stage14_data.delay_waits[within(index, STAGE14_DELAY_WAITS, "stage14_delay_wait")]; }
uint8_t stage14_chain_height(unsigned index) { return stage14_data.chain_heights[within(index, STAGE14_CHAIN_HEIGHTS, "stage14_chain_height")]; }
uint8_t stage14_lift_height(unsigned index) { return stage14_data.lift_heights[within(index, STAGE14_LIFT_HEIGHTS, "stage14_lift_height")]; }

Stage14Point stage14_dragon_point(unsigned start_arg) { return stage14_data.dragon_points[within(start_arg, STAGE14_PAIR, "stage14_dragon_point")]; }
int16_t stage14_dragon_toss_vx(unsigned start_arg) { return stage14_data.dragon_toss_vxs[within(start_arg, STAGE14_PAIR, "stage14_dragon_toss_vx")]; }
int16_t stage14_brute_walk_vx(unsigned direction) { return stage14_data.brute_walk_vxs[within(direction, STAGE14_PAIR, "stage14_brute_walk_vx")]; }
int16_t stage14_brute_lunge_vx(unsigned facing) { return stage14_data.brute_lunge_vxs[within(facing, STAGE14_PAIR, "stage14_brute_lunge_vx")]; }
int16_t stage14_brute_slide_vx(unsigned facing) { return stage14_data.brute_slide_vxs[within(facing, STAGE14_PAIR, "stage14_brute_slide_vx")]; }
int16_t stage14_brute_slide_ease(unsigned facing) { return stage14_data.brute_slide_eases[within(facing, STAGE14_PAIR, "stage14_brute_slide_ease")]; }
MapPlace stage14_crystal_place(unsigned step) { return stage14_data.crystal_places[within(step, STAGE14_CRYSTAL_CELLS, "stage14_crystal_place")]; }
int16_t stage14_lift_vy(unsigned direction) { return stage14_data.lift_vys[within(direction, STAGE14_PAIR, "stage14_lift_vy")]; }

/* The side is 1 or 2 (its place 0 over 2): the table's two words, the first word at $CF6D being the reach table's past bytes. */
int16_t stage14_conveyor_push(unsigned side)
{
    return stage14_data.conveyor_pushes[within(side - 1u, STAGE14_PAIR, "stage14_conveyor_push")];
}

/* The word at start argument + 2 for the far half (the original added 4 to the byte place of twice the argument). */
int16_t stage14_lift_push(unsigned start_arg, bool far_half)
{
    return stage14_data.lift_pushes[within(start_arg + (far_half ? 2u : 0u), STAGE14_LIFT_PUSHES, "stage14_lift_push")];
}

Stage14BlockBox stage14_block_partner_box(unsigned frame_less_57)
{
    return stage14_data.block_partner_boxes[within(frame_less_57, STAGE14_BLOCK_PARTNERS, "stage14_block_partner_box")];
}

Stage14Speed stage14_fall_offset(unsigned start_arg)
{
    return stage14_data.fall_offsets[within(start_arg, STAGE14_FALL_OFFSETS, "stage14_fall_offset")];
}

uint8_t stage14_copy_frame(unsigned step)
{
    return stage14_data.copy_steps[within(step, STAGE14_COPY_STEPS, "stage14_copy_frame")].frame;
}

uint8_t stage14_copy_hold(unsigned step)
{
    if (step == STAGE14_COPY_STEPS)             /* the end pair: its hold is 0 */
        return 0;
    return stage14_data.copy_steps[within(step, STAGE14_COPY_STEPS, "stage14_copy_hold")].hold;
}
