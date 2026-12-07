/*
 * stage10_g3_tables.c: the readers of the tables of stage 10's objects' overlay that kinds $38 to $40 read (stage10_g3_tables.h),
 * over the tables as the game holds them (stage10_g3_data.h, written by tools/tablegen). Each indexes as the original's code did:
 * an index in a byte where it took one.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage10_g3_data.h"
#include "data/stage10_g3_tables.h"

/* An index a table has no entry for: a loud stop (FIX_BRIEF rule 8). */
static unsigned within(unsigned index, unsigned count, const char *reader)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

FrameList stage10_g3_shoot_list(void) { return stage10_g3_data.shoot_list; }
int16_t stage10_g3_fire_speed(unsigned facing_left) { return stage10_g3_data.fire_speeds[within(facing_left, 2u, "stage10_g3_fire_speed")]; }
FrameList stage10_g3_door_list(void) { return stage10_g3_data.door_list; }
FrameList stage10_g3_orbit_list(void) { return stage10_g3_data.orbit_list; }
FrameList stage10_g3_away_list(void) { return stage10_g3_data.away_list; }
FrameList stage10_g3_swallow_list(void) { return stage10_g3_data.swallow_list; }
int16_t stage10_g3_away_speed(unsigned side) { return stage10_g3_data.away_speeds[within(side, 2u, "stage10_g3_away_speed")]; }
int16_t stage10_g3_pull_step(unsigned side) { return stage10_g3_data.pull_steps[within(side, 2u, "stage10_g3_pull_step")]; }
FrameList stage10_g3_fall_list(void) { return stage10_g3_data.fall_list; }

/* The caller passes the slot's entry (the slot less $10), 0 to 8. The X word is the first of its four bytes, the Y word the second. */
static unsigned slot_entry(unsigned entry, unsigned axis, const char *reader)
{
    if (entry >= 9u || axis >= 2u) {
        fprintf(stderr, "rondo: %s: entry %u axis %u, the table has 9 entries of two words\n", reader, entry, axis);
        exit(1);
    }
    return entry;
}

int16_t stage10_g3_start_move(unsigned entry, unsigned axis)
{
    return stage10_g3_data.start_moves[slot_entry(entry, axis, "stage10_g3_start_move")][axis];
}

int16_t stage10_g3_start_speed(unsigned entry, unsigned axis)
{
    return stage10_g3_data.start_speeds[slot_entry(entry, axis, "stage10_g3_start_speed")][axis];
}
