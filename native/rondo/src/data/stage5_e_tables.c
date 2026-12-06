/*
 * stage5_e_tables.c: the readers of zStage 5's objects of stage05_objects_e's tables (stage5_e_tables.h), over the tables as the
 * game holds them (stage5_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte
 * where it took one.
 */
#include "data/stage5_data.h"
#include "data/stage5_e_tables.h"

/* The summoner's pick is one random bit. */
uint8_t stage5_minion_kind(uint8_t pick)
{
    return stage5_data.e_minion_kinds[pick & 1u];
}

FrameList stage5_splash_list(void) { return stage5_data.e_splash_list; }

/* By the frame less $8A, a byte. */
uint8_t stage5_splash_dx(uint8_t row)
{
    return stage5_data.e_splash_dx[row];
}

FrameList stage5_trail_list(void) { return stage5_data.e_trail_list; }

/* Two bytes a row, at twice the (frame less $8E) in a byte: the row is the offset over two. */
uint8_t stage5_trail_offset(uint8_t row, unsigned k)
{
    return stage5_data.e_trail_offsets[row >> 1][k & 1u];
}

FrameList stage5_drift_list(void) { return stage5_data.e_drift_list; }

/* By the platform's start argument, a byte. */
uint8_t stage5_drift_end_frame(uint8_t start_arg)
{
    return stage5_data.e_drift_end_frames[start_arg];
}

/* The fish's Y is picked by two random bits, its X by three. */
uint8_t stage5_fish_y(uint8_t pick)
{
    return stage5_data.e_fish_ys[pick & 3u];
}

uint8_t stage5_fish_x(uint8_t pick)
{
    return stage5_data.e_fish_xs[pick & 7u];
}

FrameList stage5_fish_flight_list(void) { return stage5_data.e_fish_flight_list; }
FrameList stage5_fish_sink_list(void) { return stage5_data.e_fish_sink_list; }
