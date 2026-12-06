/*
 * stage14_tables.c: the readers of zStage 14's objects' tables (stage14_tables.h), over the tables as the game holds them
 * (stage14_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took
 * one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage14_data.h"
#include "data/stage14_tables.h"

/* A list a pick reaches that the tables have none for: a pick no table of the game gives (tools/tablegen gen_stage14.c names the
   picks each list is written for). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 14 has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

FrameList stage14_list(Stage14List which)
{
    return stage14_data.lists[which];
}

/* A word at twice the start argument, in a byte. */
FrameList stage14_lift_list(unsigned arg)
{
    return present(stage14_data.lift_lists[arg & 0x7Fu], "walkway", arg & 0x7Fu);
}

/* Four bytes a point, at four times the point, in a byte. */
uint16_t stage14_point_x(unsigned point) { return stage14_data.points[point & 0x3Fu].x; }
uint16_t stage14_point_y(unsigned point) { return stage14_data.points[point & 0x3Fu].y; }
int16_t stage14_scatter_step(unsigned facing) { return stage14_data.scatter_steps[facing & 0xFFu]; }
uint8_t stage14_scatter_angle(unsigned facing) { return stage14_data.scatter_angles[facing & 0xFFu]; }
uint8_t stage14_scatter_heading(unsigned facing) { return stage14_data.scatter_headings[facing & 0xFFu]; }
int16_t stage14_piece_vx(unsigned pick) { return stage14_data.piece_speeds[pick & 0x3Fu].vx; }
int16_t stage14_piece_vy(unsigned pick) { return stage14_data.piece_speeds[pick & 0x3Fu].vy; }

/* The pointer at twice (the index over 2), in a byte. */
FrameList stage14_face_list(unsigned index)
{
    return present(stage14_data.face_lists[(index >> 1) & 0x7Fu], "face", (index >> 1) & 0x7Fu);
}

int16_t stage14_drift_speed(unsigned side) { return stage14_data.drift_speeds[side & 0xFFu]; }
uint8_t stage14_throw_wait(unsigned count) { return stage14_data.throw_waits[count & 0x03u]; }
int16_t stage14_leap_across_speed(unsigned index) { return stage14_data.leap_across_speeds[index & 0xFFu]; }

/* Eight bytes a piece, at eight times the piece, in a byte. */
Stage14Fragment stage14_fragment(unsigned piece)
{
    return stage14_data.fragments[piece & 0x1Fu];
}

int16_t stage14_leap_vx(unsigned pick) { return stage14_data.leap_speeds[pick & 0x7Fu]; }

/* The pointer at twice the index, in a byte. */
FrameList stage14_toss_list(unsigned index)
{
    return present(stage14_data.toss_lists[index & 0x7Fu], "toss", index & 0x7Fu);
}

int16_t stage14_pace_speed(unsigned facing) { return stage14_data.pace_speeds[facing & 0xFFu]; }
int16_t stage14_walk_speed(unsigned side) { return stage14_data.walk_speeds[side & 0xFFu]; }

FrameList stage14_walk_list(unsigned index)
{
    return present(stage14_data.walk_lists[index & 0x7Fu], "walk", index & 0x7Fu);
}

uint8_t stage14_walker_sound(unsigned pick) { return stage14_data.walker_sounds[pick & 0xFFu]; }
uint8_t stage14_walker_health(unsigned pick) { return stage14_data.walker_healths[pick & 0xFFu]; }

/* Two bytes a row, at twice the pick, in a byte. */
Stage14Row stage14_row(unsigned pick)
{
    return stage14_data.rows[pick & 0x7Fu];
}

Stage14Box stage14_partner_box(unsigned frame_less_10)
{
    return stage14_data.partner_boxes[frame_less_10 & 0x7Fu];
}

int16_t stage14_hop_step(unsigned facing) { return stage14_data.hop_steps[facing & 0xFFu]; }
int16_t stage14_hop_vx(unsigned pick) { return stage14_data.hop_speeds[pick & 0x7Fu]; }
int16_t stage14_shard_vx(unsigned arg) { return stage14_data.shard_speeds[arg & 0x3Fu].vx; }
int16_t stage14_shard_vy(unsigned arg) { return stage14_data.shard_speeds[arg & 0x3Fu].vy; }
int16_t stage14_shed_vx(unsigned arg) { return stage14_data.shed_speeds[arg & 0x7Fu].vx; }
int16_t stage14_shed_vy(unsigned arg) { return stage14_data.shed_speeds[arg & 0x7Fu].vy; }

uint8_t stage14_dragon_facing(unsigned index) { return stage14_data.dragon_facings[index & 0xFFu]; }
uint8_t stage14_dragon_aim_spread(unsigned index) { return stage14_data.dragon_aim_spreads[index & 0xFFu]; }
bool stage14_dragon_hit_allowed(unsigned index) { return stage14_data.dragon_hit_alloweds[index & 0xFFu]; }
bool stage14_dragon_side_allowed(unsigned index) { return stage14_data.dragon_side_alloweds[index & 0xFFu]; }
uint8_t stage14_bat_heading(unsigned index) { return stage14_data.bat_headings[index & 0xFFu]; }
uint8_t stage14_bat_turn(unsigned index) { return stage14_data.bat_turns[index & 0xFFu]; }
int8_t stage14_hold_target(unsigned index) { return stage14_data.hold_targets[index & 0xFFu]; }
int8_t stage14_hold_step(unsigned index) { return stage14_data.hold_steps[index & 0xFFu]; }
bool stage14_brute_face_state(unsigned index) { return stage14_data.brute_face_states[index & 0xFFu]; }
uint8_t stage14_brute_count(unsigned index) { return stage14_data.brute_counts[index & 0xFFu]; }
uint8_t stage14_brute_substate(unsigned index) { return stage14_data.brute_substates[index & 0xFFu]; }
uint8_t stage14_block_height(unsigned index) { return stage14_data.block_heights[index & 0xFFu]; }
uint8_t stage14_column_first(unsigned index) { return stage14_data.column_firsts[index & 0xFFu]; }
uint8_t stage14_column_row(unsigned index) { return stage14_data.column_rows[index & 0xFFu]; }
uint8_t stage14_column_tile(unsigned index) { return stage14_data.column_tiles[index & 0xFFu]; }
int8_t stage14_lift_push_x(unsigned index) { return stage14_data.lift_push_xs[index & 0xFFu]; }
uint8_t stage14_lift_reach(unsigned index) { return stage14_data.lift_reachs[index & 0xFFu]; }
uint8_t stage14_conveyor_reach(unsigned index) { return stage14_data.conveyor_reachs[index & 0xFFu]; }
uint8_t stage14_delay_wait(unsigned index) { return stage14_data.delay_waits[index & 0xFFu]; }
uint8_t stage14_chain_height(unsigned index) { return stage14_data.chain_heights[index & 0xFFu]; }
uint8_t stage14_lift_height(unsigned index) { return stage14_data.lift_heights[index & 0xFFu]; }

/* A word at twice the index, in a byte (a point: two words, at four times the start argument). */
Stage14Point stage14_dragon_point(unsigned start_arg) { return stage14_data.dragon_points[start_arg & 0x3Fu]; }
int16_t stage14_dragon_toss_vx(unsigned start_arg) { return stage14_data.dragon_toss_vxs[start_arg & 0x7Fu]; }
int16_t stage14_brute_walk_vx(unsigned direction) { return stage14_data.brute_walk_vxs[direction & 0x7Fu]; }
int16_t stage14_brute_lunge_vx(unsigned facing) { return stage14_data.brute_lunge_vxs[facing & 0x7Fu]; }
int16_t stage14_brute_slide_vx(unsigned facing) { return stage14_data.brute_slide_vxs[facing & 0x7Fu]; }
int16_t stage14_brute_slide_ease(unsigned facing) { return stage14_data.brute_slide_eases[facing & 0x7Fu]; }
uint16_t stage14_crystal_address(unsigned step) { return stage14_data.crystal_addresses[step & 0x7Fu]; }
int16_t stage14_lift_vy(unsigned direction) { return stage14_data.lift_vys[direction & 0x7Fu]; }
int16_t stage14_conveyor_push(unsigned side) { return stage14_data.conveyor_pushes[side & 0x7Fu]; }

/* The word at start argument + 2 for the far half (the original added 4 to the byte place of twice the argument). */
int16_t stage14_lift_push(unsigned start_arg, bool far_half)
{
    return stage14_data.lift_pushes[(start_arg + (far_half ? 2u : 0u)) & 0x7Fu];
}

/* Four bytes a box, at four times the frame less $57, in a byte. */
Stage14BlockBox stage14_block_partner_box(unsigned frame_less_57)
{
    return stage14_data.block_partner_boxes[frame_less_57 & 0x3Fu];
}

/* Two bytes a start argument, at twice it, in a byte. */
Stage14Speed stage14_fall_offset(unsigned start_arg)
{
    return stage14_data.fall_offsets[start_arg & 0x7Fu];
}

/* Two bytes a step, at twice the step, in a byte. */
FrameHold stage14_copy_step(unsigned step)
{
    return stage14_data.copy_steps[step & 0x7Fu];
}
