/*
 * gen_stage4.c: zStage 4's objects' tables, four units, one for each of the data files src/data/stage4_a_tables.c, stage4_s2_tables.c,
 * stage4_s3_tables.c and stage4_s4_tables.c (schemas src/data/stage4_a_data.h, stage4_s2_data.h, stage4_s3_data.h, stage4_s4_data.h),
 * read with the extraction readers (read/data/stage4_*_tables.c).
 *
 * Context of every unit: StageLoad of stage 4, not secret (tg_load_stage(4, false, ...)), the route object/loop.c objects_stage_bind
 * binds stage4_objects for. The tables lie in the objects' overlay ($A000 to $DFFF, banks 8 and 9) which the stage's two scenes load.
 * No scene is loaded after StageLoad while stage 4's objects run, so there is no tg_load_scene:
 *   - the stage's sections are stream entries (system/stage_start.c object_stream_section(g.section_entry)): the stream and the
 *     entry's records lie in banks StageLoad loaded; a section loads no scene;
 *   - mode_stage (system/stage_modes.c) loads scenes only on g.mode_events bits: bit 0 (the boss's scene, SCENE_BOSS), which the
 *     only code that sets it is stage 12's (object/stage12_more.c); bit 1 (EVENT_SCREEN, the screens between stages), which stage
 *     4's kind $4A sets when the stage is done (stage4_a.c), so those scenes replace the stage and no object of it runs after; and
 *     bit 2 (the stage's clear), set by system/stage_tally.c at the stage's end;
 *   - a death or a continue loads the stage again with StageLoad, the same context.
 *
 * The reachable lists a start argument names (the tables of list words by an argument a stream record gives) are worked out from
 * the stream itself: every record of every entry of the section table (stream_section, entries 0 to 15 whose pointer lies in the
 * stream's window) whose handler spawns an object (0 and 5) and whose kind, by the dispatch's masking, is the kind in question.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/object_tables.h"
#include "data/stage4_a_tables.h"
#include "data/stage4_s2_tables.h"
#include "data/stage4_s3_tables.h"
#include "data/stage4_s4_tables.h"
#include "tablegen.h"

#define STAGE 4u
#define SHARD_COUNT 0x18u               /* the shards ThrowShards07DA throws (stage4_a.c SHARDS) */
#define ENTRY_COUNT 16u                 /* the section table's entries scanned: its entry 15 is no stream (pointer $FFFF) */
#define STREAM_LOW 0xA000u              /* a stream's pointer lies in the stream's window: $A000 on */
#define STREAM_HIGH 0xE000u
#define STREAM_RECORDS_MAX 1024u        /* a stream ends at its end mark (position $FFFF) well before this */
#define SPAWN_IF_FREE 0u                /* the stream handlers that put an object in (object/stream.c HANDLER_*) */
#define SPAWN_IF_OTHER 5u

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
    object_tables_overlay(OVERLAY_SECTOR_07D9);
}

/* ---- the stream, for the start arguments a list table is indexed by ---- */

/* The dispatch entry stage4.c's dispatch gives a kind: the table is indexed by the kind less one in seven bits. */
static unsigned dispatch_entry(unsigned kind)
{
    return kind == 0 ? 0u : ((kind - 1u) & 0x7Fu) + 1u;
}

/* The kinds that become the kind their start argument holds when broken (stage4_s4.c break_when_hit_or_passed: kinds $38 and
   $46; object/items.c item_step_release_on_hit: kind $01), and the breakable (kind $3A), which becomes the kind the table
   stage4_break_become_kind gives for its argument. */
static bool becomes_by_arg(unsigned entry)
{
    return entry == 0x01u || entry == 0x38u || entry == 0x46u;
}

/* The start arguments an object of dispatch entry `entry` can have: those of the records that put one in, and the arguments of
   the records of the kinds that become it. */
static void stream_args(unsigned entry, bool seen[256])
{
    memset(seen, 0, 256);
    for (unsigned s = 0; s < ENTRY_COUNT; s++) {
        StreamSection sec = stream_section(s);

        if (sec.pointer < STREAM_LOW || sec.pointer >= STREAM_HIGH)
            continue;
        for (unsigned n = 0;; n++) {
            StreamRecord r;
            unsigned kind_entry;

            if (n == STREAM_RECORDS_MAX)
                tg_fail("stage 4's stream entry %u has no end within %u records", s, STREAM_RECORDS_MAX);
            r = stream_record((uint16_t)(sec.pointer + 10u * n));
            if (r.position == 0xFFFFu)
                break;
            if (r.handler != SPAWN_IF_FREE && r.handler != SPAWN_IF_OTHER)
                continue;
            kind_entry = dispatch_entry(r.kind);
            if (kind_entry == entry)
                seen[r.start_arg] = true;
            if (becomes_by_arg(kind_entry) && dispatch_entry(r.start_arg) == entry)
                seen[r.start_arg] = true;
            if (kind_entry == 0x3Au && dispatch_entry(stage4_break_become_kind(r.start_arg)) == entry)
                seen[r.start_arg] = true;
        }
    }
}

/* Fails when a start argument the stream gives objects of dispatch entry `entry` is not under `limit` after `use` (the index the
   kind's reader makes of it): the tables are cut to their own entries, so the arguments must stay inside. */
static void stream_args_under(unsigned entry, unsigned limit, unsigned (*use)(unsigned arg), const char *what)
{
    bool seen[256];

    stream_args(entry, seen);
    for (unsigned arg = 0; arg < 256u; arg++)
        if (seen[arg] && use(arg) >= limit)
            tg_fail("stage 4's stream gives kind $%02X the start argument $%02X: %s %u is past the table's %u entries", entry, arg, what, use(arg), limit);
}

static unsigned arg_whole(unsigned arg) { return arg; }

/* ---- printing ---- */

static uint16_t word(uint8_t high, uint8_t low)
{
    return (uint16_t)(high << 8 | low);
}

static void list_refs(const char *field, const char *prefix, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print(" %s_%u,", prefix, i);
    tg_print(" },\n");
}

/* ======================================================================================================================== */
/* Unit stage4_a_data: kinds $20 to $22, $3E to $4A (src/object/stage4_a.c, stage4_a_walkers.c) */
/* ======================================================================================================================== */

#define A(table) stage4_a_bytes(table)

/* Each table's entry count: the table's own extent on the disc (the next table or code starts where it ends, as the dump of the
   overlay shows; the addresses are in read/data/stage4_a_tables.c). */
#define A_FALL_LISTS 6u                 /* ADE7 to ADF3: six words (the lists lie from ADF3); the shards give the numbers 0 to 5 */
#define A_ARG_LISTS 4u                  /* AFEB to AFF3: four words (the lists lie from AFF3); the stream gives kind $45 the arguments 0 to 3 */
#define A_LANTERNS 4u                   /* AF05 to AF0D (places), AF0D to AF2D (speeds, eight bytes each, code from AF2D) */
#define A_SHARD_FRAMES 4u               /* AFD7 to AFDB, and AFDB to AFEB (four bytes each) */
#define A_CHARGE_ROWS 2u                /* B3E9 to B3ED: two words, by the start argument's bits 1 to 6 */

static uint16_t a_shatter(unsigned i)       /* water_level: a word at twice the count's low three bits */
{
    const uint8_t *row = A(S4A_SHATTER_LEVELS) + ((i & 7u) << 1);

    return (uint16_t)(row[0] | row[1] << 8);
}

static uint16_t a_drop(unsigned i)
{
    const uint8_t *row = A(S4A_DROP_LEVELS) + ((i & 7u) << 1);

    return (uint16_t)(row[0] | row[1] << 8);
}

static uint8_t a_shard_list(unsigned shard)
{
    return A(S4A_SHARDS)[shard << 3];
}

/* The numbers kind $3F falls by: the list number each shard row gives (throw_shards; the only code that puts the kind in, and the
   list is what FALL_LIST then holds), and 0 when a stream record puts the kind in (object_clear leaves its own state zero): all
   under the table's six words. The arguments kind $45 steps its list by (state 2, fall_on_list(S4A_ARG_LISTS, start_arg)), and
   shards, lanterns and chargers take their rows by, are those of the stream's records of the kinds and of the kinds that become
   them by their argument (nothing else puts them in): all under the tables' entries. */
static unsigned a_charge_row(unsigned arg) { return (arg & 0x80u) != 0 ? 0u : arg >> 1; }   /* the caller returns for bit 7 set */

static void a_checks(void)
{
    for (unsigned shard = 0; shard < SHARD_COUNT; shard++)
        if (a_shard_list(shard) >= A_FALL_LISTS)
            tg_fail("stage 4's shard %u falls by list number %u, past the table's %u words", shard, a_shard_list(shard), A_FALL_LISTS);
    stream_args_under(0x45u, A_ARG_LISTS, arg_whole, "list number");
    stream_args_under(0x45u, A_SHARD_FRAMES, arg_whole, "shard row");
    stream_args_under(0x42u, A_LANTERNS, arg_whole, "lantern row");
    stream_args_under(0x20u, A_CHARGE_ROWS, a_charge_row, "charge row");
}

/* The numbers the bat's and the walker's list calls pass (stage4_a_walkers.c): step_facing_player(slot, 0, 4, 2 and 8) and
   step_facing_player_always(slot, 0, 2, 4 and 6); the word table is at half the number. */
static const unsigned a_facing_numbers[] = { 0, 4, 2, 8 };
static const unsigned a_always_numbers[] = { 0, 2, 4, 6 };

static bool a_in(const unsigned *set, unsigned n, unsigned index)
{
    for (unsigned i = 0; i < n; i++)
        if ((set[i] >> 1) == index)
            return true;
    return false;
}

static void a_lists(void)
{
    char name[48];

    for (unsigned i = 0; i < A_FALL_LISTS; i++) {
        snprintf(name, sizeof name, "fall_list_%u", i);
        tg_frame_list(name, stage4_a_list_by_word(S4A_FALL_LISTS, i));
    }
    for (unsigned i = 0; i < A_ARG_LISTS; i++) {
        snprintf(name, sizeof name, "arg_list_%u", i);
        tg_frame_list(name, stage4_a_list_by_word(S4A_ARG_LISTS, i));
    }
    tg_frame_list("bob_list", A(S4A_LIST_BOB));
    tg_frame_list("wait_player_list", A(S4A_LIST_WAIT_PLAYER));
    tg_frame_list("fade_list", A(S4A_LIST_FADE_CD));
    for (unsigned i = 0; i < 5u; i++)
        if (a_in(a_facing_numbers, 4, i)) {
            snprintf(name, sizeof name, "facing_list_%u", i);
            tg_frame_list(name, stage4_a_list_by_word(S4A_FACING_LISTS, i));
        }
    for (unsigned i = 0; i < 4u; i++) {
        if (!a_in(a_always_numbers, 4, i))
            tg_fail("stage 4's always-facing list %u is none the walker steps", i);    /* the schema holds all four */
        snprintf(name, sizeof name, "always_list_%u", i);
        tg_frame_list(name, stage4_a_list_by_word(S4A_ALWAYS_LISTS, i));
    }
}

static uint8_t a_shard_frame(unsigned i) { return A(S4A_SHARD_FRAMES)[i]; }
/* the whole speeds: the table's bytes are the high bytes of the speeds, held as the 8.8 value with a 0 fraction */
static int16_t a_orbit_kick(unsigned i) { return (int16_t)(A(S4A_ORBIT_KICKS)[i] << 8); }
static int16_t a_link_drop(unsigned i) { return (int16_t)(A(S4A_LINK_DROPS)[i] << 8); }
static uint8_t a_link_delay(unsigned i) { return A(S4A_LINK_DELAYS)[i]; }
static int16_t a_charge_x(unsigned i) { return (int16_t)(A(S4A_CHARGE_X)[i] << 8); }
static uint8_t a_state_by_distance(unsigned i) { return A(S4A_STATE_BY_DISTANCE)[i]; }
static uint8_t a_walk_timer(unsigned i) { return A(S4A_WALK_TIMERS)[i]; }
static int16_t a_walk_x(unsigned i) { return (int16_t)(A(S4A_WALK_X)[i] << 8); }
static uint8_t a_fire_timer(unsigned i) { return A(S4A_FIRE_TIMERS)[i]; }
static int16_t a_hop_speed(unsigned i) { return (int16_t)(A(S4A_HOP_SPEEDS)[i] << 8); }

/* charge_when_player_near: y = (start_arg >> 1) << 1, a word (high at y + 1, low at y). */
static int16_t a_charge_y(unsigned i)
{
    const uint8_t *table = A(S4A_CHARGE_Y);

    return (int16_t)word(table[2u * i + 1u], table[2u * i]);
}

/* chase_and_rise: object_word(pulls[(side << 1) + 1], pulls[side << 1]). */
static int16_t a_pull(unsigned i)
{
    const uint8_t *table = A(S4A_PULLS);

    return (int16_t)word(table[(i << 1) + 1u], table[i << 1]);
}

/* walk_on_random_beat: object_word(speeds[y], speeds[y + 1]) with y = side << 1: high byte first. */
static int16_t a_walk_speed(unsigned i)
{
    const uint8_t *table = A(S4A_WALK_SPEEDS);

    return (int16_t)word(table[i << 1], table[(i << 1) + 1u]);
}

static void a_shards(void)
{
    tg_print("    .shards = {");
    for (unsigned i = 0; i < SHARD_COUNT; i++) {
        const uint8_t *row = A(S4A_SHARDS) + (i << 3);     /* throw_shards: eight bytes a shard */

        tg_print("\n        { 0x%02X, 0x%02X, 0x%02X, %d, %d, 0x%02X },", row[0], row[1], row[2],
                 (int)(int16_t)word(row[3], row[4]), (int)(int16_t)word(row[5], row[6]), row[7]);
    }
    tg_print("\n    },\n");
}

static void a_lantern_places(void)
{
    const uint8_t *places = A(S4A_LANTERN_PLACES);

    tg_print("    .lantern_places = {");
    for (unsigned i = 0; i < A_LANTERNS; i++)   /* row = (uint8_t)(start_arg << 1): x at row, y at row + 1 */
        tg_print("%s{ 0x%02X, 0x%02X },", i % 4 == 0 ? "\n        " : " ", places[2u * i], places[2u * i + 1u]);
    tg_print("\n    },\n");
}

static void a_lanterns(void)
{
    const uint8_t *speeds = A(S4A_LANTERN_SPEEDS);

    tg_print("    .lanterns = {");
    for (unsigned i = 0; i < A_LANTERNS; i++) { /* row = (uint8_t)(start_arg << 3): eight bytes a number */
        const uint8_t *row = speeds + 8u * i;

        tg_print("\n        { %d, %d, 0x%02X, 0x%02X, 0x%04X },", (int)(int16_t)word(row[1], row[0]),
                 (int)(int16_t)word(row[3], row[2]), row[4], row[5], (unsigned)row[6] << 8);   /* the limit on the Y speed, whole 8.8 */
    }
    tg_print("\n    },\n");
}

static void a_shard_speeds(void)
{
    const uint8_t *speeds = A(S4A_SHARD_SPEEDS);

    tg_print("    .shard_speeds = {");
    for (unsigned i = 0; i < A_SHARD_FRAMES; i++) {     /* row = (uint8_t)(start_arg << 2) */
        const uint8_t *row = speeds + 4u * i;

        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", (int)(int16_t)word(row[1], row[0]),
                 (int)(int16_t)word(row[3], row[2]));
    }
    tg_print("\n    },\n");
}

static void a_pick_speeds(void)
{
    const uint8_t *table = A(S4A_PICK_SPEEDS);

    tg_print("    .pick_speeds = {");
    for (unsigned i = 0; i < 16u; i++) {        /* row = (uint8_t)(BAT_SPEED_ROW << 2); the row is the distance sum's nibble */
        const uint8_t *row = table + (uint8_t)(i << 2);

        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", (int)(int16_t)word(row[1], row[0]),
                 (int)(int16_t)word(row[3], row[2]));
    }
    tg_print("\n    },\n");
}

static void a_six_pieces(void)
{
    const uint8_t *table = A(S4A_SIX_PIECES);

    tg_print("    .six_pieces = {");
    for (unsigned i = 0; i < 6u; i++)           /* spawn_six_pieces: four bytes a piece; the speeds' fractions are zero */
        tg_print("\n        { 0x%02X, 0x%02X, %d, %d },", table[i << 2], table[(i << 2) + 1u],
                 (int)(int16_t)word(table[(i << 2) + 2u], 0), (int)(int16_t)word(table[(i << 2) + 3u], 0));
    tg_print("\n    },\n");
}

static void a_bursts(void)
{
    const uint8_t *table = A(S4A_SIX_BURST);

    tg_print("    .bursts = {");
    for (unsigned i = 0; i < 6u; i++) {         /* kind $22 state 6: eight bytes a piece */
        const uint8_t *row = table + (i << 3);

        tg_print("\n        { 0x%02X, 0x%02X, %d, %d },", row[0], row[1], (int)(int16_t)word(row[2], row[3]),
                 (int)(int16_t)word(row[4], row[5]));
    }
    tg_print("\n    },\n");
}

static void a_emit(void)
{
    a_checks();
    a_lists();
    tg_print("\nconst Stage4AData stage4_a_data = {\n");
    tg_u16_array("shatter_levels", 8, a_shatter);
    tg_u16_array("drop_levels", 8, a_drop);
    a_shards();
    list_refs("fall_lists", "fall_list", A_FALL_LISTS);
    a_lantern_places();
    a_lanterns();
    tg_u8_array("shard_frames", A_SHARD_FRAMES, a_shard_frame);
    a_shard_speeds();
    list_refs("arg_lists", "arg_list", A_ARG_LISTS);
    tg_i16_array("orbit_kicks", 2, a_orbit_kick);
    tg_i16_array("link_drops", 7, a_link_drop);          /* LINK_NUMBER: the loop of kind $47's link 0 to 6 writes it; others are zero */
    tg_u8_array("link_delays", 7, a_link_delay);
    tg_print("    .bob_list = bob_list,\n    .wait_player_list = wait_player_list,\n    .fade_list = fade_list,\n");
    a_six_pieces();
    tg_print("    .facing_lists = {");
    for (unsigned i = 0; i < 5u; i++)
        if (a_in(a_facing_numbers, 4, i))
            tg_print("\n        [%u] = facing_list_%u,", i, i);
    tg_print("\n    },\n");
    tg_i16_array("charge_x", 2, a_charge_x);
    tg_i16_array("charge_y", A_CHARGE_ROWS, a_charge_y);
    a_pick_speeds();
    tg_u8_array("state_by_distance", 16, a_state_by_distance);
    tg_i16_array("pulls", 2, a_pull);
    tg_i16_array("walk_speeds", 2, a_walk_speed);
    tg_u8_array("walk_timers", 8, a_walk_timer);
    list_refs("always_lists", "always_list", 4);
    tg_i16_array("walk_x", 2, a_walk_x);
    tg_u8_array("fire_timers", 4, a_fire_timer);
    tg_i16_array("hop_speeds", 2, a_hop_speed);
    a_bursts();
    tg_print("};\n");
}

TG_UNIT(tg_stage4_a, "stage4_a_data", "data/stage4_a_data.h", load, a_emit, false);

/* ======================================================================================================================== */
/* Unit stage4_s2_data: kinds $25 to $2C, $30, $31, $33 (src/object/stage4_s2_b.c to _e.c) */
/* ======================================================================================================================== */

static uint16_t s2_shot_level(unsigned i) { return stage4_shot_level_speed((uint8_t)i); }
static uint16_t s2_shot_hop(unsigned i) { return stage4_shot_hop_speed((uint8_t)(i << 1)); }
/* the whole speeds: the old readers' high byte over a zero fraction (the users' slots are emptied and their speeds' low bytes never written, see stage4_s2_c.c) */
static int16_t s2_leap_vx(unsigned i) { return (int16_t)(stage4_leap_speed((uint8_t)i) << 8); }
static uint16_t s2_boss_place(unsigned i) { return stage4_boss_place((uint8_t)(i << 1)); }
static uint8_t s2_spark_time(unsigned i) { return stage4_spark_time((uint8_t)i); }
static int16_t s2_spark_vx(unsigned i) { return (int16_t)(stage4_spark_speed((uint8_t)i) << 8); }
static uint16_t s2_water_level(unsigned i) { return stage4_water_level((uint8_t)(i << 1)); }
static uint8_t s2_tail_bob(unsigned i) { return stage4_tail_bob((uint8_t)i); }
static uint16_t s2_tail_speed(unsigned i) { return stage4_tail_speed((uint8_t)(i << 1)); }
static uint16_t s2_burning_level(unsigned i) { return stage4_burning_level((uint8_t)(i << 1)); }
static uint8_t s2_burning_time(unsigned i) { return stage4_burning_time((uint8_t)i); }
static uint8_t s2_spawn_wait(unsigned i) { return stage4_spawn_wait((uint8_t)i); }
static uint16_t s2_enter_place(unsigned i) { return stage4_enter_place((uint8_t)(i << 1)); }
static uint16_t s2_walk_speed(unsigned i) { return stage4_walk_speed((uint8_t)(i << 1)); }
static uint8_t s2_chain_power(unsigned i) { return stage4_chain_power((uint8_t)i); }
static uint8_t s2_rider_place(unsigned i) { return stage4_rider_place((uint8_t)i); }
static uint16_t s2_bounce(unsigned i) { return stage4_bounce_speed((uint8_t)(i << 1)); }
static uint8_t s2_thrower_faces(unsigned i) { return stage4_thrower_faces((uint8_t)i); }
static uint16_t s2_thrower_walk(unsigned i) { return stage4_thrower_walk_speed((uint8_t)(i << 1)); }
static uint8_t s2_thrower_wait(unsigned i) { return stage4_thrower_wait((uint8_t)i); }
static uint8_t s2_thrower_move(unsigned i) { return stage4_thrower_move((uint8_t)i); }
static uint16_t s2_thrower_dash(unsigned i) { return stage4_thrower_dash_speed((uint8_t)(i << 1)); }
static uint16_t s2_thrower_bounce(unsigned i) { return stage4_thrower_bounce((uint8_t)(i << 1)); }
static uint8_t s2_thrower_spark_time(unsigned i) { return stage4_thrower_spark_time((uint8_t)i); }

/* Each table's entry count: the table's own extent on the disc (the next table or code starts where it ends; the dumps of the
   overlay at the readers' addresses), and the reference's declaration (object/stage04_objects_*.c). */
#define S2_BOSS_PLACES 2u               /* X words by the section's entry from 1: $C0D7 to $C0DB, BossSetUp07DD's code is the next ($C0A7), CircleBodyTwoBelow07DD at $C0DB */
#define S2_WATER_LEVELS 32u             /* $C21F to $C25F, the next table at $C25F; the row is ((distance >> 2) & $F0) + ((wait & 7) << 1) of a byte distance: at most $3E, a word each */
#define S2_SPAWN_WAITS 8u               /* four waits per argument, arguments 0 and 1: $C445 to $C44D (FindEmptyOf30to34_07DD is $C44D) */
#define S2_ENTER_PLACES 4u              /* X words by number and facing, numbers 0 and 1: $C4C6 to $C4CE */
#define S2_WALKERS 2u                   /* the walkers' lists $C544 holds two words ($C548 and $C54D, where the first list begins) */
#define S2_EMIT_WAITS 2u                /* wait words by number: $C5E7 to $C5EB (JSR $C604 begins there) */
#define S2_RIDER_PLACES 4u              /* X by argument: $C7A9 to $C7AD (JSR begins there) */
#define S2_BOUNCES 4u                   /* VY words by bounce, $C7E3 to $C7EB (code begins there): -3, -2, -1 and 0 (the caller stops at the third bounce) */
#define S2_THROWER_NUMBERS 3u           /* the thrower's numbers: eight waits and sixteen substates each ($BC16 to $BC2E, $BCA5 to $BCD5) */
#define S2_THROWS 23u                   /* VX high and VY high by frame from 1: $BFCC to $BFFA (code begins there), 46 bytes of pairs */

/* Whole numbers the stream's arguments give the thrower's, the walkers' and the emitters' tables. */
static unsigned s2_walker_row(unsigned arg) { return arg * 4u + 3u; }       /* the last of four waits per argument */
static unsigned s2_walker_place(unsigned arg) { return arg * 2u + 1u; }     /* number and facing */
static unsigned s2_emit_number(unsigned arg) { return arg & 3u; }

/* The tables are cut to their own entries, so the stream's arguments must stay inside them (the stream itself is the only source
   of a start argument: the kinds a kind starts take its argument, stage4_kind_28 and stage4_kind_30). */
static void s2_checks(void)
{
    stream_args_under(0x28u, S2_WALKERS, arg_whole, "walker list");
    stream_args_under(0x28u, S2_SPAWN_WAITS, s2_walker_row, "spawn wait");
    stream_args_under(0x28u, S2_ENTER_PLACES, s2_walker_place, "entering place");
    stream_args_under(0x29u, S2_WALKERS, arg_whole, "walker list");
    stream_args_under(0x30u, S2_EMIT_WAITS, s2_emit_number, "emit wait");
    stream_args_under(0x25u, S2_THROWER_NUMBERS, arg_whole, "thrower number");
}

static void s2_lists(void)
{
    char name[48];

    tg_frame_list("shot_list", stage4_shot_list());
    tg_frame_list("circle_list", stage4_circle_list());
    tg_frame_list("water_list", stage4_water_list());
    tg_frame_list("tail_list", stage4_tail_list());
    tg_frame_list("burning_list", stage4_burning_list());
    for (unsigned i = 0; i < S2_WALKERS; i++) {
        snprintf(name, sizeof name, "walk_list_%u", i);
        tg_frame_list(name, stage4_walk_list((uint8_t)(i << 1)));
    }
    tg_frame_list("spark_list", stage4_spark_list());
    tg_frame_list("step_list", stage4_step_list());
    tg_frame_list("raise_list", stage4_raise_list());
    tg_frame_list("homing_list", stage4_homing_list());
    tg_frame_list("thrower_walk_list", stage4_thrower_walk_list());
    for (unsigned i = 0; i < 3u; i++) {
        snprintf(name, sizeof name, "thrower_list_%u", i);
        tg_frame_list(name, stage4_thrower_list(i));
    }
    tg_frame_list("thrower_dash_list", stage4_thrower_dash_list());
    tg_frame_list("thrower_burning_list", stage4_thrower_burning_list());
}

/* Two whole speeds from the two speed bytes (the high bytes) of a row of the old (row, k) readers. */
static void speed_array(const char *field, unsigned count, uint8_t (*at)(uint8_t row, unsigned k), unsigned stride)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", (int)(int16_t)(at((uint8_t)(i * stride), 0) << 8), (int)(int16_t)(at((uint8_t)(i * stride), 1) << 8));
    tg_print("\n    },\n");
}

static void s2_emit(void)
{
    tg_print("\n");
    s2_checks();
    s2_lists();
    {
        tg_print("\nconst Stage4S2Data stage4_s2_data = {\n");
        tg_u16_array("shot_level_speeds", 2, s2_shot_level);        /* number 0 or 1: the branch of launch_by_kind_of_shot that is not number 2 */
        tg_u16_array("shot_hop_speeds", 8, s2_shot_hop);            /* (distance >> 5) of a byte, doubled */
        speed_array("shot_starts", 3, stage4_shot_start, 2);        /* SHOT_NUMBER 0 to 2 (the thrower's substate less 1, substates 1 to 3) */
        tg_print("    .shot_list = shot_list,\n");
        tg_print("    .steers = {");
        for (unsigned i = 0; i < 2u; i++) {                         /* SHOT_STEER_ROW is 0 or 1 (set to 1 when launched facing left) */
            uint8_t row = (uint8_t)(i << 2);

            tg_print("\n        { 0x%04X, 0x%04X },", word(stage4_steer(row, 1), stage4_steer(row, 0)),
                     word(stage4_steer(row, 3), stage4_steer(row, 2)));
        }
        tg_print("\n    },\n");
        tg_i16_array("leap_vxs", 2, s2_leap_vx);               /* the thrower's facing_left (0 or 1) */
        tg_u16_array("boss_places", S2_BOSS_PLACES, s2_boss_place);   /* the section's entry less 1 */
        tg_print("    .circle_list = circle_list,\n");
        tg_u8_array("spark_times", 16, s2_spark_time);              /* the loop counts sixteen */
        tg_i16_array("spark_vxs", 16, s2_spark_vx);
        tg_print("    .water_list = water_list,\n");
        tg_u16_array("water_levels", S2_WATER_LEVELS, s2_water_level);   /* ((distance >> 2) & $F0) + ((wait & 7) << 1) of a byte distance: at most $3E, doubled */
        tg_u8_array("tail_bobs", 2, s2_tail_bob);
        tg_u16_array("tail_speeds", 2, s2_tail_speed);
        tg_print("    .tail_list = tail_list,\n    .burning_list = burning_list,\n");
        tg_u16_array("burning_levels", 8, s2_burning_level);
        tg_u8_array("burning_times", 8, s2_burning_time);
        speed_array("ember_speeds", 8, stage4_ember_speed, 2);      /* throw_ember_of_row: rows 0 to 7 of the loop */
        tg_u8_array("spawn_waits", S2_SPAWN_WAITS, s2_spawn_wait);      /* (random & 3) + (start_arg << 2) */
        tg_u16_array("enter_places", S2_ENTER_PLACES, s2_enter_place);  /* (start_arg << 2) + (facing << 1), doubled */
        tg_u16_array("walk_speeds", 2, s2_walk_speed);              /* facing_left 0 or 1 (enter_from_random_side sets it from 0 or a random bit) */
        list_refs("walk_lists", "walk_list", S2_WALKERS);
        tg_print("    .spark_list = spark_list,\n");
        tg_print("    .emit_waits = {");
        for (unsigned i = 0; i < S2_EMIT_WAITS; i++) {                 /* row = (start_arg & 3) << 1 */
            uint8_t row = (uint8_t)(i << 1);

            tg_print(" 0x%04X,", word(stage4_emit_wait(row, 1), stage4_emit_wait(row, 0)));
        }
        tg_print(" },\n");
        tg_print("    .step_list = step_list,\n");
        tg_u8_array("chain_powers", 6, s2_chain_power);             /* the loop counts six */
        tg_u8_array("rider_places", S2_RIDER_PLACES, s2_rider_place);   /* the argument's low seven bits */
        tg_u16_array("bounce_speeds", S2_BOUNCES, s2_bounce);           /* RIDER_BOUNCES under 3 where it is read; the fourth word is the table's own last */
        tg_print("    .raise_list = raise_list,\n    .homing_list = homing_list,\n");
        tg_u8_array("thrower_faces", 6, s2_thrower_faces);          /* the thrower's states 0 to 5 */
        tg_u16_array("thrower_walk_speeds", 2, s2_thrower_walk);    /* THROWER_WAY 0 or 1 */
        tg_print("    .thrower_walk_list = thrower_walk_list,\n");
        tg_u8_array("thrower_waits", 8u * S2_THROWER_NUMBERS, s2_thrower_wait);     /* (start_arg << 3) + (moves & 7) */
        tg_u8_array("thrower_moves", 16u * S2_THROWER_NUMBERS, s2_thrower_move);    /* (start_arg << 4) + (moves & 15) */
        list_refs("thrower_lists", "thrower_list", 3);
        tg_print("    .thrower_dash_list = thrower_dash_list,\n");
        tg_u16_array("thrower_dash_speeds", 2, s2_thrower_dash);    /* facing_left 0 or 1 */
        tg_u16_array("thrower_bounces", 7, s2_thrower_bounce);      /* THROWER_BOUNCES 0 to 6 (it stops counting at 6) */
        tg_print("    .thrower_burning_list = thrower_burning_list,\n");
        tg_u8_array("thrower_spark_times", 8, s2_thrower_spark_time);
        speed_array("thrower_spark_speeds", 8, stage4_thrower_spark_speed, 2);
        speed_array("thrower_throws", S2_THROWS, stage4_thrower_throw_speed, 2);  /* by (frame - 1): a pair of bytes each */
        tg_print("};\n");
    }
}

TG_UNIT(tg_stage4_s2, "stage4_s2_data", "data/stage4_s2_data.h", load, s2_emit, false);

/* ======================================================================================================================== */
/* Unit stage4_s3_data: kinds $2D to $2F, $34, $35, $37 (src/object/stage4_s3_chain.c, _ghost.c, _bone.c) */
/* ======================================================================================================================== */

#define S3_BYTES(name, table) \
    static uint8_t name(unsigned i) { return stage4_s3_byte(table, i); }
#define S3_WORDS(name, table) \
    static uint16_t name(unsigned i) { return stage4_s3_word(table, i); }

S3_BYTES(s3_segment_frame, S4S3_SEGMENT_FRAMES)
S3_WORDS(s3_segment_pull, S4S3_SEGMENT_PULLS)
S3_BYTES(s3_emit_kind, S4S3_EMIT_KINDS)
S3_BYTES(s3_ghost_lives, S4S3_GHOST_LIVES)
S3_BYTES(s3_place_x, S4S3_GHOST_PLACE_X)
S3_BYTES(s3_place_y, S4S3_GHOST_PLACE_Y)
S3_WORDS(s3_scroll_shift, S4S3_SCROLL_SHIFTS)
S3_WORDS(s3_ghost_leap, S4S3_GHOST_LEAPS)
S3_WORDS(s3_walk_speed, S4S3_WALK_SPEEDS)
S3_BYTES(s3_attack_choice, S4S3_ATTACK_CHOICES)
S3_WORDS(s3_leap_walk, S4S3_LEAP_WALK_SPEEDS)
S3_WORDS(s3_bounce, S4S3_BOUNCES)
S3_WORDS(s3_leap_slow, S4S3_LEAP_SLOWS)
S3_WORDS(s3_bone_speed, S4S3_BONE_SPEEDS)
S3_BYTES(s3_edge_row, S4S3_EDGE_ROWS)

static void s3_emit(void)
{
    char name[48];

    for (unsigned i = 0; i < 6u; i++) {
        snprintf(name, sizeof name, "list_%u", i);
        tg_frame_list(name, stage4_s3_list((Stage4S3List)i));
    }
    tg_print("\nconst Stage4S3Data stage4_s3_data = {\n");
    list_refs("lists", "list", 6);
    tg_u8_array("segment_frames", 6, s3_segment_frame);     /* SEGMENT_NUMBER 0 to 5: raise_six_segments' loop numbers them */
    tg_u16_array("segment_pulls", 4, s3_segment_pull);      /* the swing count's low two bits */
    tg_u8_array("emit_kinds", 8, s3_emit_kind);             /* EMIT_KIND_MASK 7 */
    tg_u8_array("ghost_lives", 4, s3_ghost_lives);          /* a random number's low two bits */
    tg_u8_array("ghost_place_x", 8, s3_place_x);            /* low three bits */
    tg_u8_array("ghost_place_y", 4, s3_place_y);            /* low two bits */
    tg_u16_array("scroll_shifts", 2, s3_scroll_shift);      /* the speed's bit 7 */
    tg_u16_array("ghost_leaps", 8, s3_ghost_leap);          /* random & $0E: a word at the row, eight of them */
    tg_u16_array("walk_speeds", 2, s3_walk_speed);          /* facing_left, 0 or 1 (set from the side of the player) */
    tg_u8_array("attack_choices", 16, s3_attack_choice);    /* a random number's high nibble */
    tg_u16_array("leap_walk_speeds", 2, s3_leap_walk);
    tg_u16_array("bounces", 2, s3_bounce);                  /* GHOUL_BOUNCES under 2 where it is read */
    tg_u16_array("leap_slows", 2, s3_leap_slow);
    tg_u16_array("bone_speeds", 2, s3_bone_speed);          /* the bone's facing is the ghoul's, 0 or 1 */
    tg_print("    .edge_sides = {");
    for (unsigned i = 0; i < 2u; i++)                       /* the speed word at 2 * side, the X word at 2 * side + 1 */
        tg_print("\n        { 0x%04X, 0x%04X },", stage4_s3_word(S4S3_EDGE_SIDES, 2u * i), stage4_s3_word(S4S3_EDGE_SIDES, 2u * i + 1u));
    tg_print("\n    },\n");
    tg_u8_array("edge_rows", 4, s3_edge_row);               /* a random number's low two bits */
    tg_print("};\n");
}

TG_UNIT(tg_stage4_s3, "stage4_s3_data", "data/stage4_s3_data.h", load, s3_emit, false);

/* ======================================================================================================================== */
/* Unit stage4_s4_data: kinds $32, $38 to $40, $46, $4B (src/object/stage4_s4.c, stage4_s4_chain.c) */
/* ======================================================================================================================== */

/* The breakable's tables (kind $3A) by its start argument: the original's tables hold two entries each, in a row from $D3EA (frames,
   waits, load waits and kinds of a byte each, then sizes and offsets of two bytes each, $D3F2 to $D3F6 and $D3F6 to $D3FA, where the
   state table of words $D477 begins): the stream gives kind $3A only the arguments 0 and 1 (s4_checks). */
#define S4_BREAKS 2u

static void s4_checks(void)
{
    stream_args_under(0x3Au, S4_BREAKS, arg_whole, "breakable");
}

static uint8_t s4_break_frame(unsigned i) { return stage4_break_frame((uint8_t)i); }
static uint8_t s4_break_wait(unsigned i) { return stage4_break_wait((uint8_t)i); }
static uint8_t s4_break_load_wait(unsigned i) { return stage4_break_load_wait((uint8_t)i); }
static uint8_t s4_break_kind(unsigned i) { return stage4_break_become_kind((uint8_t)i); }
static uint8_t s4_torch(unsigned i) { return stage4_torch_script((uint8_t)i); }
static uint8_t s4_chain_slot(unsigned i) { return stage4_chain_slot_value((uint8_t)(0x2Du + i)); }
static uint8_t s4_chain_tile(unsigned i) { return stage4_chain_tile((uint8_t)i); }
/* The terrain kind of each strip tile: the strip is drawn with attribute $73 (object/stage4_s4_chain.c STRIP_HIGH), whose low nibble is the tile's high bits. */
#define STRIP_TILE_HIGH 0x300u
static uint8_t s4_chain_kind(unsigned i) { return (uint8_t)tg_terrain_kind(STAGE, false, STRIP_TILE_HIGH | stage4_chain_tile((uint8_t)i)); }

static void s4_emit(void)
{
    char name[48];

    s4_checks();
    for (unsigned i = 0; i < 5u; i++) {
        snprintf(name, sizeof name, "list_%u", i);
        tg_frame_list(name, stage4_s4_list((Stage4S4List)i));
    }
    tg_print("\nconst Stage4S4Data stage4_s4_data = {\n");
    list_refs("lists", "list", 5);
    tg_print("    .dives = {");
    for (unsigned i = 0; i < 8u; i++) {                     /* row = (random & 7) << 2: a speed word pair, low byte first */
        uint8_t row = (uint8_t)(i << 2);

        tg_print("\n        { %d, %d },", (int)(int16_t)word(stage4_dive_speed(row, 1), stage4_dive_speed(row, 0)),
                 (int)(int16_t)word(stage4_dive_speed(row, 3), stage4_dive_speed(row, 2)));
    }
    tg_print("\n    },\n");
    tg_u8_array("break_frames", S4_BREAKS, s4_break_frame);       /* the start argument, a byte */
    tg_u8_array("break_waits", S4_BREAKS, s4_break_wait);
    tg_u8_array("break_load_waits", S4_BREAKS, s4_break_load_wait);
    tg_u8_array("break_become_kinds", S4_BREAKS, s4_break_kind);
    tg_print("    .break_sizes = {");
    for (unsigned i = 0; i < S4_BREAKS; i++) {              /* row = (uint8_t)(start_arg << 1) */
        uint8_t row = (uint8_t)(i << 1);

        tg_print("%s{ 0x%02X, 0x%02X },", i % 4 == 0 ? "\n        " : " ", stage4_break_size(row, 0), stage4_break_size(row, 1));
    }
    tg_print("\n    },\n    .break_offsets = {");
    for (unsigned i = 0; i < S4_BREAKS; i++) {
        uint8_t row = (uint8_t)(i << 1);

        tg_print("%s{ 0x%02X, 0x%02X },", i % 4 == 0 ? "\n        " : " ", stage4_break_offset(row, 0), stage4_break_offset(row, 1));
    }
    tg_print("\n    },\n");
    tg_u8_array("torch_scripts", 2, s4_torch);              /* (wave_counter >> 2) & 1 */
    tg_u8_array("chain_slot_values", 18, s4_chain_slot);    /* the slots $2D to $3E of SetUpSlotChain's loop */
    tg_u8_array("chain_tiles", 32, s4_chain_tile);          /* two strips of STRIP_WORDS (16) */
    tg_u8_array("chain_kinds", 32, s4_chain_kind);
    tg_print("};\n");
}

TG_UNIT(tg_stage4_s4, "stage4_s4_data", "data/stage4_s4_data.h", load, s4_emit, false);
