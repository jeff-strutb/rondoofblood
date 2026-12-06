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
    uint8_t shift_limits[256];                  /* by the row, in a byte (the block before's held count, or the most) */
    uint8_t shift_first_scripts[256];           /* by the start argument, in a byte */
} Stage10Data;

extern const Stage10Data stage10_data;

#endif
