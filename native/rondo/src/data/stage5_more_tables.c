/*
 * stage5_more_tables.c: the reader of the one table of the routines zStage 5's piece B takes from other record files (see
 * stage5_more_tables.h), over the table as the game holds it (stage5_data.h, written by tools/tablegen). The tables lay $18 bytes
 * into the places the record names ($A146 and $A166).
 */
#include "data/data_internal.h"
#include "data/stage5_data.h"
#include "data/stage5_more_tables.h"

uint8_t stage5_more_mark_beat(unsigned mode_two, unsigned beat)
{
    return stage5_data.more_mark_beats[mode_two ? 1u : 0u][data_index(beat, STAGE5_MARK_BEATS, __func__)];
}
