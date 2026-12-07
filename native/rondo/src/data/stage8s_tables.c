/*
 * stage8s_tables.c: the readers of stage 8's secret route's objects' tables (stage8s_tables.h), over the tables as the game holds
 * them (stage8s_data.h, written by tools/tablegen). A table that held a count of its own is read by an index checked against that
 * count: an index past it stops the run with a message naming the reader, the index and the count.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage8s_data.h"
#include "data/stage8s_tables.h"
#include "data/data_internal.h"

FrameList stage8s_list(Stage8sList list)
{
    return stage8s_data.lists[list];
}

/* An index past a table's own entries: the original has no entry there. Say which reader, the index and the entry count, and stop. */
static unsigned within(const char *reader, unsigned index, unsigned count)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u is past the table's %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

#define COUNT(a) ((unsigned)(sizeof(a) / sizeof((a)[0])))
#define AT(reader, array, index) (stage8s_data.array[within(reader, (index), COUNT(stage8s_data.array))])

int16_t stage8s_swing_step(unsigned facing_left) { return AT("stage8s_swing_step", swing_steps, facing_left); }
int16_t stage8s_swing_vx(unsigned facing_left) { return AT("stage8s_swing_vx", swing_vx, facing_left); }
/* The swings made: 1 to 4 (the kind goes at five, stage8s_kinds.c). */
uint16_t stage8s_swing_y(unsigned swings) { return AT("stage8s_swing_y", swing_ys, swings); }
uint8_t stage8s_rain_frame(unsigned pick) { return stage8s_data.rain_frames[data_index(pick, 4u, __func__)]; }
uint8_t stage8s_rain_size(unsigned pick) { return stage8s_data.rain_sizes[data_index(pick, 4u, __func__)]; }
int16_t stage8s_rain_vx(unsigned pick) { return stage8s_data.rain_vx[data_index(pick, 16u, __func__)]; }

/* The row for the frame less 1 (the boss's frames 1 to $44): the table has 78 rows. */
Stage8sHitbox stage8s_boss_box(uint8_t frame_less_one)
{
    return AT("stage8s_boss_box", boss_boxes, frame_less_one);
}

uint8_t stage8s_bat_angle(unsigned arg) { return AT("stage8s_bat_angle", bat_angles, arg); }

int16_t stage8s_shard_step_x(unsigned arg) { return AT("stage8s_shard_step_x", shard_steps, arg).x; }
int16_t stage8s_shard_step_y(unsigned arg) { return AT("stage8s_shard_step_y", shard_steps, arg).y; }

Stage8sSpeed stage8s_shard_speed(unsigned arg)
{
    return AT("stage8s_shard_speed", shard_speeds, arg);
}

int16_t stage8s_shard_bounce(unsigned bounces) { return AT("stage8s_shard_bounce", shard_bounces, bounces); }

uint8_t stage8s_boss_faces_in(unsigned state) { return AT("stage8s_boss_faces_in", boss_faces, state); }

/* The row for the frame less 1: the table has 78 rows. */
Stage8sHitbox stage8s_boss_own_box(uint8_t frame_less_one)
{
    return AT("stage8s_boss_own_box", boss_own_boxes, frame_less_one);
}

int16_t stage8s_boss_walk_vx(unsigned direction) { return AT("stage8s_boss_walk_vx", boss_walk_vx, direction); }
uint8_t stage8s_boss_walk_turn(unsigned state_less_4) { return AT("stage8s_boss_walk_turn", boss_walk_turns, state_less_4); }
uint8_t stage8s_boss_walk_wait(unsigned attacks) { return stage8s_data.boss_walk_waits[data_index(attacks, 4u, __func__)]; }
uint8_t stage8s_boss_attack_pick(unsigned index) { return AT("stage8s_boss_attack_pick", boss_attack_picks, index); }
uint8_t stage8s_boss_attack_step(unsigned pick) { return AT("stage8s_boss_attack_step", boss_attack_steps, pick); }
int16_t stage8s_boss_lunge_vx(unsigned facing_left) { return AT("stage8s_boss_lunge_vx", boss_lunge_vx, facing_left); }

Stage8sSpeed stage8s_boss_leap(unsigned distance_eighth)
{
    return AT("stage8s_boss_leap", boss_leaps, distance_eighth);
}

/* The hold counts are numbered 0 to 2 (object/stage8s_boss.c throw_swingers). */
uint8_t stage8s_boss_throw_count(unsigned n) { return stage8s_data.boss_throw_counts[data_index(n, STAGE8S_THROW_COUNTS, __func__)]; }
uint8_t stage8s_boss_drop_x(unsigned drops) { return stage8s_data.boss_drop_xs[data_index(drops, 16u, __func__)]; }
uint16_t stage8s_boss_quake_y(unsigned frames) { return stage8s_data.boss_quake_ys[data_index(frames, 8u, __func__)]; }

/* The patterns walked are 0 to 17 (g.stream_count is set to $0012, object/stage8s_boss.c), each of 64 words. */
TileWord stage8s_boss_pattern_word(unsigned pattern, unsigned word)
{
    return stage8s_data.boss_patterns[data_index(pattern, STAGE8S_BOSS_PATTERNS, __func__)][data_index(word, STAGE8S_BOSS_PATTERN_WORDS, __func__)];
}
