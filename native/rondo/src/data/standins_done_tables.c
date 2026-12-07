/*
 * standins_done_tables.c: the readers of the stage's masks of the bit its rows clear (standins_done_tables.h), over the table as the
 * game holds it (standins_done_data.h, written by tools/tablegen from the stage overlay: StageClearBitLo and StageClearBitHi of
 * ClearStageBitRows, $92DF, the same bytes in every stage overlay).
 */
#include "data/data_internal.h"
#include "data/standins_done_data.h"
#include "data/standins_done_tables.h"

uint16_t stage_clear_bit_mask(unsigned entry)
{
    return standins_done_data.clear_bit_masks[data_index(entry, STAGE_CLEAR_BIT_ENTRIES, __func__)];
}
