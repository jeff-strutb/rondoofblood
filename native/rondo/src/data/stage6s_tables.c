/*
 * stage6s_tables.c: the readers of stage 6's secret route's objects' tables (stage6s_tables.h), over the tables as the game holds
 * them (stage6s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one, so a reader gives what the original read for every index the game can pass.
 */
#include "data/stage6s_data.h"
#include "data/stage6s_tables.h"

FrameList stage6s_list(Stage6sList list)
{
    return stage6s_data.lists[list];
}

/* Eight bytes a piece at eight times the piece, in a byte. */
Stage6sScatter stage6s_scatter(unsigned n)
{
    return stage6s_data.scatters[n & 0x1Fu];
}

uint16_t stage6s_shake(unsigned phase)
{
    return stage6s_data.shakes[phase & 3u];
}

uint16_t stage6s_column_shake(unsigned phase)
{
    return stage6s_data.column_shakes[phase & 3u];
}

/* A pair at twice the cracks, in a byte. */
uint8_t stage6s_wall_dy(unsigned cracks)
{
    return stage6s_data.wall_cracks[cracks & 0x7Fu].first;
}

uint8_t stage6s_wall_frame(unsigned cracks)
{
    return stage6s_data.wall_cracks[cracks & 0x7Fu].second;
}

int16_t stage6s_wall_piece_vx(unsigned side)
{
    return stage6s_data.wall_piece_vxs[side & 1u];
}

int16_t stage6s_flame_vx(unsigned facing_left)
{
    return stage6s_data.flame_vxs[facing_left & 0xFFu];
}

/* A pair at twice the frame less 1, in a byte. */
uint8_t stage6s_flame_half_w(uint8_t frame_less_one)
{
    return stage6s_data.flame_sizes[frame_less_one & 0x7Fu].first;
}

uint8_t stage6s_flame_half_h(uint8_t frame_less_one)
{
    return stage6s_data.flame_sizes[frame_less_one & 0x7Fu].second;
}

int16_t stage6s_leap_vx(unsigned facing_left)
{
    return stage6s_data.leap_vxs[facing_left & 0xFFu];
}

/* Four bytes a leaper at four times the number, in a byte. */
Stage6sSpeed stage6s_leap_speed(unsigned n)
{
    return stage6s_data.leap_speeds[n & 0x3Fu];
}

Stage6sHitbox stage6s_follower_hitbox(uint8_t frame_less_one)
{
    return stage6s_data.follower_hitboxes[frame_less_one & 0x3Fu];
}

uint8_t stage6s_column_frame(unsigned bit)
{
    return stage6s_data.column_frames[bit & 1u];
}

uint8_t stage6s_block_wait(unsigned arg)
{
    return stage6s_data.block_waits[arg & 0xFFu];
}

/* Patterns 0 to 6 and words 0 to 63: the loops of object/stage6s_kinds.c dissolve. */
TileWord stage6s_dissolve_word(unsigned pattern, unsigned word)
{
    return stage6s_data.dissolve[pattern % STAGE6S_DISSOLVE_PATTERNS][word % STAGE6S_DISSOLVE_WORDS];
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
    return stage6s_data.boss_faces[state];
}

uint8_t stage6s_boss_damage_row(uint8_t state)
{
    return stage6s_data.boss_damage_rows[state];
}

uint8_t stage6s_boss_staggers(uint8_t state)
{
    return stage6s_data.boss_staggers[state];
}

Stage6sHitbox stage6s_boss_hitbox(uint8_t frame_less_one)
{
    return stage6s_data.boss_hitboxes[frame_less_one & 0x3Fu];
}

/* Four bytes a step at four times the step, in a byte. */
uint8_t stage6s_boss_wake_frame(unsigned step)
{
    return stage6s_data.boss_wake_steps[step & 0x3Fu].frame;
}

uint8_t stage6s_boss_wake_script(unsigned step)
{
    return stage6s_data.boss_wake_steps[step & 0x3Fu].script;
}

uint8_t stage6s_boss_wake_wait(unsigned step)
{
    return stage6s_data.boss_wake_steps[step & 0x3Fu].wait;
}

uint8_t stage6s_boss_walk_vx_high(unsigned direction)
{
    return stage6s_data.boss_walk_vx_highs[direction & 0xFFu];
}

uint8_t stage6s_boss_walk_length(unsigned count)
{
    return stage6s_data.boss_walk_lengths[count & 3u];
}

uint8_t stage6s_boss_move_pick(uint8_t row_and_random)
{
    return stage6s_data.boss_move_picks[row_and_random];
}

uint8_t stage6s_boss_move_state(unsigned pick)
{
    return stage6s_data.boss_move_states[pick & 0xFFu];
}

/* Four bytes a step at four times the distance over 32, in a byte. */
Stage6sSpeed stage6s_boss_leap(unsigned distance_step)
{
    return stage6s_data.boss_leaps[distance_step & 0x3Fu];
}

uint8_t stage6s_boss_charge_step(unsigned facing_left)
{
    return stage6s_data.boss_charge_steps[facing_left & 0xFFu];
}

int16_t stage6s_boss_charge_run_vx(unsigned facing_left)
{
    return stage6s_data.boss_charge_run_vxs[facing_left & 0xFFu];
}

int16_t stage6s_boss_stomp_hop_vx(unsigned facing_left)
{
    return stage6s_data.boss_stomp_hop_vxs[facing_left & 0xFFu];
}

uint8_t stage6s_boss_jab_step(unsigned facing_left)
{
    return stage6s_data.boss_jab_steps[facing_left & 0xFFu];
}

/* A word at twice the facing, in a byte. */
int16_t stage6s_boss_struck_vx(unsigned facing_left)
{
    return stage6s_data.boss_struck_vxs[facing_left & 0x7Fu];
}

int16_t stage6s_boss_stagger_vx(unsigned facing_left)
{
    return stage6s_data.boss_stagger_vxs[facing_left & 0xFFu];
}

int16_t stage6s_boss_topple_vx(unsigned facing_left)
{
    return stage6s_data.boss_topple_vxs[facing_left & 0xFFu];
}

/* A word at twice the count, in a byte. */
int16_t stage6s_boss_bounce_vy(unsigned count)
{
    return stage6s_data.boss_bounce_vys[count & 0x7Fu];
}

/* Counts 0 to 15: the loop over STAGE6S_BOSS_THROWS (object/stage6s_boss.c). */
uint8_t stage6s_boss_throw_count(unsigned n)
{
    return stage6s_data.boss_throw_counts[n % STAGE6S_BOSS_THROWS];
}

int16_t stage6s_boss_throw_vx(unsigned n)
{
    return stage6s_data.boss_throw_vxs[n % STAGE6S_BOSS_THROWS];
}

int16_t stage6s_boss_throw_vy(unsigned n)
{
    return stage6s_data.boss_throw_vys[n % STAGE6S_BOSS_THROWS];
}

/* The frame less $48 below 3 (object/stage6s_boss.c passes it only then). */
uint8_t stage6s_boss_collapse_script(unsigned n)
{
    return stage6s_data.boss_collapse_scripts[n % STAGE6S_COLLAPSE_SCRIPTS];
}

MapPlace stage6s_slam_place(uint8_t column)
{
    return stage6s_data.slam_places[column];
}
