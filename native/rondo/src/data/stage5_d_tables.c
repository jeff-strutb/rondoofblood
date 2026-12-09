/*
 * stage5_d_tables.c: the readers of zStage 5's objects of stage05_objects_d's tables (stage5_d_tables.h), over the tables as the
 * game holds them (stage5_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte
 * where it took one; a facing as the one bit it is.
 */
#include "data/stage5_d_tables.h"
#include "data/stage5_data.h"
#include "data/data_internal.h"
#include "system/fault.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

/* The walk's direction is 0 (left) or 1 (right) (stage5_d.c). */
int16_t stage5_d_walk_speed(uint8_t direction)
{
    return stage5_data.d_walk_speeds[data_index(direction, 2u, __func__)];
}

FrameList stage5_d_walk_list(void) { return stage5_data.d_walk_list; }

uint8_t stage5_d_next_attack(uint8_t row)
{
    return stage5_data.d_next_attacks[row & 7u];
}

FrameList stage5_d_slash_list(void) { return stage5_data.d_slash_list; }

int16_t stage5_d_slash_speed(uint8_t facing)
{
    return stage5_data.d_slash_speeds[data_index(facing, 2u, __func__)];
}

FrameList stage5_d_backstep_list(void) { return stage5_data.d_backstep_list; }

int16_t stage5_d_backstep_speed(uint8_t facing)
{
    return stage5_data.d_backstep_speeds[data_index(facing, 2u, __func__)];
}

int16_t stage5_d_thrust_speed(uint8_t facing)
{
    return stage5_data.d_thrust_speeds[data_index(facing, 2u, __func__)];
}

FrameList stage5_d_thrust_list(void) { return stage5_data.d_thrust_list; }
FrameList stage5_d_throw_list(void) { return stage5_data.d_throw_list; }

uint8_t stage5_d_attack_pause(uint8_t row)
{
    return stage5_data.d_attack_pauses[row & 3u];
}

FrameList stage5_d_rain_list(void) { return stage5_data.d_rain_list; }

/* The eight counts the rain's loop reads: rows 0 to 7. */
uint8_t stage5_d_rain_count(uint8_t row)
{
    row = fault_index("stage5_d_rain_count", "rain row", row, 8u);
    return stage5_data.d_rain_counts[row];
}

Stage5Velocity stage5_d_rain_speed(uint8_t row)
{
    row = fault_index("stage5_d_rain_speed", "rain row", row, 8u);
    return stage5_data.d_rain_speeds[row];
}

/* The ten strips the dissolve's loop reads. */
TileWord stage5_d_strip_place(unsigned strip)
{
    strip = fault_index("stage5_d_strip_place", "dissolve strip", strip, STAGE5_D_STRIPS);
    return stage5_data.d_strip_places[strip];
}

int16_t stage5_d_dagger_speed(uint8_t facing)
{
    return stage5_data.d_dagger_speeds[data_index(facing, 2u, __func__)];
}

FrameList stage5_d_dagger_list(void) { return stage5_data.d_dagger_list; }

/* Four bytes a row: the row is the dagger's frame less its first frame. */
Stage5Box stage5_d_dagger_box(uint8_t row)
{
    return stage5_data.d_dagger_boxes[fault_index("stage5_d_dagger_box", "index", row, STAGE5_D_DAGGER_BOXES)];
}

uint16_t stage5_d_hop_speed(uint8_t facing)
{
    return stage5_data.d_hop_speeds[data_index(facing, 2u, __func__)];
}

/* The shield's rows are 0 to $22 (the holder's frame less 1, the last row kept). */
Stage5Box stage5_d_shield_box(uint8_t row)
{
    row = fault_index("stage5_d_shield_box", "shield box", row, STAGE5_D_SHIELD_BOXES);
    return stage5_data.d_shield_boxes[row];
}

/* Kind $3C's start argument is three random bits (object/stage5_e.c DripEmitter0940 starts it with the random byte masked to 7). */
uint8_t stage5_d_wait(uint8_t argument)
{
    argument = fault_index("stage5_d_wait", "walker argument", argument, STAGE5_D_ARGUMENTS);
    return stage5_data.d_waits[argument];
}

FrameList stage5_d_walk_pause_list(uint8_t argument)
{
    FrameList found;

    argument = fault_index("stage5_d_walk_pause_list", "walker argument", argument, STAGE5_D_ARGUMENTS);
    found = stage5_data.d_walk_pause_lists[argument];
    if (!found) {
        fault("stage5_d_walk_pause_list", "walk pause list", argument, STAGE5_D_ARGUMENTS);
        found = no_list;
    }
    return found;
}
