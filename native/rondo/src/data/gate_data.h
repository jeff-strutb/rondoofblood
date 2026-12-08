/*
 * gate_data.h: the gate's and the tile pieces' tables as the game holds them: the schema of gen/gate_data.c, which tools/tablegen
 * writes from the disc (tools/tablegen/gen_gate.c names the contexts), one set for each stage route that runs the kind, picked by
 * the stage the game holds (g.stage's index and secret bit, as StageLoad takes them). An array's length is every index its reader
 * can give (the pieces a route has, tile_piece_entry's row and hit).
 */
#ifndef RONDO_GATE_DATA_H
#define RONDO_GATE_DATA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "data/stage_id.h"

#include "data/gate_tables.h"

#define GATE_ROUTES 24
/* A route's tile piece records are 16 bytes each in the original, as many as lie between the records' place and the entries' place
   (tools/tablegen/gen_gate.c); its entries are 16 for each row its records name. */
typedef struct GateRoute {
    StageId stage;                      /* the route: the stage's level, route and secret flag */
    uint8_t first_frames[2];            /* the gate's first frame by side */
    uint8_t list_offsets[2];            /* what its frame has added for its list by side */
    bool has_pieces;                    /* the route runs kind $17 (stage 5's own kind $17 is not the tile piece) */
    unsigned piece_count;               /* the records: 0 for a route with no piece tables */
    const TilePieceRecord *piece_records;   /* by the piece; NULL when there are none */
    unsigned piece_entry_bytes;         /* 16 for each row the records name: the most their row field gives, plus one, times 16 */
    const uint8_t *piece_entries;       /* by the row's sixteen places plus the hit; NULL when there are none */
} GateRoute;

extern const GateRoute gate_routes[GATE_ROUTES];

#endif
