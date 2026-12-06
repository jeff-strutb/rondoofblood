/*
 * stage10_g1_tables.c: the readers of the tables of stage 10's objects' overlay that kinds $23 to $2E read (stage10_g1_tables.h),
 * over the tables as the game holds them (stage10_g1_data.h, written by tools/tablegen). Each indexes as the original's code did: an
 * index in a byte where it took one.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage10_g1_data.h"
#include "data/stage10_g1_tables.h"

#define BOX_FIRST_FRAME 0x25u

/* A list a row or a start argument reaches that the tables have none for: one the game does not give (tools/tablegen
   gen_stage10_g1.c names those each is written for). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 10 has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

int16_t stage10_g1_walk_speed(unsigned side) { return stage10_g1_data.walk_speeds[side & 0xFFu]; }
FrameList stage10_g1_walk_list(void) { return stage10_g1_data.walk_list; }
FrameList stage10_g1_wait_list(void) { return stage10_g1_data.wait_list; }

/* A pair a frame, at twice the index in a byte. */
Stage10G1BoxOffset stage10_g1_box_offset(unsigned index)
{
    return stage10_g1_data.box_offsets[index & 0x7Fu];
}

/* Four bytes at the byte offset the index is. */
Stage10G1Speeds stage10_g1_beat_speeds(uint8_t index)
{
    return stage10_g1_data.beat_speeds[index];
}

FrameList stage10_g1_chase_list(void) { return stage10_g1_data.chase_list; }

/* Four bytes a pick, at four times the pick in a byte. */
Stage10G1ChaseOffset stage10_g1_chase_offset(unsigned pick)
{
    return stage10_g1_data.chase_offsets[pick & 0x3Fu];
}

FrameList stage10_g1_row_list(uint8_t row)
{
    return present(stage10_g1_data.row_lists[row], "row", row);
}

Stage10G1FrameBox stage10_g1_frame_box(uint8_t frame)
{
    return stage10_g1_data.frame_boxes[(uint8_t)(frame - BOX_FIRST_FRAME)];
}

int16_t stage10_g1_slow_step(unsigned facing) { return stage10_g1_data.slow_steps[facing & 1u]; }
int16_t stage10_g1_side_speed(uint8_t entry) { return stage10_g1_data.side_speeds[entry]; }
int16_t stage10_g1_leap_speed(unsigned side) { return stage10_g1_data.leap_speeds[side & 1u]; }

/* The pieces 0 and 1 (object/stage10_g1.c split_in_two). */
Stage10G1Half stage10_g1_half(unsigned piece)
{
    return stage10_g1_data.halves[piece % STAGE10_G1_HALVES];
}

/* The list the word at twice the start argument, in a byte, names. */
FrameList stage10_g1_fish_list(uint8_t start_arg)
{
    return present(stage10_g1_data.fish_lists[start_arg & 0x7Fu], "fish", start_arg & 0x7Fu);
}

FrameList stage10_g1_spit_list(void) { return stage10_g1_data.spit_list; }
