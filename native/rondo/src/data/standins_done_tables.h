/*
 * standins_done_tables.h: the table system/standins_done.c reads: the stage overlay's masks of the bit its rows clear.
 */
#ifndef RONDO_DATA_STANDINS_DONE_TABLES_H
#define RONDO_DATA_STANDINS_DONE_TABLES_H

#include <stdint.h>

#define STAGE_CLEAR_BIT_ENTRIES 16u

/* StageClearBitLo and StageClearBitHi (the stage overlay's two 16-byte tables, one copy in each of the 24 stage overlays, all with the
   same bytes) as the one word they make: the AND mask that clears bit `entry` of a video memory word. `entry` is 0 to 15 (its low nibble). */
uint16_t stage_clear_bit_mask(unsigned entry);

#endif
