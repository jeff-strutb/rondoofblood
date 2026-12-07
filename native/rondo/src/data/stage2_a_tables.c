/*
 * stage2_a_tables.c: the readers of stage 2's first slice's tables (stage2_a_tables.h), over the tables as the game holds them
 * (stage2_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took
 * one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage2_a_tables.h"
#include "data/stage2_data.h"
#include "data/data_internal.h"

#define ENTRIES(table) (sizeof(table) / sizeof((table)[0]))

/* An index past the table's entries: the tables hold the original's own entries (tools/tablegen gen_stage2.c says where each ends
   and what the game passes), so a bigger index is a fault of the caller. */
static unsigned checked(const char *reader, unsigned index, unsigned entries)
{
    if (index >= entries) {
        fprintf(stderr, "rondo: %s: index %u is past the table's %u entries\n", reader, index, entries);
        exit(1);
    }
    return index;
}

FrameList stage2_a_list(Stage2AList list)
{
    return stage2_data.a_lists[list];
}

FrameList stage2_a_fall_list(unsigned number)
{
    return stage2_data.a_fall_lists[checked("stage2_a_fall_list", number, ENTRIES(stage2_data.a_fall_lists))];
}

/* Four bytes a row at the number doubled twice, in a byte: the X speed word, then the Y speed word. */
Stage2ASpeed stage2_a_release_speed(unsigned number)
{
    return stage2_data.a_release_speeds[checked("stage2_a_release_speed", number, ENTRIES(stage2_data.a_release_speeds))];
}

Stage2ASpeed stage2_a_bounce_speed(unsigned pick)
{
    return stage2_data.a_bounce_speeds[data_index(pick, 8u, __func__)];
}

uint16_t stage2_a_spawn_timer(unsigned pick)
{
    return stage2_data.a_spawn_timers[data_index(pick, 4u, __func__)];
}

FrameList stage2_a_turn_list(unsigned way)
{
    return stage2_data.a_turn_lists[checked("stage2_a_turn_list", way, ENTRIES(stage2_data.a_turn_lists))];
}

int16_t stage2_a_side_speed(unsigned side)
{
    return stage2_data.a_side_speeds[side & 1u];
}

int16_t stage2_a_walk_near_speed(unsigned side)
{
    return stage2_data.a_walk_near_speeds[data_index(side, 2u, __func__)];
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
    return stage2_data.a_land_speeds[checked("stage2_a_land_speed", bounces, ENTRIES(stage2_data.a_land_speeds))];
}

uint8_t stage2_a_sway_speed(unsigned side)
{
    return stage2_data.a_sway_speeds[data_index(side, 2u, __func__)];
}

uint8_t stage2_a_attack_order(unsigned next)
{
    return stage2_data.a_attack_order[next & 7u];
}

uint8_t stage2_a_drip_time(unsigned row)
{
    return stage2_data.a_drip_times[data_index(row, 8u, __func__)];
}

Stage2APair stage2_a_drip_speed(unsigned row)
{
    return stage2_data.a_drip_speeds[data_index(row, 8u, __func__)];
}

/* The word of the entry the caller makes: eight to a distance step (a quarter of the distance's high nibble) and a count's low
   three bits. */
uint16_t stage2_a_water_level(unsigned entry)
{
    return stage2_data.a_water_levels[checked("stage2_a_water_level", entry, ENTRIES(stage2_data.a_water_levels))];
}

uint8_t stage2_a_launch_angle(uint8_t start_arg)
{
    return stage2_data.a_launch_angles[checked("stage2_a_launch_angle", start_arg, ENTRIES(stage2_data.a_launch_angles))];
}

Stage2ABurst stage2_a_burst(unsigned piece)
{
    return stage2_data.a_bursts[data_index(piece, 2u, __func__)];
}

/* The word at (side xor place) doubled, in a byte. */
int16_t stage2_a_player_side_speed(unsigned side_xor_place)
{
    return stage2_data.a_player_side_speeds[checked("stage2_a_player_side_speed", side_xor_place, ENTRIES(stage2_data.a_player_side_speeds))];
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
    unsigned row = checked("stage2_a_box_by_frame (frame less $29)", (uint8_t)(frame - 0x29u), ENTRIES(stage2_data.a_box_rows));

    return stage2_data.a_boxes[checked("stage2_a_box_by_frame (box row)", stage2_data.a_box_rows[row], ENTRIES(stage2_data.a_boxes))];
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
