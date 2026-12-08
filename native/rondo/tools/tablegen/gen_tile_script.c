/*
 * gen_tile_script.c: the stages' tile scripts (src/data/tile_script_data.h) for every stage route that draws them, read with the
 * extraction readers (read/data/tile_script_tables.c).
 *
 * Context: the overlay's pointer at $8014 (stage overlay, bank 3) leads to the table of groups, each a table of scripts, and the
 * scripts lie in the objects' overlay (banks 8 and 9, $A000 on) wherever the pointers lead; all are written by the stage's own
 * StageLoad (tg_load_stage of its index and secret flag; no scene is loaded after it that the scripts read: the one scene loaded in
 * a stage afterwards, the boss scene, is followed by no frame). A table is written for each route object/loop.c objects_stage_bind
 * binds objects for (stages 0, 2, 4 to 12, 14 and 16, the secret stages 2 to 10, 12 and 14) whose overlay holds a table of scripts
 * (below). The game picks the one of the stage it holds (g.stage).
 *
 * Domain: draw_tile_script (system/tile_script.c) is called with group 0 at every call (src/object: the second argument of every
 * call is the constant 0), so only group 0's table is written. Its items are the table's entries. The table of scripts is laid
 * out as the original's data is: the table's words, then the scripts' bytes directly after it, so item 0's script starts where
 * the table ends and the table holds (item 0's place - the table's place) / 2 items; the items beyond it are other data (read
 * as pointers they lead into code and tables, and would draw whatever lies there). The callers' items are the constants and the
 * sums of a constant, a record's field or a start argument, which the objects' own tables bound; the table's extent is
 * the bound taken here, and a call past it is a stop with a message in the reader. A route whose pointers do not lead to such a
 * layout has no scripts. Routes whose code calls draw_tile_script must have one: stages 2, 4, 5, 6, 7, 10, 12, 14 (the stage
 * objects' calls: object/stage2_*, stage4_a, stage5_a*, tile_piece_debris (stages 6 and 7), stage7_*, stage10_kinds,
 * stage12_more, stage14_blocks) and the secret stages 2, 4, 6, 7 and 12 (stage2s_kinds, stage4s_kinds, stage6s_*, stage7s_kinds,
 * stage12s_kinds): the generator stops when one has none.
 *
 * Format: a script is its start place and its ops with the original's end condition (op $FF); the jump op ($E0) is followed at
 * generation, so a script's ops are those it runs in the order it runs them (the walker keeps no place of its own: nothing else
 * reads the bytes a jump leads over); a script that runs 4096 ops without ending (the original's MAX_OPS) stops the generator.
 */
#include <stdio.h>

#include "data/data_internal.h"
#include "data/tile_script_tables.h"
#include "tablegen.h"

#define TILE_SCRIPTS_POINTER 0x8014u    /* the stage overlay's pointer to its tile scripts (read/data/tile_script_tables.c) */
#define OBJECT_BANKS_FIRST 0xA000u
#define OBJECT_BANKS_END 0xE000u
#define MAX_OPS 4096u                   /* system/tile_script.c MAX_OPS */
#define ITEMS_MAX 128u                  /* the item is doubled in a byte to index the table */

typedef struct Route {
    unsigned stage;
    bool secret;
    bool draws;                         /* the stage's code calls draw_tile_script */
} Route;

/* The stages objects_stage_bind binds objects for. */
static const Route routes[] = {
    { 0, false, false }, { 2, false, true }, { 4, false, true }, { 5, false, true }, { 6, false, true }, { 7, false, true },
    { 8, false, false }, { 9, false, false }, { 10, false, true }, { 11, false, false }, { 12, false, true }, { 14, false, true },
    { 16, false, false },
    { 2, true, true }, { 3, true, false }, { 4, true, true }, { 5, true, false }, { 6, true, true }, { 7, true, true },
    { 8, true, false }, { 9, true, false }, { 10, true, false }, { 12, true, true }, { 14, true, false },
};
#define ROUTE_COUNT (sizeof routes / sizeof routes[0])

static unsigned the_character;
static uint8_t the_fill;

static void load(unsigned character, uint8_t fill)
{
    the_character = character;
    the_fill = fill;
}

/* One byte of the overlay's address space as the old reader reads it (script_byte). */
static unsigned byte_at(unsigned address)
{
    return address >= OBJECT_BANKS_FIRST ? overlay_bytes((uint16_t)address)[0] : stage_overlay_byte((uint16_t)address);
}

static unsigned word_at(unsigned address)
{
    return byte_at(address) | byte_at(address + 1u) << 8;
}

/* The items of group 0's table of scripts, by the layout above; 0 when the pointers do not lead to it. */
static unsigned item_count(void)
{
    unsigned groups = word_at(TILE_SCRIPTS_POINTER);
    unsigned table, first;

    if (groups < OBJECT_BANKS_FIRST || groups + 2u >= OBJECT_BANKS_END)
        return 0;
    table = word_at(groups);
    if (table < OBJECT_BANKS_FIRST || table + 2u >= OBJECT_BANKS_END)
        return 0;
    first = word_at(table);
    if (first <= table || first >= OBJECT_BANKS_END || ((first - table) & 1u) != 0 || (first - table) / 2u > ITEMS_MAX)
        return 0;
    return (first - table) / 2u;
}

static unsigned run_count(unsigned bits)
{
    return bits == 0 ? 256u : bits;
}

/* One script's ops, written as static arrays `tiles_<tag>_<n>` and `ops_<tag>`; returns its start place by the out argument. */
static void script(const char *tag, unsigned item, MapPlace *start, unsigned stage, bool secret)
{
    TileScript s = tile_script_find(0, (uint8_t)item);
    enum { LITERAL, REPEAT, ASCENDING, ALTERNATE_UP, ALTERNATE_DOWN, TILES, PALETTE, ATTRIBUTE_LOW, NEXT_LINE, SET_ADDRESS, END };
    static const char *const names[] = { "TILE_OP_LITERAL", "TILE_OP_REPEAT", "TILE_OP_ASCENDING", "TILE_OP_ALTERNATE_UP",
                                         "TILE_OP_ALTERNATE_DOWN", "TILE_OP_TILES", "TILE_OP_PALETTE", "TILE_OP_ATTRIBUTE_LOW",
                                         "TILE_OP_NEXT_LINE", "TILE_OP_SET_ADDRESS", "TILE_OP_END" };
    struct { unsigned kind, count, value, high; MapPlace place; unsigned tiles; } ops[MAX_OPS];
    static uint8_t tile_bytes[MAX_OPS][256];
    unsigned n = 0, runs = 0;

    *start = tile_script_map_place(&s);
    for (unsigned steps = 0;; steps++) {
        unsigned op, count;

        if (steps >= MAX_OPS)
            tg_fail("tile script %s runs %u ops without ending", tag, MAX_OPS);
        op = tile_script_next(&s);
        ops[n].count = 0;
        ops[n].value = 0;
        ops[n].high = 0;
        ops[n].place.column = ops[n].place.row = 0;
        ops[n].tiles = 0;
        if (op == 0xFFu) {
            ops[n++].kind = END;
            break;
        } else if (op == 0xFEu) {
            ops[n].kind = SET_ADDRESS;
            ops[n++].place = tile_script_map_place(&s);
        } else if (op == 0xF0u) {
            ops[n++].kind = NEXT_LINE;
        } else if (op == 0x00u) {
            ops[n].kind = LITERAL;
            ops[n].value = tile_script_next(&s);
            ops[n++].high = tile_script_next(&s);
        } else if (op == 0xE0u) {
            tile_script_jump(&s);
        } else if (op >= 0xD0u) {
            ops[n].kind = ATTRIBUTE_LOW;
            ops[n++].value = op & 0x0Fu;
        } else if (op >= 0xC0u) {
            ops[n].kind = PALETTE;
            ops[n++].value = op;
        } else if (op < 0x80u && op >= 0x20u) {
            ops[n].kind = op < 0x40u ? ASCENDING : op < 0x60u ? ALTERNATE_UP : ALTERNATE_DOWN;
            ops[n].count = run_count(op & 0x1Fu);
            ops[n++].value = tile_script_next(&s);
        } else if (op < 0x20u) {
            ops[n].kind = REPEAT;
            ops[n].count = op & 0x1Fu;
            ops[n++].value = tile_script_next(&s);
        } else {
            ops[n].kind = TILES;
            ops[n].count = count = run_count(op & 0x3Fu);
            ops[n].tiles = runs;
            for (unsigned i = 0; i < count; i++)
                tile_bytes[runs][i] = tile_script_next(&s);
            runs++;
            n++;
        }
    }
    /* the entries the script writes lie inside the 64 x 64 map: the script's place goes on along the rows, and a line of it starts at the
       line's column on the next row (the original's address would run on into pattern words past entry 4095) */
    {
        unsigned at = start->row * 64u + start->column, line = at;

        for (unsigned i = 0; i < n; i++) {
            unsigned writes = 0;

            switch (ops[i].kind) {
            case SET_ADDRESS:
                at = line = ops[i].place.row * 64u + ops[i].place.column;
                break;
            case NEXT_LINE:
                line += 64u;
                at = line;
                break;
            case LITERAL:
                writes = 1;
                break;
            case REPEAT: case ASCENDING: case ALTERNATE_UP: case ALTERNATE_DOWN: case TILES:
                writes = ops[i].count;
                break;
            default:
                break;
            }
            if (writes != 0 && at + writes > 64u * 64u)
                tg_fail("tile script %s writes entries %u to %u, past the 4096 of the map", tag, at, at + writes);
            at += writes;
        }
    }
    for (unsigned r = 0; r < runs; r++) {
        unsigned count = 0;

        for (unsigned i = 0; i < n; i++)
            if (ops[i].kind == TILES && ops[i].tiles == r)
                count = ops[i].count;
        tg_print("static const uint8_t tiles_%s_%u[] = {", tag, r);
        for (unsigned i = 0; i < count; i++)
            tg_print("%s0x%02X,", i % 16 == 0 ? "\n    " : " ", tile_bytes[r][i]);
        tg_print("\n};\n");
    }
    /* the terrain kind of every tile an op writes: the tile is the tile page (the attribute's low nibble, set by an op of the script before
       its first write: the game keeps the page between scripts, so a script that wrote first would take another's) times 256 plus the
       op's byte; the byte wraps within the page in the ascending and alternating runs (system/tile_script.c) */
    {
        int page = -1;

        for (unsigned i = 0; i < n; i++) {
            unsigned writes = 0;

            if (ops[i].kind == ATTRIBUTE_LOW)
                page = (int)(ops[i].value & 0x0Fu);
            if (ops[i].kind == LITERAL)
                writes = 1;
            else if (ops[i].kind == REPEAT || ops[i].kind == ASCENDING || ops[i].kind == ALTERNATE_UP || ops[i].kind == ALTERNATE_DOWN ||
                     ops[i].kind == TILES)
                writes = ops[i].count;
            if (writes == 0)
                continue;
            if (ops[i].kind != LITERAL && page < 0)
                tg_fail("tile script %s writes tiles before it sets the tile page", tag);
            tg_print("static const uint8_t kinds_%s_%u[] = {", tag, i);
            for (unsigned j = 0; j < writes; j++) {
                unsigned low = ops[i].value, tile;

                if (ops[i].kind == ASCENDING)
                    low = (low + j) & 0xFFu;
                else if (ops[i].kind == ALTERNATE_UP)
                    low = (low + (j & 1u)) & 0xFFu;
                else if (ops[i].kind == ALTERNATE_DOWN)
                    low = (low - (j & 1u)) & 0xFFu;
                else if (ops[i].kind == TILES)
                    low = tile_bytes[ops[i].tiles][j];
                tile = ops[i].kind == LITERAL ? (ops[i].high & 0x0Fu) << 8 | low : (unsigned)page << 8 | low;
                if (tile >= 2048u)      /* the engine's tiles are 0 to 2047 (video.h TILE_COUNT); video_draw stops on a map entry past them */
                    tg_fail("tile script %s writes the tile %03X, past the engine's 2048 tiles", tag, tile);
                tg_print("%s%u,", j % 16 == 0 ? "\n    " : " ", tg_terrain_kind(stage, secret, tile));
            }
            tg_print("\n};\n");
        }
    }
    tg_print("static const TileOp ops_%s[] = {", tag);
    for (unsigned i = 0; i < n; i++) {
        tg_print("\n    { %s, %u, 0x%02X, 0x%02X, ", names[ops[i].kind], ops[i].count, ops[i].value, ops[i].high);
        if (ops[i].kind == TILES)
            tg_print("tiles_%s_%u, ", tag, ops[i].tiles);
        else
            tg_print("NULL, ");
        tg_print("{ %u, %u }, ", ops[i].place.column, ops[i].place.row);
        if (ops[i].kind == LITERAL || ops[i].kind == REPEAT || ops[i].kind == ASCENDING || ops[i].kind == ALTERNATE_UP ||
            ops[i].kind == ALTERNATE_DOWN || ops[i].kind == TILES)
            tg_print("kinds_%s_%u },", tag, i);
        else
            tg_print("NULL },");
    }
    tg_print("\n};\n");
}

/* The items of the loaded stage's table of scripts (item_count above). */
unsigned tg_tile_script_items(void)
{
    return item_count();
}

/* The map places, in the order the script writes them, of script `item` of the loaded stage: the script's own walk (script() above and
   system/tile_script.c run_script): a write goes to the place and moves it on one (a column past 63 wraps to the next row), a new place and
   the next line set it as in the ops. Returns how many writes; stops (tg_fail) past `max`. */
unsigned tg_tile_script_places(unsigned item, unsigned *columns, unsigned *rows, unsigned max)
{
    TileScript s = tile_script_find(0, (uint8_t)item);
    MapPlace start = tile_script_map_place(&s), at = start, line = start;
    unsigned n = 0;

    for (unsigned steps = 0;; steps++) {
        unsigned op, writes = 0;

        if (steps >= MAX_OPS)
            tg_fail("tile script item %u runs %u ops without ending", item, MAX_OPS);
        op = tile_script_next(&s);
        if (op == 0xFFu) {
            return n;
        } else if (op == 0xFEu) {
            at = line = tile_script_map_place(&s);
        } else if (op == 0xF0u) {
            line.row++;
            at = line;
        } else if (op == 0x00u) {
            (void)tile_script_next(&s);
            (void)tile_script_next(&s);
            writes = 1;
        } else if (op == 0xE0u) {
            tile_script_jump(&s);
        } else if (op >= 0xD0u || op >= 0xC0u) {
            /* attribute and palette ops: no write */
        } else if (op < 0x20u) {
            (void)tile_script_next(&s);
            writes = op & 0x1Fu;
        } else if (op < 0x80u) {
            (void)tile_script_next(&s);
            writes = run_count(op & 0x1Fu);
        } else {
            writes = run_count(op & 0x3Fu);
            for (unsigned i = 0; i < writes; i++)
                (void)tile_script_next(&s);
        }
        for (unsigned i = 0; i < writes; i++) {
            if (n >= max)
                tg_fail("tile script item %u writes more than %u entries", item, max);
            columns[n] = at.column;
            rows[n] = at.row;
            n++;
            at.column++;
            if (at.column >= 64u) {
                at.column = 0;
                at.row++;
            }
        }
    }
}

static void emit(void)
{
    unsigned counts[ROUTE_COUNT];

    for (unsigned n = 0; n < ROUTE_COUNT; n++) {
        const Route *r = &routes[n];
        MapPlace start[ITEMS_MAX];
        char tag[32];

        tg_load_stage(r->stage, r->secret, the_character, the_fill);
        counts[n] = item_count();
        if (counts[n] == 0 && r->draws)
            tg_fail("stage %u%s calls draw_tile_script but its overlay's pointers lead to no table of scripts", r->stage,
                    r->secret ? " (secret)" : "");
        for (unsigned item = 0; item < counts[n]; item++) {
            snprintf(tag, sizeof tag, "%u_%u_%u", r->stage, r->secret ? 1u : 0u, item);
            script(tag, item, &start[item], r->stage, r->secret);
        }
        if (counts[n] != 0) {
            tg_print("static const TileScript scripts_%u_%u[] = {", r->stage, r->secret ? 1u : 0u);
            for (unsigned item = 0; item < counts[n]; item++)
                tg_print("\n    { { %u, %u }, ops_%u_%u_%u },", start[item].column, start[item].row, r->stage, r->secret ? 1u : 0u,
                         item);
            tg_print("\n};\n");
        }
    }
    tg_print("\nconst TileScriptRoute tile_script_routes[TILE_SCRIPT_ROUTES] = {\n");
    for (unsigned n = 0; n < ROUTE_COUNT; n++) {
        const Route *r = &routes[n];

        if (counts[n] != 0)
        {
            tg_print("    { ");
            tg_stage_id(r->stage, r->secret, false);
            tg_print(", %u, scripts_%u_%u },\n", counts[n], r->stage, r->secret ? 1u : 0u);
        }
        else
        {
            tg_print("    { ");
            tg_stage_id(r->stage, r->secret, false);
            tg_print(", 0, NULL },\n");
        }
    }
    tg_print("};\n");
}

TG_UNIT(tg_tile_script, "tile_script_data", "data/tile_script_data.h", load, emit, false);
