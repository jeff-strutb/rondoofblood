/*
 * stage10s_tables.c: the readers of stage 10's secret route's objects' tables (stage10s_tables.h), over the tables as the game
 * holds them (stage10s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where
 * it took one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage10s_data.h"
#include "data/stage10s_tables.h"
#include "data/data_internal.h"

/* An index a table has no entry for: a loud stop (FIX_BRIEF rule 8). */
static unsigned within(unsigned index, unsigned count, const char *reader)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

FrameList stage10s_list(Stage10sList list)
{
    return stage10s_data.lists[list];
}

int16_t stage10s_hopper_vx(unsigned facing_left) { return stage10s_data.hopper_vx[within(facing_left, 2u, "stage10s_hopper_vx")]; }

/* Four bytes a frame, frames $A6 to $AD. */
Stage10sBox stage10s_arm_box(unsigned frame_less_a6) { return stage10s_data.arm_boxes[within(frame_less_a6, 8u, "stage10s_arm_box")]; }
int16_t stage10s_chip_step_x(unsigned facing_left) { return stage10s_data.chip_step_x[within(facing_left, 2u, "stage10s_chip_step_x")]; }
uint8_t stage10s_chip_angle_base(unsigned direction) { return stage10s_data.chip_angle_base[data_index(direction, 2u, __func__)]; }
uint8_t stage10s_bat_angle_base(unsigned side) { return stage10s_data.bat_angle_base[data_index(side, 2u, __func__)]; }
uint8_t stage10s_bat_count(unsigned pick) { return stage10s_data.bat_counts[data_index(pick, 4u, __func__)]; }
uint8_t stage10s_bat_count_armed(unsigned pick) { return stage10s_data.bat_counts_armed[data_index(pick, 4u, __func__)]; }
uint16_t stage10s_bat_speed(unsigned pick) { return stage10s_data.bat_speeds[data_index(pick, 4u, __func__)]; }
uint16_t stage10s_spore_speed(unsigned pick) { return stage10s_data.spore_speeds[data_index(pick, 4u, __func__)]; }

/* Four bytes a seeker, numbers 0 to 5 (slots $13 to $18). */
int16_t stage10s_seeker_step_x(unsigned n) { return stage10s_data.seekers[within(n, 6u, "stage10s_seeker_step_x")].step_x; }
int16_t stage10s_seeker_step_y(unsigned n) { return stage10s_data.seekers[within(n, 6u, "stage10s_seeker_step_y")].step_y; }
uint8_t stage10s_seeker_angle(unsigned n) { return stage10s_data.seekers[within(n, 6u, "stage10s_seeker_angle")].angle; }
uint8_t stage10s_riser_list_number(unsigned pick) { return stage10s_data.riser_list_numbers[data_index(pick, 8u, __func__)]; }
int16_t stage10s_riser_dx(unsigned pick) { return stage10s_data.riser_dx[data_index(pick, 8u, __func__)]; }
uint16_t stage10s_riser_turn(unsigned pick) { return stage10s_data.riser_turns[data_index(pick, 8u, __func__)]; }

/* The word at the number doubled: the table is the two words at $C4C1 (the numbers table follows at $C4C5). */
FrameList stage10s_riser_list(unsigned number)
{
    FrameList list = stage10s_data.riser_lists[within(number, 2u, "stage10s_riser_list")];

    if (!list) {
        fprintf(stderr, "rondo: stage 10's secret route has no riser list %u\n", number);
        exit(1);
    }
    return list;
}

FrameList stage10s_boss_list(Stage10sBossList list)
{
    return stage10s_data.boss_lists[list];
}

/* The cue of the frame less one: the 169 bytes at $B1A9, and for the crouch's frames $AA to $AD the four bytes of code after them that the
   original's index reaches (boss_cues_past, calls_b11.c:895); no other index is read. */
uint8_t stage10s_boss_cue(uint8_t frame_less_one)
{
    unsigned past = (unsigned)frame_less_one - STAGE10S_BOSS_CUES;

    if (frame_less_one >= STAGE10S_BOSS_CUES)
        return stage10s_data.boss_cues_past[within(past, STAGE10S_BOSS_CUES_PAST, "stage10s_boss_cue")];
    return stage10s_data.boss_cues[frame_less_one];
}

/* The cues are numbered 0 to $15 and 0 to 7 (object/stage10s_boss.c rise_cues, roar_cues). */
uint8_t stage10s_boss_rise_cue(unsigned n) { return stage10s_data.boss_rise_cues[data_index(n, STAGE10S_RISE_CUES, __func__)]; }
uint8_t stage10s_boss_roar_cue(unsigned n) { return stage10s_data.boss_roar_cues[data_index(n, STAGE10S_ROAR_CUES, __func__)]; }
uint16_t stage10s_boss_target_x(unsigned n) { return stage10s_data.boss_target_x[data_index(n, 8u, __func__)]; }
uint16_t stage10s_boss_target_y(unsigned n) { return stage10s_data.boss_target_y[data_index(n, 8u, __func__)]; }
uint8_t stage10s_boss_landing_x(unsigned n) { return stage10s_data.boss_landing_x[data_index(n, 2u, __func__)]; }

/* Four bytes a frame less $94: frames $94 to $AD. */
Stage10sBox stage10s_boss_box(uint8_t frame_less_94)
{
    return stage10s_data.boss_boxes[within(frame_less_94, STAGE10S_BOSS_BOXES, "stage10s_boss_box")];
}

int16_t stage10s_boss_walk_vx(unsigned facing_left)
{
    return stage10s_data.boss_walk_vx[within(facing_left, 4u, "stage10s_boss_walk_vx")];
}

int16_t stage10s_boss_leap_vx(unsigned facing_left)
{
    return stage10s_data.boss_leap_vx[within(facing_left, 2u, "stage10s_boss_leap_vx")];
}

int16_t stage10s_boss_stomp_vx(unsigned side) { return stage10s_data.boss_stomp_vx[within(side, 2u, "stage10s_boss_stomp_vx")]; }

/* The patterns walked are 0 to 13 (g.stream_count is set to $000E, object/stage10s_boss.c), each of 64 words. */
TileWord stage10s_boss_pattern_word(unsigned pattern, unsigned word)
{
    return stage10s_data.boss_patterns[data_index(pattern, STAGE10S_BOSS_PATTERNS, __func__)][data_index(word, STAGE10S_BOSS_PATTERN_WORDS, __func__)];
}
