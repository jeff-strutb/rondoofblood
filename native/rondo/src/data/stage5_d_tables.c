/*
 * stage5_d_tables.c: the readers of zStage 5's objects of stage05_objects_d's tables (stage5_d_tables.h), over the tables as the
 * game holds them (stage5_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte
 * where it took one; a facing as the one bit it is.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage5_d_tables.h"
#include "data/stage5_data.h"
#include "data/data_internal.h"

/* An index the tables have no entry for: one no caller of the game passes (tools/tablegen gen_stage5.c). */
static void outside(const char *what, unsigned index)
{
    fprintf(stderr, "rondo: stage 5 has no %s %u\n", what, index);
    exit(1);
}

/* An index past the end of the table the reader reads: the original read the bytes after the table, which are another table's or
   code; no object of the game does (the limit is the table's own extent in the original's overlay, STAGE5_* in stage5_data.h). */
static unsigned inside(unsigned index, unsigned count, const char *reader)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list)
        outside(what, index);
    return list;
}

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
    if (row >= 8u)
        outside("rain row", row);
    return stage5_data.d_rain_counts[row];
}

Stage5Velocity stage5_d_rain_speed(uint8_t row)
{
    if (row >= 8u)
        outside("rain row", row);
    return stage5_data.d_rain_speeds[row];
}

/* The ten strips the dissolve's loop reads. */
TileWord stage5_d_strip_place(unsigned strip)
{
    if (strip >= STAGE5_D_STRIPS)
        outside("dissolve strip", strip);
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
    return stage5_data.d_dagger_boxes[inside(row, STAGE5_D_DAGGER_BOXES, __func__)];
}

uint16_t stage5_d_hop_speed(uint8_t facing)
{
    return stage5_data.d_hop_speeds[data_index(facing, 2u, __func__)];
}

/* The shield's rows are 0 to $22 (the holder's frame less 1, the last row kept). */
Stage5Box stage5_d_shield_box(uint8_t row)
{
    if (row >= STAGE5_D_SHIELD_BOXES)
        outside("shield box", row);
    return stage5_data.d_shield_boxes[row];
}

/* Kind $3C's start argument is three random bits (object/stage5_e.c DripEmitter0940 starts it with the random byte masked to 7). */
uint8_t stage5_d_wait(uint8_t argument)
{
    if (argument >= STAGE5_D_ARGUMENTS)
        outside("walker argument", argument);
    return stage5_data.d_waits[argument];
}

FrameList stage5_d_walk_pause_list(uint8_t argument)
{
    if (argument >= STAGE5_D_ARGUMENTS)
        outside("walker argument", argument);
    return present(stage5_data.d_walk_pause_lists[argument], "walk pause list", argument);
}
