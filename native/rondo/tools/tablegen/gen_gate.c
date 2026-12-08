/*
 * gen_gate.c: the gate's and the tile pieces' tables (src/data/gate_data.h), read with the extraction readers
 * (read/data/gate_tables.c), for every stage route that runs the kinds.
 *
 * Context: one StageLoad for each route (tg_load_stage of its index and secret flag, the routes object/loop.c objects_stage_bind
 * binds objects for); no scene is loaded after it that these tables lie in (the gate's lie in the stage overlay's bank, the tile
 * pieces' in the objects' overlay, both written by the StageLoad). The game picks the route's set by g.stage's index and secret
 * bit.
 *   - the gate (kind $19, object/gate.c object_kind_19): every route's dispatch has case $19 (object/stage1.c, stage2.c, stage4.c
 *     to stage12.c, stage14.c, stage16.c and the secret routes' stage2s.c to stage14s.c): all 24 routes;
 *   - the tile pieces (kind $17, object/stage2_tile.c stage2_kind_17 and object/tile_piece_debris.c tile_piece_with_debris): the
 *     same 24 routes but stage 5's, whose case $17 is its own kind (object/stage5.c stage5_kind_17, no copy of the tile piece: its
 *     overlay 0939 has no tile piece tables in the reader either). Each route's tables are those of its objects' overlay, which
 *     the old reader takes from the overlay the game selects (object_tables_overlay) as loop.c does, so the unit selects it.
 *
 * Domains:
 *   gate_first_frame, gate_list_offset: the side is the start argument's bit 0 at every caller (object/gate.c): 2 entries.
 *   tile_piece_record: the route's records (the record `k`, from the original's bytes k * 16 + field), 16 bytes each, as many as lie from the records' place to the entries' place in the
 *     original (read/data/object_tables.c tile_places: the two tables follow each other; routes whose two places are equal have no
 *     records and no entries).
 *   tile_piece_entry: 16 for each row the records name (record byte 4, the row; the entry index is (row << 4) plus the hit, 0 to
 *     15): the most row any record gives, plus one, times 16.
 */
#include "data/gate_tables.h"
#include "data/object_tables.h"
#include "object_stages.h"
#include "tablegen.h"

typedef struct Route {
    unsigned stage;
    bool secret;
    ObjectOverlay overlay;
    bool has_pieces;
} Route;

/* The routes objects_stage_bind binds objects for, with the overlay each route's ObjectStage names. */
static const Route routes[] = {
    { 0, false, OVERLAY_SECTOR_0259, true },
    { 2, false, OVERLAY_SECTOR_0519, true },
    { 4, false, OVERLAY_SECTOR_07D9, true },
    { 5, false, OVERLAY_SECTOR_0939, false },
    { 6, false, OVERLAY_SECTOR_0A99, true },
    { 7, false, OVERLAY_SECTOR_0BF9, true },
    { 8, false, OVERLAY_SECTOR_0D59, true },
    { 9, false, OVERLAY_SECTOR_0EB9, true },
    { 10, false, OVERLAY_SECTOR_1019, true },
    { 11, false, OVERLAY_SECTOR_1179, true },
    { 12, false, OVERLAY_SECTOR_12D9, true },
    { 14, false, OVERLAY_SECTOR_1619, true },
    { 16, false, OVERLAY_SECTOR_18D9, true },
    { 2, true, OVERLAY_SECTOR_05C9, true },
    { 3, true, OVERLAY_SECTOR_0729, true },
    { 4, true, OVERLAY_SECTOR_0889, true },
    { 5, true, OVERLAY_SECTOR_09E9, true },
    { 6, true, OVERLAY_SECTOR_0B49, true },
    { 7, true, OVERLAY_SECTOR_0CA9, true },
    { 8, true, OVERLAY_SECTOR_0E09, true },
    { 9, true, OVERLAY_SECTOR_0F69, true },
    { 10, true, OVERLAY_SECTOR_10C9, true },
    { 12, true, OVERLAY_SECTOR_13F9, true },
    { 14, true, OVERLAY_SECTOR_16C9, true },
};
#define ROUTE_COUNT (sizeof routes / sizeof routes[0])
#define SIDES 2u
#define RECORD_BYTES 16u
#define ROW_FIELD 4u                    /* stage2_tile.c FIELD_RECORD_ROW */
#define ENTRIES_PER_ROW 16u
#define SPEED_PAIRS 5u                  /* TILE_PIECE_SPEEDS: the record's bytes 6 to 15 */

static unsigned the_character;
static uint8_t the_fill;

static void load(unsigned character, uint8_t fill)
{
    the_character = character;
    the_fill = fill;
}

static void emit(void)
{
    unsigned record_bytes[24], entry_bytes[24];

    if (ROUTE_COUNT != 24u)
        tg_fail("the gate unit has %u routes, the schema 24", (unsigned)ROUTE_COUNT);
    for (unsigned n = 0; n < ROUTE_COUNT; n++) {
        const Route *r = &routes[n];
        unsigned rows = 0;

        tg_load_stage(r->stage, r->secret, the_character, the_fill);
        object_tables_overlay(r->overlay);
        record_bytes[n] = 0;
        entry_bytes[n] = 0;
        if (!r->has_pieces)
            continue;
        if (tile_piece_entries_place() < tile_piece_records_place())
            tg_fail("stage %u%s: the entries' place is before the records'", r->stage, r->secret ? " (secret)" : "");
        record_bytes[n] = (unsigned)(tile_piece_entries_place() - tile_piece_records_place());
        if (record_bytes[n] % RECORD_BYTES != 0)
            tg_fail("stage %u%s: the records are %u bytes, not whole records", r->stage, r->secret ? " (secret)" : "", record_bytes[n]);
        if (record_bytes[n] == 0)
            continue;
        for (unsigned y = 0; y < record_bytes[n]; y += RECORD_BYTES) {
            unsigned row = tile_piece_record((uint8_t)y, ROW_FIELD);

            if (row + 1u > rows)
                rows = row + 1u;
        }
        entry_bytes[n] = rows * ENTRIES_PER_ROW;
        tg_print("static const TilePieceRecord pieces_%u%s_records[] = {", r->stage, r->secret ? "s" : "");
        for (unsigned k = 0; k < record_bytes[n] / RECORD_BYTES; k++) {
            uint8_t b[RECORD_BYTES];

            for (unsigned f = 0; f < RECORD_BYTES; f++)       /* the original's bytes of record k: its start plus the field */
                b[f] = tile_piece_record((uint8_t)(k * RECORD_BYTES + (f & ~7u)), f & 7u);
            tg_print("\n    { 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, {", b[0], b[1], b[2], b[3], b[4], b[5]);
            for (unsigned m = 0; m < SPEED_PAIRS; m++)
                tg_print(" { %d, %d },", (int)(int8_t)b[6 + 2 * m], (int)(int8_t)b[7 + 2 * m]);
            tg_print(" } },");
        }
        tg_print("\n};\nstatic const uint8_t pieces_%u%s_entries[] = {", r->stage, r->secret ? "s" : "");
        for (unsigned i = 0; i < entry_bytes[n]; i++)
            tg_print("%s0x%02X,", i % 16 == 0 ? "\n    " : " ", tile_piece_entry((uint8_t)i));
        tg_print("\n};\n\n");
    }
    tg_print("const GateRoute gate_routes[GATE_ROUTES] = {\n");
    for (unsigned n = 0; n < ROUTE_COUNT; n++) {
        const Route *r = &routes[n];

        tg_load_stage(r->stage, r->secret, the_character, the_fill);
        object_tables_overlay(r->overlay);
        tg_print("    {   /* stage %u%s, tables %s */\n        ", r->stage, r->secret ? " (secret)" : "", object_stage_name(r->overlay)->stem);
        tg_stage_id(r->stage, r->secret, false);
        tg_print(",\n        { ");
        for (unsigned side = 0; side < SIDES; side++)
            tg_print("0x%02X, ", gate_first_frame(side));
        tg_print("},\n        { ");
        for (unsigned side = 0; side < SIDES; side++)
            tg_print("0x%02X, ", gate_list_offset(side));
        tg_print("},\n        %s,\n        %u, ", r->has_pieces ? "true" : "false", record_bytes[n] / RECORD_BYTES);
        if (record_bytes[n] != 0)
            tg_print("pieces_%u%s_records, ", r->stage, r->secret ? "s" : "");
        else
            tg_print("NULL, ");
        tg_print("%u, ", entry_bytes[n]);
        if (record_bytes[n] != 0)
            tg_print("pieces_%u%s_entries,\n", r->stage, r->secret ? "s" : "");
        else
            tg_print("NULL,\n");
        tg_print("    },\n");
    }
    tg_print("};\n");
}

TG_UNIT(tg_gate, "gate_data", "data/gate_data.h", load, emit, false);
