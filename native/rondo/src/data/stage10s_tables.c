/*
 * stage10s_tables.c: the readers of stage 10's secret route's objects' tables (stage10s_tables.h), over the tables as the game
 * holds them (stage10s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where
 * it took one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage10s_data.h"
#include "data/stage10s_tables.h"

FrameList stage10s_list(Stage10sList list)
{
    return stage10s_data.lists[list];
}

int16_t stage10s_hopper_vx(unsigned facing_left) { return stage10s_data.hopper_vx[facing_left & 0x7Fu]; }

/* Four bytes a frame at four times it, in a byte. */
Stage10sBox stage10s_arm_box(unsigned frame_less_a6) { return stage10s_data.arm_boxes[frame_less_a6 & 0x3Fu]; }
int16_t stage10s_chip_step_x(unsigned facing_left) { return stage10s_data.chip_step_x[facing_left & 0xFFu]; }
uint8_t stage10s_chip_angle_base(unsigned direction) { return stage10s_data.chip_angle_base[direction & 1u]; }
uint8_t stage10s_bat_angle_base(unsigned side) { return stage10s_data.bat_angle_base[side & 1u]; }
uint8_t stage10s_bat_count(unsigned pick) { return stage10s_data.bat_counts[pick & 3u]; }
uint8_t stage10s_bat_count_armed(unsigned pick) { return stage10s_data.bat_counts_armed[pick & 3u]; }
uint16_t stage10s_bat_speed(unsigned pick) { return stage10s_data.bat_speeds[pick & 3u]; }
uint16_t stage10s_spore_speed(unsigned pick) { return stage10s_data.spore_speeds[pick & 3u]; }

/* Four bytes a seeker at four times its number, in a byte. */
int16_t stage10s_seeker_step_x(unsigned n) { return stage10s_data.seekers[n & 0x3Fu].step_x; }
int16_t stage10s_seeker_step_y(unsigned n) { return stage10s_data.seekers[n & 0x3Fu].step_y; }
uint8_t stage10s_seeker_angle(unsigned n) { return stage10s_data.seekers[n & 0x3Fu].angle; }
uint8_t stage10s_riser_list_number(unsigned pick) { return stage10s_data.riser_list_numbers[pick & 7u]; }
int16_t stage10s_riser_dx(unsigned pick) { return stage10s_data.riser_dx[pick & 7u]; }
uint16_t stage10s_riser_turn(unsigned pick) { return stage10s_data.riser_turns[pick & 7u]; }

/* The word at the number doubled, in a byte; the numbers are those the numbers table gives (tools/tablegen gen_stage10s.c). */
FrameList stage10s_riser_list(unsigned number)
{
    FrameList list = stage10s_data.riser_lists[number & 0x7Fu];

    if (!list) {
        fprintf(stderr, "rondo: stage 10's secret route has no riser list %u\n", number & 0x7Fu);
        exit(1);
    }
    return list;
}

FrameList stage10s_boss_list(Stage10sBossList list)
{
    return stage10s_data.boss_lists[list];
}

uint8_t stage10s_boss_cue(uint8_t frame_less_one) { return stage10s_data.boss_cues[frame_less_one]; }

/* The cues are numbered 0 to $15 and 0 to 7 (object/stage10s_boss.c rise_cues, roar_cues). */
uint8_t stage10s_boss_rise_cue(unsigned n) { return stage10s_data.boss_rise_cues[n % STAGE10S_RISE_CUES]; }
uint8_t stage10s_boss_roar_cue(unsigned n) { return stage10s_data.boss_roar_cues[n % STAGE10S_ROAR_CUES]; }
uint16_t stage10s_boss_target_x(unsigned n) { return stage10s_data.boss_target_x[n & 7u]; }
uint16_t stage10s_boss_target_y(unsigned n) { return stage10s_data.boss_target_y[n & 7u]; }
uint8_t stage10s_boss_landing_x(unsigned n) { return stage10s_data.boss_landing_x[n & 1u]; }

/* Four bytes a frame less $94 at four times it, in a byte. */
Stage10sBox stage10s_boss_box(uint8_t frame_less_94) { return stage10s_data.boss_boxes[frame_less_94 & 0x3Fu]; }
int16_t stage10s_boss_walk_vx(unsigned facing_left) { return stage10s_data.boss_walk_vx[facing_left & 0x7Fu]; }
int16_t stage10s_boss_leap_vx(unsigned facing_left) { return stage10s_data.boss_leap_vx[facing_left & 0x7Fu]; }
int16_t stage10s_boss_stomp_vx(unsigned side) { return stage10s_data.boss_stomp_vx[side & 0x7Fu]; }

/* The patterns walked are 0 to 13 (g.stream_count is set to $000E, object/stage10s_boss.c), each of 64 words. */
TileWord stage10s_boss_pattern_word(unsigned pattern, unsigned word)
{
    return stage10s_data.boss_patterns[pattern % STAGE10S_BOSS_PATTERNS][word % STAGE10S_BOSS_PATTERN_WORDS];
}
