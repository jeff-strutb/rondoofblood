/*
 * standins_done_data.h: the table of the stage's clearing of a bit (standins_done_tables.h) as the game holds it: the schema of
 * gen/standins_done_data.c, which tools/tablegen writes from the disc (gen_standins_done.c says where it was read). The reader masks the
 * entry with STAGE_CLEAR_BIT_ENTRIES - 1, so the length is every entry.
 */
#ifndef RONDO_STANDINS_DONE_DATA_H
#define RONDO_STANDINS_DONE_DATA_H

#include <stdint.h>

#include "data/standins_done_tables.h"

typedef struct StandinsDoneData {
    uint16_t clear_bit_masks[STAGE_CLEAR_BIT_ENTRIES];     /* the AND mask that clears bit `entry` of a video memory word */
} StandinsDoneData;

extern const StandinsDoneData standins_done_data;

#endif
