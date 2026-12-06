/*
 * stage10_g3_tables.c: the readers of the tables of stage 10's objects' overlay that kinds $38 to $40 read (stage10_g3_tables.h),
 * over the tables as the game holds them (stage10_g3_data.h, written by tools/tablegen). Each indexes as the original's code did:
 * an index in a byte where it took one.
 */
#include "data/stage10_g3_data.h"
#include "data/stage10_g3_tables.h"

FrameList stage10_g3_shoot_list(void) { return stage10_g3_data.shoot_list; }
int16_t stage10_g3_fire_speed(unsigned facing_left) { return stage10_g3_data.fire_speeds[facing_left & 0xFFu]; }
FrameList stage10_g3_door_list(void) { return stage10_g3_data.door_list; }
FrameList stage10_g3_orbit_list(void) { return stage10_g3_data.orbit_list; }
FrameList stage10_g3_away_list(void) { return stage10_g3_data.away_list; }
FrameList stage10_g3_swallow_list(void) { return stage10_g3_data.swallow_list; }
int16_t stage10_g3_away_speed(unsigned side) { return stage10_g3_data.away_speeds[side & 0xFFu]; }
int16_t stage10_g3_pull_step(unsigned side) { return stage10_g3_data.pull_steps[side & 0xFFu]; }
FrameList stage10_g3_fall_list(void) { return stage10_g3_data.fall_list; }

/* A word at the byte offset the index is, plus two for the Y. */
int16_t stage10_g3_start_move(unsigned index, unsigned axis)
{
    return stage10_g3_data.start_moves[index & 0xFFu][axis & 1u];
}

int16_t stage10_g3_start_speed(unsigned index, unsigned axis)
{
    return stage10_g3_data.start_speeds[index & 0xFFu][axis & 1u];
}
