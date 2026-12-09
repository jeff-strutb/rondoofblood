/*
 * gate_tables.c: the gate's and stage 2's tile pieces' tables (see gate_tables.h), over the tables as the game holds them
 * (gate_data.h, written by tools/tablegen for each stage route that runs the kinds). They are those of the stage the game holds:
 * g.stage's index and secret bit, as StageLoad takes them.
 */
#include "data/gate_data.h"
#include "data/gate_tables.h"
#include "system/fault.h"
#include "system/stage.h"
#include "system/state.h"

static const GateRoute *route(void)
{
    for (unsigned i = 0; i < GATE_ROUTES; i++)
        if (stage_same_route(gate_routes[i].stage, g.stage))
            return &gate_routes[i];
    fault("gate_route", "level", g.stage.level, GATE_ROUTES);
    return &gate_routes[0];
}

/* The route's tile pieces, for a route that has them (a route that has none holds no records and no entries). */
static const GateRoute *with_pieces(void)
{
    const GateRoute *r = route();

    if (!r->has_pieces)
        fault("with_pieces", "level", r->stage.level, GATE_ROUTES);
    return r;
}

/* The side is the start argument's bit 0. */
uint8_t gate_first_frame(unsigned side)
{
    side = fault_index("gate_first_frame", "side", side, 2u);
    return route()->first_frames[side];
}

uint8_t gate_list_offset(unsigned side)
{
    side = fault_index("gate_list_offset", "side", side, 2u);
    return route()->list_offsets[side];
}

/* A piece the route has no record for is one the game does not give: a fault, and the first record, or a record of zeros on a
   route that has none. */
TilePieceRecord tile_piece_record(unsigned piece)
{
    const GateRoute *r = with_pieces();

    if (piece >= r->piece_count) {
        TilePieceRecord none = { 0 };

        fault("tile_piece_record", "piece", piece, r->piece_count);
        return r->piece_count != 0 ? r->piece_records[0] : none;
    }
    return r->piece_records[piece];
}

TilePieceSpeed tile_piece_speed(unsigned piece, unsigned break_less_1)
{
    TilePieceRecord record = tile_piece_record(piece);

    break_less_1 = fault_index("tile_piece_speed", "break less 1", break_less_1, TILE_PIECE_SPEEDS);
    return record.speeds[break_less_1];
}

/* The entries are a row of sixteen a row of the record's row field; a hit past the row's sixteen reads on into the next row, as the
   disc's table does, and a place past the table's last row is one the game does not give: a fault, and the first entry, or 0 on a
   route that has none. */
uint8_t tile_piece_entry(unsigned row, unsigned hit)
{
    const GateRoute *r = with_pieces();
    unsigned index = row * 16u + hit;

    if (index >= r->piece_entry_bytes) {
        fault("tile_piece_entry", "row times 16 plus hit", index, r->piece_entry_bytes);
        return r->piece_entry_bytes != 0 ? r->piece_entries[0] : 0;
    }
    return r->piece_entries[index];
}
