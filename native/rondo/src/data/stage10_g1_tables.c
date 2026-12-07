/*
 * stage10_g1_tables.c: the readers of the tables of stage 10's objects' overlay that kinds $23 to $2E read (stage10_g1_tables.h),
 * over the tables as the game holds them (stage10_g1_data.h, written by tools/tablegen). Each indexes as the original's code did: an
 * index in a byte where it took one.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage10_g1_data.h"
#include "data/stage10_g1_tables.h"
#include "data/data_internal.h"

#define BOX_FIRST_FRAME 0x25u

/* An index a table has no entry for: one the code does not give (a loud stop, FIX_BRIEF rule 8). */
static unsigned within(unsigned index, unsigned count, const char *reader)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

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

int16_t stage10_g1_walk_speed(unsigned side) { return stage10_g1_data.walk_speeds[within(side, 2u, "stage10_g1_walk_speed")]; }
FrameList stage10_g1_walk_list(void) { return stage10_g1_data.walk_list; }
FrameList stage10_g1_wait_list(void) { return stage10_g1_data.wait_list; }

/* A pair a frame, frames 6 to $15. */
Stage10G1BoxOffset stage10_g1_box_offset(unsigned index)
{
    return stage10_g1_data.box_offsets[within(index, 16u, "stage10_g1_box_offset")];
}

/* The entry is the piece's number (its start argument), 0 to 7. */
Stage10G1Speeds stage10_g1_beat_speeds(unsigned piece)
{
    return stage10_g1_data.beat_speeds[within(piece, 8u, "stage10_g1_beat_speeds")];
}

FrameList stage10_g1_chase_list(void) { return stage10_g1_data.chase_list; }

/* Four bytes a pick, pick 0 to 7. */
Stage10G1ChaseOffset stage10_g1_chase_offset(unsigned pick)
{
    return stage10_g1_data.chase_offsets[within(pick, 8u, "stage10_g1_chase_offset")];
}

/* The row is the entry of the table at $B88F: 0 to 10. */
FrameList stage10_g1_row_list(unsigned row)
{
    return present(stage10_g1_data.row_lists[within(row, 11u, "stage10_g1_row_list")], "row", row);
}

Stage10G1FrameBox stage10_g1_frame_box(uint8_t frame)
{
    return stage10_g1_data.frame_boxes[within((uint8_t)(frame - BOX_FIRST_FRAME), 78u, "stage10_g1_frame_box")];
}

/* The original masks here: object/leaf_b3.c:524 (the facing is masked to a bit before the doubling). */
int16_t stage10_g1_slow_step(unsigned facing) { return stage10_g1_data.slow_steps[facing & 1u]; }
/* The caller passes the entry: the facing eor its piece place, 0 to 11. */
int16_t stage10_g1_side_speed(unsigned entry)
{
    return stage10_g1_data.side_speeds[within(entry, 12u, "stage10_g1_side_speed")];
}
int16_t stage10_g1_leap_speed(unsigned side) { return stage10_g1_data.leap_speeds[data_index(side, 2u, __func__)]; }

/* The pieces 0 and 1 (object/stage10_g1.c split_in_two). */
Stage10G1Half stage10_g1_half(unsigned piece)
{
    return stage10_g1_data.halves[data_index(piece, STAGE10_G1_HALVES, __func__)];
}

/* The list the word at twice the start argument names: the table has the two words at $BA08 (the first list starts at $BA0C). */
FrameList stage10_g1_fish_list(uint8_t start_arg)
{
    return present(stage10_g1_data.fish_lists[within(start_arg, 2u, "stage10_g1_fish_list")], "fish", start_arg);
}

FrameList stage10_g1_spit_list(void) { return stage10_g1_data.spit_list; }
