/*
 * gate_data.h: the gate's and the tile pieces' tables as the game holds them: the schema of gen/gate_data.c, which tools/tablegen
 * writes from the disc (tools/tablegen/gen_gate.c names the contexts), one set for each stage route that runs the kind, picked by
 * the stage the game holds (g.stage's index and secret bit, as StageLoad takes them). An array's length is every index its reader
 * can give (tile_piece_record's byte offset added to a byte, tile_piece_entry's byte index).
 */
#ifndef RONDO_GATE_DATA_H
#define RONDO_GATE_DATA_H

#include <stdbool.h>
#include <stdint.h>

#define GATE_ROUTES 24
/* tile_piece_record's address is the records' place plus a byte y plus a field of 0 to 7 (fields 0 to 6 and 7, the Y speed's, which
   the debris and the pieces take with 6 and 6 + 1): y + field runs 0 to 255 + 7. */
#define GATE_PIECE_RECORD_BYTES (256 + 7)
#define GATE_PIECE_ENTRY_BYTES 256

typedef struct GateRoute {
    uint8_t stage;                      /* g.stage & STAGE_INDEX_MASK */
    bool secret;
    uint8_t first_frames[2];            /* the gate's first frame by side */
    uint8_t list_offsets[2];            /* what its frame has added for its list by side */
    bool has_pieces;                    /* the route runs kind $17 (stage 5's own kind $17 is not the tile piece) */
    uint8_t piece_records[GATE_PIECE_RECORD_BYTES];     /* by the record's start y plus the field */
    uint8_t piece_entries[GATE_PIECE_ENTRY_BYTES];      /* by the row's sixteen places plus the hit */
} GateRoute;

extern const GateRoute gate_routes[GATE_ROUTES];

#endif
