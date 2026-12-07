/*
 * stage10_tables.c: the readers of the tables of stage 10's objects' overlay (stage10_tables.h), over the tables as the game holds
 * them (stage10_data.h, written by tools/tablegen). Each indexes as the original's code did: an index in a byte where it took one.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage10_data.h"
#include "data/stage10_tables.h"

uint8_t stage10_burst_next_kind(unsigned pick)
{
    return stage10_data.burst_next_kinds[pick & 7u];
}

uint8_t stage10_shift_limit(unsigned row)
{
    if (row >= 3u) {
        fprintf(stderr, "rondo: stage10_shift_limit: row %u, the table has 3 entries\n", row);
        exit(1);
    }
    return stage10_data.shift_limits[row];
}

uint8_t stage10_shift_first_script(unsigned arg)
{
    if (arg >= 2u) {
        fprintf(stderr, "rondo: stage10_shift_first_script: start argument %u, the table has 2 entries\n", arg);
        exit(1);
    }
    return stage10_data.shift_first_scripts[arg];
}
