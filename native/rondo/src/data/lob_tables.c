/*
 * lob_tables.c: the lob's and the faller's tables (lob_tables.h), over the tables as the game holds them (lob_data.h, written by
 * tools/tablegen), by the overlay the caller names. Each indexes as the original's code did: an index in a byte where it took one.
 */
#include "data/lob_data.h"
#include "data/lob_tables.h"
#include "system/fault.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

static const LobTables *tables(ObjectTablesStage stage)
{
    if ((unsigned)stage >= OBJECT_TABLES_STAGES || !lob_tables[stage]) {
        fault("lob_tables", "stage", (unsigned)stage, OBJECT_TABLES_STAGES);
        return lob_tables[OBJECT_TABLES_STAGE4];        /* the first stage that has them */
    }
    return lob_tables[stage];
}

/* A word by distance step (the distance in steps of 32 pixels). */
int16_t lob_speed(ObjectTablesStage stage, unsigned distance_step)
{
    distance_step = fault_index("lob_speed", "distance step", distance_step, LOB_SPEEDS);
    return tables(stage)->speeds[distance_step];
}

FrameList lob_list(ObjectTablesStage stage)
{
    return tables(stage)->list;
}

/* A list's address, a word by pick: only the picks the game gives have a list (tools/tablegen/gen_lob.c). */
FrameList lob_fall_list(ObjectTablesStage stage, unsigned pick)
{
    FrameList list;

    pick = fault_index("lob_fall_list", "pick", pick, LOB_FALL_LISTS);
    list = tables(stage)->fall_lists[pick];
    if (!list) {
        fault("lob_fall_list", "faller list", pick, LOB_FALL_LISTS);
        list = no_list;
    }
    return list;
}
