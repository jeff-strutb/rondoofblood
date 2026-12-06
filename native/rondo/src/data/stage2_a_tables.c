/*
 * stage2_a_tables.c: the readers of stage 2's first slice's tables (stage2_a_tables.h), over the tables as the game holds them
 * (stage2_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took
 * one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage2_a_tables.h"
#include "data/stage2_data.h"

/* A list a table of the game's gives for an index that the tables here have none for: an index no kind of stage 2 passes
   (tools/tablegen gen_stage2.c names the indexes each list is written for). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 2 has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

FrameList stage2_a_list(Stage2AList list)
{
    return stage2_data.a_lists[list];
}

FrameList stage2_a_fall_list(unsigned number)
{
    return present(stage2_data.a_fall_lists[number & 0xFFu], "falling piece", number & 0xFFu);
}

/* Four bytes a row at the number doubled twice, in a byte: the X speed word, then the Y speed word. */
Stage2ASpeed stage2_a_release_speed(unsigned number)
{
    return stage2_data.a_release_speeds[number & 0x3Fu];
}

Stage2ASpeed stage2_a_bounce_speed(unsigned pick)
{
    return stage2_data.a_bounce_speeds[pick & 7u];
}

uint16_t stage2_a_spawn_timer(unsigned pick)
{
    return stage2_data.a_spawn_timers[pick & 3u];
}

FrameList stage2_a_turn_list(unsigned way)
{
    return present(stage2_data.a_turn_lists[way & 0x7Fu], "walker turn", way & 0x7Fu);
}

int16_t stage2_a_side_speed(unsigned side)
{
    return stage2_data.a_side_speeds[side & 1u];
}

int16_t stage2_a_walk_near_speed(unsigned side)
{
    return stage2_data.a_walk_near_speeds[side & 1u];
}

/* The throws a walker makes are the throwing list's steps to frame $1D or later (gen_stage2.c throws_count): its throw number is
   under that, the walker cleared when the list ends. */
uint8_t stage2_a_throw_kind(unsigned throw_number)
{
    if (throw_number >= STAGE2_A_THROWS) {
        fprintf(stderr, "rondo: stage 2's walker has no throw %u\n", throw_number);
        exit(1);
    }
    return stage2_data.a_throw_kinds[throw_number];
}

Stage2APair stage2_a_throw_speed(unsigned throw_number)
{
    if (throw_number >= STAGE2_A_THROWS) {
        fprintf(stderr, "rondo: stage 2's walker has no throw %u\n", throw_number);
        exit(1);
    }
    return stage2_data.a_throw_speeds[throw_number];
}

Stage2ASpeed stage2_a_land_speed(unsigned bounces)
{
    return stage2_data.a_land_speeds[bounces & 0x3Fu];
}

uint8_t stage2_a_sway_speed(unsigned side)
{
    return stage2_data.a_sway_speeds[side & 1u];
}

uint8_t stage2_a_attack_order(unsigned next)
{
    return stage2_data.a_attack_order[next & 7u];
}

uint8_t stage2_a_drip_time(unsigned row)
{
    return stage2_data.a_drip_times[row & 7u];
}

Stage2APair stage2_a_drip_speed(unsigned row)
{
    return stage2_data.a_drip_speeds[row & 7u];
}

/* The original read the word at the byte `row`, which the caller makes even: a distance's high nibble and twice a count's low
   three bits. */
uint16_t stage2_a_water_level(uint8_t row)
{
    return stage2_data.a_water_levels[row >> 1];
}

uint8_t stage2_a_launch_angle(uint8_t start_arg)
{
    return stage2_data.a_launch_angles[start_arg];
}

Stage2ABurst stage2_a_burst(unsigned piece)
{
    return stage2_data.a_bursts[piece & 1u];
}

/* The word at (side xor place) doubled, in a byte. */
int16_t stage2_a_player_side_speed(unsigned side_xor_place)
{
    return stage2_data.a_player_side_speeds[side_xor_place & 0x7Fu];
}

int16_t stage2_a_slow_step(unsigned facing)
{
    return stage2_data.a_slow_steps[facing & 1u];
}

int16_t stage2_a_leap_speed(unsigned side)
{
    return stage2_data.a_leap_speeds[side & 1u];
}

/* The row the frame less $29 picks (a byte), then the hit box and the record's first two bytes of that row (a byte). */
Stage2ABox stage2_a_box_by_frame(uint8_t frame)
{
    return stage2_data.a_boxes[stage2_data.a_box_rows[(uint8_t)(frame - 0x29u)]];
}

/* The list words of the original's table by half the number a state names: the numbers the kind $4E's states name are the
   ones its eleven lists lie at (0 to $14). */
FrameList stage2_a_number_list(unsigned number)
{
    unsigned half = number >> 1;

    if (half >= STAGE2_A_NUMBER_LISTS) {
        fprintf(stderr, "rondo: stage 2's big walker has no list number %u\n", number);
        exit(1);
    }
    return stage2_data.a_number_lists[half];
}
