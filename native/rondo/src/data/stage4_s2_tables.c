/*
 * stage4_s2_tables.c: the readers of stage 4's second slice's tables (stage4_s2_tables.h), over the tables as the game holds them
 * (stage4_s2_data.h, written by tools/tablegen). A row a reader takes is the byte the original's caller computed (doubled for a
 * table of words); the reader gives the entry that byte names, for every value the callers can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage4_s2_data.h"
#include "data/stage4_s2_tables.h"

/* A list a row reaches that the tables have none for: an argument no record of the stream gives (tools/tablegen gen_stage4.c). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 4 has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

uint16_t stage4_shot_level_speed(uint8_t number)
{
    return stage4_s2_data.shot_level_speeds[number % 2u];
}

/* Words at twice the distance over 32, in a byte; the distance is a byte, so eight. */
uint16_t stage4_shot_hop_speed(uint8_t row)
{
    return stage4_s2_data.shot_hop_speeds[(row >> 1) & 7u];
}

Stage4Speed stage4_shot_start(unsigned number)
{
    return stage4_s2_data.shot_starts[number % 3u];
}

FrameList stage4_shot_list(void)
{
    return stage4_s2_data.shot_list;
}

Stage4Steer stage4_steer(unsigned row)
{
    return stage4_s2_data.steers[row & 1u];
}

int16_t stage4_leap_vx(uint8_t facing)
{
    return stage4_s2_data.leap_vxs[facing & 1u];
}

uint16_t stage4_boss_place(uint8_t row)
{
    return stage4_s2_data.boss_places[(row >> 1) & 0x7Fu];
}

FrameList stage4_circle_list(void)
{
    return stage4_s2_data.circle_list;
}

uint8_t stage4_spark_time(uint8_t index)
{
    return stage4_s2_data.spark_times[index & 0x0Fu];
}

int16_t stage4_spark_vx(uint8_t index)
{
    return stage4_s2_data.spark_vxs[index & 0x0Fu];
}

FrameList stage4_water_list(void)
{
    return stage4_s2_data.water_list;
}

uint16_t stage4_water_level(uint8_t row)
{
    return stage4_s2_data.water_levels[(row >> 1) & 0x7Fu];
}

uint8_t stage4_tail_bob(uint8_t phase)
{
    return stage4_s2_data.tail_bobs[phase & 1u];
}

uint16_t stage4_tail_speed(uint8_t row)
{
    return stage4_s2_data.tail_speeds[(row >> 1) & 1u];
}

FrameList stage4_tail_list(void)
{
    return stage4_s2_data.tail_list;
}

FrameList stage4_burning_list(void)
{
    return stage4_s2_data.burning_list;
}

uint16_t stage4_burning_level(uint8_t row)
{
    return stage4_s2_data.burning_levels[(row >> 1) & 7u];
}

uint8_t stage4_burning_time(uint8_t index)
{
    return stage4_s2_data.burning_times[index & 7u];
}

Stage4Speed stage4_ember_speed(unsigned row)
{
    return stage4_s2_data.ember_speeds[row & 7u];
}

uint8_t stage4_spawn_wait(uint8_t row)
{
    return stage4_s2_data.spawn_waits[row];
}

uint16_t stage4_enter_place(uint8_t row)
{
    return stage4_s2_data.enter_places[(row >> 1) & 0x7Fu];
}

uint16_t stage4_walk_speed(uint8_t row)
{
    return stage4_s2_data.walk_speeds[(row >> 1) & 1u];
}

/* A word at the argument doubled, in a byte. */
FrameList stage4_walk_list(uint8_t row)
{
    return present(stage4_s2_data.walk_lists[(row >> 1) & 0x7Fu], "walker", (unsigned)(row >> 1) & 0x7Fu);
}

FrameList stage4_spark_list(void)
{
    return stage4_s2_data.spark_list;
}

uint16_t stage4_emit_wait(unsigned number)
{
    return stage4_s2_data.emit_waits[number & 3u];
}

FrameList stage4_step_list(void)
{
    return stage4_s2_data.step_list;
}

uint8_t stage4_chain_power(uint8_t link)
{
    return stage4_s2_data.chain_powers[link % 6u];
}

uint8_t stage4_rider_place(uint8_t argument)
{
    return stage4_s2_data.rider_places[argument & 0x7Fu];
}

uint16_t stage4_bounce_speed(uint8_t row)
{
    return stage4_s2_data.bounce_speeds[(row >> 1) % 3u];
}

FrameList stage4_raise_list(void)
{
    return stage4_s2_data.raise_list;
}

FrameList stage4_homing_list(void)
{
    return stage4_s2_data.homing_list;
}

uint8_t stage4_thrower_faces(uint8_t state)
{
    return stage4_s2_data.thrower_faces[state % 6u];
}

uint16_t stage4_thrower_walk_speed(uint8_t row)
{
    return stage4_s2_data.thrower_walk_speeds[(row >> 1) & 1u];
}

FrameList stage4_thrower_walk_list(void)
{
    return stage4_s2_data.thrower_walk_list;
}

uint8_t stage4_thrower_wait(uint8_t row)
{
    return stage4_s2_data.thrower_waits[row];
}

uint8_t stage4_thrower_move(uint8_t row)
{
    return stage4_s2_data.thrower_moves[row];
}

FrameList stage4_thrower_list(unsigned which)
{
    return stage4_s2_data.thrower_lists[which % 3u];
}

FrameList stage4_thrower_dash_list(void)
{
    return stage4_s2_data.thrower_dash_list;
}

uint16_t stage4_thrower_dash_speed(uint8_t row)
{
    return stage4_s2_data.thrower_dash_speeds[(row >> 1) & 1u];
}

uint16_t stage4_thrower_bounce(uint8_t row)
{
    return stage4_s2_data.thrower_bounces[(row >> 1) % 7u];
}

FrameList stage4_thrower_burning_list(void)
{
    return stage4_s2_data.thrower_burning_list;
}

uint8_t stage4_thrower_spark_time(uint8_t index)
{
    return stage4_s2_data.thrower_spark_times[index & 7u];
}

Stage4Speed stage4_thrower_spark_speed(unsigned row)
{
    return stage4_s2_data.thrower_spark_speeds[row & 7u];
}

/* Two bytes a frame at twice the frame less 1, in a byte. */
Stage4Speed stage4_thrower_throw_speed(unsigned frame_less_1)
{
    return stage4_s2_data.thrower_throws[frame_less_1 & 0x7Fu];
}
