/*
 * gen_object.c: the object core's tables (src/data/object_data.h), read with the extraction readers (read/data/object_tables.c).
 *
 * Units (each writes gen/<name>.c, one variable):
 *
 *   object_tables_<stage>_data (24 of them, ObjectData, one for each stage that has objects, named object_stages.h: stage1, stage2, ..,
 *     stage14s): the tables of that stage's copy of the objects' overlay and of
 *     the stage overlay it runs with (hit and drop tables, kind scores, the cue and slow tables, the records, the hit handlers, the
 *     item and tile tables, the debris, the terrain probes, the object stream). Context: StageLoad of the stage route object/loop.c
 *     objects_stage_bind binds that overlay for (tg_load_stage(stage, secret, ...)), then object_tables_overlay(overlay) of the frozen readers, which the
 *     extraction readers choose their copy by. No scene is loaded after StageLoad while the stage's objects run: a section of the
 *     stream loads no scene (object/stream.c walks the banks StageLoad filled).
 *   object_stage1_data (ObjectStage1Data): the kinds $21 to $30 only stage 1's objects' overlay (sector 025B and on, in the copy of
 *     sector 0259) has, the tables at $B000 on. Context: StageLoad of stage 1 (index 0; both its routes load the same scenes).
 *   object_kernel_data (ObjectKernelData): the resident kernel's wall table, read from the kernel as the disc holds it: no bank, so
 *     no context.
 *
 * Domains (the schema's array lengths are the same numbers): where the reader indexes in a byte, as the original did, that whole range;
 * where it does not, the values the callers can pass, said where each is filled below.
 */
#include <stdlib.h>
#include <string.h>

#include "data/data_internal.h"
#include "data/object_tables.h"
#include "object_stages.h"
#include "tablegen.h"

static ObjectOverlay cur;               /* the copy being written */
static uint8_t cur_stage;               /* its stage, the secret route's bit $80 set */

/* The sizes of the tables, as src/data/object_data.h names them (OBJECT_*): the table's own entries in the original. */
#define HIT_FRAMES 16u                  /* OBJECT_HIT_FRAMES */
#define DROP_LIMITS 8u                  /* OBJECT_DROP_LIMITS */
#define DROP_ROWS 7u                    /* OBJECT_DROP_ROWS */
#define TILE_HALF_STEPS 8u              /* OBJECT_TILE_HALF_STEPS */
#define TILE_HALF_STEPS_A_FROM 8u       /* OBJECT_TILE_HALF_STEPS_A_FROM */
#define TILE_STEPS 8u                   /* OBJECT_TILE_STEPS */
#define TILE_ROWS 64u                   /* OBJECT_TILE_ROWS */
#define TILE_ROWS_E 56u                 /* OBJECT_TILE_ROWS_E */
#define ITEM_HEARTS 2u                  /* OBJECT_ITEM_*: each the next table's place less the table's in read/data/object_tables.c item_table_byte */
#define ITEM_SCORES 4u
#define ITEM_CHANGE_FIELDS 24u
#define ITEM_CHANGE_KINDS 9u
#define ITEM_KIND_FRAMES 32u
#define ITEM_THROWN_FRAMES 2u
#define ITEM_THROWN_ROWS 8u
#define ITEM_PICKUPS 5u
#define KIND21_PLACES 2u                /* OBJECT_KIND21_PLACES, OBJECT_KIND2F_ATTRIBUTES, OBJECT_KIND2A_THROWS, OBJECT_WALL_PUSH_PIXELS */
#define KIND2F_ATTRIBUTES 2u
#define KIND2A_THROWS 8u
#define WALL_PUSH_PIXELS 8u
#define KIND28_LISTS 5u                 /* OBJECT_KIND28_LISTS */

/* Each copy's damage table, in bytes: the next table's place less the table's (read/data/object_tables.c hit_places: drop_limits'
   place less damage's). Overlay 10C9's last row is one byte short (79): its own byte at index 78 is the last of row 4, and index 79,
   hit kind 15 on a record of nibble 4, is the byte of drop_chance_limits[0] it overlaps; that byte is kept (80) because no hit kind
   above $0E is written in the game's code but a kind of hit that comes from a table (stage 4's chain power) is not shown to stay
   below 15. */
static const uint8_t damage_count[OBJECT_OVERLAYS] = {
    [OVERLAY_SECTOR_0259] = 32, [OVERLAY_SECTOR_0519] = 32, [OVERLAY_SECTOR_07D9] = 48, [OVERLAY_SECTOR_0D59] = 48,
    [OVERLAY_SECTOR_0BF9] = 32, [OVERLAY_SECTOR_0A99] = 48, [OVERLAY_SECTOR_0939] = 48, [OVERLAY_SECTOR_05C9] = 48,
    [OVERLAY_SECTOR_0729] = 48, [OVERLAY_SECTOR_0889] = 48, [OVERLAY_SECTOR_09E9] = 80, [OVERLAY_SECTOR_0B49] = 48,
    [OVERLAY_SECTOR_0CA9] = 64, [OVERLAY_SECTOR_0E09] = 48, [OVERLAY_SECTOR_0F69] = 64, [OVERLAY_SECTOR_10C9] = 80,
    [OVERLAY_SECTOR_13F9] = 48, [OVERLAY_SECTOR_16C9] = 48, [OVERLAY_SECTOR_0EB9] = 32, [OVERLAY_SECTOR_1019] = 64,
    [OVERLAY_SECTOR_1179] = 64, [OVERLAY_SECTOR_12D9] = 96, [OVERLAY_SECTOR_1619] = 64, [OVERLAY_SECTOR_18D9] = 64,
};

/* Each copy's drop items, in bytes (16 a row): hit_sound's place less drop_items' (hit_places). */
static const uint8_t drop_item_count[OBJECT_OVERLAYS] = {
    [OVERLAY_SECTOR_0259] = 32, [OVERLAY_SECTOR_0519] = 32, [OVERLAY_SECTOR_07D9] = 48, [OVERLAY_SECTOR_0D59] = 48,
    [OVERLAY_SECTOR_0BF9] = 48, [OVERLAY_SECTOR_0A99] = 48, [OVERLAY_SECTOR_0939] = 48, [OVERLAY_SECTOR_05C9] = 32,
    [OVERLAY_SECTOR_0729] = 32, [OVERLAY_SECTOR_0889] = 16, [OVERLAY_SECTOR_09E9] = 32, [OVERLAY_SECTOR_0B49] = 16,
    [OVERLAY_SECTOR_0CA9] = 32, [OVERLAY_SECTOR_0E09] = 16, [OVERLAY_SECTOR_0F69] = 32, [OVERLAY_SECTOR_10C9] = 32,
    [OVERLAY_SECTOR_13F9] = 32, [OVERLAY_SECTOR_16C9] = 32, [OVERLAY_SECTOR_0EB9] = 32, [OVERLAY_SECTOR_1019] = 32,
    [OVERLAY_SECTOR_1179] = 48, [OVERLAY_SECTOR_12D9] = 32, [OVERLAY_SECTOR_1619] = 32, [OVERLAY_SECTOR_18D9] = 32,
};

/* ---- the readers as functions of one index, for the array helpers ---- */
static uint8_t w_hit_damage(unsigned i) { return hit_damage(cur, 0, (uint8_t)i); }
static uint8_t w_invulnerable(unsigned i) { return hit_invulnerable_frames(cur, (uint8_t)i); }
static uint8_t w_hurt(unsigned i) { return hit_hurt_frames(cur, (uint8_t)i); }
static uint8_t w_hit_sound(unsigned i) { return hit_sound_command(cur, (uint8_t)i); }
/* ScoreForKind's table (object/hit.c score_for_kind; the overlays' @routine nnnn:2A3): a word of four packed decimal digits (low byte
   first) by the kind less $20 in seven bits; the generated table holds the points as numbers.
   The table's length is what the overlay lays out: its words end where the data after them begins. Past that the words are other bytes
   (the next structure's, which begins $1107, $110B or $1118 and then $11AA, $05AA ..., or code). The length of each overlay is below,
   the position of that start read from the overlay's bytes; score_domain_check holds the generator to it: every counted word packed
   decimal, the word after not a score, and no object that can die of a hit has a kind whose word lies past the count. */
static const uint8_t score_count[OBJECT_OVERLAYS] = {
    [OVERLAY_SECTOR_0259] = 80, [OVERLAY_SECTOR_0519] = 80, [OVERLAY_SECTOR_07D9] = 48, [OVERLAY_SECTOR_0D59] = 64,
    [OVERLAY_SECTOR_0BF9] = 48, [OVERLAY_SECTOR_0A99] = 48, [OVERLAY_SECTOR_0939] = 41, [OVERLAY_SECTOR_0EB9] = 80,
    [OVERLAY_SECTOR_1019] = 80, [OVERLAY_SECTOR_1179] = 80, [OVERLAY_SECTOR_12D9] = 32, [OVERLAY_SECTOR_1619] = 80,
    [OVERLAY_SECTOR_18D9] = 80, [OVERLAY_SECTOR_05C9] = 16, [OVERLAY_SECTOR_0729] = 16, [OVERLAY_SECTOR_0889] = 16,
    [OVERLAY_SECTOR_09E9] = 32, [OVERLAY_SECTOR_0B49] = 32, [OVERLAY_SECTOR_0CA9] = 16, [OVERLAY_SECTOR_0E09] = 16,
    [OVERLAY_SECTOR_0F69] = 80, [OVERLAY_SECTOR_10C9] = 80, [OVERLAY_SECTOR_13F9] = 96, [OVERLAY_SECTOR_16C9] = 80,
};

static bool packed_decimal(uint16_t word)
{
    for (unsigned d = 0; d < 4; d++)
        if (((word >> (4 * d)) & 0x0Fu) > 9u)
            return false;
    return true;
}

static uint16_t w_score(unsigned i)
{
    uint16_t bcd = kind_score(cur, (uint8_t)(0x20u + i));
    uint16_t points = 0;

    if (!packed_decimal(bcd))
        tg_fail("the score word %u of tables %s is not packed decimal ($%04X)", i, object_stage_name(cur)->stem, bcd);
    for (unsigned d = 0, place = 1; d < 4; d++, place *= 10u)
        points = (uint16_t)(points + ((bcd >> (4 * d)) & 0x0Fu) * place);
    return points;
}
static uint8_t w_play_sound(unsigned i) { return hit_play_sound_command(cur, (uint8_t)i); }
static uint8_t w_drop_limit(unsigned i) { return drop_chance_limit(cur, (uint8_t)i); }
static uint8_t w_drop_item(unsigned i) { return drop_item_kind(cur, (uint8_t)i); }
static uint8_t w_cue(unsigned i) { return loop_cue_script(cur, (uint8_t)i); }
static uint8_t w_kind21_frame(unsigned i) { uint8_t f, y; kind21_place((uint8_t)i, &f, &y); return f; }
static uint8_t w_kind21_y(unsigned i) { uint8_t f, y; kind21_place((uint8_t)i, &f, &y); return y; }
/* the step as the word the original subtracts (its two bytes, low first) */
static int16_t w_scroll_step(unsigned i) { return (int16_t)(uint16_t)(sequence_scroll_step_high(i) << 8 | sequence_scroll_step_low(i)); }
static uint8_t w_boss_random(unsigned i) { return boss_random_script(i); }
static uint8_t w_boss_mark(unsigned i) { return boss_mark(i); }
static uint8_t w_boss_mark_script(unsigned i) { return boss_mark_script(i); }
static uint8_t w_kind2f_attribute(unsigned i) { return kind2f_attribute((uint8_t)i); }
static uint8_t w_fireball_hit(unsigned i) { return fireball_hit_value(i); }
static uint8_t w_wall_push(unsigned i) { return wall_push_pixels((uint8_t)i); }
static uint16_t w_debris_speed(unsigned i) { return debris_speed((uint8_t)(2u * i)); }

static unsigned w_slow_mode;
static uint8_t w_slow_skip(unsigned i) { return loop_slow_skip(cur, w_slow_mode + 1u, (uint8_t)i); }   /* the row is mode less one */
/* the handlers' tables as signed row offsets (the reader's byte, reinterpreted) */
#define W_TILE(name, table) static int8_t name(unsigned i) { return (int8_t)tile_table_byte(table, (uint8_t)i); }
/* tile_half_step_a's index is 8 on (the pairs start 8 bytes after the operand): the table's entry i is the reader's i + 8 */
static int8_t w_tile_half_steps_a(unsigned i) { return (int8_t)tile_table_byte(TILE_TABLE_HALF_STEPS_A, (uint8_t)(i + TILE_HALF_STEPS_A_FROM)); }
W_TILE(w_tile_half_steps_b, TILE_TABLE_HALF_STEPS_B)
W_TILE(w_tile_steps_c, TILE_TABLE_STEPS_C)
W_TILE(w_tile_rows_a, TILE_TABLE_ROWS_A)
W_TILE(w_tile_rows_b, TILE_TABLE_ROWS_B)
W_TILE(w_tile_steps_d, TILE_TABLE_STEPS_D)
W_TILE(w_tile_rows_c, TILE_TABLE_ROWS_C)
W_TILE(w_tile_rows_d, TILE_TABLE_ROWS_D)
W_TILE(w_tile_rows_e, TILE_TABLE_ROWS_E)           /* the reader's whole byte index; only the first TILE_ROWS_E are the table's own */
W_TILE(w_tile_row_offsets, TILE_TABLE_OFFSETS)
/* The items' tables as typed whole-value tables: a table by its own index, a number where the original held BCD, a speed where it held
   its two bytes (low, high). */
static uint8_t item_byte(ItemTable table, unsigned i) { return item_table_byte(table, i); }
static unsigned bcd_number(unsigned bcd) { return (bcd & 0xFu) + ((bcd >> 4) & 0xFu) * 10u + ((bcd >> 8) & 0xFu) * 100u + ((bcd >> 12) & 0xFu) * 1000u; }
static uint8_t w_item_heart_sound(unsigned i) { return item_byte(ITEM_HEART_SOUND, i); }
static uint8_t w_item_heart_add(unsigned i) { return (uint8_t)bcd_number(item_byte(ITEM_HEART_ADD, i)); }
static uint8_t w_item_score_add(unsigned i) { return (uint8_t)bcd_number(item_byte(ITEM_SCORE_ADD, i)); }
static uint8_t w_item_change_field(unsigned i) { return item_byte(ITEM_CHANGE_FIELD, i); }
static uint8_t w_item_change_kind(unsigned i) { return item_byte(ITEM_CHANGE_KIND, i); }
static int16_t w_item_change_throw(unsigned facing)
{
    return (int16_t)(uint16_t)(item_byte(ITEM_CHANGE_THROW, 2u * facing + 1u) << 8 | item_byte(ITEM_CHANGE_THROW, 2u * facing));
}
static uint8_t w_item_frame_by_character(unsigned i) { return item_byte(ITEM_FRAME_BY_CHARACTER, i); }
static uint8_t w_item_thrown_frame(unsigned i) { return item_byte(ITEM_THROWN_FRAME, i); }
static int16_t w_item_thrown_vx(unsigned row)
{
    return (int16_t)(uint16_t)(item_byte(ITEM_THROWN_SPEED, 4u * row + 1u) << 8 | item_byte(ITEM_THROWN_SPEED, 4u * row));
}
static int16_t w_item_thrown_vy(unsigned row)
{
    return (int16_t)(uint16_t)(item_byte(ITEM_THROWN_SPEED, 4u * row + 3u) << 8 | item_byte(ITEM_THROWN_SPEED, 4u * row + 2u));
}
static uint8_t w_item_pickup_frame(unsigned i) { return item_byte(ITEM_PICKUP_FRAME, i); }
static uint16_t w_item_pickup_score(unsigned i)
{
    return (uint16_t)bcd_number((unsigned)(item_byte(ITEM_PICKUP_SCORE, 2u * i) | item_byte(ITEM_PICKUP_SCORE, 2u * i + 1u) << 8));
}

/* A named static array before the struct that points to it. */
static void static_u8(const char *name, unsigned count, uint8_t (*at)(unsigned i))
{
    tg_print("static const uint8_t %s[] = {", name);
    for (unsigned i = 0; i < count; i++)
        tg_print("%s0x%02X,", i % 16 == 0 ? "\n    " : " ", at(i));
    tg_print("\n};\n");
}

static void static_u16(const char *name, unsigned count, uint16_t (*at)(unsigned i))
{
    tg_print("static const uint16_t %s[] = {", name);
    for (unsigned i = 0; i < count; i++)
        tg_print("%s0x%04X,", i % 12 == 0 ? "\n    " : " ", at(i));
    tg_print("\n};\n");
}

/* A two-dimensional array of bytes, one row for each of `rows` (the row is chosen through *selector by the caller's wrapper). */
static void byte_rows(const char *field, unsigned rows, unsigned columns, unsigned *selector, uint8_t (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned r = 0; r < rows; r++) {
        *selector = r;
        tg_print("\n        {");
        for (unsigned c = 0; c < columns; c++)
            tg_print("%s0x%02X,", c % 16 == 0 ? "\n            " : " ", at(c));
        tg_print("\n        },");
    }
    tg_print("\n    },\n");
}

/* ---- names of the enums the readers give, as the game's header spells them ---- */
static const char *hit_handler_name(HitHandlerKind k)
{
    switch (k) {
    case HIT_HANDLER_NONE: return "HIT_HANDLER_NONE";
    case HIT_HANDLER_STORE: return "HIT_HANDLER_STORE";
    case HIT_HANDLER_REPORT: return "HIT_HANDLER_REPORT";
    case HIT_HANDLER_REPORT_LOW: return "HIT_HANDLER_REPORT_LOW";
    case HIT_HANDLER_TAKE: return "HIT_HANDLER_TAKE";
    case HIT_HANDLER_REPORT_HIGH: return "HIT_HANDLER_REPORT_HIGH";
    case HIT_HANDLER_REPORT_TOP: return "HIT_HANDLER_REPORT_TOP";
    }
    tg_fail("a hit handler of no name");
    return "";
}

static const char *tile_handler_name(TileHandler h)
{
    static const char *const names[] = {
        "TILE_HANDLER_NO_HANDLER", "TILE_HANDLER_STEP_C", "TILE_HANDLER_ROW_A", "TILE_HANDLER_ROW_B", "TILE_HANDLER_HALF_STEP_A",
        "TILE_HANDLER_HALF_STEP_B", "TILE_HANDLER_NUDGE", "TILE_HANDLER_STEP_D", "TILE_HANDLER_ROW_C", "TILE_HANDLER_ROW_D",
        "TILE_HANDLER_STEP_TWICE", "TILE_HANDLER_ROW_OFFSET", "TILE_HANDLER_STEP_OFFSET", "TILE_HANDLER_ROW_E",
        "TILE_HANDLER_LIFT_7", "TILE_HANDLER_LIFT_6", "TILE_HANDLER_LIFT_5", "TILE_HANDLER_LIFT_4", "TILE_HANDLER_LIFT_3",
        "TILE_HANDLER_LIFT_2", "TILE_HANDLER_LIFT_1",
    };

    if ((unsigned)h >= sizeof names / sizeof names[0])
        tg_fail("a tile handler of no name");
    return names[h];
}

static const char *stream_call_name(StreamCall c)
{
    switch (c) {
    case STREAM_CALL_UNKNOWN: return "STREAM_CALL_UNKNOWN";
    case STREAM_CALL_SOUND_58: return "STREAM_CALL_SOUND_58";
    case STREAM_CALL_MUSIC_FADE: return "STREAM_CALL_MUSIC_FADE";
    case STREAM_CALL_RASTER_STAGE_1: return "STREAM_CALL_RASTER_STAGE_1";
    case STREAM_CALL_FIELD92_1: return "STREAM_CALL_FIELD92_1";
    case STREAM_CALL_PLAYER_HITBOX_ON: return "STREAM_CALL_PLAYER_HITBOX_ON";
    case STREAM_CALL_MARIA_NUDGE_41: return "STREAM_CALL_MARIA_NUDGE_41";
    }
    tg_fail("a stream call of no name");
    return "";
}

/* ---- the object records ---- */

/* LoadObjectRecord's table: a word by the kind less one in seven bits, each pointing to the kind's twelve bytes. The records follow the
   table of words directly (the first record pointed to past the table's start lies at the start plus twice the entries), so the
   table has that many entries; a kind past them has no record (the dispatch has no handler for it either). The pointer is the stage
   overlay's word at $8012. */
#define RECORDS_POINTER 0x8012u
#define KIND_ENTRIES 128u

static uint16_t objects_word(uint16_t address)
{
    const uint8_t *p = overlay_bytes(address);

    return (uint16_t)(p[0] | p[1] << 8);
}

static unsigned record_count(void)
{
    uint16_t table = (uint16_t)(stage_overlay_byte(RECORDS_POINTER) | stage_overlay_byte(RECORDS_POINTER + 1u) << 8);
    unsigned first = 0xFFFFu;

    for (unsigned i = 0; i < KIND_ENTRIES; i++) {
        unsigned p = objects_word((uint16_t)(table + 2u * i));

        if (p >= table && p < first)
            first = p;
    }
    if (first == 0xFFFFu || ((first - table) & 1u) != 0 || (first - table) / 2u < 1u || (first - table) / 2u > KIND_ENTRIES)
        tg_fail("the records' table of tables %s has no end its records show", object_stage_name(cur)->stem);
    return (first - table) / 2u;
}

static void records(void)
{
    unsigned count = record_count();

    tg_print("static const ObjectRecord records[] = {");
    for (unsigned kind = 1; kind <= count; kind++) {
        ObjectRecord r = object_record(kind);

        tg_print("\n    { 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, %d, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X },",
                 r.byte_0, r.byte_1, r.health, r.hitbox_on, r.nibble, r.flag ? 1 : 0, r.hitbox_half_w, r.hitbox_half_h, r.sprite_set,
                 r.frame, r.loop_flags, r.pace, r.hit_status, r.hit_reaction);
    }
    tg_print("\n};\n");
}

/* ---- the terrain probes ---- */

/* TerrainLookupB's table: a word by probe (in a byte, doubled), each pointing to four columns of four bytes. The columns follow the table
   of words directly: the first probe's lies at the table plus twice the probes, so the table has that many entries, and every
   probe's columns lie in the run from there that many sixteens on. The table's place is the operand of the stage overlay's code at
   $95AE. */
#define PROBES_OPERAND 0x95AEu
#define PROBE_BYTES 16u

static unsigned probe_count(void)
{
    uint16_t at = stage_overlay_place(PROBES_OPERAND);
    uint16_t table = (uint16_t)(stage_overlay_byte(at) | stage_overlay_byte((uint16_t)(at + 1u)) << 8);
    unsigned first = objects_word(table);
    unsigned count;

    if (first <= table || ((first - table) & 1u) != 0 || (first - table) / 2u > 128u)
        tg_fail("the probe table of tables %s does not end where its columns begin", object_stage_name(cur)->stem);
    count = (first - table) / 2u;
    for (unsigned p = 0; p < count; p++) {
        unsigned entry = objects_word((uint16_t)(table + 2u * p));

        if (entry < first || entry + PROBE_BYTES > first + PROBE_BYTES * count)
            tg_fail("probe %u of tables %s lies outside the run of its columns", p, object_stage_name(cur)->stem);
    }
    return count;
}

static unsigned probes(void)
{
    unsigned count = probe_count();

    tg_print("static const ObjectProbeColumn probes[][%u] = {", 4u);
    for (unsigned p = 0; p < count; p++) {
        tg_print("\n    {");
        for (unsigned c = 0; c < 4u; c++) {
            ObjectProbeColumn col = object_probe_column(p, c);

            tg_print(" { %d, 0x%04X, 0x%04X },", col.present ? 1 : 0, col.dx, col.dy);
        }
        tg_print(" },");
    }
    tg_print("\n};\n");
    return count;
}

/* ---- the object stream ---- */

#define STREAM_SECTIONS_MAX 64u
#define STREAM_RECORDS_MAX 1024u
#define STREAM_END 0xFFFFu              /* a section's pointer, and a record's position, that end the sections and a stream */
#define RECORD_BYTES 10u
#define HANDLER_SPAWN_IF_FREE 0u
#define HANDLER_START_SCRIPT 1u
#define HANDLER_CLEAR_OBJECT 4u
#define HANDLER_SPAWN_IF_OTHER 5u
#define HANDLER_CALL 6u

/* A record's start argument as the game holds it. Stage 2's kind $3F (kind bit 7 aside) takes its start argument as the byte offset of a
   word of its list table (0, 2 or 4: the original indexes the words by it); the game's reader takes the entry, so the argument is
   written halved (0, 1 or 2). Any other argument for that kind is a failure here. */
static unsigned stream_start_arg(const StreamRecord *r)
{
    if (strcmp(object_stage_name(cur)->stem, "stage2") == 0 && (r->kind & 0x7Fu) == 0x3Fu
        && (r->handler == HANDLER_SPAWN_IF_FREE || r->handler == HANDLER_SPAWN_IF_OTHER)) {
        if ((r->start_arg & 1u) != 0 || r->start_arg > 4u)
            tg_fail("stage 2's kind $3F record at %04X has start argument %02X, not the byte offset 0, 2 or 4 of a word of its list table", r->position, r->start_arg);
        return r->start_arg / 2u;
    }
    return r->start_arg;
}

/* The sections the overlay's table gives, to its end (pointer $FFFF); each section's records to its end mark, the mark included. A
   section's records are walked by object/stream.c by index; two things it relies on are checked here: a section has a record before its
   end mark, and the record before a section's first (the 10 bytes before it in the stream) has the top bit of its position set, so a
   walk back stops there (the previous stream's end mark, $FFFF). Sections with the same pointer share one array. */
/* Streams the overlay's code opens in the same records as a section's, right after that section's end mark: the records of stage 10's
   secret route's section 0 run on from $B229 (the record after its end mark, 20 records from $B161) as a second stream that has its own end
   mark; the route's kind $21 (10CD:358, object/stage10s_kinds.c) sets the stream to $B229 once the vertical shaft is open. They are emitted in
   the section's array, the second stream's first record being the index the first stream's records number (the walks stop at an end mark). */
static unsigned streams_after_end(unsigned section)
{
    return strcmp(object_stage_name(cur)->stem, "stage10s") == 0 && section == 0 ? 1u : 0u;
}

static unsigned sections(void)
{
    unsigned count = 0, entries;
    unsigned first_of[STREAM_SECTIONS_MAX];
    uint16_t pointer_of[STREAM_SECTIONS_MAX];

    for (;;) {
        StreamSection s = stream_section(count);
        unsigned n = 0;
        unsigned shared = count;

        if (s.pointer == STREAM_END)
            break;
        if (count == STREAM_SECTIONS_MAX)
            tg_fail("the stream of tables %s has no last section within %u", object_stage_name(cur)->stem, STREAM_SECTIONS_MAX);
        pointer_of[count] = s.pointer;
        first_of[count] = count;
        for (unsigned i = 0; i < count; i++)
            if (pointer_of[i] == s.pointer) {
                shared = first_of[i];
                break;
            }
        first_of[count] = shared;
        if (shared == count) {
            StreamRecord before = stream_record((uint16_t)(s.pointer - RECORD_BYTES));

            if ((before.position & 0x8000u) == 0)
                tg_fail("the record before section %u of tables %s has no top bit in its position", count, object_stage_name(cur)->stem);
            unsigned ends = streams_after_end(count);

            tg_print("static const StreamRecord section_%u[] = {", count);
            for (;;) {
                StreamRecord r = stream_record((uint16_t)(s.pointer + RECORD_BYTES * n));
                /* the two argument bytes by what the handler takes them as: a place across the level (0 and 5), a number and the slot
                   or channel it goes to (1 to 4), the address of the code called (6); the end mark has none */
                uint16_t both = (uint16_t)(r.arg_b << 8 | r.arg_a);
                bool spawns = r.handler == HANDLER_SPAWN_IF_FREE || r.handler == HANDLER_SPAWN_IF_OTHER;
                bool numbered = r.handler >= HANDLER_START_SCRIPT && r.handler <= HANDLER_CLEAR_OBJECT;
                StreamCall call = r.handler == HANDLER_CALL ? stream_call_target(both) : STREAM_CALL_UNKNOWN;

                tg_print("\n    { 0x%04X, %u, 0x%04X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, %s },", r.position,
                         r.handler, spawns ? both : 0u, numbered ? r.arg_a : 0u, numbered ? r.arg_b : 0u,
                         r.slot, r.kind, stream_start_arg(&r), r.flags, r.event, stream_call_name(call));
                n++;
                if (r.position == STREAM_END) {
                    if (ends == 0)
                        break;
                    ends--;
                }
                if (n == STREAM_RECORDS_MAX)
                    tg_fail("section %u of tables %s has no end within %u records", count, object_stage_name(cur)->stem, STREAM_RECORDS_MAX);
            }
            tg_print("\n};\n");
            if (n < 2u)
                tg_fail("section %u of tables %s has no record before its end mark", count, object_stage_name(cur)->stem);
        }
        count++;
    }
    if (count == 0)
        tg_fail("the stream of tables %s has no section", object_stage_name(cur)->stem);
    tg_print("static const StreamSection sections[] = {");
    for (unsigned s = 0; s < count; s++) {
        StreamSection sec = stream_section(s);
        unsigned n = 0;

        unsigned ends = streams_after_end(s);

        for (;; n++) {
            if (stream_record((uint16_t)(sec.pointer + RECORD_BYTES * n)).position != STREAM_END)
                continue;
            if (ends == 0)
                break;
            ends--;
        }
        tg_print("\n    { section_%u, %u, %u, %d },", first_of[s], n + 1u, sec.axis, sec.clear_event_flags ? 1 : 0);
    }
    /* The stage's entries past the last real section: the game starts the stage on any entry its order table names, and the original's
       table (SetUpObjectsBody: record_table + 4 * entry) holds a record for each, a filler one (pointer $FFFF, axis $FF, clear 1) where
       the stage has no stream. The original's walk from $FFFF reads the bytes at $FFFF and on into $0000 (machine registers), steps
       over four records and stops at $0027 with nothing placed (lockstep stage 0C section 1: level_stream $FFFF, then $0027; no
       object kind set in the first 1000 frames). Such a section is kept as no records, and the walks place nothing in it. */
    entries = tg_system_entry_count(cur_stage & 0x7Fu, (cur_stage & 0x80u) != 0);
    if (entries > STREAM_SECTIONS_MAX)
        tg_fail("the stage of tables %s has %u entries, past %u", object_stage_name(cur)->stem, entries, STREAM_SECTIONS_MAX);
    for (unsigned s = count; s < entries; s++) {
        StreamSection sec = stream_section(s);

        if (sec.pointer != STREAM_END)
            tg_fail("entry %u of tables %s is not the table's filler record (pointer %04X)", s, object_stage_name(cur)->stem, sec.pointer);
        tg_print("\n    { 0, 0, %u, %d },", sec.axis, sec.clear_event_flags ? 1 : 0);
    }
    tg_print("\n};\n");
    /* the original's address of each section's first record, for the development aids (dev_keyframe.c), which take the original's
       stream place (a record's address) to the index of the record */
    tg_print("#ifdef RONDO_DEV\nstatic const uint16_t section_addresses[] = {");
    for (unsigned s = 0; s < (count > entries ? count : entries); s++)
        tg_print("%s0x%04X,", s % 8 == 0 ? "\n    " : " ", (unsigned)stream_section(s).pointer);
    tg_print("\n};\n#endif\n");
    return count > entries ? count : entries;
}

/* ---- one copy of the objects' overlay ---- */

#define DEBRIS_KINDS 4u                 /* OBJECT_DEBRIS_KINDS in data/object_data.h: the kinds $1B to $1E (and $9B to $9E) */
#define HIT_HANDLER_KINDS 15u
#define TILE_HANDLERS 28u               /* the attributes $80 to $9B */
#define SLOW_MODES 2u
#define SLOW_SKIPS 32u

/* The score table's domain. A kind scores only when ObjectHit (object/hit.c) lets a hit kill it: an object with health bit 7 set returns
   before any damage or score, and the kill-outright path needs the record's loop-flags bit 6 for the attack that scores (the attack
   flags' bit 0 clear, bit 1 set). So a kind whose word lies past the table (a kind below $20 or from $80 on reads index
   (kind - $20) & $7F) must have a record with health bit 7 set and loop-flags bit 6 clear; the generator fails on any record that has not.
   The kinds without a record are never loaded (object_record stops on them). The record's health is set on load; the code that sets an
   object's health afterwards (stage 14's walker, stage 9's flyer and others) sets it on kinds whose words lie inside the table. */
static void score_domain_check(unsigned record_total)
{
    unsigned count = score_count[cur];

    if (count == 0 || count > 128u)
        tg_fail("tables %s has no score table length", object_stage_name(cur)->stem);
    if (count < 128u) {
        uint16_t after = kind_score(cur, (uint8_t)(0x20u + count));
        uint16_t next = kind_score(cur, (uint8_t)(0x20u + count + 1u));

        if (packed_decimal(after) && !((after & 0xFF00u) == 0x1100u && next == 0x11AAu))
            tg_fail("the word after tables %s's %u scores is a score-looking word, $%04X", object_stage_name(cur)->stem, count, after);
    }
    for (unsigned kind = 1; kind <= 0xFFu; kind++) {
        unsigned index = (kind - 1u) & 0x7Fu;
        ObjectRecord r;

        if (index >= record_total || ((kind - 0x20u) & 0x7Fu) < count)
            continue;
        r = object_record(kind);
        if (!(r.health & 0x80u) || (r.loop_flags & 0x40u))
            tg_fail("kind $%02X of tables %s can be killed by a hit but its score word lies past the table", kind, object_stage_name(cur)->stem);
    }
}

/* The tables cut to their own entries (the sizes above): what the game reads must lie inside them. Every record's damage row must
   lie inside the damage table; a record's drop row, when its limit is nonzero, inside the drop items; and the eighth row of the $90 tile's
   rows is the offsets table's own eight bytes. (Overlay 10C9's damage count of 80 holds its nibble 4 row.) */
static void domain_checks(unsigned record_total)
{
    for (unsigned kind = 1; kind <= record_total; kind++) {
        ObjectRecord r = object_record(kind);

        if ((r.nibble + 1u) * 16u > damage_count[cur])
            tg_fail("kind $%02X of tables %s has damage row %u, past its %u damage bytes", kind, object_stage_name(cur)->stem, r.nibble,
                    (unsigned)damage_count[cur]);
    }
    for (unsigned kind = 1; kind <= record_total; kind++) {
        unsigned bits = (object_record(kind).hit_reaction >> 2) & 7u;

        if (bits != 0 && drop_chance_limit(cur, (uint8_t)(bits - 1u)) != 0 && bits * 16u > drop_item_count[cur])
            tg_fail("kind $%02X of tables %s drops on row %u, past its %u drop item bytes", kind, object_stage_name(cur)->stem, bits - 1u,
                    (unsigned)drop_item_count[cur]);
    }
    for (unsigned i = 0; i < TILE_STEPS; i++)
        if (tile_table_byte(TILE_TABLE_ROWS_E, (uint8_t)(TILE_ROWS_E + i)) != tile_table_byte(TILE_TABLE_OFFSETS, (uint8_t)i))
            tg_fail("tables %s: the $90 tile's eighth row is not the offsets table's byte %u", object_stage_name(cur)->stem, i);
}

/* The domains of the tables that are not indexed by a whole byte:
   - hit_sound_commands: the death-sound bits, (hit_status >> 3) & 3 (object/hit.c object_hit);
   - hit_play_sound_commands: bits 5 to 7 of the hit reaction less one, bits not 0 (play_hit_sound): 0 to 6;
   - drop_chance_limits: bits 2 to 4 of the hit reaction less one, bits not 0 (drop_item_when_hit): 0 to 6, and drop_item_kinds that row
     times 16 plus the low nibble of the player-distance sum, so below 7 * 16;
   - cue_scripts: g.object_cue_index, which object/loop.c counts 0 to 9 and returns to 0 (its reset in system/reset.c is 0);
   - slow_skips: the wave counter's low three bits plus a row of the object's pace (pace & $18, or pace & $60 shifted right twice in
     mode 2: 0, 8, $10 or $18; the rows the stage files read are $18), so below 32, for the two modes the callers give;
   - debris: the dispatch gives object_kind_debris the kinds $1B to $1E (every stage's dispatch has those four cases), whose index
     (uint8_t)((uint8_t)(kind - $9B) << 1) is 0, 2, 4 or 6;
   - kind_scores: (uint8_t)((uint8_t)(kind - $20) << 1) over words, the overlay's score_count entries (score_domain_check); the hit handlers: the 15 of the stage overlay's
     table (hit_handler_kind returns none for any other kind in code, not by the table). */
static void emit_overlay(ObjectOverlay overlay, const char *stem)
{
    unsigned record_total, probe_total, section_total;

    cur = overlay;
    tg_print("/* the object tables of %s */\n", stem);
    tg_frame_list("item_list_0", item_list(ITEM_LIST_RELEASE));
    tg_frame_list("item_list_1", item_list(ITEM_LIST_KIND88));
    for (unsigned i = 0; i < DEBRIS_KINDS; i++) {
        char name[32];

        snprintf(name, sizeof name, "debris_list_%u", i);
        tg_frame_list(name, debris_list((uint8_t)(2u * i)));
    }
    record_total = record_count();
    score_domain_check(record_total);
    domain_checks(record_total);
    static_u8("hit_damage_bytes", damage_count[overlay], w_hit_damage);
    static_u16("kind_scores", score_count[overlay], w_score);
    static_u8("drop_item_kinds", drop_item_count[overlay], w_drop_item);
    records();
    probe_total = probes();
    section_total = sections();
    tg_print("\nconst ObjectData object_data_%s = {\n", stem);
    tg_print("    .records = records,\n    .record_count = %u,\n", record_total);
    tg_print("    .hit_handlers = {");
    for (unsigned k = 1; k <= HIT_HANDLER_KINDS; k++)
        tg_print(" %s,", hit_handler_name(hit_handler_kind((uint8_t)k)));
    tg_print(" },\n");
    tg_print("    .hit_damage = hit_damage_bytes,\n    .hit_damage_count = %u,\n", (unsigned)damage_count[overlay]);
    tg_u8_array("hit_invulnerable_frames", HIT_FRAMES, w_invulnerable);
    tg_u8_array("hit_hurt_frames", HIT_FRAMES, w_hurt);
    tg_u8_array("hit_sound_commands", 4, w_hit_sound);
    tg_print("    .kind_score_count = %u,\n", (unsigned)score_count[overlay]);
    tg_print("    .kind_scores = kind_scores,\n");
    tg_u8_array("hit_play_sound_commands", 7, w_play_sound);
    tg_u8_array("drop_chance_limits", DROP_LIMITS, w_drop_limit);
    tg_print("    .drop_item_kinds = drop_item_kinds,\n    .drop_item_count = %u,\n", (unsigned)drop_item_count[overlay]);
    tg_u8_array("cue_scripts", 10, w_cue);
    byte_rows("slow_skips", SLOW_MODES, SLOW_SKIPS, &w_slow_mode, w_slow_skip);
    tg_print("    .tile_handlers = {");
    for (unsigned a = 0; a < TILE_HANDLERS; a++)
        tg_print("%s%s,", a % 4 == 0 ? "\n        " : " ", tile_handler_name(tile_handler((uint8_t)(0x80u + a))));
    tg_print("\n    },\n");
    tg_i8_array("tile_half_steps_a", TILE_HALF_STEPS, w_tile_half_steps_a);
    tg_i8_array("tile_half_steps_b", TILE_HALF_STEPS, w_tile_half_steps_b);
    tg_i8_array("tile_steps_c", TILE_STEPS, w_tile_steps_c);
    tg_i8_array("tile_rows_a", TILE_ROWS, w_tile_rows_a);
    tg_i8_array("tile_rows_b", TILE_ROWS, w_tile_rows_b);
    tg_i8_array("tile_steps_d", TILE_STEPS, w_tile_steps_d);
    tg_i8_array("tile_rows_c", TILE_ROWS, w_tile_rows_c);
    tg_i8_array("tile_rows_d", TILE_ROWS, w_tile_rows_d);
    tg_i8_array("tile_rows_e", TILE_ROWS_E, w_tile_rows_e);
    tg_i8_array("tile_row_offsets", TILE_STEPS, w_tile_row_offsets);
    tg_u8_array("item_heart_sound", ITEM_HEARTS, w_item_heart_sound);
    tg_u8_array("item_heart_add", ITEM_HEARTS, w_item_heart_add);
    tg_u8_array("item_score_add", ITEM_SCORES, w_item_score_add);
    tg_u8_array("item_change_field", ITEM_CHANGE_FIELDS, w_item_change_field);
    tg_u8_array("item_change_kind", ITEM_CHANGE_KINDS, w_item_change_kind);
    tg_i16_array("item_change_throw", 2, w_item_change_throw);
    tg_u8_array("item_frame_by_character", ITEM_KIND_FRAMES, w_item_frame_by_character);
    tg_u8_array("item_thrown_frame", ITEM_THROWN_FRAMES, w_item_thrown_frame);
    tg_i16_array("item_thrown_vx", ITEM_THROWN_ROWS, w_item_thrown_vx);
    tg_i16_array("item_thrown_vy", ITEM_THROWN_ROWS, w_item_thrown_vy);
    /* the ninth row, which the original reads past the table (data/object_data.h OBJECT_ITEM_THROWN_ROWS) */
    tg_print("    .item_thrown_vx_past = %d,\n    .item_thrown_vy_past = %d,\n", w_item_thrown_vx(ITEM_THROWN_ROWS),
             w_item_thrown_vy(ITEM_THROWN_ROWS));
    tg_u8_array("item_pickup_frame", ITEM_PICKUPS, w_item_pickup_frame);
    tg_u16_array("item_pickup_score", ITEM_PICKUPS, w_item_pickup_score);
    tg_print("    .item_lists = { item_list_0, item_list_1 },\n");
    tg_u16_array("debris_speeds", DEBRIS_KINDS, w_debris_speed);
    tg_print("    .debris_lists = { debris_list_0, debris_list_1, debris_list_2, debris_list_3 },\n");
    tg_print("    .probes = probes,\n    .probe_count = %u,\n", probe_total);
    tg_print("    .sections = sections,\n    .section_count = %u,\n", section_total);
    tg_print("#ifdef RONDO_DEV\n    .section_addresses = section_addresses,\n#endif\n");
    tg_print("};\n");
}

#define OVERLAY_UNIT(stem, overlay, stage, secret)                                                                                  \
    static void load_##stem(unsigned character, uint8_t fill)                                                                       \
    {                                                                                                                                 \
        tg_load_stage(stage, secret, character, fill);                                                                                \
        cur_stage = (uint8_t)((stage) | ((secret) ? 0x80u : 0u));                                                                     \
        object_tables_overlay(overlay);                                                                                               \
    }                                                                                                                                 \
    static void emit_##stem(void) { emit_overlay(overlay, #stem); }                                                               \
    TG_UNIT(tg_object_tables_##stem, "object_tables_" #stem "_data", "data/object_data.h", load_##stem, emit_##stem, false)

/* Stage route (the stage index and secret flag objects_stage_bind in object/loop.c binds the copy's ObjectStage for). */
OVERLAY_UNIT(stage1, OVERLAY_SECTOR_0259, 0, false);      /* stage 1 */
OVERLAY_UNIT(stage2, OVERLAY_SECTOR_0519, 2, false);
OVERLAY_UNIT(stage4, OVERLAY_SECTOR_07D9, 4, false);
OVERLAY_UNIT(stage8, OVERLAY_SECTOR_0D59, 8, false);
OVERLAY_UNIT(stage7, OVERLAY_SECTOR_0BF9, 7, false);
OVERLAY_UNIT(stage6, OVERLAY_SECTOR_0A99, 6, false);
OVERLAY_UNIT(stage5, OVERLAY_SECTOR_0939, 5, false);
OVERLAY_UNIT(stage9, OVERLAY_SECTOR_0EB9, 9, false);
OVERLAY_UNIT(stage10, OVERLAY_SECTOR_1019, 10, false);
OVERLAY_UNIT(stage11, OVERLAY_SECTOR_1179, 11, false);
OVERLAY_UNIT(stage12, OVERLAY_SECTOR_12D9, 12, false);
OVERLAY_UNIT(stage14, OVERLAY_SECTOR_1619, 14, false);
OVERLAY_UNIT(stage16, OVERLAY_SECTOR_18D9, 16, false);
OVERLAY_UNIT(stage2s, OVERLAY_SECTOR_05C9, 2, true);
OVERLAY_UNIT(stage3s, OVERLAY_SECTOR_0729, 3, true);
OVERLAY_UNIT(stage4s, OVERLAY_SECTOR_0889, 4, true);
OVERLAY_UNIT(stage5s, OVERLAY_SECTOR_09E9, 5, true);
OVERLAY_UNIT(stage6s, OVERLAY_SECTOR_0B49, 6, true);
OVERLAY_UNIT(stage7s, OVERLAY_SECTOR_0CA9, 7, true);
OVERLAY_UNIT(stage8s, OVERLAY_SECTOR_0E09, 8, true);
OVERLAY_UNIT(stage9s, OVERLAY_SECTOR_0F69, 9, true);
OVERLAY_UNIT(stage10s, OVERLAY_SECTOR_10C9, 10, true);
OVERLAY_UNIT(stage12s, OVERLAY_SECTOR_13F9, 12, true);
OVERLAY_UNIT(stage14s, OVERLAY_SECTOR_16C9, 14, true);

/* ---- stage 1's own kinds ---- */

#define KIND22_ENTRIES 4u               /* OBJECT_KIND22_LISTS in data/object_data.h */
#define KIND23_ENTRIES 2u               /* OBJECT_KIND23_LISTS */
#define KIND22 0x22u
#define KIND23 0x23u
#define KIND_BOSS_MODES 9u              /* BOSS_MODE is written 0 to 8 (object/stage1_boss.c, stage1_boss_death.c, stage1_fireball.c) */
#define SPAWN_IF_FREE 0u                /* the stream handlers that put an object in (object/stream.c HANDLER_*) */
#define SPAWN_IF_OTHER 5u

/* The kind's entry in the dispatch (object/stage1.c): a kind from $81 on goes round to the table's start again. */
static unsigned dispatch_entry(uint8_t kind)
{
    return kind == 0 ? 0 : (((unsigned)kind - 1u) & 0x7Fu) + 1u;
}

/* The start arguments of the objects of dispatch entry `entry` stage 1's stream puts in (its one section): kinds $22 and $23 are
   started only by the stream (no other file of stage 1 starts them: object_start_at_place there names kinds $21, $2A to $2F), and
   LoadRecordThenStepListByKind reads its list at the argument, or two entries on. */
static void stream_args(unsigned entry, bool seen[256])
{
    StreamSection s = stream_section(0);

    memset(seen, 0, 256);
    for (unsigned n = 0;; n++) {
        StreamRecord r = stream_record((uint16_t)(s.pointer + RECORD_BYTES * n));

        if (r.position == STREAM_END)
            break;
        if (n == STREAM_RECORDS_MAX)
            tg_fail("stage 1's stream has no end within %u records", STREAM_RECORDS_MAX);
        if ((r.handler == SPAWN_IF_FREE || r.handler == SPAWN_IF_OTHER) && dispatch_entry(r.kind) == entry)
            seen[r.start_arg] = true;
    }
}

static bool kind22_entry_reached(unsigned entry)
{
    bool seen[256];

    stream_args(KIND22, seen);
    for (unsigned a = 0; a < 256u; a++)
        if (seen[a] && (a == entry || a + 2u == entry))
            return true;
    return false;
}

static bool kind23_entry_reached(unsigned entry)
{
    bool seen[256];

    stream_args(KIND23, seen);
    return entry < 256u && seen[entry];
}

static bool within(unsigned entry, bool (*reached)(unsigned), unsigned count, const char *what)
{
    for (unsigned e = count; e < 256u + 2u; e++)
        if (reached(e))
            tg_fail("stage 1's %s list %u is reached but the schema has only %u", what, e, count);
    return reached(entry);
}

/* The list numbers an entry of kind $28's table names (bit 7 set: the list is the low nibble) for the boss's modes 0 to 8. */
static bool kind28_list_reached(unsigned list)
{
    for (unsigned mode = 0; mode < KIND_BOSS_MODES; mode++) {
        uint8_t entry = kind28_entry((uint8_t)mode);

        if ((entry & 0x80u) != 0 && (entry & 0x0Fu) == list)
            return true;
    }
    return false;
}

static void stage1_load(unsigned character, uint8_t fill)
{
    tg_load_stage(0, false, character, fill);
    object_tables_overlay(OVERLAY_SECTOR_0259);
}

static uint8_t kind28_mode_entry(unsigned i) { return kind28_entry((uint8_t)i); }

static void stage1_emit(void)
{
    char name[48];
    bool seen21[256];

    /* kind $21 reads its place by the stream's start argument (stage 1's one section): every argument it starts with must lie in the
       table's own entries */
    stream_args(0x21u, seen21);
    for (unsigned a = KIND21_PLACES; a < 256u; a++)
        if (seen21[a])
            tg_fail("the stream starts kind $21 with argument %u, past the table's %u", a, KIND21_PLACES);

    for (unsigned e = 0; e < KIND22_ENTRIES; e++)
        if (within(e, kind22_entry_reached, KIND22_ENTRIES, "kind $22")) {
            snprintf(name, sizeof name, "kind22_list_%u", e);
            tg_frame_list(name, kind22_list(e));
        }
    for (unsigned e = 0; e < KIND23_ENTRIES; e++)
        if (within(e, kind23_entry_reached, KIND23_ENTRIES, "kind $23")) {
            snprintf(name, sizeof name, "kind23_list_%u", e);
            tg_frame_list(name, kind23_list(e));
        }
    tg_frame_list("kind25_list_0", kind25_list(false));
    tg_frame_list("kind25_list_1", kind25_list(true));
    for (unsigned i = 0; i < 8u; i++) {
        snprintf(name, sizeof name, "boss_list_%u", i);
        tg_frame_list(name, boss_list((BossList)i));
    }
    for (unsigned l = KIND28_LISTS; l < 16u; l++)
        if (kind28_list_reached(l))
            tg_fail("kind $28's list %u is reached but the table has only %u", l, KIND28_LISTS);
    for (unsigned l = 0; l < KIND28_LISTS; l++)
        if (kind28_list_reached(l)) {
            snprintf(name, sizeof name, "kind28_list_%u", l);
            tg_frame_list(name, kind28_list(l));
        }
    tg_frame_list("flash_list", kind2f_list());
    tg_frame_list("burst_list", kind30_list());
    tg_frame_list("thrown_list", kind2a_list());
    for (unsigned i = 0; i < 3u; i++) {
        snprintf(name, sizeof name, "fireball_list_%u", i);
        tg_frame_list(name, fireball_list((FireballList)i));
    }
    tg_print("\nconst ObjectStage1Data object_stage1_data = {\n");
    tg_u8_array("kind21_frames", KIND21_PLACES, w_kind21_frame);
    tg_u8_array("kind21_y_lows", KIND21_PLACES, w_kind21_y);
    tg_print("    .kind22_lists = {");
    for (unsigned e = 0; e < KIND22_ENTRIES; e++)
        if (kind22_entry_reached(e))
            tg_print("\n        [%u] = kind22_list_%u,", e, e);
    tg_print("\n    },\n    .kind23_lists = {");
    for (unsigned e = 0; e < KIND23_ENTRIES; e++)
        if (kind23_entry_reached(e))
            tg_print("\n        [%u] = kind23_list_%u,", e, e);
    tg_print("\n    },\n    .kind25_lists = { kind25_list_0, kind25_list_1 },\n");
    tg_i16_array("scroll_steps", 10, w_scroll_step);
    tg_print("    .boss_lists = { boss_list_0, boss_list_1, boss_list_2, boss_list_3, boss_list_4, boss_list_5, boss_list_6, boss_list_7 },\n");
    tg_u8_array("boss_random_scripts", 4, w_boss_random);
    tg_u8_array("boss_marks", 8, w_boss_mark);
    tg_u8_array("boss_mark_scripts", 8, w_boss_mark_script);
    tg_u8_array("kind28_entries", KIND_BOSS_MODES, kind28_mode_entry);
    tg_print("    .kind28_lists = {");
    for (unsigned l = 0; l < KIND28_LISTS; l++)
        if (kind28_list_reached(l))
            tg_print("\n        [%u] = kind28_list_%u,", l, l);
    tg_print("\n    },\n");
    tg_u8_array("kind2f_attributes", KIND2F_ATTRIBUTES, w_kind2f_attribute);
    tg_print("    .kind2f_list = flash_list,\n    .kind30_list = burst_list,\n    .kind2a_throws = {");
    for (unsigned n = 0; n < KIND2A_THROWS; n++) {
        Kind2aThrow t = kind2a_throw((uint8_t)n);

        tg_print("%s{ %d, %d, 0x%02X },", n % 4 == 0 ? "\n        " : " ", t.vx, t.vy, t.timer);
    }
    tg_print("\n    },\n    .kind2a_list = thrown_list,\n    .fireball_lists = { fireball_list_0, fireball_list_1, fireball_list_2 },\n");
    tg_u8_array("fireball_hit_values", 4, w_fireball_hit);
    tg_print("};\n");
}

TG_UNIT(tg_object_stage1, "object_stage1_data", "data/object_data.h", stage1_load, stage1_emit, false);

/* ---- the kernel's wall table ---- */

static void kernel_load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;                         /* the resident kernel is not a bank: it is the disc's bytes, whatever was loaded */
}

static void kernel_emit(void)
{
    tg_print("const ObjectKernelData object_kernel_data = {\n");
    tg_u8_array("wall_push_pixels", WALL_PUSH_PIXELS, w_wall_push);
    tg_print("};\n");
}

TG_UNIT(tg_object_kernel, "object_kernel_data", "data/object_data.h", kernel_load, kernel_emit, false);
