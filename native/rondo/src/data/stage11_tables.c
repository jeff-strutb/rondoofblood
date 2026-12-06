/*
 * stage11_tables.c: the readers of stage 11's objects' overlay tables (stage11_tables.h), over the tables as the game holds them
 * (stage11_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took one,
 * so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage11_data.h"
#include "data/stage11_tables.h"

/* An index a table has no entry for: one the code does not give (tools/tablegen gen_stage11.c names each table's domain). */
static unsigned within(unsigned index, unsigned count, const char *what)
{
    if (index >= count) {
        fprintf(stderr, "rondo: stage 11 has no %s entry %u\n", what, index);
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
    return stage11_data.bat_charge_x[facing & 0xFFu];
}

uint8_t stage11_bat_state_by_distance(unsigned sum)
{
    return stage11_data.bat_state_by_distance[sum & 0x0Fu];
}

/* Four bytes a row at work_i doubled twice, in a byte. */
Stage11Speed stage11_bat_pick_speed(unsigned row)
{
    return stage11_data.bat_pick_speeds[row & 0x3Fu];
}

int16_t stage11_bat_pull(unsigned side)
{
    return stage11_data.bat_pulls[side & 1u];
}

int16_t stage11_bat_walk_speed(unsigned side)
{
    return stage11_data.bat_walk_speeds[side & 1u];
}

uint8_t stage11_bat_walk_timer(unsigned pick)
{
    return stage11_data.bat_walk_timers[pick & 7u];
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
    return stage11_data.fall_frames[picture & 0xFFu];
}

int16_t stage11_spin_speed(unsigned facing)
{
    return stage11_data.spin_speeds[facing & 0xFFu];
}

FrameList stage11_spin_list(void)
{
    return stage11_data.spin_list;
}

/* The row of four bytes at the frame less $2C doubled twice, in a byte. */
Stage11Box stage11_spin_box(unsigned row)
{
    return stage11_data.spin_boxes[row & 0x3Fu];
}

Stage11Box stage11_arm_box(unsigned row)
{
    return stage11_data.arm_boxes[within(row, STAGE11_ARM_ROWS, "arm box")];
}

uint8_t stage11_copy_byte(unsigned index)
{
    return stage11_data.copy_rows[within(index, STAGE11_COPY_BYTES, "copied byte")];
}

/* A word at the facing doubled in a byte. */
int16_t stage11_launch_speed(unsigned facing)
{
    return stage11_data.launch_speeds[facing & 0x7Fu];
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
