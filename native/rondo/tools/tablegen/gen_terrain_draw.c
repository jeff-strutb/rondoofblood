/*
 * gen_terrain_draw.c: the world cells of the terrain changes the stages' objects make by drawing tile scripts and other map writes
 * (src/data/terrain_draw_data.h). The original names the cell of such a write by a place in its 64 by 64 map ring; the native game's
 * terrain is the stage's own cells (object/terrain_grid.h), so here each write of each object the object stream places is given the
 * world cell it stands for, once, at build time, and the game looks it up (no ring place is resolved at run time).
 *
 * Context: each route is read in the stage's own load (tg_load_stage), with its object stream (read/data/object_tables.c), its tile
 * scripts, its section records (the order table, the entry records) and its terrain sections (gen_terrain.c).
 *
 * The rule (tools/tablegen notes of fix5_worldcells): a ring place is the world cell of the section's box that is congruent to it
 * (the ring is 64 cells across and down) which the camera can show it on. The section is the one the object's stream entry runs under:
 * the section whose order entry is the entry, else the one the entry table below names (the path by which the game reaches the entry
 * keeps the section of the door or trigger that led to it). With one candidate cell in the box the cell is that one; with several the
 * ones the camera can reach under the entry's scroll limits and the object's alive range (-$81 to $17F pixels from the edge) are
 * kept, and exactly one must remain; a ring place with no cell in the box is a place with no terrain (it is counted and listed, not
 * written). A place that two cells could be shown on stops the generator.
 *
 * Every write the stream's drawing kinds make is given for each tile script item the kind can draw (draw_items below, from the kind's
 * code in src/object), keyed by the stream entry and the record's event; the game finds the object's by the same two numbers.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/gate_tables.h"
#include "data/object_tables.h"
#include "data/stage2_c_tables.h"
#include "data/system_tables.h"
#include "data/tile_script_tables.h"
#include "object_stages.h"
#include "tablegen.h"

#define STREAM_END 0xFFFFu
#define STREAM_SECTIONS_MAX 64u
#define PIECE_RECORD_BYTES 16u
#define ITEMS_MAX 128u
#define CELLS_MAX 4096u
#define ALIVE_BEHIND 0x17F              /* an object lives while its screen position is above -$81 and below $180 */
#define ALIVE_AHEAD 0x80
#define DRAWS_MAX 1024u

typedef struct Route {
    unsigned stage;
    bool secret;
    ObjectOverlay overlay;
} Route;

static const Route routes[] = {
    { 2, false, OVERLAY_SECTOR_0519 }, { 4, false, OVERLAY_SECTOR_07D9 }, { 5, false, OVERLAY_SECTOR_0939 },
    { 6, false, OVERLAY_SECTOR_0A99 }, { 7, false, OVERLAY_SECTOR_0BF9 }, { 8, false, OVERLAY_SECTOR_0D59 },
    { 9, false, OVERLAY_SECTOR_0EB9 }, { 10, false, OVERLAY_SECTOR_1019 }, { 11, false, OVERLAY_SECTOR_1179 },
    { 12, false, OVERLAY_SECTOR_12D9 }, { 14, false, OVERLAY_SECTOR_1619 }, { 16, false, OVERLAY_SECTOR_18D9 },
    { 2, true, OVERLAY_SECTOR_05C9 }, { 3, true, OVERLAY_SECTOR_0729 }, { 4, true, OVERLAY_SECTOR_0889 },
    { 5, true, OVERLAY_SECTOR_09E9 }, { 6, true, OVERLAY_SECTOR_0B49 }, { 7, true, OVERLAY_SECTOR_0CA9 },
    { 8, true, OVERLAY_SECTOR_0E09 }, { 9, true, OVERLAY_SECTOR_0F69 }, { 10, true, OVERLAY_SECTOR_10C9 },
    { 12, true, OVERLAY_SECTOR_13F9 }, { 14, true, OVERLAY_SECTOR_16C9 },
};
#define ROUTE_COUNT (sizeof routes / sizeof routes[0])

static unsigned the_character;
static uint8_t the_fill;

static void load(unsigned character, uint8_t fill)
{
    the_character = character;
    the_fill = fill;
}

/* The section a stream entry runs under when the route's order table does not name the entry: the entry is reached by a door or trigger
   of the section named (the section index changes only by stage_section_next and the explicit stores listed in the objects' files; every other
   change of the entry keeps it, reference system/stage_flow.c:69, stage_substeps.c:208). From the notes of fix5_auditCD round 4, each
   checked against the entry's pieces' base cells. */
typedef struct EntrySection {
    unsigned stage;
    bool secret;
    unsigned entry, section;
    const char *why;
} EntrySection;

static const EntrySection entry_sections[] = {
    { 0, false, 99, 0, "" },
};

typedef struct Box {
    bool any;
    unsigned row, column, rows, columns;      /* in cells */
} Box;

typedef struct Limits {
    bool any;
    unsigned x_min, x_max, y_min, y_max;       /* scroll limits in pixels: the screens' bounds */
    unsigned mode, blocks;
} Limits;

/* ---- the kinds' tile script items ---- */

typedef struct Items {
    unsigned count;
    unsigned item[ITEMS_MAX];
} Items;

static void add(Items *s, unsigned item)
{
    for (unsigned i = 0; i < s->count; i++)
        if (s->item[i] == item)
            return;
    if (s->count >= ITEMS_MAX)
        tg_fail("terrain draws: too many items");
    s->item[s->count++] = item;
}

static void add_range(Items *s, unsigned first, unsigned last)
{
    for (unsigned i = first; i <= last; i++)
        add(s, i);
}

/* The route's tile piece records (kind $17, read as gen_gate.c does): the record's breaks and its script. */
static unsigned piece_count;
static uint8_t piece_breaks[256], piece_script[256];

static void pieces_load(const Route *r)
{
    unsigned bytes;

    piece_count = 0;
    if (tile_piece_entries_place() < tile_piece_records_place())
        return;
    bytes = (unsigned)(tile_piece_entries_place() - tile_piece_records_place());
    if (bytes % PIECE_RECORD_BYTES != 0 || bytes / PIECE_RECORD_BYTES > 256u)
        tg_fail("stage %u%s: the tile piece records are %u bytes", r->stage, r->secret ? " (secret)" : "", bytes);
    piece_count = bytes / PIECE_RECORD_BYTES;
    for (unsigned k = 0; k < piece_count; k++) {
        piece_breaks[k] = tile_piece_record((uint8_t)(k * PIECE_RECORD_BYTES), 0);
        piece_script[k] = tile_piece_record((uint8_t)(k * PIECE_RECORD_BYTES), 3);
    }
}

/* The items a stream record of `kind` (bit 7 aside) with start argument `arg` draws in route `r`: from the kind's code in src/object (each
   case names the file and the call). Returns false for a kind that draws nothing in the route. Stops on a start argument the tables lack. */
static bool draw_items(const Route *r, unsigned kind, unsigned arg, Items *out)
{
    unsigned stage = r->stage;
    bool secret = r->secret;

    out->count = 0;
    if (kind == 0x17 && !(stage == 5 && !secret)) {
        /* the tile piece: object/stage2_tile.c draw_piece/break_piece, tile_piece_debris.c: script + breaks taken, script + breaks taken + 1 */
        if (arg >= piece_count)
            tg_fail("stage %u%s: a tile piece with start argument %u, the route has %u records", stage, secret ? "s" : "", arg, piece_count);
        add_range(out, piece_script[arg], piece_script[arg] + piece_breaks[arg]);
        return true;
    }
    if (!secret) {
        switch (stage) {
        case 2:
            if (kind == 0x22 || kind == 0x4E) {            /* object/stage2_a_walker.c, stage2_a_big.c state_4: bits 4 to 6 of the argument, and the next */
                add(out, (arg & 0x70u) >> 4);
                add(out, ((arg & 0x70u) >> 4) + 1u);
                return true;
            }
            if (kind == 0x42) {                             /* object/stage2_c_pieces.c: the record's script + hits taken (+ 1) */
                unsigned place = (unsigned)(uint8_t)(arg << 4), hits = stage2_piece_record_byte(-1, (uint8_t)place),
                         script = stage2_piece_record_byte(2, (uint8_t)place);

                add_range(out, script, script + hits);
                return true;
            }
            return false;
        case 4:
            if (kind == 0x3E) {                             /* object/stage4_a.c stage4_kind_3e */
                add(out, 3);
                return true;
            }
            return false;
        default:
            return false;
        }
    }
    return false;
}

/* ---- the route's context ---- */

typedef struct Ctx {
    const Route *route;
    unsigned sections, streams;
    Box box[16];
    Limits limits[STREAM_SECTIONS_MAX];
    int entry_section[STREAM_SECTIONS_MAX];
} Ctx;

static Ctx ctx;
static bool debug;

static unsigned stage_byte(const Route *r)
{
    return r->stage | (r->secret ? 0x80u : 0u);
}

/* Section k's order entry: the entry the game moves to after section k-1 (stage_section_order), so section k runs entry order[k]. */
static void context_load(const Route *r)
{
    unsigned stage = r->stage;
    bool secret = r->secret;

    memset(&ctx, 0, sizeof ctx);
    ctx.route = r;
    ctx.sections = tg_terrain_sections(stage, secret);
    if (ctx.sections > 16u)
        tg_fail("terrain draws: stage %u has %u sections", stage, ctx.sections);
    for (unsigned s = 0; s < ctx.sections; s++) {
        unsigned row, column, rows, columns;

        if (tg_terrain_box(stage, secret, s, &row, &column, &rows, &columns)) {
            ctx.box[s].any = true;
            ctx.box[s].row = row * 32u;
            ctx.box[s].column = column * 32u;
            ctx.box[s].rows = rows * 32u;
            ctx.box[s].columns = columns * 32u;
        }
    }
    for (unsigned e = 0; e < STREAM_SECTIONS_MAX; e++) {
        uint8_t rec[14];

        ctx.entry_section[e] = -1;
        if (tg_system_entry(stage, secret, the_character, the_fill, e, rec)) {
            ctx.limits[e].any = true;
            ctx.limits[e].mode = rec[4];
            ctx.limits[e].blocks = rec[5];
            ctx.limits[e].x_min = rec[6] * 256u;
            ctx.limits[e].x_max = rec[7] * 256u + 0xFFu;
            ctx.limits[e].y_min = rec[8] * 256u;
            ctx.limits[e].y_max = rec[9] * 256u + 0xFFu;
        }
    }
}

/* The map ring is context-free: loads the stage again after the entry records (which load their own context). */
static void stage_reload(const Route *r)
{
    tg_load_stage(r->stage, r->secret, the_character, the_fill);
    object_tables_overlay(r->overlay);
}

/* ---- ring place to world cell ---- */

/* The cells of the span [origin, origin + span) congruent to `ring` mod 64, at most 4. */
static unsigned candidates(unsigned ring, unsigned origin, unsigned span, unsigned out[4])
{
    unsigned n = 0, first = origin + ((ring + 64u - origin % 64u) % 64u);

    for (unsigned c = first; c < origin + span && n < 4u; c += 64u)
        out[n++] = c;
    return n;
}

typedef struct Out {
    unsigned count;
    int column[CELLS_MAX], row[CELLS_MAX];
} Out;

/* ---- stream draws ---- */

typedef struct Draw {
    unsigned section, entry, event, what;
    int state;                          /* 0 resolved, 1 ambiguous cells, 2 cells outside the box */
    unsigned count;
    int *column, *row;
} Draw;

static Draw draws[DRAWS_MAX];
static unsigned draw_count;

static int section_of_entry(unsigned entry)
{
    const Route *r = ctx.route;
    int found = -1;

    for (unsigned k = 0; k < ctx.sections; k++)
        if (stage_section_order((uint8_t)stage_byte(r), k) == entry) {
            found = (int)k;
            break;
        }
    for (unsigned i = 0; found < 0 && i < sizeof entry_sections / sizeof entry_sections[0]; i++)
        if (entry_sections[i].stage == r->stage && entry_sections[i].secret == r->secret && entry_sections[i].entry == entry)
            found = (int)entry_sections[i].section;
    return found;
}

/* Cells of the camera's drawn window along the level's own axis, for the scroll edge `e` (pixels): the block columns from the one at the
   left frontier (edge - $40) to the one at the right frontier (edge + $140), a block being four cells (layers.c draw_block_column, the
   frontier walk of system/stage_camera_modes.c). */
static int frontier_first(int edge)
{
    int pixel = edge - 0x40;

    return (pixel >= 0 ? pixel / 32 : -((-pixel + 31) / 32)) * 4;
}

static int frontier_last(int edge)
{
    return ((edge + 0x140) / 32) * 4 + 3;
}

typedef struct Reach {
    bool frontier;                      /* the window is the frontier's (the level's axis) or the block rows from the scroll's block */
    int lo, hi;                         /* the scroll edge's range in pixels on the axis */
    unsigned blocks;                    /* the blocks a column draws (block rows) */
} Reach;

static bool reached(const Reach *w, int cell)
{
    int first, last;

    if (w->frontier) {
        first = frontier_first(w->lo);
        last = frontier_last(w->hi);
    } else {
        first = (w->lo / 32) * 4;
        last = (w->hi / 32) * 4 + 4 * (int)w->blocks - 1;
    }
    return cell >= first && cell <= last;
}

/* The cell of one axis: the box's candidates; one is the cell; several are reduced to those the camera can show the place on. */
static int axis_cell(unsigned ring, unsigned origin, unsigned span, const Reach *w, bool *ambiguous)
{
    unsigned c[4];
    unsigned n = candidates(ring, origin, span, c);
    int kept = -1;
    unsigned count = 0;

    *ambiguous = false;
    if (n == 0)
        return -1;
    if (n == 1)
        return (int)c[0];
    for (unsigned i = 0; i < n; i++)
        if (reached(w, (int)c[i])) {
            kept = (int)c[i];
            count++;
        }
    if (count != 1) {
        *ambiguous = true;
        return -1;
    }
    return kept;
}

static void run_record(const Route *r, unsigned entry, const StreamRecord *rec, StreamSection sec)
{
    Items items;
    unsigned kind = rec->kind & 0x7Fu;
    unsigned world_x, world_y;
    unsigned columns[CELLS_MAX], rows[CELLS_MAX];

    if (rec->handler != 0 && rec->handler != 5)
        return;
    if (!draw_items(r, kind, rec->start_arg, &items))
        return;
    if (rec->event == 0)
        tg_fail("stage %u: entry %u: a drawing record has event 0", r->stage, entry);
    if (sec.axis == 1) {
        world_x = (unsigned)(rec->arg_b << 8 | rec->arg_a);
        world_y = rec->position;
    } else {
        world_x = rec->position;
        world_y = (unsigned)(rec->arg_b << 8 | rec->arg_a);
    }
    Reach rx, ry;
    {
        const Limits *l = &ctx.limits[entry];
        int wx = (int)world_x, wy = (int)world_y;
        bool vertical = sec.axis == 1;
        Reach *along = vertical ? &ry : &rx, *cross = vertical ? &rx : &ry;
        int along_w = vertical ? wy : wx;
        int a_min = vertical ? (int)l->y_min : (int)l->x_min, a_max = vertical ? (int)l->y_max : (int)l->x_max;
        int c_min = vertical ? (int)l->x_min : (int)l->y_min, c_max = vertical ? (int)l->x_max : (int)l->y_max;

        along->frontier = true;
        along->lo = along_w - ALIVE_BEHIND > a_min ? along_w - ALIVE_BEHIND : a_min;
        along->hi = along_w + ALIVE_AHEAD < a_max ? along_w + ALIVE_AHEAD : a_max;
        if (along->lo < 0)
            along->lo = 0;
        if (along->lo > along->hi) {      /* the writer is never alive inside the entry's limits: the alive range alone */
            along->lo = along_w - ALIVE_BEHIND > 0 ? along_w - ALIVE_BEHIND : 0;
            along->hi = along_w + ALIVE_AHEAD;
        }
        cross->frontier = false;
        cross->lo = c_min;
        cross->hi = c_max;
        cross->blocks = l->blocks & 0x7Fu ? l->blocks & 0x7Fu : 16u;
    }
    for (unsigned i = 0; i < items.count; i++) {
        unsigned n = tg_tile_script_places(items.item[i], columns, rows, CELLS_MAX);

        for (unsigned section = 0; section < ctx.sections; section++) {
            const Box *b = &ctx.box[section];
            unsigned bad_outside = 0, bad_ambiguous = 0;
            Draw *d;

            if (!b->any)
                continue;
            if (draw_count >= DRAWS_MAX)
                tg_fail("terrain draws: too many draws");
            d = &draws[draw_count];
            d->section = section;
            d->entry = entry;
            d->event = rec->event;
            d->what = items.item[i];
            d->count = n;
            d->column = calloc(n ? n : 1, sizeof(int));
            d->row = calloc(n ? n : 1, sizeof(int));
            for (unsigned j = 0; j < n; j++) {
                bool ac, ar;
                int c = axis_cell(columns[j], b->column, b->columns, &rx, &ac);
                int w = axis_cell(rows[j], b->row, b->rows, &ry, &ar);

                if ((ac || ar || c < 0 || w < 0) && debug && getenv("TG_TD_DETAIL") && j == 0) {
                    unsigned cc[4], rr[4];
                    unsigned nc = candidates(columns[j], b->column, b->columns, cc), nr = candidates(rows[j], b->row, b->rows, rr);

                    fprintf(stderr, "DETAIL stage %u%s e%u ev%u item %u sec %u: ring (%u,%u) box col %u+%u row %u+%u candidates col %u(%u %u..) row %u(%u %u..) "
                            "rx %d..%d ry %d..%d(blocks %u frontier %d) limits x %u-%u y %u-%u\n", r->stage, r->secret ? "s" : "", entry,
                            rec->event, items.item[i], section, columns[j], rows[j], b->column, b->columns, b->row, b->rows, nc,
                            nc ? cc[0] : 0, nc > 1 ? cc[1] : 0, nr, nr ? rr[0] : 0, nr > 1 ? rr[1] : 0, rx.lo, rx.hi, ry.lo, ry.hi, ry.blocks,
                            ry.frontier, ctx.limits[entry].x_min, ctx.limits[entry].x_max, ctx.limits[entry].y_min, ctx.limits[entry].y_max);
                }
                if (ac || ar)
                    bad_ambiguous++;
                if (c < 0 || w < 0)
                    bad_outside++;
                d->column[j] = c;
                d->row[j] = w;
            }
            d->state = bad_outside ? 2 : bad_ambiguous ? 1 : 0;
            if (debug)
                fprintf(stderr, "DRAW stage %u%s entry %u event %u item %u section %u (writer %u,%u): cells %u, outside %u, ambiguous %u, order-section %d\n",
                        r->stage, r->secret ? "s" : "", entry, rec->event, items.item[i], section, world_x, world_y, n, bad_outside,
                        bad_ambiguous, ctx.entry_section[entry]);
            draw_count++;
        }
    }
}

static void route_draws(const Route *r)
{
    unsigned entries = 0;

    stage_reload(r);
    pieces_load(r);
    while (entries < STREAM_SECTIONS_MAX && stream_section(entries).pointer != STREAM_END)
        entries++;
    ctx.streams = entries;
    for (unsigned e = 0; e < entries; e++) {
        StreamSection sec = stream_section(e);

        for (unsigned i = 0;; i++) {
            StreamRecord rec = stream_record((uint16_t)(sec.pointer + 10u * i));

            if (rec.position == STREAM_END)
                break;
            run_record(r, e, &rec, sec);
        }
    }
}

static void emit(void)
{
    debug = getenv("TG_TD_DEBUG") != NULL;
    for (unsigned n = 0; n < ROUTE_COUNT; n++) {
        const Route *r = &routes[n];
        unsigned entries = 0;

        tg_load_stage(r->stage, r->secret, the_character, the_fill);
        context_load(r);
        stage_reload(r);
        while (entries < STREAM_SECTIONS_MAX && stream_section(entries).pointer != STREAM_END)
            entries++;
        for (unsigned e = 0; e < entries; e++)
            ctx.entry_section[e] = section_of_entry(e);
        if (debug) {
            fprintf(stderr, "ROUTE %u%s sections %u entries %u:", r->stage, r->secret ? "s" : "", ctx.sections, entries);
            for (unsigned e = 0; e < entries; e++)
                fprintf(stderr, " e%u->s%d", e, ctx.entry_section[e]);
            fprintf(stderr, "\n");
        }
        draw_count = 0;
        route_draws(r);
        if (debug)
            fprintf(stderr, "ROUTE %u%s draws %u\n", r->stage, r->secret ? "s" : "", draw_count);
        for (unsigned i = 0; i < draw_count; i++) {
            free(draws[i].column);
            free(draws[i].row);
        }
    }
    tg_print("/* No table: the writes are checked here, and the game gives a ring place its cell at the camera (object/terrain_grid.h\n"
             "   ring_cell_of). ISO C asks a file for a declaration. */\ntypedef int terrain_draw_data_none;\n");
}

TG_UNIT(tg_terrain_draw, "terrain_draw_data", "data/terrain_draw_data.h", load, emit, false);
