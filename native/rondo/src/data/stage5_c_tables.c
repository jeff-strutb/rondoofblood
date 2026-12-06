/*
 * stage5_c_tables.c: the readers of zStage 5's pale enemy, flames and boss head's tables (stage5_c_tables.h), over the tables as
 * the game holds them (stage5_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte
 * where it took one; a facing or a side as the one bit it is.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage5_c_tables.h"
#include "data/stage5_data.h"

/* An index the tables have no entry for: one no caller of the game passes (tools/tablegen gen_stage5.c). */
static void outside(const char *what, unsigned index)
{
    fprintf(stderr, "rondo: stage 5 has no %s %u\n", what, index);
    exit(1);
}

FrameList stage5_c_list(Stage5CList list)
{
    return stage5_data.c_lists[list];
}

/* The random pick is four bits. */
uint8_t stage5_c_choice_row(uint8_t pick)
{
    return stage5_data.c_choice_rows[pick & 0x0Fu];
}

/* The rows are those of the table above (0 and 1). */
uint8_t stage5_c_choice_state(uint8_t row)
{
    if (row >= STAGE5_C_CHOICE_ROWS)
        outside("choice row", row);
    return stage5_data.c_choice_states[row];
}

uint8_t stage5_c_wait(uint8_t pick)
{
    return stage5_data.c_waits[pick & 3u];
}

uint8_t stage5_c_turn_count(uint8_t pick)
{
    return stage5_data.c_turn_counts[pick & 3u];
}

/* The aim row is three bits. */
uint8_t stage5_c_aim_offset(uint8_t row)
{
    return stage5_data.c_aim_offsets[row & 7u];
}

uint8_t stage5_c_aim_wait(uint8_t row)
{
    return stage5_data.c_aim_waits[row & 7u];
}

uint16_t stage5_c_drift_speed(unsigned side)
{
    return stage5_data.c_drift_speeds[side & 1u];
}

uint16_t stage5_c_dash_speed(unsigned facing)
{
    return stage5_data.c_dash_speeds[facing & 1u];
}

uint16_t stage5_c_beside_offset(unsigned facing)
{
    return stage5_data.c_beside_offsets[facing & 1u];
}

uint8_t stage5_c_edge_aim_x(unsigned facing)
{
    return stage5_data.c_edge_aim_xs[facing & 1u];
}

uint8_t stage5_c_lunge_turn(unsigned pick)
{
    return stage5_data.c_lunge_turns[pick & 1u];
}

/* The eight counts the dying enemy sparks at: the callers' loop is over rows 0 to 7. */
uint8_t stage5_c_spark_time(uint8_t row)
{
    if (row >= 8u)
        outside("spark count", row);
    return stage5_data.c_spark_times[row];
}

/* The burst's rows are 0 to 5 (the frame less $70, the last row kept). */
uint8_t stage5_c_flame_burst_box(uint8_t index, unsigned k)
{
    if (index >= STAGE5_C_BURST_BOXES)
        outside("flame burst box", index);
    return stage5_data.c_flame_burst_boxes[index][k & 3u];
}

int16_t stage5_c_flame_launch_speed(unsigned facing)
{
    return stage5_data.c_flame_launch_speeds[facing & 1u];
}

uint8_t stage5_c_flame_launch_angle(unsigned facing)
{
    return stage5_data.c_flame_launch_angles[facing & 1u];
}

/* The flame's number in the volley, 0 to 6. */
uint8_t stage5_c_flame_spread(uint8_t number)
{
    if (number >= STAGE5_C_FLAME_SPREADS)
        outside("flame number", number);
    return stage5_data.c_flame_spreads[number];
}

/* By the head's state, a byte. */
uint8_t stage5_c_head_faces_player(uint8_t state)
{
    return stage5_data.c_head_faces_player[state];
}

/* The head's rows are 0 to $22 (the frame less 1, the last row kept). */
uint8_t stage5_c_head_box(uint8_t index, unsigned k)
{
    if (index >= STAGE5_C_HEAD_BOXES)
        outside("head box", index);
    return stage5_data.c_head_boxes[index][k & 3u];
}

/* By an offset in a byte: a pair a frame, doubled, and the pair's second byte. */
int16_t stage5_c_body_speed(uint8_t offset)
{
    return stage5_data.c_body_speeds[offset];
}
