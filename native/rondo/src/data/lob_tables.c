/*
 * lob_tables.c: the lob's and the faller's tables (lob_tables.h), over the tables as the game holds them (lob_data.h, written by
 * tools/tablegen), by the overlay the caller names. Each indexes as the original's code did: an index in a byte where it took one.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/lob_data.h"
#include "data/lob_tables.h"

static const LobTables *tables(ObjectTablesStage stage)
{
    if ((unsigned)stage >= OBJECT_TABLES_STAGES || !lob_tables[stage]) {
        fprintf(stderr, "rondo: %s has no lob tables\n", object_tables_stage_name(stage));
        exit(1);
    }
    return lob_tables[stage];
}

/* A word by distance step (the distance in steps of 32 pixels). */
int16_t lob_speed(ObjectTablesStage stage, unsigned distance_step)
{
    if (distance_step >= LOB_SPEEDS) {
        fprintf(stderr, "rondo: lob_speed: step %u, the table has %u\n", distance_step, (unsigned)LOB_SPEEDS);
        exit(1);
    }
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

    if (pick >= LOB_FALL_LISTS) {
        fprintf(stderr, "rondo: lob_fall_list: pick %u, the table has %u\n", pick, (unsigned)LOB_FALL_LISTS);
        exit(1);
    }
    list = tables(stage)->fall_lists[pick];
    if (!list) {
        fprintf(stderr, "rondo: %s has no faller list %u\n", object_tables_stage_name(stage), pick);
        exit(1);
    }
    return list;
}
