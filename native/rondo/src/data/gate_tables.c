/*
 * gate_tables.c: the gate's and stage 2's tile pieces' tables (see gate_tables.h), over the tables as the game holds them
 * (gate_data.h, written by tools/tablegen for each stage route that runs the kinds). They are those of the stage the game holds:
 * g.stage's index and secret bit, as StageLoad takes them.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/gate_data.h"
#include "data/gate_tables.h"
#include "system/stage.h"
#include "system/state.h"

static const GateRoute *route(void)
{
    unsigned stage = g.stage & STAGE_INDEX_MASK;
    bool secret = (g.stage & STAGE_SECRET_BIT) != 0;

    for (unsigned i = 0; i < GATE_ROUTES; i++)
        if (gate_routes[i].stage == stage && gate_routes[i].secret == secret)
            return &gate_routes[i];
    fprintf(stderr, "rondo: the gate has no tables for stage %u%s\n", stage, secret ? " (secret)" : "");
    exit(1);
}

/* The route's tile pieces, for a route that has them. */
static const GateRoute *with_pieces(void)
{
    const GateRoute *r = route();

    if (!r->has_pieces) {
        fprintf(stderr, "rondo: stage %u%s has no tile piece tables\n", r->stage, r->secret ? " (secret)" : "");
        exit(1);
    }
    return r;
}

/* The side is the start argument's bit 0. */
uint8_t gate_first_frame(unsigned side)
{
    if (side > 1u) {
        fprintf(stderr, "rondo: the gate has no side %u\n", side);
        exit(1);
    }
    return route()->first_frames[side];
}

uint8_t gate_list_offset(unsigned side)
{
    if (side > 1u) {
        fprintf(stderr, "rondo: the gate has no side %u\n", side);
        exit(1);
    }
    return route()->list_offsets[side];
}

/* The records' place plus the byte y plus the field, as the original added them: a sum past the table is a field the game does not
   give (its fields are 0 to 7). */
uint8_t tile_piece_record(uint8_t y, unsigned field)
{
    if (field > 7u) {
        fprintf(stderr, "rondo: the tile piece has no record field %u\n", field);
        exit(1);
    }
    return with_pieces()->piece_records[y + field];
}

uint8_t tile_piece_entry(uint8_t index)
{
    return with_pieces()->piece_entries[index];
}
