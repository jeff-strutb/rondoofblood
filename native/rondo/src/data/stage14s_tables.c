/*
 * stage14s_tables.c: the readers of stage 14's secret route's objects' tables (stage14s_tables.h), over the tables as the game
 * holds them (stage14s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where
 * it took one, so a reader gives what the original read for every index the game can pass.
 */
#include "data/stage14s_data.h"
#include "data/stage14s_tables.h"

FrameList stage14s_boss_list(Stage14sBossList list)
{
    return stage14s_data.boss_lists[list];
}

/* The cry cues are numbered 0 to 4 (object/stage14s_boss.c). */
uint8_t stage14s_boss_cry_count(unsigned n) { return stage14s_data.boss_cry_counts[n % STAGE14S_CRIES]; }
uint8_t stage14s_boss_cry_script(unsigned n) { return stage14s_data.boss_cry_scripts[n % STAGE14S_CRIES]; }

/* Four bytes a point at four times it, in a byte. */
uint16_t stage14s_boss_point_x(unsigned n) { return stage14s_data.boss_points[n & 0x3Fu].x; }
uint16_t stage14s_boss_point_y(unsigned n) { return stage14s_data.boss_points[n & 0x3Fu].y; }
uint8_t stage14s_boss_call_kind(unsigned n) { return stage14s_data.boss_call_kinds[n & 0xFFu]; }
int16_t stage14s_boss_recoil_vx(unsigned facing_left) { return stage14s_data.boss_recoil_vx[facing_left & 0x7Fu]; }

FrameList stage14s_list(Stage14sList list)
{
    return stage14s_data.lists[list];
}

int16_t stage14s_spit_vx(unsigned pick) { return stage14s_data.spit_vx[pick & 3u]; }
int16_t stage14s_spit_vy(unsigned pick) { return stage14s_data.spit_vy[pick & 3u]; }
uint8_t stage14s_arm_step(unsigned frame_less_0c) { return stage14s_data.arm_steps[frame_less_0c & 0xFFu]; }
uint8_t stage14s_segment_wait(unsigned n) { return stage14s_data.segment_waits[n & 0xFFu]; }
uint8_t stage14s_segment_frame(unsigned n) { return stage14s_data.segment_frames[n & 0xFFu]; }
int16_t stage14s_hand_step(unsigned n) { return stage14s_data.hand_steps[n & 0xFFu]; }
uint8_t stage14s_pull_ease(unsigned negative) { return stage14s_data.pull_ease[negative & 1u]; }
uint8_t stage14s_shard_frame(unsigned arg) { return stage14s_data.shard_frames[arg & 0xFFu]; }

/* Four bytes a start argument at four times it, in a byte. */
int16_t stage14s_shard_vx(unsigned arg) { return stage14s_data.shard_speeds[arg & 0x3Fu].vx; }
int16_t stage14s_shard_vy(unsigned arg) { return stage14s_data.shard_speeds[arg & 0x3Fu].vy; }

/* The patterns walked are 0 to 9 (g.stream_count is set to $000A, object/stage14s_boss.c), each of 64 words. */
TileWord stage14s_boss_pattern_word(unsigned pattern, unsigned word)
{
    return stage14s_data.boss_patterns[pattern % STAGE14S_BOSS_PATTERNS][word % STAGE14S_BOSS_PATTERN_WORDS];
}
