/*
 * gen_stage14.c: zStage 14's objects' tables (src/data/stage14_data.h), read in stage 14's context (StageLoad of stage 14, the route
 * object/loop.c objects_stage_bind binds stage14_objects for: stage 14, not secret; all of them lie in the objects' overlay, sector
 * 1619) with the extraction readers (read/data/stage14_tables.c).
 */
#include <string.h>

#include "data/data_internal.h"
#include "data/stage14_tables.h"
#include "tablegen.h"

#define STAGE 14u
#define LIFT_LISTS 2u                   /* STAGE14_LIFT_LISTS (data/stage14_data.h): the walkway's start argument 0 or 1 */
#define TOSS_LISTS 4u                   /* STAGE14_TOSS_LISTS: the fragments' picks are 0 to 3 */
#define POINTS 8u                       /* $B49E: the pest's points 0 to 7 */
#define PAIR 2u                         /* a facing, side, way, row or start argument of two */
#define PIECE_PICKS 8u
#define FRAGMENTS 6u
#define LEAP_PICKS 8u
#define WALKER_HEALTHS 5u
#define PARTNER_FRAMES 7u
#define HOP_PICKS 8u
#define SHARDS 9u
#define DRAGON_STATES 8u
#define BAT_SLOTS 3u
#define HOLD_TARGETS 8u
#define BRUTE_STATES 16u
#define BRUTE_COUNTS 4u
#define BRUTE_SUBSTATES 8u
#define BLOCK_HEIGHTS 5u
#define COLUMN_FIRSTS 4u
#define COLUMN_ROWS 8u
#define COLUMN_TILES 20u
#define LIFT_REACHS 20u
#define CONVEYOR_PAST 2u
#define DELAY_WAITS 6u
#define CHAIN_HEIGHTS 16u
#define LIFT_HEIGHTS 64u
#define CRYSTAL_CELLS 7u
#define LIFT_PUSHES 4u
#define BLOCK_PARTNERS 22u              /* kind $4E's box by the brute's frame less $57: its walk, lunge and slide lists' frames are $57 to
                                           $6C (the burst's clear the partner first); 8 to 21 read the bytes after the table's eight */
#define FALL_OFFSETS 6u
#define COPY_STEPS 6u                   /* the six steps; the pair after them (hold 0) is the end mark, not printed */
#define LIFT_LISTS_AT 0xD0F7u           /* the table of kind $24's list pointers (the extraction reader's place for it) */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
/* A speed the original held as its high byte alone is a whole pixel speed: high byte << 8 (the low byte 0 at every site that uses it, as
   the objects' code says where it writes it). */
static int16_t scatter_step(unsigned i) { return (int16_t)(stage14_scatter_step(i) << 8); }
static uint8_t scatter_angle(unsigned i) { return stage14_scatter_angle(i); }
static uint8_t scatter_heading(unsigned i) { return stage14_scatter_heading(i); }
static int16_t drift_speed(unsigned i) { return (int16_t)(stage14_drift_speed(i) << 8); }
static uint8_t throw_wait(unsigned i) { return stage14_throw_wait(i); }
static int16_t leap_across_speed(unsigned i) { return (int16_t)(stage14_leap_across_speed(i) << 8); }
static int16_t leap_speed(unsigned i) { return stage14_leap_vx(i); }
static int16_t pace_speed(unsigned i) { return (int16_t)(stage14_pace_speed(i) << 8); }
static int16_t walk_speed(unsigned i) { return (int16_t)(stage14_walk_speed(i) << 8); }
static uint8_t walker_sound(unsigned i) { return stage14_walker_sound(i); }
static uint8_t walker_health(unsigned i) { return stage14_walker_health(i); }
static int16_t hop_step(unsigned i) { return (int16_t)(stage14_hop_step(i) << 8); }
static int16_t hop_speed(unsigned i) { return stage14_hop_vx(i); }

/* ---- the lists, first, as static arrays the struct points at ---- */

/* The lists of FaceAndAnimate a crawler (kind $35) steps: the four it calls with in object/stage14_crawler.c, FACE_LIST_DRIFT,
   _THROW, _LEAP and _LAND (0, 2, 4, 6), each a pointer at half the number. */
static const unsigned face_picks[] = { 0, 2, 4, 6 };
#define FACE_PICKS (sizeof face_picks / sizeof face_picks[0])

/* The lists a piece of the crawler (kind $37) steps: by its place 0, which the crawler's break gives it from the first byte of the
   fragment table, for the pieces 0 to PIECES - 1 (object/stage14_crawler.c: PIECES is 6). */
#define PIECES 6u

/* The big walker's (kind $47) step lists: by its state less 4, called in states 4 and 5 only (walker_toward and walker_away). */
#define WALK_FIRST_STATE 4u
#define WALK_STATES 2u

static bool toss_reached[128];

/* The walkway's (kind $24) lists: its start argument picks the pointer; the table of pointers ends where its first list begins
   (no list lies before the pointers), and the walkway's pushes (stage14_word S14_T_LIFT_PUSHES, two words a start argument for its
   two halves) are those of the same number of start arguments. */
static unsigned lift_list_count(void)
{
    const uint8_t *table = overlay_bytes(LIFT_LISTS_AT);
    unsigned first = (unsigned)(table[0] | table[1] << 8);

    if (first <= LIFT_LISTS_AT || ((first - LIFT_LISTS_AT) & 1u) != 0)
        tg_fail("stage 14's walkway list table does not end where its first list begins");
    return (first - LIFT_LISTS_AT) / 2u;
}

/* The pairs of a list from its start to its end mark, the mark included. */
static unsigned pairs_to_end(const uint8_t *bytes)
{
    unsigned pairs = 0;

    while (pairs < 128u && bytes[2u * pairs] != 0)
        pairs++;
    if (pairs == 128u)
        tg_fail("a stage 14 frame list has no end mark");
    return pairs + 1u;
}

/* Kind $4A's fall list ($C42D) is entered on death with the animation step the dragon was at (stage14_boss.c dragon_hit sets state 5 and
   leaves anim_step, anim_timer): the lists it plays before (wait, dive, fly, swoop, launch) leave a step up to one less than their pair
   count (the step standing on the end mark). The launch list has the most pairs, so the fall list is entered at a step up to
   launch pairs - 1, past its own end mark (the original reads the bytes that follow: code, as pairs, $C43B and $C43D). Those pairs are
   kept after the end mark as the list's reads past it (NOTES: Reads past the table). */
static void dragon_fall_list(const char *name, const uint8_t *bytes)
{
    unsigned own = pairs_to_end(bytes);
    unsigned last = 0;
    unsigned total;
    static const Stage14List before[] = { S14_LIST_DRAGON_WAIT, S14_LIST_DRAGON_DIVE, S14_LIST_DRAGON_FLY, S14_LIST_DRAGON_SWOOP,
                                          S14_LIST_DRAGON_LAUNCH };

    for (unsigned i = 0; i < sizeof before / sizeof before[0]; i++) {
        unsigned step = pairs_to_end(stage14_list(before[i])) - 1u;

        if (step > last)
            last = step;
    }
    total = last + 1u > own ? last + 1u : own;
    tg_frame_list_past(name, bytes, own - 1u, total - own);
}

static void lists(void)
{
    char name[48];
    unsigned lifts = lift_list_count();

    memset(toss_reached, 0, sizeof toss_reached);
    for (unsigned i = 0; i < S14_LISTS; i++) {
        snprintf(name, sizeof name, "list_%u", i);
        if (i == S14_LIST_DRAGON_FALL)
            dragon_fall_list(name, stage14_list((Stage14List)i));
        else
            tg_frame_list(name, stage14_list((Stage14List)i));
    }
    for (unsigned i = 0; i < lifts; i++) {
        snprintf(name, sizeof name, "lift_list_%u", i);
        tg_frame_list(name, stage14_lift_list(i));
    }
    for (unsigned i = 0; i < FACE_PICKS; i++) {
        snprintf(name, sizeof name, "face_list_%u", face_picks[i] >> 1);
        tg_frame_list(name, stage14_face_list(face_picks[i]));
    }
    for (unsigned piece = 0; piece < PIECES; piece++) {
        unsigned pick = stage14_fragment(piece).wait & 0x7Fu;

        if (toss_reached[pick])
            continue;
        toss_reached[pick] = true;
        snprintf(name, sizeof name, "toss_list_%u", pick);
        tg_frame_list(name, stage14_toss_list(pick));
    }
    for (unsigned i = 0; i < WALK_STATES; i++) {
        snprintf(name, sizeof name, "walk_list_%u", i);
        tg_frame_list(name, stage14_walk_list(i));
    }
    for (unsigned pick = 0; pick < 128u; pick++)
        if (toss_reached[pick] != (pick < TOSS_LISTS))
            tg_fail("stage 14's fragments do not reach the toss lists 0 to %u exactly (pick %u)", TOSS_LISTS - 1u, pick);
}

/* ---- printing ---- */

static void list_refs(const char *field, const char *prefix, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print(" %s_%u,", prefix, i);
    tg_print(" },\n");
}

static void sparse_open(const char *field)
{
    tg_print("    .%s = {", field);
}

static void sparse_close(void)
{
    tg_print("\n    },\n");
}

/* The byte tables, each by the index in a byte, as the old reader gave them. */
static uint8_t b_DRAGON_FACING(unsigned i) { return stage14_byte(S14_T_DRAGON_FACING, i); }
static uint8_t b_DRAGON_AIM_SPREAD(unsigned i) { return stage14_byte(S14_T_DRAGON_AIM_SPREAD, i); }
static uint8_t b_DRAGON_HIT_ALLOWED(unsigned i) { return stage14_byte(S14_T_DRAGON_HIT_ALLOWED, i) != 0; }
static uint8_t b_DRAGON_SIDE_ALLOWED(unsigned i) { return stage14_byte(S14_T_DRAGON_SIDE_ALLOWED, i) != 0; }
static uint8_t b_BAT_HEADING(unsigned i) { return stage14_byte(S14_T_BAT_HEADINGS, i); }
static uint8_t b_BAT_TURN(unsigned i) { return stage14_byte(S14_T_BAT_TURNS, i); }
static int8_t b_HOLD_TARGET(unsigned i) { return (int8_t)stage14_byte(S14_T_HOLD_TARGETS, i); }
static int8_t b_HOLD_STEP(unsigned i) { return (int8_t)stage14_byte(S14_T_HOLD_STEPS, i); }
static uint8_t b_BRUTE_FACE_STATE(unsigned i) { return stage14_byte(S14_T_BRUTE_FACE_STATES, i) != 0; }
static uint8_t b_BRUTE_COUNT(unsigned i) { return stage14_byte(S14_T_BRUTE_COUNTS, i); }
static uint8_t b_BRUTE_SUBSTATE(unsigned i) { return stage14_byte(S14_T_BRUTE_SUBSTATES, i); }
static uint8_t b_BLOCK_HEIGHT(unsigned i) { return stage14_byte(S14_T_BLOCK_HEIGHTS, i); }
static uint8_t b_COLUMN_FIRST(unsigned i) { return stage14_byte(S14_T_COLUMN_FIRST, i); }
static uint8_t b_COLUMN_ROW(unsigned i) { return stage14_byte(S14_T_COLUMN_ROWS, i); }
static uint8_t b_COLUMN_TILE(unsigned i) { return stage14_byte(S14_T_COLUMN_TILES, i); }
/* the column is drawn with the attribute $B1 (object/stage14_blocks.c COLUMN_ATTR): its low nibble 1 is the tile's high bits */
static uint8_t b_COLUMN_KIND(unsigned i) { return (uint8_t)tg_terrain_kind(STAGE, false, 0x100u | stage14_byte(S14_T_COLUMN_TILES, i)); }
static int8_t b_LIFT_PUSH_X(unsigned i) { return (int8_t)stage14_byte(S14_T_LIFT_PUSH_X, i); }
static uint8_t b_LIFT_REACH(unsigned i) { return stage14_byte(S14_T_LIFT_REACH, i); }
static uint8_t b_CONVEYOR_REACH(unsigned i) { return stage14_byte(S14_T_CONVEYOR_REACH, i); }
/* Picks 2 and 3 of the reach table read the two bytes after it (calls_b33.c:289). */
static uint8_t b_CONVEYOR_REACH_PAST(unsigned i) { return stage14_byte(S14_T_CONVEYOR_REACH, i + PAIR); }
static uint8_t b_DELAY_WAIT(unsigned i) { return stage14_byte(S14_T_DELAY_WAITS, i); }
static uint8_t b_CHAIN_HEIGHT(unsigned i) { return stage14_byte(S14_T_CHAIN_HEIGHTS, i); }
static uint8_t b_LIFT_HEIGHT(unsigned i) { return stage14_byte(S14_T_LIFT_HEIGHTS, i); }

/* The word tables, 128 words by the index (the word at twice it, in a byte); a speed or push is signed, a map address unsigned. */
#define WORD_I16(NAME, OLD) static int16_t NAME(unsigned i) { return (int16_t)stage14_word(OLD, i); }
WORD_I16(w_DRAGON_TOSS_VX, S14_T_DRAGON_TOSS_VX)
WORD_I16(w_BRUTE_WALK_VX, S14_T_BRUTE_WALK_VX)
WORD_I16(w_BRUTE_LUNGE_VX, S14_T_BRUTE_LUNGE_VX)
WORD_I16(w_BRUTE_SLIDE_VX, S14_T_BRUTE_SLIDE_VX)
WORD_I16(w_BRUTE_SLIDE_EASE, S14_T_BRUTE_SLIDE_EASE)
WORD_I16(w_LIFT_VY, S14_T_LIFT_VY)
/* The side is 1 or 2: the entry is the push table's word at the side (word 0 of $CF6D is the reach table's past bytes). */
static int16_t conveyor_push(unsigned i) { return (int16_t)stage14_word(S14_T_CONVEYOR_PUSH, i + 1u); }
WORD_I16(w_LIFT_PUSHES, S14_T_LIFT_PUSHES)
static uint16_t w_CRYSTAL_ADDRESS(unsigned i) { return stage14_word(S14_T_CRYSTAL_ADDRESSES, i); }

static void emit(void)
{
    lists();
    tg_print("\nconst Stage14Data stage14_data = {\n");
    list_refs("lists", "list", S14_LISTS);
    if (lift_list_count() != LIFT_LISTS)
        tg_fail("stage 14's walkway list table is not the two pointers stage14_data.h declares");
    sparse_open("lift_lists");
    for (unsigned i = 0; i < LIFT_LISTS; i++)
        tg_print("\n        [%u] = lift_list_%u,", i, i);
    sparse_close();
    sparse_open("face_lists");
    for (unsigned i = 0; i < FACE_PICKS; i++)
        tg_print("\n        [%u] = face_list_%u,", face_picks[i] >> 1, face_picks[i] >> 1);
    sparse_close();
    sparse_open("toss_lists");
    for (unsigned pick = 0; pick < TOSS_LISTS; pick++)
        tg_print("\n        [%u] = toss_list_%u,", pick, pick);
    sparse_close();
    sparse_open("walk_lists");
    for (unsigned i = 0; i < WALK_STATES; i++)
        tg_print("\n        [%u] = walk_list_%u,", i, i);
    sparse_close();
    tg_print("    .points = {");
    for (unsigned i = 0; i < POINTS; i++)
        tg_print("%s{ 0x%04X, 0x%04X },", i % 4 == 0 ? "\n        " : " ", stage14_point_x(i), stage14_point_y(i));
    tg_print("\n    },\n");
    tg_i16_array("scatter_steps", PAIR, scatter_step);
    tg_u8_array("scatter_angles", PAIR, scatter_angle);
    tg_u8_array("scatter_headings", PAIR, scatter_heading);
    tg_print("    .piece_speeds = {");
    for (unsigned i = 0; i < PIECE_PICKS; i++)
        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", stage14_piece_vx(i), stage14_piece_vy(i));
    tg_print("\n    },\n");
    tg_i16_array("drift_speeds", PAIR, drift_speed);
    tg_u8_array("throw_waits", 4, throw_wait);
    tg_i16_array("leap_across_speeds", PAIR, leap_across_speed);
    tg_print("    .fragments = {");
    for (unsigned i = 0; i < FRAGMENTS; i++) {
        Stage14Fragment f = stage14_fragment(i);

        tg_print("\n        { 0x%02X, 0x%02X, %d, %d },", f.wait, f.frames, f.vx, f.vy);
    }
    tg_print("\n    },\n");
    tg_i16_array("leap_speeds", LEAP_PICKS, leap_speed);
    tg_i16_array("pace_speeds", PAIR, pace_speed);
    tg_i16_array("walk_speeds", PAIR, walk_speed);
    tg_u8_array("walker_sounds", PAIR, walker_sound);
    tg_u8_array("walker_healths", WALKER_HEALTHS, walker_health);
    tg_print("    .rows = {");
    for (unsigned i = 0; i < PAIR; i++) {
        Stage14Row r = stage14_row(i);

        tg_print("%s{ 0x%02X, 0x%02X },", i % 8 == 0 ? "\n        " : " ", r.first, r.end);
    }
    tg_print("\n    },\n    .partner_boxes = {");
    for (unsigned i = 0; i < PARTNER_FRAMES; i++) {
        Stage14Box b = stage14_partner_box(i);

        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", (int)(int8_t)b.dx, (int)(int8_t)b.dy);
    }
    tg_print("\n    },\n");
    tg_i16_array("hop_steps", PAIR, hop_step);
    tg_i16_array("hop_speeds", HOP_PICKS, hop_speed);
    tg_print("    .shard_speeds = {");
    for (unsigned i = 0; i < SHARDS; i++)
        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", stage14_shard_vx(i), stage14_shard_vy(i));
    tg_print("\n    },\n    .shed_speeds = {");
    for (unsigned i = 0; i < SHARDS; i++)
        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", (int)(int16_t)(stage14_shed_vx_high(i) << 8),
                 (int)(int16_t)(stage14_shed_vy_high(i) << 8));
    tg_print("\n    },\n");
    tg_u8_array("dragon_facings", PAIR, b_DRAGON_FACING);
    tg_u8_array("dragon_aim_spreads", PAIR, b_DRAGON_AIM_SPREAD);
    tg_u8_array("dragon_hit_alloweds", DRAGON_STATES, b_DRAGON_HIT_ALLOWED);
    tg_u8_array("dragon_side_alloweds", DRAGON_STATES, b_DRAGON_SIDE_ALLOWED);
    tg_u8_array("bat_headings", BAT_SLOTS, b_BAT_HEADING);
    tg_u8_array("bat_turns", PAIR, b_BAT_TURN);
    tg_i8_array("hold_targets", HOLD_TARGETS, b_HOLD_TARGET);
    tg_i8_array("hold_steps", PAIR, b_HOLD_STEP);
    tg_u8_array("brute_face_states", BRUTE_STATES, b_BRUTE_FACE_STATE);
    tg_u8_array("brute_counts", BRUTE_COUNTS, b_BRUTE_COUNT);
    tg_u8_array("brute_substates", BRUTE_SUBSTATES, b_BRUTE_SUBSTATE);
    tg_u8_array("block_heights", BLOCK_HEIGHTS, b_BLOCK_HEIGHT);
    tg_u8_array("column_firsts", COLUMN_FIRSTS, b_COLUMN_FIRST);
    tg_u8_array("column_rows", COLUMN_ROWS, b_COLUMN_ROW);
    tg_u8_array("column_tiles", COLUMN_TILES, b_COLUMN_TILE);
    tg_u8_array("column_tile_kinds", COLUMN_TILES, b_COLUMN_KIND);
    /* the terrain kinds of the tiles the sinking block writes (object/stage14_blocks.c: the blank entry BLANK_ENTRY_ATTR $01 / TILE $10, the
       crystal's cells CRYSTAL_ENTRY_ATTR $01 / TILE $11: tiles $0110 and $0111) */
    tg_print("    .blank_entry_kind = %u,\n    .crystal_entry_kind = %u,\n", tg_terrain_kind(STAGE, false, 0x110u), tg_terrain_kind(STAGE, false, 0x111u));
    tg_i8_array("lift_push_xs", PAIR, b_LIFT_PUSH_X);
    tg_u8_array("lift_reachs", LIFT_REACHS, b_LIFT_REACH);
    tg_u8_array("conveyor_reachs", PAIR, b_CONVEYOR_REACH);
    tg_u8_array("conveyor_reach_past", CONVEYOR_PAST, b_CONVEYOR_REACH_PAST);
    tg_u8_array("delay_waits", DELAY_WAITS, b_DELAY_WAIT);
    tg_u8_array("chain_heights", CHAIN_HEIGHTS, b_CHAIN_HEIGHT);
    tg_u8_array("lift_heights", LIFT_HEIGHTS, b_LIFT_HEIGHT);
    tg_print("    .dragon_points = {");
    for (unsigned i = 0; i < PAIR; i++)
        tg_print("%s{ 0x%04X, 0x%04X },", i % 4 == 0 ? "\n        " : " ", stage14_word(S14_T_DRAGON_POINTS, 2u * i),
                 stage14_word(S14_T_DRAGON_POINTS, 2u * i + 1u));
    tg_print("\n    },\n");
    tg_i16_array("dragon_toss_vxs", PAIR, w_DRAGON_TOSS_VX);
    tg_i16_array("brute_walk_vxs", PAIR, w_BRUTE_WALK_VX);
    tg_i16_array("brute_lunge_vxs", PAIR, w_BRUTE_LUNGE_VX);
    tg_i16_array("brute_slide_vxs", PAIR, w_BRUTE_SLIDE_VX);
    tg_i16_array("brute_slide_eases", PAIR, w_BRUTE_SLIDE_EASE);
    tg_print("    .crystal_places = {");
    for (unsigned i = 0; i < CRYSTAL_CELLS; i++) {
        unsigned entry = w_CRYSTAL_ADDRESS(i);      /* a map entry of the 64 x 64 map */

        if (entry >= 64u * 64u)
            tg_fail("stage 14 crystal place %u is not in the map", entry);
        tg_print("%s{ %u, %u },", i % 4 == 0 ? "\n        " : " ", entry % 64u, entry / 64u);
    }
    tg_print("\n    },\n");
    tg_i16_array("lift_vys", PAIR, w_LIFT_VY);
    tg_i16_array("conveyor_pushes", PAIR, conveyor_push);
    tg_i16_array("lift_pushes", LIFT_PUSHES, w_LIFT_PUSHES);
    tg_print("    .block_partner_boxes = {");
    for (unsigned i = 0; i < BLOCK_PARTNERS; i++)
        tg_print("%s{ %d, %d, 0x%02X, 0x%02X },", i % 4 == 0 ? "\n        " : " ", (int)(int8_t)stage14_byte(S14_T_PARTNER_BOXES, 4u * i),
                 (int)(int8_t)stage14_byte(S14_T_PARTNER_BOXES, 4u * i + 1u), stage14_byte(S14_T_PARTNER_BOXES, 4u * i + 2u),
                 stage14_byte(S14_T_PARTNER_BOXES, 4u * i + 3u));
    tg_print("\n    },\n    .fall_offsets = {");
    for (unsigned i = 0; i < FALL_OFFSETS; i++)
        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", (int)(int16_t)(stage14_byte(S14_T_FALL_OFFSETS, 2u * i) << 8),
                 (int)(int16_t)(stage14_byte(S14_T_FALL_OFFSETS, 2u * i + 1u) << 8));
    tg_print("\n    },\n    .copy_steps = {");
    for (unsigned i = 0; i < COPY_STEPS; i++)
        tg_print("%s{ %u, 0x%02X },", i % 8 == 0 ? "\n        " : " ", stage14_byte(S14_T_COPY_STEPS, 2u * i),
                 stage14_byte(S14_T_COPY_STEPS, 2u * i + 1u));
    tg_print("\n    },\n};\n");
}

TG_UNIT(tg_stage14, "stage14_data", "data/stage14_data.h", load, emit, false);
