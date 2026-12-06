/*
 * chain_data.h: the chain's tables as the game holds them (chain_tables.h says what each is): the schema of gen/chain_data.c, which
 * tools/tablegen writes from the disc, one set for each objects' overlay that has the chain (stage 7's and stage 8's), by the
 * overlay the look names. An array's length is every index its reader can give: the reader's own index in a byte, as the original
 * indexed it (tools/tablegen/gen_chain.c names the domains).
 */
#ifndef RONDO_CHAIN_DATA_H
#define RONDO_CHAIN_DATA_H

#include <stdint.h>

#include "data/chain_tables.h"
#include "data/frame_list.h"

#define CHAIN_SWAY_ROWS 64              /* the row, four bytes a row, in a byte */
#define CHAIN_WAITS 4
#define CHAIN_STEPS 16
#define CHAIN_EASES 128                 /* the ease, doubled, in a byte */
#define CHAIN_LINKS 256
#define CHAIN_LAUNCHES 64               /* the link, four bytes a launch, in a byte */
#define CHAIN_FLICKERS 2

typedef struct ChainTables {
    ChainSwayRow sway_rows[CHAIN_SWAY_ROWS];
    uint8_t waits[CHAIN_WAITS];
    uint8_t next_states[CHAIN_STEPS];   /* the pattern's state for each step: the states table by the steps table */
    uint8_t speed_targets[CHAIN_EASES];
    uint16_t speed_steps[CHAIN_EASES];
    uint8_t trail_places[CHAIN_LINKS];
    uint8_t turn_frames[CHAIN_LINKS];
    uint8_t turn_targets[CHAIN_LINKS];
    ChainLaunch launches[CHAIN_LAUNCHES];
    uint8_t flicker_frames[CHAIN_FLICKERS];
    uint8_t piece_counts[CHAIN_PIECE_COUNTS];
    FrameList shot_list;
    FrameList firing_list;
} ChainTables;

/* By ObjectOverlay: NULL for an overlay that has no chain. */
extern const ChainTables *const chain_tables[OBJECT_OVERLAYS];

#endif
