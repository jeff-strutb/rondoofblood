/*
 * stage10_tables.c: the readers of the tables of stage 10's objects' overlay (stage10_tables.h), over the tables as the game holds
 * them (stage10_data.h, written by tools/tablegen). Each indexes as the original's code did: an index in a byte where it took one.
 */
#include "data/stage10_data.h"
#include "data/stage10_tables.h"
#include "system/fault.h"

uint8_t stage10_burst_next_kind(unsigned pick)
{
    return stage10_data.burst_next_kinds[pick & 7u];
}

uint8_t stage10_shift_limit(unsigned row)
{
    row = fault_index("stage10_shift_limit", "row", row, 3u);
    return stage10_data.shift_limits[row];
}

uint8_t stage10_shift_first_script(unsigned arg)
{
    arg = fault_index("stage10_shift_first_script", "start argument", arg, 2u);
    return stage10_data.shift_first_scripts[arg];
}
