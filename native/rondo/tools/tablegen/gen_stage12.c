/*
 * gen_stage12.c: zStage 12's objects' tables (src/data/stage12_data.h: the two units stage12_data and stage12_more_data), read in
 * stage 12's context (StageLoad of stage 12, not the secret route, the route object/loop.c objects_stage_bind binds stage12_objects
 * for) with the extraction readers (read/data/stage12_tables.c and stage12_more_tables.c). All of them lie in the objects' overlay
 * ($A000 to $DFFF, banks 8 and 9, sector 12D9): none lies in the stage overlay at $8000, whose long build stage 12 has, and none in a
 * scene loaded later (the one later scene a stage loads, the boss's scene $5E, is asked for only at the end of stage 12's rush,
 * object/stage12_more.c rush_end, once the stage's objects are done with these tables).
 *
 * The old readers give a pointer or index in a byte; each table's domain is the arithmetic the callers do on it, which is here: a byte
 * index as the original's byte arithmetic gave it (a byte, a word table by twice the index in a byte, four bytes a row in a byte), or the
 * values the code bounds it to (a mask, a held row, a constant, a loop). Each count says which in a comment.
 */
#include "data/stage12_more_tables.h"
#include "data/stage12_tables.h"
#include "tablegen.h"

#define STAGE 12u

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

/* ---- printing ---- */

static void item(unsigned i, unsigned per_line)
{
    tg_print(i % per_line == 0 ? "\n        " : " ");
}

/* A table of `count` bytes, words or pairs, entry `i` being `expr`. */
#define U8S(field, count, expr) \
    do { \
        tg_print("    .%s = {", field); \
        for (unsigned i = 0; i < (count); i++) { \
            item(i, 16); \
            tg_print("0x%02X,", (unsigned)(expr)); \
        } \
        tg_print("\n    },\n"); \
    } while (0)

#define U16S(field, count, expr) \
    do { \
        tg_print("    .%s = {", field); \
        for (unsigned i = 0; i < (count); i++) { \
            item(i, 8); \
            tg_print("0x%04X,", (unsigned)(expr)); \
        } \
        tg_print("\n    },\n"); \
    } while (0)

#define I16S(field, count, expr) \
    do { \
        tg_print("    .%s = {", field); \
        for (unsigned i = 0; i < (count); i++) { \
            item(i, 8); \
            tg_print("%d,", (int)(int16_t)(expr)); \
        } \
        tg_print("\n    },\n"); \
    } while (0)

/* Pairs of whole speeds from the original's high bytes (each speed's low byte is 0 where the objects' code uses it: it writes the high
   byte into an emptied slot): `a` and `b` are the two high-byte expressions of entry `i`. */
#define SPEEDS(field, count, a, b) \
    do { \
        tg_print("    .%s = {", field); \
        for (unsigned i = 0; i < (count); i++) { \
            item(i, 4); \
            tg_print("{ %d, %d },", (int)(int16_t)((unsigned)(a) << 8), (int)(int16_t)((unsigned)(b) << 8)); \
        } \
        tg_print("\n    },\n"); \
    } while (0)

/* Whole speeds from a byte table's high bytes: entry `i` is `expr` << 8. */
#define I16S_HIGH(field, count, expr) I16S(field, count, (unsigned)(expr) << 8)

/* Pairs of bytes: `a` and `b` are the two expressions of entry `i`. */
#define PAIRS(field, count, a, b) \
    do { \
        tg_print("    .%s = {", field); \
        for (unsigned i = 0; i < (count); i++) { \
            item(i, 8); \
            tg_print("{ 0x%02X, 0x%02X },", (unsigned)(a), (unsigned)(b)); \
        } \
        tg_print("\n    },\n"); \
    } while (0)

/* ---- stage12_data: stage12_tables.c's tables ---- */

#define SPEW_DIRECTIONS 8u              /* the direction is masked to 7 (object/stage12_kinds.c) */
#define SPLASH_PICKS 4u                 /* the pick is a random byte masked to 3 */
#define PIECES 16u                      /* the drip's numbers, a random byte masked to $0F (object/stage12_boss.c); the burst's are 0 to 7.
                                           Numbers 8 to 15 read the 32 bytes after the eight speeds, as the original does */
#define BOX_ROWS 6u                     /* the leader's frame is $43 to $48 (BOX_FIRST_FRAME, BOX_END_FRAME) */
#define FACINGS 2u                      /* a facing, or a way: 0 or 1 */
#define START_ANGLES 8u                 /* facing * 4 + the start argument (0 to 3) */
#define SHIELD_ROWS 3u                  /* the leader's frame is $74 to $76 (SHIELD_FIRST_FRAME, SHIELD_END_FRAME) */

static void emit_stage12(void)
{
    tg_frame_list("sink_list", stage12_sink_list());
    tg_frame_list("cross_list", stage12_cross_list());
    tg_frame_list("pop_list", stage12_pop_list());
    tg_frame_list("slowing_list", stage12_slowing_list());
    tg_frame_list("hover_list", stage12_hover_list());
    tg_frame_list("burst_list", stage12_burst_list());
    tg_frame_list("bit_list", stage12_bit_list());

    tg_print("\nconst Stage12Data stage12_data = {\n");
    SPEEDS("spew_steps", SPEW_DIRECTIONS, stage12_spew_step_x(i), stage12_spew_step_y(i));
    I16S("splash_vx", SPLASH_PICKS, stage12_splash_vx(i));
    I16S("splash_vy", SPLASH_PICKS, stage12_splash_vy(i));
    tg_print("    .sink_list = sink_list,\n");
    tg_print("    .piece_speeds = {");
    for (unsigned i = 0; i < PIECES; i++) {
        item(i, 4);
        tg_print("{ %d, %d },", (int)stage12_piece_vx(i), (int)stage12_piece_vy(i));
    }
    tg_print("\n    },\n");
    tg_print("    .boxes = {");
    for (unsigned i = 0; i < BOX_ROWS; i++) {
        item(i, 4);
        tg_print("{ %u, %u, %u, %u },", stage12_box_dx(i), stage12_box_dy(i), stage12_box_half_w(i), stage12_box_half_h(i));
    }
    tg_print("\n    },\n");
    tg_print("    .cross_list = cross_list,\n");
    tg_print("    .pop_list = pop_list,\n");
    tg_print("    .slowing_list = slowing_list,\n");
    tg_print("    .hover_list = hover_list,\n");
    tg_print("    .burst_list = burst_list,\n");
    tg_print("    .bit_list = bit_list,\n");
    U8S("scatter_steps", FACINGS, stage12_scatter_step(i));         /* by facing, a byte */
    U8S("scatter_headings", FACINGS, stage12_scatter_heading(i));
    I16S_HIGH("start_steps", FACINGS, stage12_start_step(i));
    U8S("start_angles", START_ANGLES, stage12_start_angle(i));           /* by facing * 4 + the start argument, in a byte */
    I16S_HIGH("above_steps", FACINGS, stage12_above_step(i));
    PAIRS("shield_offsets", SHIELD_ROWS, stage12_shield_dx(i), stage12_shield_dy(i));
    tg_print("};\n");
}

TG_UNIT(tg_stage12, "stage12_data", "data/stage12_data.h", load, emit_stage12, false);

/* ---- stage12_more_data: stage12_more_tables.c's tables ---- */

#define TOSS_ENTRIES 8u                 /* THROWN_ENTRIES (object/stage12_more.c) */
#define RUSH_BOSSES 5u                  /* g.boss_beaten at the start of a boss is 0 to RUSH_LAST_BOSS (4): it counts on only in state 3,
                                           and the fifth boss goes to state 5, which ends the kind */
#define FLICKER_MASKS 8u                /* the timer starts at LOAD_TIMER ($70) and counts down: its high nibble is 0 to 7 */
#define RUSH_ADPCM 6u                   /* the six values the reference lists (StartSlot16KindByField92_12DAAdpcm) */
#define STREAMER_X 32u                  /* eight streamers, four entries each */
#define STREAMER_Y 30u                  /* the X table two bytes on: number*4+facing is 0 to 29 */
#define CARRIER_ARGS 3u                 /* the carrier's start argument */
#define SPINNER_ARGS 16u                /* the spinner's start argument */
#define BOSS_POINTS 4u                  /* ORBIT_POINTS */
#define BOSS_RATES 8u                   /* ORBIT_RATES */
#define CYCLE_PLACES 8u                 /* each cycle is read by its count's low three bits */
#define THROW_ENTRIES 8u                /* THROW_ENTRIES (object/stage12_boss.c) */
#define DEBRIS 12u                      /* the death's twelve pieces: slots $20 to $2B */
#define LEAD_PATTERNS 13u               /* DISSOLVE_PATTERNS (object/stage12_lead.c) */
#define LEAD_SCRIPT_COUNTS 4u           /* DEATH_SCRIPTS */
#define STREAMERS 8u                    /* STREAMERS (object/stage12_lead.c) */
#define WALKER1_WALK_FIRST_STATE 2u     /* the walking list is state 2's or state 3's */
#define SPINNER_LISTS 4u                /* (angle & $70) >> 5 */
#define LEVEL_YS 8u                     /* the count's low three bits */
#define DRIP_PLACES 16u                 /* W2_DRIP_PLACES_MASK */
#define WALKER2_PATTERNS 18u            /* W2_LAST_PATTERNS_END ($12) */
#define PATTERN_WORDS 64u               /* STAGE12_PATTERN_WORDS (object/stage12_more.h) */

static void tile_words(const char *field, unsigned patterns, TileWord (*word)(unsigned pattern, unsigned word))
{
    tg_print("    .%s = {", field);
    for (unsigned p = 0; p < patterns; p++) {
        tg_print("\n        {");
        for (unsigned w = 0; w < PATTERN_WORDS; w++) {
            TileWord t = word(p, w);

            tg_print("%s{ %u, %u },", w % 8 == 0 ? "\n            " : " ", t.tile, t.word);
        }
        tg_print("\n        },");
    }
    tg_print("\n    },\n");
}

static void emit_more_lists(void)
{
    tg_frame_list("arena_hold_list", stage12_arena_hold_list());
    tg_frame_list("arena_shoot_list", stage12_arena_shoot_list());
    tg_frame_list("boss_flash_list", stage12_boss_flash_list());
    tg_frame_list("boss_spawn_list", stage12_boss_spawn_list());
    tg_frame_list("boss_box_list", stage12_boss_box_list());
    tg_frame_list("boss_move_list", stage12_boss_move_list());
    tg_frame_list("boss_end_list", stage12_boss_end_list());
    tg_frame_list("debris_list", stage12_debris_list());
    tg_frame_list("lead_walk_list", stage12_lead_walk_list());
    tg_frame_list("lead_spit_list", stage12_lead_spit_list());
    tg_frame_list("lead_bob_list", stage12_lead_bob_list());
    tg_frame_list("lead_charge_list", stage12_lead_charge_list());
    tg_frame_list("lead_fall_list", stage12_lead_fall_list());
    tg_frame_list("spit_list", stage12_spit_list());
    tg_frame_list("spit_fly_list", stage12_spit_fly_list());
    tg_frame_list("walker1_arms_list", stage12_walker1_arms_list());
    for (unsigned i = 0; i < 2u; i++) {
        char name[48];

        snprintf(name, sizeof name, "walker1_walk_list_%u", i);
        tg_frame_list(name, stage12_walker1_walk_list(WALKER1_WALK_FIRST_STATE + i));
    }
    tg_frame_list("walker1_roar_list", stage12_walker1_roar_list());
    tg_frame_list("walker1_small_list", stage12_walker1_small_list());
    tg_frame_list("walker1_big_list", stage12_walker1_big_list());
    tg_frame_list("walker1_shoot_list", stage12_walker1_shoot_list());
    for (unsigned i = 0; i < SPINNER_LISTS; i++) {
        char name[48];

        snprintf(name, sizeof name, "spinner_list_%u", i);
        tg_frame_list(name, stage12_spinner_list(i));
    }
    tg_frame_list("walker2_walk_list", stage12_walker2_walk_list());
    tg_frame_list("walker2_chase_list", stage12_walker2_chase_list());
    tg_frame_list("walker2_strike_list", stage12_walker2_strike_list());
    tg_frame_list("walker2_leap_list", stage12_walker2_leap_list());
    tg_frame_list("walker2_crash_list", stage12_walker2_crash_list());
    tg_frame_list("walker2_quake_list", stage12_walker2_quake_list());
    tg_frame_list("walker2_shoot_list", stage12_walker2_shoot_list());
    tg_frame_list("walker2_fall_list", stage12_walker2_fall_list());
}

#define LIST_REF(name) tg_print("    ." #name " = " #name ",\n")

static void emit_more(void)
{
    emit_more_lists();
    tg_print("\nconst Stage12MoreData stage12_more_data = {\n");
    /* kind $23 */
    LIST_REF(arena_hold_list);
    LIST_REF(arena_shoot_list);
    /* kind $25 */
    U8S("toss_counts", TOSS_ENTRIES, stage12_toss_count(i));
    SPEEDS("toss_speeds", TOSS_ENTRIES, stage12_toss_vx(i), stage12_toss_vy(i));
    /* kind $27 */
    U8S("rush_adpcm", RUSH_ADPCM, stage12_rush_adpcm(i));
    U8S("rush_kinds", RUSH_BOSSES, stage12_rush_kind(i));
    U8S("rush_scripts", RUSH_BOSSES, stage12_rush_script(i));
    /* kind $28 */
    LIST_REF(boss_flash_list);
    LIST_REF(boss_spawn_list);
    LIST_REF(boss_box_list);
    LIST_REF(boss_move_list);
    LIST_REF(boss_end_list);
    U8S("boss_flicker_masks", FLICKER_MASKS, stage12_boss_flicker_mask(i));
    PAIRS("boss_points", BOSS_POINTS, stage12_boss_point_x(i), stage12_boss_point_y(i));
    U8S("boss_rates", BOSS_RATES, stage12_boss_rate(i));
    U8S("boss_cycle", CYCLE_PLACES, stage12_boss_cycle(i));
    U8S("boss_throw_counts", THROW_ENTRIES, stage12_boss_throw_count(i));
    SPEEDS("boss_throw_speeds", THROW_ENTRIES, stage12_boss_throw_vx(i), stage12_boss_throw_vy(i));
    /* kind $2A */
    U8S("debris_waits", DEBRIS, stage12_debris_wait(i));
    SPEEDS("debris_first_steps", DEBRIS, stage12_debris_step_x(i), stage12_debris_step_y(i));
    I16S("debris_vy", DEBRIS, stage12_debris_vy(i));
    I16S("debris_steps", DEBRIS, stage12_debris_step(i));
    U8S("debris_lifts", DEBRIS, stage12_debris_lift(i));
    LIST_REF(debris_list);
    /* kind $2C */
    LIST_REF(lead_walk_list);
    I16S("lead_walk_speeds", FACINGS, stage12_lead_walk_speed(i));  /* by its way doubled in a byte */
    U8S("lead_facing_angles", FACINGS, stage12_lead_facing_angle(i));
    U8S("lead_cycle", CYCLE_PLACES, stage12_lead_cycle(i));
    LIST_REF(lead_spit_list);
    LIST_REF(lead_bob_list);
    I16S("lead_launch", FACINGS, (unsigned)stage12_lead_launch(i) << 8 | stage12_lead_launch(i));   /* a word a facing, its first byte read, both halves */
    LIST_REF(lead_charge_list);
    I16S("lead_charge_speeds", FACINGS, stage12_lead_charge_speed(i));
    LIST_REF(lead_fall_list);
    U8S("lead_script_counts", LEAD_SCRIPT_COUNTS, stage12_lead_script_count(i));
    tile_words("lead_patterns", LEAD_PATTERNS, stage12_lead_pattern_word);
    /* kind $2D */
    U8S("streamer_frames", STREAMERS, stage12_streamer_frame(i));
    U8S("streamer_lags", STREAMERS, stage12_streamer_lag(i));
    tg_print("    .streamer_offsets_x = {\n");
    for (unsigned table = 0; table < 2u; table++) {
        tg_print("    [%u] = {", table);
        for (unsigned i = 0; i < STREAMER_X; i++) {
            item(i, 16);
            tg_print("0x%02X,", stage12_streamer_offset_x(table, i));
        }
        tg_print("\n    },\n");
    }
    tg_print("    },\n");
    tg_print("    .streamer_offsets_y = {\n");
    for (unsigned table = 0; table < 2u; table++) {
        tg_print("    [%u] = {", table);
        for (unsigned i = 0; i < STREAMER_Y; i++) {
            item(i, 16);
            tg_print("0x%02X,", stage12_streamer_offset_y(table, i));
        }
        tg_print("\n    },\n");
    }
    tg_print("    },\n");
    /* kind $2F */
    LIST_REF(spit_list);
    I16S_HIGH("spit_steps", FACINGS, stage12_spit_step(i));
    I16S("spit_speeds", FACINGS, stage12_spit_speed(i));
    LIST_REF(spit_fly_list);
    /* kind $31 */
    LIST_REF(walker1_arms_list);
    tg_print("    .walker1_walk_lists = { walker1_walk_list_0, walker1_walk_list_1, },\n");
    I16S("walker1_walk_speeds", FACINGS, stage12_walker1_walk_speed(i));
    U8S("walker1_cycle", CYCLE_PLACES, stage12_walker1_cycle(i));
    LIST_REF(walker1_roar_list);
    LIST_REF(walker1_small_list);
    LIST_REF(walker1_big_list);
    LIST_REF(walker1_shoot_list);
    /* kind $34 */
    tg_print("    .carrier_places = {");
    for (unsigned i = 0; i < CARRIER_ARGS; i++) {
        item(i, 4);
        tg_print("{ 0x%04X, 0x%04X },", stage12_carrier_x(i), stage12_carrier_y(i));
    }
    tg_print("\n    },\n");
    I16S("carrier_speeds", CARRIER_ARGS, stage12_carrier_vx(i));
    /* kind $35 */
    U8S("spinner_angles", SPINNER_ARGS, stage12_spinner_angle(i));
    U8S("spinner_waits", SPINNER_ARGS, stage12_spinner_wait(i));
    U16S("spinner_speeds", SPINNER_ARGS, stage12_spinner_speed(i));
    U8S("spinner_turns", FACINGS, stage12_spinner_turn(i));
    tg_print("    .spinner_lists = { spinner_list_0, spinner_list_1, spinner_list_2, spinner_list_3, },\n");
    /* kind $37 */
    LIST_REF(walker2_walk_list);
    I16S("walker2_walk_speeds", FACINGS, stage12_walker2_walk_speed(i));
    U8S("walker2_cycle", CYCLE_PLACES, stage12_walker2_cycle(i));
    LIST_REF(walker2_chase_list);
    LIST_REF(walker2_strike_list);
    LIST_REF(walker2_leap_list);
    LIST_REF(walker2_crash_list);
    LIST_REF(walker2_quake_list);
    LIST_REF(walker2_shoot_list);
    LIST_REF(walker2_fall_list);
    U16S("walker2_level_ys", LEVEL_YS, stage12_walker2_level_y(i));
    U8S("walker2_drip_places", DRIP_PLACES, stage12_walker2_drip_place(i));
    tile_words("walker2_patterns", WALKER2_PATTERNS, stage12_walker2_pattern_word);
    tg_print("};\n");
}

TG_UNIT(tg_stage12_more, "stage12_more_data", "data/stage12_data.h", load, emit_more, false);
