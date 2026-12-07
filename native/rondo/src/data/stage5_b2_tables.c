/*
 * stage5_b2_tables.c: the readers of zStage 5's kinds $2B, $2C and $2E's tables (stage5_b2_tables.h), over the tables as the game
 * holds them (stage5_data.h, written by tools/tablegen). Each reader indexes as the original's code did.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage5_b2_tables.h"
#include "data/stage5_data.h"
#include "data/data_internal.h"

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

/* The speeds are by the side of the player, which the callers pass as bit 0 of a byte (object_side_of_player & 1), or by the walker's
   side (0 or 1: the player's side, or the object's facing, or its reverse). */
uint16_t stage5_b2_pull(unsigned side)
{
    return stage5_data.b2_pulls[side & 1u];
}

int8_t stage5_b2_slash_speed(uint8_t number)
{
    return stage5_data.b2_slash_speeds[data_index(number, 2u, __func__)];
}

FrameList stage5_b2_slash_list(void)
{
    return stage5_data.b2_slash_list;
}

FrameList stage5_b2_land_list(void)
{
    return stage5_data.b2_land_list;
}

uint16_t stage5_b2_hop_speed(unsigned side)
{
    return stage5_data.b2_hop_speeds[side & 1u];
}

/* By the object's state, a byte. */
uint8_t stage5_b2_faces_player(uint8_t state)
{
    return stage5_data.b2_faces_player[inside(state, STAGE5_B2_FACES_STATES, __func__)];
}

uint8_t stage5_b2_grabs(uint8_t state)
{
    return stage5_data.b2_grabs[inside(state, STAGE5_B2_GRAB_STATES, __func__)];
}

uint8_t stage5_b2_hitbox_row(uint8_t index)
{
    return stage5_data.b2_hitbox_rows[inside(index, STAGE5_B2_BOX_FRAMES, __func__)];
}

/* The hit box of a row. */
Stage5Box stage5_b2_hitbox(uint8_t row)
{
    return stage5_data.b2_hitbox_boxes[inside(row, STAGE5_B2_HITBOX_ROWS, __func__)];
}
