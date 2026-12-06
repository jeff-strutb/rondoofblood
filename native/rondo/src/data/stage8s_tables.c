/*
 * stage8s_tables.c: the readers of stage 8's secret route's objects' tables (stage8s_tables.h), over the tables as the game holds
 * them (stage8s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one, so a reader gives what the original read for every index the game can pass.
 */
#include "data/stage8s_data.h"
#include "data/stage8s_tables.h"

FrameList stage8s_list(Stage8sList list)
{
    return stage8s_data.lists[list];
}

int16_t stage8s_swing_step(unsigned facing_left) { return stage8s_data.swing_steps[facing_left & 0xFFu]; }
int16_t stage8s_swing_vx(unsigned facing_left) { return stage8s_data.swing_vx[facing_left & 0xFFu]; }
uint16_t stage8s_swing_y(unsigned swings) { return stage8s_data.swing_ys[swings & 0x7Fu]; }
uint8_t stage8s_rain_frame(unsigned pick) { return stage8s_data.rain_frames[pick & 3u]; }
uint8_t stage8s_rain_size(unsigned pick) { return stage8s_data.rain_sizes[pick & 3u]; }
int16_t stage8s_rain_vx(unsigned pick) { return stage8s_data.rain_vx[pick & 0x0Fu]; }

/* Four bytes a frame less 1, from the table's start: not wrapped in a byte. */
Stage8sHitbox stage8s_boss_box(uint8_t frame_less_one)
{
    return stage8s_data.boss_boxes[frame_less_one];
}

uint8_t stage8s_bat_angle(unsigned arg) { return stage8s_data.bat_angles[arg & 0xFFu]; }

/* A pair of bytes a start argument at twice it, in a byte. */
int16_t stage8s_shard_step_x(unsigned arg) { return stage8s_data.shard_steps[arg & 0x7Fu].x; }
int16_t stage8s_shard_step_y(unsigned arg) { return stage8s_data.shard_steps[arg & 0x7Fu].y; }

/* Four bytes a start argument at four times it, in a byte. */
Stage8sSpeed stage8s_shard_speed(unsigned arg)
{
    return stage8s_data.shard_speeds[arg & 0x3Fu];
}

int16_t stage8s_shard_bounce(unsigned bounces) { return stage8s_data.shard_bounces[bounces & 0x7Fu]; }

uint8_t stage8s_boss_faces_in(unsigned state) { return stage8s_data.boss_faces[state & 0xFFu]; }

/* The frame less 1 doubled in a byte, then added twice: four bytes a frame, the frame's low seven bits. */
Stage8sHitbox stage8s_boss_own_box(uint8_t frame_less_one)
{
    return stage8s_data.boss_own_boxes[frame_less_one & 0x7Fu];
}

int16_t stage8s_boss_walk_vx(unsigned direction) { return stage8s_data.boss_walk_vx[direction & 0x7Fu]; }
uint8_t stage8s_boss_walk_turn(unsigned state_less_4) { return stage8s_data.boss_walk_turns[state_less_4 & 0xFFu]; }
uint8_t stage8s_boss_walk_wait(unsigned attacks) { return stage8s_data.boss_walk_waits[attacks & 3u]; }
uint8_t stage8s_boss_attack_pick(unsigned index) { return stage8s_data.boss_attack_picks[index & 0xFFu]; }
uint8_t stage8s_boss_attack_step(unsigned pick) { return stage8s_data.boss_attack_steps[pick & 0xFFu]; }
int16_t stage8s_boss_lunge_vx(unsigned facing_left) { return stage8s_data.boss_lunge_vx[facing_left & 0xFFu]; }

Stage8sSpeed stage8s_boss_leap(unsigned distance_eighth)
{
    return stage8s_data.boss_leaps[distance_eighth & 0x3Fu];
}

/* The hold counts are numbered 0 to 2 (object/stage8s_boss.c throw_swingers). */
uint8_t stage8s_boss_throw_count(unsigned n) { return stage8s_data.boss_throw_counts[n % STAGE8S_THROW_COUNTS]; }
uint8_t stage8s_boss_drop_x(unsigned drops) { return stage8s_data.boss_drop_xs[drops & 0x0Fu]; }
uint16_t stage8s_boss_quake_y(unsigned frames) { return stage8s_data.boss_quake_ys[frames & 7u]; }

/* The patterns walked are 0 to 17 (g.stream_count is set to $0012, object/stage8s_boss.c), each of 64 words. */
TileWord stage8s_boss_pattern_word(unsigned pattern, unsigned word)
{
    return stage8s_data.boss_patterns[pattern % STAGE8S_BOSS_PATTERNS][word % STAGE8S_BOSS_PATTERN_WORDS];
}
