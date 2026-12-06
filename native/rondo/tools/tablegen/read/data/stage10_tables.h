/*
 * stage10_tables.h: the tables of stage 10's objects' overlay (sector 1019), read where the original's code read them.
 */
#ifndef RONDO_DATA_STAGE10_TABLES_H
#define RONDO_DATA_STAGE10_TABLES_H

#include <stdint.h>

/* The kind a burst object becomes after its last burst, by the stage counter's low three bits (0 to 7). */
uint8_t stage10_burst_next_kind(unsigned pick);

/* ShiftAwayFromPlayer101F: the most shifts the right-hand block makes, by the block below's count (0 to 2), and the first tile script
   by the start argument (0 or 1). */
uint8_t stage10_shift_limit(unsigned row);
uint8_t stage10_shift_first_script(unsigned arg);

#endif
