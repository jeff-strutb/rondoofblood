/*
 * lob_data.h: the lob's and the faller's tables as the game holds them (lob_tables.h says what each is): the schema of
 * gen/lob_data.c, which tools/tablegen writes from the disc, one set for each objects' overlay that has their code (stage 4's,
 * stage 7's and stage 8's), by the overlay the caller names. An array's length is every index its reader can give
 * (tools/tablegen/gen_lob.c names the domains and the picks a list is generated for).
 */
#ifndef RONDO_LOB_DATA_H
#define RONDO_LOB_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/lob_tables.h"

#define LOB_SPEEDS 8                    /* the distance in steps of 32 pixels: 16 bytes, StepLobArc's table to its next routine (07DC:231,
                                           enemies_stage04_temp.c:1371; stage 7 0BFC:700; stage 8 0D5E:3FD) */
#define LOB_FALL_LISTS 4                /* the picks: four words, 0xBA89 to 0xBA91, then ThrowFromHandAndMove07DB (07DC:291, stage04_objects_b.c:478) */

typedef struct LobTables {
    int16_t speeds[LOB_SPEEDS];
    FrameList list;
    FrameList fall_lists[LOB_FALL_LISTS];       /* by pick: only the picks the game gives; NULL for the others */
} LobTables;

/* By ObjectTablesStage: NULL for an overlay that has no lob. */
extern const LobTables *const lob_tables[OBJECT_TABLES_STAGES];

#endif
