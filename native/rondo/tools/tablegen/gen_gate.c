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
 *   tile_piece_record: the address is the place plus a byte y plus the field; the callers' fields are 0 to 6 and 6 + 1 (object/
 *     stage2_tile.c, tile_piece_debris.c): y + field is 0 to 255 + 7, so the table is 263 bytes.
 *   tile_piece_entry: the index is a byte (the row's sixteen places plus the hit, in a byte): 256 entries.
 */
#include "data/gate_tables.h"
#include "data/object_tables.h"
#include "tablegen.h"

typedef struct Route {
    unsigned stage;
    bool secret;
    ObjectOverlay overlay;
    const char *overlay_name;
    bool has_pieces;
} Route;

/* The routes objects_stage_bind binds objects for, with the overlay each route's ObjectStage names. */
static const Route routes[] = {
    { 0, false, OVERLAY_SECTOR_0259, "0259", true },
    { 2, false, OVERLAY_SECTOR_0519, "0519", true },
    { 4, false, OVERLAY_SECTOR_07D9, "07D9", true },
    { 5, false, OVERLAY_SECTOR_0939, "0939", false },
    { 6, false, OVERLAY_SECTOR_0A99, "0A99", true },
    { 7, false, OVERLAY_SECTOR_0BF9, "0BF9", true },
    { 8, false, OVERLAY_SECTOR_0D59, "0D59", true },
    { 9, false, OVERLAY_SECTOR_0EB9, "0EB9", true },
    { 10, false, OVERLAY_SECTOR_1019, "1019", true },
    { 11, false, OVERLAY_SECTOR_1179, "1179", true },
    { 12, false, OVERLAY_SECTOR_12D9, "12D9", true },
    { 14, false, OVERLAY_SECTOR_1619, "1619", true },
    { 16, false, OVERLAY_SECTOR_18D9, "18D9", true },
    { 2, true, OVERLAY_SECTOR_05C9, "05C9", true },
    { 3, true, OVERLAY_SECTOR_0729, "0729", true },
    { 4, true, OVERLAY_SECTOR_0889, "0889", true },
    { 5, true, OVERLAY_SECTOR_09E9, "09E9", true },
    { 6, true, OVERLAY_SECTOR_0B49, "0B49", true },
    { 7, true, OVERLAY_SECTOR_0CA9, "0CA9", true },
    { 8, true, OVERLAY_SECTOR_0E09, "0E09", true },
    { 9, true, OVERLAY_SECTOR_0F69, "0F69", true },
    { 10, true, OVERLAY_SECTOR_10C9, "10C9", true },
    { 12, true, OVERLAY_SECTOR_13F9, "13F9", true },
    { 14, true, OVERLAY_SECTOR_16C9, "16C9", true },
};
#define ROUTE_COUNT (sizeof routes / sizeof routes[0])
#define SIDES 2u
#define RECORD_BYTES (256u + 7u)
#define ENTRY_BYTES 256u

static unsigned the_character;
static uint8_t the_fill;

static void load(unsigned character, uint8_t fill)
{
    the_character = character;
    the_fill = fill;
}

/* The record bytes by y + field: the address is the sum, so a sum past a byte is read as y 255 and the rest as field. */
static uint8_t record_byte(unsigned sum)
{
    unsigned y = sum > 255u ? 255u : sum;

    return tile_piece_record((uint8_t)y, sum - y);
}

static void emit(void)
{
    if (ROUTE_COUNT != 24u)
        tg_fail("the gate unit has %u routes, the schema 24", (unsigned)ROUTE_COUNT);
    tg_print("const GateRoute gate_routes[GATE_ROUTES] = {\n");
    for (unsigned n = 0; n < ROUTE_COUNT; n++) {
        const Route *r = &routes[n];

        tg_load_stage(r->stage, r->secret, the_character, the_fill);
        object_tables_overlay(r->overlay);
        tg_print("    {   /* stage %u%s, overlay %s */\n        %u, %s,\n        { ", r->stage, r->secret ? " (secret)" : "",
                 r->overlay_name, r->stage, r->secret ? "true" : "false");
        for (unsigned side = 0; side < SIDES; side++)
            tg_print("0x%02X, ", gate_first_frame(side));
        tg_print("},\n        { ");
        for (unsigned side = 0; side < SIDES; side++)
            tg_print("0x%02X, ", gate_list_offset(side));
        tg_print("},\n        %s,\n        {", r->has_pieces ? "true" : "false");
        if (r->has_pieces)
            for (unsigned i = 0; i < RECORD_BYTES; i++)
                tg_print("%s0x%02X,", i % 16 == 0 ? "\n            " : " ", record_byte(i));
        tg_print("\n        },\n        {");
        if (r->has_pieces)
            for (unsigned i = 0; i < ENTRY_BYTES; i++)
                tg_print("%s0x%02X,", i % 16 == 0 ? "\n            " : " ", tile_piece_entry((uint8_t)i));
        tg_print("\n        },\n    },\n");
    }
    tg_print("};\n");
}

TG_UNIT(tg_gate, "gate_data", "data/gate_data.h", load, emit, false);
