/*
 * gen_lob.c: the lob's and the faller's tables (src/data/lob_data.h), read with the extraction readers (read/data/lob_tables.c).
 *
 * Context: the lob (kinds $23, $39, $41) and the faller (kinds $24, $3A, $42) run in the three routes whose dispatch names them
 * (object/stage4_s2_lob.c, stage7_thrower.c, stage8.c): stage 4 (tg_load_stage(4, false), overlay 07D9), stage 7 (7, overlay 0BF9)
 * and stage 8 (8, overlay 0D59), the routes object/loop.c objects_stage_bind binds stage4_objects, stage7_objects and
 * stage8_objects for; their tables lie in the objects' overlay which the route's StageLoad loads (no scene is loaded after it
 * that these lie in). The game picks the set by the overlay value the caller passes.
 *
 * Domains:
 *   lob_speed: a word each, the 8 entries the original's table holds (16 bytes before the next routine).
 *   lob_fall_list: a pointer table by pick: 4 entries (the original's four words), only the picks the game gives (below), NULL the others.
 *
 * The picks a faller has (its own state's `list`, object/lob.h Faller): the faller is started
 *   - by its spawner's burst, with the pick the burst's row gives: stage 4's kind $22 (object/stage4_a_walkers.c, the six rows of
 *     the table S4A_SIX_BURST, byte 0), stage 7's thrower (object/stage7_thrower.c burst: stage7_thrower_piece(0 to 5).first),
 *     stage 8's lobber (object/stage8_lobber.c burst: stage8_lobber_piece(0 to 5).list);
 *   - by the stage's object stream (a record of handler 0 or 5 whose kind, by the dispatch's masking, is the faller's): started
 *     with its own state cleared, so pick 0. The unit scans the stream's every record and adds pick 0 when one is the faller.
 * No other code starts the faller (every start of kind $24 / $3A / $42 in the stage's object files is the burst's; the kinds
 * those files make by a table are checked below not to be it, and so are the records whose start argument would make an object
 * the faller by a kind that becomes its start argument). The unit fails when any of those checks finds the faller.
 */
#include <string.h>

#include "data/lob_tables.h"
#include "data/object_tables.h"
#include "data/stage4_a_tables.h"
#include "data/stage4_s3_tables.h"
#include "data/stage4_s4_tables.h"
#include "data/stage7_tables.h"
#include "data/stage8_tables.h"
#include "object_stages.h"
#include "tablegen.h"

#define SPEEDS 8u                       /* src/data/lob_data.h LOB_SPEEDS, LOB_FALL_LISTS */
#define FALL_LISTS 4u
#define PIECES 6u                       /* the six pieces every burst starts */
#define STREAM_SECTIONS_MAX 16u         /* the sections table's entries scanned: entry 15 is no stream in these stages */
#define STREAM_RECORDS_MAX 1024u
#define STREAM_LOW 0xA000u              /* a stream's pointer lies in the stream's window: $A000 on */
#define STREAM_HIGH 0xE000u
#define SPAWN_IF_FREE 0u                /* the stream handlers that put an object in (object/stream.c HANDLER_*) */
#define SPAWN_IF_OTHER 5u

typedef struct Route {
    unsigned stage;
    ObjectOverlay overlay;
    unsigned faller_kind;               /* the faller's dispatch entry */
} Route;

static const Route routes[] = {
    { 4, OVERLAY_SECTOR_07D9, 0x24u },
    { 7, OVERLAY_SECTOR_0BF9, 0x3Au },
    { 8, OVERLAY_SECTOR_0D59, 0x42u },
};
#define ROUTE_COUNT (sizeof routes / sizeof routes[0])

static unsigned the_character;
static uint8_t the_fill;
static ObjectOverlay overlay_now;

static void load(unsigned character, uint8_t fill)
{
    the_character = character;
    the_fill = fill;
}

static int16_t speed(unsigned i) { return lob_speed(overlay_now, i); }

/* The dispatch entry a kind runs (every stage's dispatch: the table is indexed by the kind less one in seven bits). */
static unsigned dispatch_entry(unsigned kind)
{
    return kind == 0 ? 0u : ((kind - 1u) & 0x7Fu) + 1u;
}

/* The picks the bursts give, as the old readers hold the rows (by the stage). */
static unsigned burst_pick(const Route *r, unsigned piece)
{
    switch (r->stage) {
    case 4: return stage4_a_bytes(S4A_SIX_BURST)[piece << 3];
    case 7: return stage7_thrower_piece(piece).first;
    default: return stage8_lobber_piece(piece).list;
    }
}

/* The kinds that become the kind their start argument holds when hit: the item that releases what it holds (object/items.c
   item_step_release_on_hit, entry 1 of every stage's dispatch; stage 6's other caller is not in these routes), and stage 4's $38
   and $46 (object/stage4_s4.c break_when_hit_or_passed). */
static bool becomes_by_arg(const Route *r, unsigned entry)
{
    return entry == 0x01u || (r->stage == 4 && (entry == 0x38u || entry == 0x46u));
}

#define STAGE4_BREAKABLE 0x3Au          /* stage 4's kind that becomes the kind its argument's table names (object/stage4_s4.c) */
#define STAGE8_HIDDEN 0x5Fu             /* stage 8's hidden item: its record is its start argument, or five on (stage8_bank19.c) */
#define STAGE8_HIDDEN_OTHER 5u

/* A kind the stream's record would make by a table of its start argument is not the faller. */
static void table_kind_check(const Route *r, const StreamRecord *rec)
{
    unsigned entry = dispatch_entry(rec->kind);

    if (r->stage == 4 && entry == STAGE4_BREAKABLE
        && dispatch_entry(stage4_break_become_kind(rec->start_arg)) == r->faller_kind)
        tg_fail("stage 4's breakable with start argument $%02X becomes kind $%02X", rec->start_arg, r->faller_kind);
    if (r->stage == 8 && entry == STAGE8_HIDDEN)
        for (unsigned i = 0; i < 2u; i++) {
            uint8_t record = (uint8_t)(rec->start_arg + i * STAGE8_HIDDEN_OTHER);

            if (dispatch_entry(stage8_hidden_record(record).kind) == r->faller_kind)
                tg_fail("stage 8's hidden item with start argument $%02X becomes kind $%02X", rec->start_arg, r->faller_kind);
        }
}

/* The stage's stream: every record of every section that places an object; whether one is the faller, and whether any other
   record's start argument is the faller's kind (which a kind that becomes its start argument would turn it into). */
static void stream_scan(const Route *r, bool *places_faller)
{
    bool seen_end = false;

    *places_faller = false;
    object_tables_overlay(r->overlay);
    for (unsigned s = 0; s < STREAM_SECTIONS_MAX; s++) {
        StreamSection sec = stream_section(s);

        if (sec.pointer < STREAM_LOW || sec.pointer >= STREAM_HIGH) {
            seen_end = true;
            continue;
        }
        if (seen_end)
            tg_fail("stage %u's stream section %u follows a section with no stream", r->stage, s);
        for (unsigned n = 0;; n++) {
            StreamRecord rec;

            if (n == STREAM_RECORDS_MAX)
                tg_fail("stage %u's stream section %u has no end within %u records", r->stage, s, STREAM_RECORDS_MAX);
            rec = stream_record((uint16_t)(sec.pointer + 10u * n));
            if (rec.position == 0xFFFFu)
                break;
            if (rec.handler != SPAWN_IF_FREE && rec.handler != SPAWN_IF_OTHER)
                continue;
            table_kind_check(r, &rec);
            if (dispatch_entry(rec.kind) == r->faller_kind)
                *places_faller = true;
            else if (becomes_by_arg(r, dispatch_entry(rec.kind)) && dispatch_entry(rec.start_arg) == r->faller_kind)
                tg_fail("stage %u's stream places kind $%02X with start argument $%02X, which becomes the faller with a pick no "
                        "table gives", r->stage, rec.kind, rec.start_arg);
        }
    }
}

/* The kinds the stage's other code starts or changes into by a table are not the faller. */
static void tables_checks(const Route *r)
{
    /* The item kind change (object/items.c) is by g.item_in_hand, 0 to 8 (system/state.h: 0 and 1 the whip, 2 to 5 a thrown item, 6
       to 8 a special; its writers clear it or take the change field table's 2 to 8). */
    for (unsigned i = 0; i < 9u; i++)
        if (dispatch_entry(item_table_byte(ITEM_CHANGE_KIND, i)) == r->faller_kind)
            tg_fail("the item kind change table makes kind $%02X at %u", r->faller_kind, i);
    switch (r->stage) {
    case 4:
        for (unsigned i = 0; i < 8u; i++)
            if (dispatch_entry(stage4_s3_byte(S4S3_EMIT_KINDS, i)) == r->faller_kind)
                tg_fail("stage 4's emitter emits kind $%02X at %u", r->faller_kind, i);
        break;
    case 7: {
        Stage7Start s;

        /* the column's thrown kind is by its pick, one of the sixteen throw picks (object/stage7_column.c) */
        for (unsigned i = 0; i < 16u; i++)
            if (dispatch_entry(stage7_column_thrown_kind(stage7_column_throw_pick(i))) == r->faller_kind)
                tg_fail("stage 7's column throws kind $%02X at %u", r->faller_kind, i);
        for (unsigned i = 0; stage7_guard_start(i, &s); i++) {
            if (i == 64u)
                tg_fail("stage 7's guard list has no end within 64 records");
            if (dispatch_entry(s.kind) == r->faller_kind)
                tg_fail("stage 7's opener starts kind $%02X at %u", r->faller_kind, i);
        }
        break;
    }
    default:
        /* the pillar's breath is stage8_pillar_breath of a pick (object/stage8_pillar.c pick_breath): sixteen picks */
        for (unsigned i = 0; i < 16u; i++)
            if (dispatch_entry(stage8_pillar_breath_kind(stage8_pillar_breath(i))) == r->faller_kind)
                tg_fail("stage 8's pillar breathes kind $%02X at %u", r->faller_kind, i);
        break;
    }
}

static void emit_route(const Route *r)
{
    bool reached[FALL_LISTS];
    bool places_faller;
    char name[48];

    tg_load_stage(r->stage, false, the_character, the_fill);
    overlay_now = r->overlay;
    memset(reached, 0, sizeof reached);
    stream_scan(r, &places_faller);
    tables_checks(r);
    for (unsigned piece = 0; piece < PIECES; piece++) {
        unsigned pick = burst_pick(r, piece);

        if (pick >= FALL_LISTS)
            tg_fail("a burst's pick %u is past the table's %u", pick, FALL_LISTS);
        reached[pick] = true;
    }
    if (places_faller)
        reached[0] = true;
    snprintf(name, sizeof name, "list_%s", object_stage_name(r->overlay)->stem);
    tg_frame_list(name, lob_list(r->overlay));
    for (unsigned pick = 0; pick < FALL_LISTS; pick++)
        if (reached[pick]) {
            snprintf(name, sizeof name, "fall_list_%s_%02X", object_stage_name(r->overlay)->stem, pick);
            tg_frame_list(name, lob_fall_list(r->overlay, pick));
        }
    tg_print("static const LobTables tables_%s = {\n", object_stage_name(r->overlay)->stem);
    tg_i16_array("speeds", SPEEDS, speed);
    tg_print("    .list = list_%s,\n    .fall_lists = {", object_stage_name(r->overlay)->stem);
    for (unsigned pick = 0; pick < FALL_LISTS; pick++)
        if (reached[pick])
            tg_print("\n        [0x%02X] = fall_list_%s_%02X,", pick, object_stage_name(r->overlay)->stem, pick);
    tg_print("\n    },\n};\n\n");
}

static void emit(void)
{
    for (unsigned n = 0; n < ROUTE_COUNT; n++)
        emit_route(&routes[n]);
    tg_print("const LobTables *const lob_tables[OBJECT_TABLES_STAGES] = {");
    for (unsigned n = 0; n < ROUTE_COUNT; n++)
        tg_print("\n    [%s] = &tables_%s,", object_stage_name(routes[n].overlay)->key, object_stage_name(routes[n].overlay)->stem);
    tg_print("\n};\n");
}

TG_UNIT(tg_lob, "lob_data", "data/lob_data.h", load, emit, false);
