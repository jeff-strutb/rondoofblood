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
    for (unsigned i = 0; i < GATE_ROUTES; i++)
        if (stage_same_route(gate_routes[i].stage, g.stage))
            return &gate_routes[i];
    fprintf(stderr, "rondo: the gate has no tables for level %u%s%s\n", (unsigned)g.stage.level, g.stage.route_second ? " second route" : "", g.stage.secret ? " (secret)" : "");
    exit(1);
}

/* The route's tile pieces, for a route that has them. */
static const GateRoute *with_pieces(void)
{
    const GateRoute *r = route();

    if (!r->has_pieces) {
        fprintf(stderr, "rondo: level %u%s%s has no tile piece tables\n", (unsigned)r->stage.level, r->stage.route_second ? " second route" : "", r->stage.secret ? " (secret)" : "");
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

/* A piece the route has no record for is one the game does not give. */
TilePieceRecord tile_piece_record(unsigned piece)
{
    const GateRoute *r = with_pieces();

    if (piece >= r->piece_count) {
        fprintf(stderr, "rondo: tile_piece_record: piece %u, the route has %u records\n", piece, r->piece_count);
        exit(1);
    }
    return r->piece_records[piece];
}

TilePieceSpeed tile_piece_speed(unsigned piece, unsigned break_less_1)
{
    TilePieceRecord record = tile_piece_record(piece);

    if (break_less_1 >= TILE_PIECE_SPEEDS) {
        fprintf(stderr, "rondo: tile_piece_speed: break %u, a record holds %u speeds\n", break_less_1, TILE_PIECE_SPEEDS);
        exit(1);
    }
    return record.speeds[break_less_1];
}

/* The entries are a row of sixteen a row of the record's row field; a hit past the row's sixteen reads on into the next row, as the
   disc's table does, and a place past the table's last row is one the game does not give. */
uint8_t tile_piece_entry(unsigned row, unsigned hit)
{
    const GateRoute *r = with_pieces();
    unsigned index = row * 16u + hit;

    if (index >= r->piece_entry_bytes) {
        fprintf(stderr, "rondo: tile_piece_entry: row %u hit %u, the route's entries have %u bytes\n", row, hit, r->piece_entry_bytes);
        exit(1);
    }
    return r->piece_entries[index];
}
