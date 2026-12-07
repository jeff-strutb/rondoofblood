/*
 * stage10_g3_data.h: the tables of stage 10's objects' overlay that kinds $38 to $40 read (stage10_g3_tables.h) as the game holds
 * them: the schema of gen/stage10_g3_data.c, which tools/tablegen writes from the disc. An array's length is every index its reader
 * can give: the reader's own index in a byte, as the original indexed it.
 */
#ifndef RONDO_STAGE10_G3_DATA_H
#define RONDO_STAGE10_G3_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage10_g3_tables.h"

typedef struct Stage10G3Data {
    FrameList shoot_list;
    int16_t fire_speeds[2];                    /* whole X speeds (the original byte is the high byte, the low byte 0) */
    FrameList door_list;
    FrameList orbit_list;
    FrameList away_list;
    FrameList swallow_list;
    int16_t away_speeds[2];                     /* words by the side ($C5B9) */
    int16_t pull_steps[2];                       /* words by the side ($C5EC) */
    FrameList fall_list;
    int16_t start_moves[9][2];                  /* by the slot less $10 (slots $10 to $18, four bytes each, $C739 to $C75D), then the axis */
    int16_t start_speeds[9][2];                 /* the same ($C75D to $C781) */
} Stage10G3Data;

extern const Stage10G3Data stage10_g3_data;

#endif
