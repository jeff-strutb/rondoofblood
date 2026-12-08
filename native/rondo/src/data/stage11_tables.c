/*
 * stage11_tables.c: the readers of stage 11's objects' overlay tables (stage11_tables.h), over the tables as the game holds them
 * (stage11_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took one,
 * so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage11_data.h"
#include "data/stage11_tables.h"
#include "data/data_internal.h"

/* An index a table has no entry for: one the code does not give (tools/tablegen gen_stage11.c names each table's domain). */
static unsigned within(unsigned index, unsigned count, const char *what)
{
    if (index >= count) {
        fprintf(stderr, "rondo: stage 11 %s: index %u, the table has %u entries\n", what, index, count);
        exit(1);
    }
    return index;
}

/* A list the bat does not step: an entry the code does not name (0, 1, 2 and 4 are the ones it steps). */
FrameList stage11_bat_list(unsigned entry)
{
    FrameList list = stage11_data.bat_lists[within(entry, STAGE11_BAT_LISTS, "bat list")];

    if (!list) {
        fprintf(stderr, "rondo: stage 11 has no bat list %u\n", entry);
        exit(1);
    }
    return list;
}

int16_t stage11_bat_charge_x(unsigned facing)
{
    return stage11_data.bat_charge_x[within(facing, 2u, "stage11_bat_charge_x")];
}

/* The original masks the distance sum inside the picking helper,
 * `y = sum & 0x0F` (include/enemy_objects.h:905, pick_state_by_distance, called
 * from object/enemies_stage0b_temp.c:1236 with the table at $B663); the caller
 * passes the whole sum. */
uint8_t stage11_bat_state_by_distance(unsigned sum)
{
    return stage11_data.bat_state_by_distance[sum & 0x0Fu];
}

/* Four bytes a row, work_i 0 to 15 ($B6E2 to $B722). */
Stage11Speed stage11_bat_pick_speed(unsigned row)
{
    return stage11_data.bat_pick_speeds[within(row, 16u, "stage11_bat_pick_speed")];
}

int16_t stage11_bat_pull(unsigned side)
{
    return stage11_data.bat_pulls[data_index(side, 2u, __func__)];
}

int16_t stage11_bat_walk_speed(unsigned side)
{
    return stage11_data.bat_walk_speeds[data_index(side, 2u, __func__)];
}

uint8_t stage11_bat_walk_timer(unsigned pick)
{
    return stage11_data.bat_walk_timers[data_index(pick, 8u, __func__)];
}

Stage11BatBurst stage11_bat_piece(unsigned piece)
{
    return stage11_data.bat_pieces[within(piece, STAGE11_BAT_PIECES, "bat piece")];
}

/* The row the leader's frame less $29 gives, held to $13. */
Stage11Box stage11_follow_box(unsigned row)
{
    return stage11_data.follow_boxes[within(row, STAGE11_FOLLOW_ROWS, "following box")];
}

uint8_t stage11_fall_frame(unsigned picture)
{
    return stage11_data.fall_frames[within(picture, 5u, "stage11_fall_frame")];
}

int16_t stage11_spin_speed(unsigned facing)
{
    return stage11_data.spin_speeds[within(facing, 2u, "stage11_spin_speed")];
}

FrameList stage11_spin_list(void)
{
    return stage11_data.spin_list;
}

/* The row of four bytes at the frame less $2C (PlayD7B2HitBoxByFrame117F, @routine 117F:780, stage0b_objects_c.c:2062-2075). The reference
   declares the table for frames $2C to $33 ($D966 to $D986), but the list at $D7B2 gives frames to $35 and the original reads on: the
   frames $34 and $35 read the two rows at $D986 to $D98E (spin_boxes_past), where the next routine's code begins. Beyond them a stop. */
Stage11Box stage11_spin_box(unsigned row)
{
    unsigned own = sizeof stage11_data.spin_boxes / sizeof stage11_data.spin_boxes[0];

    if (row < own)
        return stage11_data.spin_boxes[row];
    return stage11_data.spin_boxes_past[within(row - own, sizeof stage11_data.spin_boxes_past / sizeof stage11_data.spin_boxes_past[0],
                                               "stage11_spin_box (the part past the table)")];
}

Stage11Box stage11_arm_box(unsigned row)
{
    return stage11_data.arm_boxes[within(row, STAGE11_ARM_ROWS, "arm box")];
}

uint8_t stage11_copy_byte(unsigned index)
{
    return stage11_data.copy_rows[within(index, STAGE11_COPY_BYTES, "copied byte")];
}

/* A word at the facing. */
int16_t stage11_launch_speed(unsigned facing)
{
    return stage11_data.launch_speeds[within(facing, 2u, "stage11_launch_speed")];
}

FrameList stage11_launch_list(void)
{
    return stage11_data.launch_list;
}

FrameList stage11_pass_list(void)
{
    return stage11_data.pass_list;
}

Stage11Box stage11_shield_box(unsigned row)
{
    return stage11_data.shield_boxes[within(row, STAGE11_SHIELD_ROWS, "shield box")];
}
