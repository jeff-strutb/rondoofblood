/*
 * stage4_s3_tables.c: the readers of stage 4's third slice's tables (stage4_s3_tables.h), over the tables as the game holds them
 * (stage4_s3_data.h, written by tools/tablegen). Each indexes as the original's code did: by the mask or the constant its caller
 * gives.
 */
#include "data/stage4_s3_data.h"
#include "data/stage4_s3_tables.h"
#include "data/data_internal.h"

FrameList stage4_s3_list(Stage4S3List list)
{
    return stage4_s3_data.lists[list];
}

uint8_t stage4_s3_segment_frame(unsigned number)
{
    return stage4_s3_data.segment_frames[data_index(number, 6u, __func__)];
}

uint16_t stage4_s3_segment_pull(unsigned half)
{
    return stage4_s3_data.segment_pulls[data_index(half, 4u, __func__)];
}

uint8_t stage4_s3_emit_kind(unsigned count)
{
    return stage4_s3_data.emit_kinds[count & 7u];
}

uint8_t stage4_s3_ghost_lives(unsigned pick)
{
    return stage4_s3_data.ghost_lives[data_index(pick, 4u, __func__)];
}

uint8_t stage4_s3_ghost_place_x(unsigned pick)
{
    return stage4_s3_data.ghost_place_x[data_index(pick, 8u, __func__)];
}

uint8_t stage4_s3_ghost_place_y(unsigned pick)
{
    return stage4_s3_data.ghost_place_y[data_index(pick, 4u, __func__)];
}

uint16_t stage4_s3_scroll_shift(unsigned direction)
{
    return stage4_s3_data.scroll_shifts[direction & 1u];
}

/* The word of the pick (0 to 7). */
uint16_t stage4_s3_ghost_leap(unsigned pick)
{
    return stage4_s3_data.ghost_leaps[data_index(pick, 8u, __func__)];
}

uint16_t stage4_s3_walk_speed(unsigned facing_left)
{
    return stage4_s3_data.walk_speeds[data_index(facing_left, 2u, __func__)];
}

uint8_t stage4_s3_attack_choice(unsigned pick)
{
    return stage4_s3_data.attack_choices[data_index(pick, 16u, __func__)];
}

uint16_t stage4_s3_leap_walk_speed(unsigned facing_left)
{
    return stage4_s3_data.leap_walk_speeds[data_index(facing_left, 2u, __func__)];
}

uint16_t stage4_s3_bounce(unsigned bounce)
{
    return stage4_s3_data.bounces[bounce & 1u];
}

uint16_t stage4_s3_leap_slow(unsigned facing_left)
{
    return stage4_s3_data.leap_slows[facing_left & 1u];
}

uint16_t stage4_s3_bone_speed(unsigned facing_left)
{
    return stage4_s3_data.bone_speeds[data_index(facing_left, 2u, __func__)];
}

Stage4S3Edge stage4_s3_edge_side(unsigned side)
{
    return stage4_s3_data.edge_sides[side & 1u];
}

uint8_t stage4_s3_edge_row(unsigned pick)
{
    return stage4_s3_data.edge_rows[data_index(pick, 4u, __func__)];
}
