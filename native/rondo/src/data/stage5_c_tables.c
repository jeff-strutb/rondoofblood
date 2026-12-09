/*
 * stage5_c_tables.c: the readers of zStage 5's pale enemy, flames and boss head's tables (stage5_c_tables.h), over the tables as
 * the game holds them (stage5_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte
 * where it took one; a facing or a side as the one bit it is.
 */
#include "data/stage5_c_tables.h"
#include "data/stage5_data.h"
#include "data/data_internal.h"
#include "system/fault.h"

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
    row = fault_index("stage5_c_choice_state", "choice row", row, STAGE5_C_CHOICE_ROWS);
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
    return stage5_data.c_dash_speeds[data_index(facing, 2u, __func__)];
}

uint16_t stage5_c_beside_offset(unsigned facing)
{
    return stage5_data.c_beside_offsets[data_index(facing, 2u, __func__)];
}

uint8_t stage5_c_edge_aim_x(unsigned facing)
{
    return stage5_data.c_edge_aim_xs[data_index(facing, 2u, __func__)];
}

uint8_t stage5_c_lunge_turn(unsigned pick)
{
    return stage5_data.c_lunge_turns[pick & 1u];
}

/* The eight counts the dying enemy sparks at: the callers' loop is over rows 0 to 7. */
uint8_t stage5_c_spark_time(uint8_t row)
{
    row = fault_index("stage5_c_spark_time", "spark count", row, 8u);
    return stage5_data.c_spark_times[row];
}

/* The burst's rows are 0 to 5 (the frame less $70, the last row kept). */
Stage5Box stage5_c_flame_burst_box(uint8_t index)
{
    index = fault_index("stage5_c_flame_burst_box", "flame burst box", index, STAGE5_C_BURST_BOXES);
    return stage5_data.c_flame_burst_boxes[index];
}

int16_t stage5_c_flame_launch_speed(unsigned facing)
{
    return stage5_data.c_flame_launch_speeds[data_index(facing, 2u, __func__)];
}

uint8_t stage5_c_flame_launch_angle(unsigned facing)
{
    return stage5_data.c_flame_launch_angles[data_index(facing, 2u, __func__)];
}

/* The flame's number in the volley, 0 to 6. */
uint8_t stage5_c_flame_spread(uint8_t number)
{
    number = fault_index("stage5_c_flame_spread", "flame number", number, STAGE5_C_FLAME_SPREADS);
    return stage5_data.c_flame_spreads[number];
}

/* By the head's state, a byte. */
uint8_t stage5_c_head_faces_player(uint8_t state)
{
    return stage5_data.c_head_faces_player[fault_index("stage5_c_head_faces_player", "index", state, STAGE5_C_HEAD_STATES)];
}

/* The head's rows are 0 to $22 (the frame less 1, the last row kept). */
Stage5Box stage5_c_head_box(uint8_t index)
{
    index = fault_index("stage5_c_head_box", "head box", index, STAGE5_C_HEAD_BOXES);
    return stage5_data.c_head_boxes[index];
}

/* A pair (X, Y) a frame, by the frame less one. */
Stage5Velocity stage5_c_body_speed(uint8_t frame_less_1)
{
    return stage5_data.c_body_speeds[fault_index("stage5_c_body_speed", "index", frame_less_1, STAGE5_C_BODY_FRAMES)];
}
