/*
 * stage10_g3_tables.c: the readers of the tables of stage 10's objects' overlay that kinds $38 to $40 read (stage10_g3_tables.h),
 * over the tables as the game holds them (stage10_g3_data.h, written by tools/tablegen). Each indexes as the original's code did:
 * an index in a byte where it took one.
 */
#include "data/stage10_g3_data.h"
#include "data/stage10_g3_tables.h"
#include "system/fault.h"

FrameList stage10_g3_shoot_list(void) { return stage10_g3_data.shoot_list; }
int16_t stage10_g3_fire_speed(unsigned facing_left) { return stage10_g3_data.fire_speeds[fault_index("stage10_g3_fire_speed", "index", facing_left, 2u)]; }
FrameList stage10_g3_door_list(void) { return stage10_g3_data.door_list; }
FrameList stage10_g3_orbit_list(void) { return stage10_g3_data.orbit_list; }
FrameList stage10_g3_away_list(void) { return stage10_g3_data.away_list; }
FrameList stage10_g3_swallow_list(void) { return stage10_g3_data.swallow_list; }
int16_t stage10_g3_away_speed(unsigned side) { return stage10_g3_data.away_speeds[fault_index("stage10_g3_away_speed", "index", side, 2u)]; }
int16_t stage10_g3_pull_step(unsigned side) { return stage10_g3_data.pull_steps[fault_index("stage10_g3_pull_step", "index", side, 2u)]; }
FrameList stage10_g3_fall_list(void) { return stage10_g3_data.fall_list; }

/* The caller passes the slot's entry (the slot less $10), 0 to 8. The X word is the first of its four bytes, the Y word the second. */
int16_t stage10_g3_start_move(unsigned entry, unsigned axis)
{
    entry = fault_index("stage10_g3_start_move", "entry", entry, 9u);
    axis = fault_index("stage10_g3_start_move", "axis", axis, 2u);
    return stage10_g3_data.start_moves[entry][axis];
}

int16_t stage10_g3_start_speed(unsigned entry, unsigned axis)
{
    entry = fault_index("stage10_g3_start_speed", "entry", entry, 9u);
    axis = fault_index("stage10_g3_start_speed", "axis", axis, 2u);
    return stage10_g3_data.start_speeds[entry][axis];
}
