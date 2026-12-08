/*
 * gen_terrain.c: the stage's own terrain (src/data/terrain_data.h) for every stage route the game runs, built from the stage's data
 * alone: the layout of each section (the VRAM runs' stores: which block set stands at which screen), the block sets and their blocks'
 * tiles, and the stage lists' records (the attribute of each tile). Nothing here reads the camera's or the picture's state.
 *
 * Context: each route is read with gen_system_lists.c tg_system_route (its records of the stage lists and VRAM runs, in the stage's own
 * load) and gen_camera.c tg_camera_route (its block sets and block graphics), in all four contexts (both characters, both fills) before any
 * unit runs (tg_terrain_prepare, called by the generator's main); the four must agree on everything the game uses (a block no set
 * names is never read, and is zeroed before the compare). The units that print tables of tiles a writer puts in the map ask for the kind of
 * each tile by tg_terrain_kind, which is a lookup of that one reading.
 *
 * Kinds: a tile number (the original's terrain read takes bits 8 to 10 of it for the block page and its low byte for the index in the
 * page; bit 11 is not read, so a tile's kind is that of the tile without it) is classed by its terrain behaviour on the route: its vector
 * of values over the route's valid records (the sections' records and the records the stage's code names: gen_system_lists.c
 * section_constants), where a tile standing at a slot of the route's rewriter contributes that slot instead of its value, since the
 * rewriter's runtime value replaces it. Kind numbers are given in order of the lowest tile number of each class, over all 2048 tiles, so
 * they do not depend on which tiles the game uses. A route has at most 255 kinds (a cell is a byte).
 *
 * A section's box: the bounding box, in screens, of the screens its record of VRAM runs stores. Every screen of it not stored holds map
 * byte 0, the stage's empty set. What lies outside every box reads as the empty set too (the original's map holds nothing but that
 * where no screen is stored), so the game answers the kind of the empty set there.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tablegen.h"

#define ROUTES 24u
#define TILES 2048u                     /* tile numbers the terrain read can tell apart: bits 0 to 10 */
#define TILE_BITS 0x07FFu               /* a map word's tile bits the terrain read takes: the block page (8 to 10) and the index (0 to 7) */
#define PAGE_BYTES 256u
#define HEADER_BYTES 8u                 /* the buffer's first eight bytes are the block-page table */
#define NO_ATTRIBUTES 0x80u             /* a block page with this bit: the block's tiles have no attributes (value 0) */
#define SET_PLACES 64u
#define BLOCK_WORDS 16u
#define BLOCKS_MAX 512u
#define KINDS_MAX 255u
#define SLOT_MARK 0x100u                /* a signature element for a tile at a rewriter slot: the mark plus the slot */
#define SCREEN_SIDE 16u

typedef struct Route {
    unsigned stage;
    bool secret;
} Route;

/* The stages objects_stage_bind binds objects for (the same routes, in the same order, as gen_camera.c and gen_system_lists.c). */
static const Route routes[ROUTES] = {
    { 0, false }, { 2, false }, { 4, false }, { 5, false }, { 6, false }, { 7, false }, { 8, false }, { 9, false },
    { 10, false }, { 11, false }, { 12, false }, { 14, false }, { 16, false },
    { 2, true }, { 3, true }, { 4, true }, { 5, true }, { 6, true }, { 7, true }, { 8, true }, { 9, true }, { 10, true },
    { 12, true }, { 14, true },
};

/* The attributes the stages' objects rewrite at run time (reference SaveBuffer plus an offset; the buffer is the attribute buffer
   gen_system_lists.c lists_record builds): a page of the buffer and a range of its indexes. */
typedef struct Rewriter {
    unsigned stage;
    const char *name;                   /* the TerrainRewriter enumerator */
    unsigned page, first, count;
    unsigned page2, first2, count2;     /* a second range (count2 0: none); its slots follow the first range's */
} Rewriter;

static const Rewriter rewriters[] = {
    /* stage 7: the gate's byte (reference stage0607_ram_c.c:95: SaveBuffer + $4C := 0), slot 0; then the eight bytes at $7E70 (page 1, from
       index $70) that FillEightWithArgThenClear0BFF fills with its start argument (reference stage0607_ram_c.c:60), slots 1 to 8 */
    { 7, "TERRAIN_REWRITE_STAGE7", 0, 0x4C, 1, 1, 0x70, 8 },
    { 10, "TERRAIN_REWRITE_STAGE10_KEEP", 1, 0x00, 0x40, 0, 0, 0 },  /* stage 10's kind $35: page 1 ($7E00) from index 0, $40 bytes */
    { 11, "TERRAIN_REWRITE_STAGE11_COPY", 0, 0x10, 0xF0, 0, 0, 0 },  /* stage 11's kind $39: page 0 ($7D00) from index $10, $F0 bytes */
    { 12, "TERRAIN_REWRITE_STAGE12_RUSH", 0, 0x2C, 8, 0, 0, 0 },     /* reference stage0c_objects_c.c:1292: SaveBuffer + $2C to + $33 */
    { 14, "TERRAIN_REWRITE_STAGE14_BLOCKS", 0, 0x6B, 4, 0, 0, 0 },   /* reference stage0e_objects_c.c:1457: SaveBuffer + $6B to + $6E := 0 */
};
#define REWRITERS (sizeof rewriters / sizeof rewriters[0])

typedef struct RouteData {
    TgSystemRoute sys;
    TgCamera cam;
    int rewriter;                       /* index into rewriters, or -1 */
    uint8_t kind_of[TILES];
    unsigned kinds;
    uint8_t blank;
    unsigned block_count;
    uint16_t block_of[2][256];          /* [bank bit][number] -> the route's block, 0xFFFF where no set names it */
    uint8_t block_kind[BLOCKS_MAX][BLOCK_WORDS];
    uint16_t set_block[256][SET_PLACES];
} RouteData;

static RouteData data[ROUTES];
static bool prepared;

/* Zeroes the blocks no set of the route names: the game never reads them and no load writes their bytes (gen_camera.c clear_unnamed_blocks). */
static void clear_unnamed(TgCamera *c)
{
    bool named[2][256] = { { false } };

    for (unsigned m = 0; m < c->set_count; m++)
        for (unsigned i = 0; i < SET_PLACES; i++)
            named[(c->bank_bits[m][i >> 3] >> (i & 7u)) & 1u][c->numbers[m][i]] = true;
    for (unsigned bit = 0; bit < 2; bit++)
        for (unsigned b = 0; b < 256; b++)
            if (!named[bit][b])
                memset(c->tile[bit][b], 0, sizeof c->tile[bit][b]);
}

/* The value of a tile in a record's attribute buffer (ExpandStageLists's pages, the block-page table in the first eight bytes of page 0). */
static unsigned page_of(const uint8_t *buffer, unsigned tile)
{
    return buffer[(tile >> 8) & 7u];
}

static unsigned value_of(const uint8_t *buffer, unsigned tile)
{
    unsigned page = page_of(buffer, tile);

    if (page & NO_ATTRIBUTES)
        return 0;
    return buffer[page * PAGE_BYTES + (tile & (PAGE_BYTES - 1u))];
}

/* The slot of the route's rewriter a tile stands at in a record, or -1. */
static int slot_of(const RouteData *d, const uint8_t *buffer, unsigned tile)
{
    const Rewriter *w;
    unsigned page, index;

    if (d->rewriter < 0)
        return -1;
    w = &rewriters[d->rewriter];
    page = page_of(buffer, tile);
    index = tile & (PAGE_BYTES - 1u);
    if (page & NO_ATTRIBUTES)
        return -1;
    if (page == w->page && index >= w->first && index < w->first + w->count)
        return (int)(index - w->first);
    if (w->count2 != 0 && page == w->page2 && index >= w->first2 && index < w->first2 + w->count2)
        return (int)(w->count + index - w->first2);
    return -1;
}

static void classify(unsigned n)
{
    RouteData *d = &data[n];
    static uint16_t sig[TILES][TG_RECORDS_MAX];
    unsigned records[TG_RECORDS_MAX], record_count = 0;

    d->rewriter = -1;
    for (unsigned i = 0; i < REWRITERS; i++)
        if (rewriters[i].stage == routes[n].stage && !routes[n].secret)
            d->rewriter = (int)i;
    for (unsigned s = 0; s < d->sys.lists; s++)
        if (d->sys.valid[s])
            records[record_count++] = s;
    d->kinds = 0;
    for (unsigned t = 0; t < TILES; t++) {
        unsigned k;

        for (unsigned r = 0; r < record_count; r++) {
            const uint8_t *buffer = d->sys.buffer[records[r]];
            int slot = slot_of(d, buffer, t);

            sig[t][r] = slot >= 0 ? (uint16_t)(SLOT_MARK + (unsigned)slot) : (uint16_t)value_of(buffer, t);
        }
        for (k = 0; k < t; k++)
            if (memcmp(sig[k], sig[t], record_count * sizeof sig[t][0]) == 0)
                break;
        d->kind_of[t] = k < t ? d->kind_of[k] : (uint8_t)d->kinds;
        if (k == t) {
            if (d->kinds >= KINDS_MAX)
                tg_fail("terrain: route %u has more than %u kinds", n, KINDS_MAX);
            d->kinds++;
        }
    }
}

static void blocks_of(unsigned n)
{
    RouteData *d = &data[n];
    unsigned blank = TILES;

    memset(d->block_of, 0xFF, sizeof d->block_of);
    for (unsigned m = 0; m < d->cam.set_count; m++)
        for (unsigned i = 0; i < SET_PLACES; i++) {
            unsigned bit = (d->cam.bank_bits[m][i >> 3] >> (i & 7u)) & 1u, number = d->cam.numbers[m][i];

            if (d->block_of[bit][number] == 0xFFFFu) {
                if (d->block_count >= BLOCKS_MAX)
                    tg_fail("terrain: route %u names more than %u blocks", n, BLOCKS_MAX);
                d->block_of[bit][number] = (uint16_t)d->block_count;
                for (unsigned w = 0; w < BLOCK_WORDS; w++) {
                    unsigned word = d->cam.tile[bit][number][w];

                    if (word & 0x0800u)
                        tg_fail("terrain: route %u block %u of bank %u has tile bit 11 (%03X)", n, number, bit, word & 0x0FFFu);
                    d->block_kind[d->block_count][w] = d->kind_of[word & TILE_BITS];
                    if (m == 0) {                                   /* set 0: the empty set */
                        if (blank != TILES && blank != (word & TILE_BITS))
                            tg_fail("terrain: route %u: block set 0 holds more than one tile", n);
                        blank = word & TILE_BITS;
                    }
                }
                d->block_count++;
            }
            d->set_block[m][i] = d->block_of[bit][number];
        }
    if (d->cam.set_count == 0)
        tg_fail("terrain: route %u has no block sets", n);
    /* block set 0's places are the blank tile only: any other tile in it is not the empty screen the outside reads as */
    for (unsigned i = 0; i < SET_PLACES; i++)
        for (unsigned w = 0; w < BLOCK_WORDS; w++) {
            unsigned bit = (d->cam.bank_bits[0][i >> 3] >> (i & 7u)) & 1u;

            if ((d->cam.tile[bit][d->cam.numbers[0][i]][w] & TILE_BITS) != blank)
                tg_fail("terrain: route %u: block set 0 is not one tile throughout", n);
        }
    d->blank = d->kind_of[blank];
}

void tg_terrain_prepare(void)
{
    static const uint8_t fills[2] = { 0x00, 0xA5 };
    static TgSystemRoute sys;
    static TgCamera cam;

    for (unsigned n = 0; n < ROUTES; n++)
        for (unsigned c = 0; c < 2; c++)
            for (unsigned f = 0; f < 2; f++) {
                tg_system_route(routes[n].stage, routes[n].secret, c, fills[f], c == 0 && f == 0 ? &data[n].sys : &sys);
                tg_camera_route(routes[n].stage, routes[n].secret, c, fills[f], c == 0 && f == 0 ? &data[n].cam : &cam);
                clear_unnamed(c == 0 && f == 0 ? &data[n].cam : &cam);
                if (c != 0 || f != 0) {
                    if (memcmp(&sys, &data[n].sys, sizeof sys) != 0)
                        tg_fail("terrain: route %u's section records differ by character or fill", n);
                    if (memcmp(&cam, &data[n].cam, sizeof cam) != 0)
                        tg_fail("terrain: route %u's block sets or blocks differ by character or fill", n);
                }
            }
    for (unsigned n = 0; n < ROUTES; n++) {
        classify(n);
        blocks_of(n);
    }
    prepared = true;
}

static const RouteData *route_of(unsigned stage, bool secret)
{
    if (!prepared)
        tg_fail("terrain: a kind asked for before tg_terrain_prepare");
    for (unsigned n = 0; n < ROUTES; n++)
        if (routes[n].stage == stage && routes[n].secret == secret)
            return &data[n];
    tg_fail("terrain: no route for stage %u%s", stage, secret ? " (secret)" : "");
    return NULL;
}

unsigned tg_terrain_kind(unsigned stage, bool secret, unsigned tile)
{
    return route_of(stage, secret)->kind_of[tile & TILE_BITS];
}

unsigned tg_terrain_blank(unsigned stage, bool secret)
{
    return route_of(stage, secret)->blank;
}

/* ---- the unit's text ---- */

typedef struct Box {
    bool any;
    unsigned row, column, rows, columns;
} Box;

/* The screens the stages' code writes into the screen map (g.screen_map) at run time, with the map byte it chooses: a section of the route
   holds them in its box, so that the write has a screen to change (they hold the empty set until then, as any screen not stored does).
   The native code is the evidence: object/stage8_lift.c BLOCK_DONE_ROW/COLUMN, stage8_bank0c.c SCENE_MAP_ROW/COLUMN, stage10_kinds.c
   BURST_MAP_ROW/COLUMN, stage9_kinds.c (the two stores to [0][2]) and stage9_bell.c (the stores to [$0B][$0D] and [$0B][$0E]). */
static const struct { unsigned stage; unsigned row, column; } layout_writes[] = {
    { 8, 3, 4 }, { 8, 1, 3 }, { 10, 6, 2 }, { 9, 0, 2 }, { 9, 0x0B, 0x0D }, { 9, 0x0B, 0x0E },
};

static Box box_of(const TgStores *s, unsigned stage, bool secret)
{
    Box b = { false, 0, 0, 0, 0 };
    unsigned r0 = 255, r1 = 0, c0 = 255, c1 = 0;

    if (s->count == 0)
        return b;
    for (unsigned i = 0; i < s->count; i++) {
        if (s->row[i] < r0)
            r0 = s->row[i];
        if (s->row[i] > r1)
            r1 = s->row[i];
        if (s->column[i] < c0)
            c0 = s->column[i];
        if (s->column[i] > c1)
            c1 = s->column[i];
    }
    for (unsigned i = 0; i < sizeof layout_writes / sizeof layout_writes[0]; i++)
        if (layout_writes[i].stage == stage && !secret) {
            if (layout_writes[i].row < r0)
                r0 = layout_writes[i].row;
            if (layout_writes[i].row > r1)
                r1 = layout_writes[i].row;
            if (layout_writes[i].column < c0)
                c0 = layout_writes[i].column;
            if (layout_writes[i].column > c1)
                c1 = layout_writes[i].column;
        }
    b.any = true;
    b.row = r0;
    b.column = c0;
    b.rows = r1 - r0 + 1u;
    b.columns = c1 - c0 + 1u;
    return b;
}

bool tg_terrain_box(unsigned stage, bool secret, unsigned section, unsigned *row, unsigned *column, unsigned *rows, unsigned *columns)
{
    const RouteData *d = route_of(stage, secret);
    Box b;

    if (section >= d->sys.sections || !d->sys.has_stores[section])
        return false;
    b = box_of(&d->sys.stores[section], stage, secret);
    if (!b.any)
        return false;
    *row = b.row;
    *column = b.column;
    *rows = b.rows;
    *columns = b.columns;
    return true;
}

unsigned tg_terrain_sections(unsigned stage, bool secret)
{
    return route_of(stage, secret)->sys.sections;
}

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;
}

static void emit(void)
{
    unsigned largest = 0, most_kinds = 0;

    if (!prepared)
        tg_fail("terrain: the unit ran before tg_terrain_prepare");
    for (unsigned n = 0; n < ROUTES; n++) {
        const RouteData *d = &data[n];
        const Rewriter *w = d->rewriter >= 0 ? &rewriters[d->rewriter] : NULL;

        if (d->kinds > most_kinds)
            most_kinds = d->kinds;
        /* the records: a value table for each the game uses, and the rewriter's slots */
        for (unsigned s = 0; s < d->sys.lists; s++) {
            if (!d->sys.valid[s])
                continue;
            tg_print("static const uint8_t t%u_values_%u[%u] = {", n, s, d->kinds);
            for (unsigned k = 0; k < d->kinds; k++) {
                unsigned tile = 0, value;

                while (d->kind_of[tile] != k)
                    tile++;
                value = value_of(d->sys.buffer[s], tile);     /* a slot's tile starts at the record's own value */
                tg_print("%s0x%02X,", k % 16 == 0 ? "\n    " : " ", value);
            }
            tg_print("\n};\n");
            if (w) {
                unsigned count = 0;

                tg_print("static const TerrainSlot t%u_slots_%u[] = {", n, s);
                for (unsigned k = 0; k < d->kinds; k++) {
                    bool seen[256] = { false };

                    for (unsigned t = 0; t < TILES; t++)
                        if (d->kind_of[t] == k) {
                            int slot = slot_of(d, d->sys.buffer[s], t);

                            if (slot >= 0 && !seen[slot]) {
                                seen[slot] = true;
                                tg_print("\n    { %u, %u },", k, (unsigned)slot);
                                count++;
                            }
                        }
                }
                if (count == 0)
                    tg_print("\n    { 0, 0 },");
                tg_print("\n};\n");
                tg_print("#define T%u_SLOTS_%u %u\n", n, s, count);
            }
        }
        tg_print("static const TerrainRecord t%u_records[] = {\n", n);
        for (unsigned s = 0; s < d->sys.lists; s++) {
            if (!d->sys.valid[s])
                tg_print("    { false, NULL, NULL, 0 },\n");
            else if (w)
                tg_print("    { true, t%u_values_%u, t%u_slots_%u, T%u_SLOTS_%u },\n", n, s, n, s, n, s);
            else
                tg_print("    { true, t%u_values_%u, NULL, 0 },\n", n, s);
        }
        tg_print("};\n");
        /* the sections' layouts */
        for (unsigned s = 0; s < d->sys.sections; s++) {
            Box b = box_of(&d->sys.stores[s], routes[n].stage, routes[n].secret);
            uint8_t screens[SCREEN_SIDE * SCREEN_SIDE];

            if (!d->sys.has_stores[s] || !b.any)
                continue;
            memset(screens, 0, sizeof screens);
            for (unsigned i = 0; i < d->sys.stores[s].count; i++)
                screens[(d->sys.stores[s].row[i] - b.row) * b.columns + (d->sys.stores[s].column[i] - b.column)] = d->sys.stores[s].value[i];
            if (b.rows * b.columns * TILES / 2u > largest)       /* a screen is 1,024 cells: TILES / 2 */
                largest = b.rows * b.columns * TILES / 2u;
            tg_print("static const uint8_t t%u_screens_%u[%u] = {", n, s, b.rows * b.columns);
            for (unsigned i = 0; i < b.rows * b.columns; i++)
                tg_print("%s0x%02X,", i % 16 == 0 ? "\n    " : " ", screens[i]);
            tg_print("\n};\n");
        }
        tg_print("static const TerrainSection t%u_sections[] = {\n", n);
        for (unsigned s = 0; s < d->sys.sections; s++) {
            Box b = box_of(&d->sys.stores[s], routes[n].stage, routes[n].secret);

            if (!d->sys.has_stores[s] || !b.any)
                tg_print("    { 0, 0, 0, 0, NULL },\n");
            else
                tg_print("    { %u, %u, %u, %u, t%u_screens_%u },\n", b.row, b.column, b.rows, b.columns, n, s);
        }
        tg_print("};\n");
        /* the block sets and the blocks */
        tg_print("static const TerrainSet t%u_sets[] = {", n);
        for (unsigned m = 0; m < d->cam.set_count; m++) {
            tg_print("\n    { {");
            for (unsigned i = 0; i < SET_PLACES; i++)
                tg_print("%s%u,", i % 16 == 0 ? "\n        " : " ", d->set_block[m][i]);
            tg_print("\n    } },");
        }
        tg_print("\n};\n");
        tg_print("static const TerrainBlock t%u_blocks[] = {", n);
        for (unsigned b = 0; b < d->block_count; b++) {
            tg_print("\n    { {");
            for (unsigned i = 0; i < BLOCK_WORDS; i++)
                tg_print(" %u,", d->block_kind[b][i]);
            tg_print(" } },");
        }
        tg_print("\n};\n");
    }
    tg_print("\n_Static_assert(TERRAIN_GRID_CELLS == %uu, \"the largest section's box is %u cells: set TERRAIN_GRID_CELLS in data/terrain_data.h\");\n", largest, largest);
    tg_print("_Static_assert(TERRAIN_KINDS_MAX == %uu, \"the most kinds of a route is %u: set TERRAIN_KINDS_MAX in data/terrain_data.h\");\n\n", most_kinds, most_kinds);
    tg_print("const TerrainRoute terrain_routes[TERRAIN_ROUTES] = {\n");
    for (unsigned n = 0; n < ROUTES; n++) {
        const RouteData *d = &data[n];

        tg_print("    { ");
        tg_stage_id(routes[n].stage, routes[n].secret, false);
        tg_print(", %u, %u, %s, %u, t%u_records, %u, t%u_sections, %u, t%u_sets, %u, t%u_blocks },\n", d->kinds, d->blank,
                 d->rewriter >= 0 ? rewriters[d->rewriter].name : "TERRAIN_NO_REWRITER",
                 d->rewriter >= 0 ? rewriters[d->rewriter].count + rewriters[d->rewriter].count2 : 0u, n, d->sys.lists, n, d->sys.sections, n, d->cam.set_count, n);
    }
    tg_print("};\n");
}

TG_UNIT(tg_terrain, "terrain_data", "data/terrain_data.h", load, emit, false);
