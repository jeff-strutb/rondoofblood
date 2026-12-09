/*
 * stage14s_tables.c: the readers of stage 14's secret route's objects' tables (stage14s_tables.h), over the tables as the game
 * holds them (stage14s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where
 * it took one, so a reader gives what the original read for every index the game can pass.
 */
#include "data/stage14s_data.h"
#include "data/stage14s_tables.h"
#include "data/data_internal.h"
#include "system/fault.h"

FrameList stage14s_boss_list(Stage14sBossList list)
{
    return stage14s_data.boss_lists[list];
}

/* The cry cues are numbered 0 to 4 (object/stage14s_boss.c). */
uint8_t stage14s_boss_cry_count(unsigned n) { return stage14s_data.boss_cry_counts[data_index(n, STAGE14S_CRIES, __func__)]; }
uint8_t stage14s_boss_cry_script(unsigned n) { return stage14s_data.boss_cry_scripts[data_index(n, STAGE14S_CRIES, __func__)]; }

uint16_t stage14s_boss_point_x(unsigned n) { return stage14s_data.boss_points[fault_index("stage14s_boss_point_x", "index", n, STAGE14S_POINTS)].x; }
uint16_t stage14s_boss_point_y(unsigned n) { return stage14s_data.boss_points[fault_index("stage14s_boss_point_y", "index", n, STAGE14S_POINTS)].y; }
uint8_t stage14s_boss_call_kind(unsigned n) { return stage14s_data.boss_call_kinds[fault_index("stage14s_boss_call_kind", "index", n, STAGE14S_CALL_KINDS)]; }
int16_t stage14s_boss_recoil_vx(unsigned facing_left) { return stage14s_data.boss_recoil_vx[fault_index("stage14s_boss_recoil_vx", "index", facing_left, STAGE14S_PAIR)]; }

FrameList stage14s_list(Stage14sList list)
{
    return stage14s_data.lists[list];
}

int16_t stage14s_spit_vx(unsigned pick) { return stage14s_data.spit_vx[data_index(pick, 4u, __func__)]; }
int16_t stage14s_spit_vy(unsigned pick) { return stage14s_data.spit_vy[data_index(pick, 4u, __func__)]; }
uint8_t stage14s_arm_step(unsigned frame_less_0c) { return stage14s_data.arm_steps[fault_index("stage14s_arm_step", "index", frame_less_0c, STAGE14S_ARM_STEPS)]; }
uint8_t stage14s_segment_wait(unsigned n) { return stage14s_data.segment_waits[fault_index("stage14s_segment_wait", "index", n, STAGE14S_SEGMENTS)]; }
uint8_t stage14s_segment_frame(unsigned n) { return stage14s_data.segment_frames[fault_index("stage14s_segment_frame", "index", n, STAGE14S_SEGMENTS)]; }
int16_t stage14s_hand_step(unsigned n) { return stage14s_data.hand_steps[fault_index("stage14s_hand_step", "index", n, STAGE14S_PAIR)]; }
uint8_t stage14s_pull_ease(unsigned negative) { return stage14s_data.pull_ease[data_index(negative, 2u, __func__)]; }
uint8_t stage14s_shard_frame(unsigned arg) { return stage14s_data.shard_frames[fault_index("stage14s_shard_frame", "index", arg, STAGE14S_SHARDS)]; }

int16_t stage14s_shard_vx(unsigned arg) { return stage14s_data.shard_speeds[fault_index("stage14s_shard_vx", "index", arg, STAGE14S_SHARDS)].vx; }
int16_t stage14s_shard_vy(unsigned arg) { return stage14s_data.shard_speeds[fault_index("stage14s_shard_vy", "index", arg, STAGE14S_SHARDS)].vy; }

/* The patterns walked are 0 to 9 (g.stream_count is set to $000A, object/stage14s_boss.c), each of 64 words. */
TileWord stage14s_boss_pattern_word(unsigned pattern, unsigned word)
{
    return stage14s_data.boss_patterns[data_index(pattern, STAGE14S_BOSS_PATTERNS, __func__)][data_index(word, STAGE14S_BOSS_PATTERN_WORDS, __func__)];
}
