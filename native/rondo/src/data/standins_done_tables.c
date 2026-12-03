/*
 * standins_done_tables.c: the stage overlay's masks of the bit its rows clear (standins_done_tables.h), at the addresses the
 * overlay's code (ClearStageBitRows, $92DF) reads them at, in the stage overlay's bank. Every stage overlay holds the code and the
 * tables at the same places with the same bytes.
 */
#include "data/data_internal.h"
#include "data/standins_done_tables.h"

#define CLEAR_BIT_LO 0x9327u            /* StageClearBitLo: the low byte of the AND mask by entry */
#define CLEAR_BIT_HI 0x932Fu            /* StageClearBitHi: the high byte */

uint16_t stage_clear_bit_mask(unsigned entry)
{
    unsigned i = entry & (STAGE_CLEAR_BIT_ENTRIES - 1u);
    unsigned lo = stage_overlay_byte((uint16_t)(CLEAR_BIT_LO + i));
    unsigned hi = stage_overlay_byte((uint16_t)(CLEAR_BIT_HI + i));

    return (uint16_t)(lo | hi << 8);
}
