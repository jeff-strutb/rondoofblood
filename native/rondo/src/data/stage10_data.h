/*
 * stage10_data.h: the tables of stage 10's objects' overlay (stage10_tables.h) as the game holds them: the schema of
 * gen/stage10_data.c, which tools/tablegen writes from the disc. An array's length is every index its reader can give.
 */
#ifndef RONDO_STAGE10_DATA_H
#define RONDO_STAGE10_DATA_H

#include <stdint.h>

#include "data/stage10_tables.h"

typedef struct Stage10Data {
    uint8_t burst_next_kinds[8];
    uint8_t shift_limits[3];                    /* by the row: the block below's count 0 to 2, or the most (2) (stage0a_objects_c.c:1037) */
    uint8_t shift_first_scripts[2];             /* by the start argument 0 or 1 (stage0a_objects_c.c:1038) */
} Stage10Data;

extern const Stage10Data stage10_data;

#endif
