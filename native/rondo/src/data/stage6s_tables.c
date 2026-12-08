/*
 * stage6s_tables.c: the readers of stage 6's secret route's objects' tables (stage6s_tables.h), over the tables as the game holds
 * them (stage6s_data.h, written by tools/tablegen). Each table has its length on the disc (stage6s_data.h); a reader given an index
 * outside it prints its name, the index and the limit, and stops. The two hit-box readers keep the original's byte offset, which
 * wraps at 64 rows, as frames $42 to $4D of the boss reach it.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage6s_data.h"
#include "data/stage6s_tables.h"
#include "data/data_internal.h"

/* The index if it is inside the table; else the reader's name, the index and the limit, and the game stops. */
static unsigned inside(unsigned index, unsigned count, const char *reader)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

FrameList stage6s_list(Stage6sList list)
{
    return stage6s_data.lists[list];
}

Stage6sScatter stage6s_scatter(unsigned n)
{
    return stage6s_data.scatters[inside(n, 24, __func__)];
}

uint16_t stage6s_shake(unsigned phase)
{
    return stage6s_data.shakes[data_index(phase, 4u, __func__)];
}

uint16_t stage6s_column_shake(unsigned phase)
{
    return stage6s_data.column_shakes[data_index(phase, 4u, __func__)];
}

uint8_t stage6s_wall_dy(unsigned cracks)
{
    return stage6s_data.wall_cracks[inside(cracks, 3, __func__)].first;
}

uint8_t stage6s_wall_frame(unsigned cracks)
{
    return stage6s_data.wall_cracks[inside(cracks, 3, __func__)].second;
}

int16_t stage6s_wall_piece_vx(unsigned side)
{
    return stage6s_data.wall_piece_vxs[inside(side, 2, __func__)];
}

int16_t stage6s_flame_vx(unsigned facing_left)
{
    return stage6s_data.flame_vxs[inside(facing_left, 2, __func__)];
}

uint8_t stage6s_flame_half_w(uint8_t frame_less_one)
{
    return stage6s_data.flame_sizes[inside(frame_less_one, 2, __func__)].first;
}

uint8_t stage6s_flame_half_h(uint8_t frame_less_one)
{
    return stage6s_data.flame_sizes[inside(frame_less_one, 2, __func__)].second;
}

int16_t stage6s_leap_vx(unsigned facing_left)
{
    return stage6s_data.leap_vxs[inside(facing_left, 2, __func__)];
}

Stage6sSpeed stage6s_leap_speed(unsigned n)
{
    return stage6s_data.leap_speeds[inside(n, 5, __func__)];
}

/* wrong: the original's byte offset (four times the frame less 1) wraps at 64 rows, and the table has 77 (frames up to $4D): frames $42 and up read
   rows 0 on. The wrap is kept, as frames $42 to $4D of the boss are reachable. */
/* The original masks here: object/enemies_l8_st19.c:1220 (the row is the byte of the frame difference shifted left twice, so bits 6 and 7 fall off (64 rows)). */
Stage6sHitbox stage6s_follower_hitbox(uint8_t frame_less_one)
{
    return stage6s_data.follower_hitboxes[frame_less_one & 0x3Fu];
}

uint8_t stage6s_column_frame(unsigned bit)
{
    return stage6s_data.column_frames[data_index(bit, 2u, __func__)];
}

uint8_t stage6s_block_wait(unsigned arg)
{
    return stage6s_data.block_waits[inside(arg, 13, __func__)];
}

/* Patterns 0 to 6 and words 0 to 63: the loops of object/stage6s_kinds.c dissolve. */
TileWord stage6s_dissolve_word(unsigned pattern, unsigned word)
{
    return stage6s_data.dissolve[data_index(pattern, STAGE6S_DISSOLVE_PATTERNS, __func__)][data_index(word, STAGE6S_DISSOLVE_WORDS, __func__)];
}

MapPlace stage6s_floor_place(uint8_t place)
{
    return stage6s_data.floor_places[place];
}

/* ---- the boss ---- */

FrameList stage6s_boss_list(Stage6sBossList list)
{
    return stage6s_data.boss_lists[list];
}

uint8_t stage6s_boss_faces(uint8_t state)
{
    return stage6s_data.boss_faces[inside(state, 24, __func__)];
}

uint8_t stage6s_boss_damage_row(uint8_t state)
{
    return stage6s_data.boss_damage_rows[inside(state, 16, __func__)];
}

uint8_t stage6s_boss_staggers(uint8_t state)
{
    return stage6s_data.boss_staggers[inside(state, 16, __func__)];
}

/* wrong: the original's byte offset (four times the frame less 1) wraps at 64 rows, and the table has 77 (frames up to $4D): frames $42 and up read
   rows 0 on. The wrap is kept, as frames $42 to $4D of the boss are reachable. */
Stage6sHitbox stage6s_boss_hitbox(uint8_t frame_less_one)
{
    return stage6s_data.boss_hitboxes[frame_less_one & 0x3Fu];
}

uint8_t stage6s_boss_wake_frame(unsigned step)
{
    return stage6s_data.boss_wake_steps[inside(step, STAGE6S_WAKE_STEPS, __func__)].frame;
}

uint8_t stage6s_boss_wake_script(unsigned step)
{
    return stage6s_data.boss_wake_steps[inside(step, STAGE6S_WAKE_STEPS, __func__)].script;
}

uint8_t stage6s_boss_wake_wait(unsigned step)
{
    return stage6s_data.boss_wake_steps[inside(step, STAGE6S_WAKE_STEPS, __func__)].wait;
}

int8_t stage6s_boss_walk_speed(unsigned direction)
{
    return stage6s_data.boss_walk_speeds[inside(direction, 2, __func__)];
}

uint8_t stage6s_boss_walk_length(unsigned count)
{
    return stage6s_data.boss_walk_lengths[data_index(count, 4u, __func__)];
}

uint8_t stage6s_boss_move_pick(uint8_t row_and_random)
{
    return stage6s_data.boss_move_picks[inside(row_and_random, 53, __func__)];
}

uint8_t stage6s_boss_move_state(unsigned pick)
{
    return stage6s_data.boss_move_states[inside(pick, 5, __func__)];
}

Stage6sSpeed stage6s_boss_leap(unsigned distance_step)
{
    return stage6s_data.boss_leaps[inside(distance_step, 8, __func__)];
}

int8_t stage6s_boss_charge_step(unsigned facing_left)
{
    return stage6s_data.boss_charge_steps[inside(facing_left, 2, __func__)];
}

int16_t stage6s_boss_charge_run_vx(unsigned facing_left)
{
    return stage6s_data.boss_charge_run_vxs[inside(facing_left, 2, __func__)];
}

int16_t stage6s_boss_stomp_hop_vx(unsigned facing_left)
{
    return stage6s_data.boss_stomp_hop_vxs[inside(facing_left, 2, __func__)];
}

int8_t stage6s_boss_jab_step(unsigned facing_left)
{
    return stage6s_data.boss_jab_steps[inside(facing_left, 2, __func__)];
}

int16_t stage6s_boss_struck_vx(unsigned facing_left)
{
    return stage6s_data.boss_struck_vxs[inside(facing_left, 2, __func__)];
}

int16_t stage6s_boss_stagger_vx(unsigned facing_left)
{
    return stage6s_data.boss_stagger_vxs[inside(facing_left, 2, __func__)];
}

int16_t stage6s_boss_topple_vx(unsigned facing_left)
{
    return stage6s_data.boss_topple_vxs[inside(facing_left, 2, __func__)];
}

int16_t stage6s_boss_bounce_vy(unsigned count)
{
    return stage6s_data.boss_bounce_vys[inside(count, 3, __func__)];
}

/* Counts 0 to 15: the loop over STAGE6S_BOSS_THROWS (object/stage6s_boss.c). */
uint8_t stage6s_boss_throw_count(unsigned n)
{
    return stage6s_data.boss_throw_counts[data_index(n, STAGE6S_BOSS_THROWS, __func__)];
}

int16_t stage6s_boss_throw_vx(unsigned n)
{
    return stage6s_data.boss_throw_vxs[data_index(n, STAGE6S_BOSS_THROWS, __func__)];
}

int16_t stage6s_boss_throw_vy(unsigned n)
{
    return stage6s_data.boss_throw_vys[data_index(n, STAGE6S_BOSS_THROWS, __func__)];
}

/* The frame less $48 below 3 (object/stage6s_boss.c passes it only then). */
uint8_t stage6s_boss_collapse_script(unsigned n)
{
    return stage6s_data.boss_collapse_scripts[data_index(n, STAGE6S_COLLAPSE_SCRIPTS, __func__)];
}

uint8_t stage6s_slam_mark_kind(void)
{
    return stage6s_data.slam_mark_kind;
}

uint8_t stage6s_floor_blank_kind(void)
{
    return stage6s_data.floor_blank_kind;
}

MapPlace stage6s_slam_place(uint8_t column)
{
    return stage6s_data.slam_places[inside(column, 64, __func__)];
}
