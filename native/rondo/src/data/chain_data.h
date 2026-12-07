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

/* Each count is the table's own entries in the original (the next routine's start less the table's, in both overlays): 4 rows at
   0BFD:6BC to 6CC (AngleFromNinthToPlayer0BFD starts 0BFD:6CC), 3 eases (EaseWorkFToTarget0BFD's tables C7CF, C7D4 to C7DA, where
   StartKindC2ThenState1_0BFD starts 0BFD:7DA), 16 trail places (0BFE:1B9 EaseThenBySubstate0BFE starts after), 9 turn frames and 9
   turn targets (0BFE:1FC, 0BFE:229), 9 launches (0BFE:2CD). The reader stops on an index past its count. */
#define CHAIN_SWAY_ROWS 4
#define CHAIN_WAITS 4
#define CHAIN_STEPS 16
#define CHAIN_EASES 3
#define CHAIN_TRAIL_PLACES 16
#define CHAIN_TURNS 9
#define CHAIN_LAUNCHES 9
#define CHAIN_FLICKERS 2

typedef struct ChainTables {
    ChainSwayRow sway_rows[CHAIN_SWAY_ROWS];
    uint8_t waits[CHAIN_WAITS];
    uint8_t next_states[CHAIN_STEPS];   /* the pattern's state for each step: the states table by the steps table */
    uint8_t speed_targets[CHAIN_EASES];
    uint16_t speed_steps[CHAIN_EASES];
    uint8_t trail_places[CHAIN_TRAIL_PLACES];
    uint8_t turn_frames[CHAIN_TURNS];
    uint8_t turn_targets[CHAIN_TURNS];
    ChainLaunch launches[CHAIN_LAUNCHES];
    uint8_t flicker_frames[CHAIN_FLICKERS];
    uint8_t piece_counts[CHAIN_PIECE_COUNTS];
    FrameList shot_list;
    FrameList firing_list;
} ChainTables;

/* By ObjectTablesStage: NULL for an overlay that has no chain. */
extern const ChainTables *const chain_tables[OBJECT_TABLES_STAGES];

#endif
