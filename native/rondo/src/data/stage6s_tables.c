/*
 * stage6s_tables.c: the readers of stage 6's secret route's objects' tables (stage6s_tables.h), over the tables as the game holds
 * them (stage6s_data.h, written by tools/tablegen). Each table has its length on the disc (stage6s_data.h); a reader given an index
 * outside it is a fault (system/fault.h), and the reader reads the table's first entry. The two hit-box readers keep the original's
 * byte offset, which wraps at 64 rows, as frames $42 to $4D of the boss reach it.
 */
#include "data/stage6s_data.h"
#include "data/stage6s_tables.h"
#include "data/data_internal.h"
#include "system/fault.h"

FrameList stage6s_list(Stage6sList list)
{
    return stage6s_data.lists[list];
}

Stage6sScatter stage6s_scatter(unsigned n)
{
    return stage6s_data.scatters[fault_index("stage6s_scatter", "index", n, 24)];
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
    return stage6s_data.wall_cracks[fault_index("stage6s_wall_dy", "index", cracks, 3)].first;
}

uint8_t stage6s_wall_frame(unsigned cracks)
{
    return stage6s_data.wall_cracks[fault_index("stage6s_wall_frame", "index", cracks, 3)].second;
}

int16_t stage6s_wall_piece_vx(unsigned side)
{
    return stage6s_data.wall_piece_vxs[fault_index("stage6s_wall_piece_vx", "index", side, 2)];
}

int16_t stage6s_flame_vx(unsigned facing_left)
{
    return stage6s_data.flame_vxs[fault_index("stage6s_flame_vx", "index", facing_left, 2)];
}

uint8_t stage6s_flame_half_w(uint8_t frame_less_one)
{
    return stage6s_data.flame_sizes[fault_index("stage6s_flame_half_w", "index", frame_less_one, 2)].first;
}

uint8_t stage6s_flame_half_h(uint8_t frame_less_one)
{
    return stage6s_data.flame_sizes[fault_index("stage6s_flame_half_h", "index", frame_less_one, 2)].second;
}

int16_t stage6s_leap_vx(unsigned facing_left)
{
    return stage6s_data.leap_vxs[fault_index("stage6s_leap_vx", "index", facing_left, 2)];
}

Stage6sSpeed stage6s_leap_speed(unsigned n)
{
    return stage6s_data.leap_speeds[fault_index("stage6s_leap_speed", "index", n, 5)];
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
    return stage6s_data.block_waits[fault_index("stage6s_block_wait", "index", arg, 13)];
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
    return stage6s_data.boss_faces[fault_index("stage6s_boss_faces", "index", state, 24)];
}

uint8_t stage6s_boss_damage_row(uint8_t state)
{
    return stage6s_data.boss_damage_rows[fault_index("stage6s_boss_damage_row", "index", state, 16)];
}

uint8_t stage6s_boss_staggers(uint8_t state)
{
    return stage6s_data.boss_staggers[fault_index("stage6s_boss_staggers", "index", state, 16)];
}

/* wrong: the original's byte offset (four times the frame less 1) wraps at 64 rows, and the table has 77 (frames up to $4D): frames $42 and up read
   rows 0 on. The wrap is kept, as frames $42 to $4D of the boss are reachable. */
Stage6sHitbox stage6s_boss_hitbox(uint8_t frame_less_one)
{
    return stage6s_data.boss_hitboxes[frame_less_one & 0x3Fu];
}

uint8_t stage6s_boss_wake_frame(unsigned step)
{
    return stage6s_data.boss_wake_steps[fault_index("stage6s_boss_wake_frame", "index", step, STAGE6S_WAKE_STEPS)].frame;
}

uint8_t stage6s_boss_wake_script(unsigned step)
{
    return stage6s_data.boss_wake_steps[fault_index("stage6s_boss_wake_script", "index", step, STAGE6S_WAKE_STEPS)].script;
}

uint8_t stage6s_boss_wake_wait(unsigned step)
{
    return stage6s_data.boss_wake_steps[fault_index("stage6s_boss_wake_wait", "index", step, STAGE6S_WAKE_STEPS)].wait;
}

int8_t stage6s_boss_walk_speed(unsigned direction)
{
    return stage6s_data.boss_walk_speeds[fault_index("stage6s_boss_walk_speed", "index", direction, 2)];
}

uint8_t stage6s_boss_walk_length(unsigned count)
{
    return stage6s_data.boss_walk_lengths[data_index(count, 4u, __func__)];
}

uint8_t stage6s_boss_move_pick(uint8_t row_and_random)
{
    return stage6s_data.boss_move_picks[fault_index("stage6s_boss_move_pick", "index", row_and_random, 53)];
}

uint8_t stage6s_boss_move_state(unsigned pick)
{
    return stage6s_data.boss_move_states[fault_index("stage6s_boss_move_state", "index", pick, 5)];
}

Stage6sSpeed stage6s_boss_leap(unsigned distance_step)
{
    return stage6s_data.boss_leaps[fault_index("stage6s_boss_leap", "index", distance_step, 8)];
}

int8_t stage6s_boss_charge_step(unsigned facing_left)
{
    return stage6s_data.boss_charge_steps[fault_index("stage6s_boss_charge_step", "index", facing_left, 2)];
}

int16_t stage6s_boss_charge_run_vx(unsigned facing_left)
{
    return stage6s_data.boss_charge_run_vxs[fault_index("stage6s_boss_charge_run_vx", "index", facing_left, 2)];
}

int16_t stage6s_boss_stomp_hop_vx(unsigned facing_left)
{
    return stage6s_data.boss_stomp_hop_vxs[fault_index("stage6s_boss_stomp_hop_vx", "index", facing_left, 2)];
}

int8_t stage6s_boss_jab_step(unsigned facing_left)
{
    return stage6s_data.boss_jab_steps[fault_index("stage6s_boss_jab_step", "index", facing_left, 2)];
}

int16_t stage6s_boss_struck_vx(unsigned facing_left)
{
    return stage6s_data.boss_struck_vxs[fault_index("stage6s_boss_struck_vx", "index", facing_left, 2)];
}

int16_t stage6s_boss_stagger_vx(unsigned facing_left)
{
    return stage6s_data.boss_stagger_vxs[fault_index("stage6s_boss_stagger_vx", "index", facing_left, 2)];
}

int16_t stage6s_boss_topple_vx(unsigned facing_left)
{
    return stage6s_data.boss_topple_vxs[fault_index("stage6s_boss_topple_vx", "index", facing_left, 2)];
}

int16_t stage6s_boss_bounce_vy(unsigned count)
{
    return stage6s_data.boss_bounce_vys[fault_index("stage6s_boss_bounce_vy", "index", count, 3)];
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
    return stage6s_data.slam_places[fault_index("stage6s_slam_place", "index", column, 64)];
}
