/*
 * gen_stage4s.c: the tables of stage 4's secret route's objects (src/data/stage4s_data.h), read in the secret route's context
 * (StageLoad of stage 4, secret: the route object/loop.c objects_stage_bind binds stage4s_objects for) with the extraction readers
 * (read/data/stage4s_tables.c). The route loads the long build of the stage overlay at $8000; these tables are in the objects'
 * overlay at $A000 and on, which that StageLoad leaves loaded.
 */
#include "data/stage4s_tables.h"
#include "tablegen.h"

#define STAGE 4u
#define HELPERS 5u                      /* object/stage4s_boss.c: slots $11 to $15, the boss's helpers */
#define HELPER_FIRST 0x11u
#define ECHO_KIND 0x26u                 /* the boss's echoes (object/stage4s.h): started only as a helper, in slot $12 to $15 */
#define ECHO_FIRST 0x12u                /* object/stage4s.h STAGE4S_ECHO_FIRST: an echo's number is its slot less this, in a byte */
#define BOSS_LIST_COUNT 11u             /* the indices object/stage4s_boss.c passes to step_list: 0 to 10, each by a constant */
#define ERASE_ENTRIES 16u               /* entry 0 to 30, even: a multiple of 4 from the step's place, plus 0 or 2 (stage4s_boss.c erase) */
#define ERASE_WORDS 64u                 /* a row's low nibble plus sixteen a quarter, a quarter 0 to 3 */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, true, character, fill);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
static int16_t shard_vx(unsigned i) { return stage4s_shard_vx(i); }
static uint8_t shard_wait(unsigned i) { return stage4s_shard_wait(i); }
static uint8_t echo_lag(unsigned i) { return stage4s_echo_lag(i); }
static uint8_t echo_lag_shadow(unsigned i) { return stage4s_echo_lag_shadow(i); }
static uint8_t boss_faces_player(unsigned i) { return stage4s_boss_faces_player((uint8_t)i) ? 1u : 0u; }
static uint8_t boss_stunnable(unsigned i) { return stage4s_boss_stunnable((uint8_t)i) ? 1u : 0u; }
static uint8_t boss_helper_kind(unsigned i) { return stage4s_boss_helper_kind(i); }
/* the whole speeds: the old readers' high byte over a zero fraction (the walk keeps the live fraction itself, see stage4s_boss.c) */
static int16_t boss_walk_vx(unsigned i) { return (int16_t)(stage4s_boss_walk_vx_high(i) << 8); }
static uint8_t boss_move_state(unsigned i) { return stage4s_boss_move_state(i); }
static uint8_t boss_move_wait(unsigned i) { return stage4s_boss_move_wait(i); }
static uint8_t boss_move_pick(unsigned i) { return stage4s_boss_move_pick((uint8_t)i); }
static uint8_t boss_bounce_pick(unsigned i) { return stage4s_boss_bounce_pick(i); }
static int16_t boss_return_vx(unsigned i) { return (int16_t)(stage4s_boss_return_vx_high(i) << 8); }
static uint16_t boss_swoop_speed(unsigned i) { return stage4s_boss_swoop_speed(i); }
static int16_t boss_dash_vx(unsigned i) { return stage4s_boss_dash_vx(i); }
static int16_t boss_dash_slow(unsigned i) { return stage4s_boss_dash_slow(i); }
static int16_t boss_struck_vx(unsigned i) { return stage4s_boss_struck_vx(i); }

/* The echoes' numbers the game reaches: an echo (kind $26) is started only as one of the boss's five helpers, in the slot its entry
   of the helper-kind table names it for; its number is its slot less $12, in a byte. Each of the 128 words a byte-index reaches. */
static bool echo_reached(unsigned word_index)
{
    for (unsigned i = 0; i < HELPERS; i++)
        if (stage4s_boss_helper_kind(i) == ECHO_KIND && (((uint8_t)(HELPER_FIRST + i - ECHO_FIRST)) & 0x7Fu) == word_index)
            return true;
    return false;
}

static void lists(void)
{
    char name[48];

    tg_frame_list("faller_list", stage4s_faller_list());
    tg_frame_list("waker_list_0", stage4s_waker_list(false));
    tg_frame_list("waker_list_1", stage4s_waker_list(true));
    tg_frame_list("waker_fall_list", stage4s_waker_fall_list());
    tg_frame_list("thrown_list", stage4s_thrown_list());
    for (unsigned i = 0; i < 128u; i++)
        if (echo_reached(i)) {
            snprintf(name, sizeof name, "echo_list_%u", i);
            tg_frame_list(name, stage4s_echo_list(i));
        }
    for (unsigned i = 0; i < BOSS_LIST_COUNT; i++) {
        snprintf(name, sizeof name, "boss_list_%u", i);
        tg_frame_list(name, stage4s_boss_list(i));
    }
}

static void hitbox_array(const char *field, Stage4sHitbox (*at)(uint8_t i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < 64u; i++) {
        Stage4sHitbox b = at((uint8_t)i);

        tg_print("%s{ %u, %u, %u, %u },", i % 4 == 0 ? "\n        " : " ", b.dx, b.dy, b.half_w, b.half_h);
    }
    tg_print("\n    },\n");
}

static void speed_array(const char *field, unsigned count, Stage4sSpeed (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage4sSpeed s = at(i);

        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", s.vx, s.vy);
    }
    tg_print("\n    },\n");
}

/* The tables the byte index reaches 64 of, four bytes each, at four times the index in a byte. */
static Stage4sHitbox boss_hitbox(uint8_t i) { return stage4s_boss_hitbox(i); }
static Stage4sHitbox follower_hitbox(uint8_t i) { return stage4s_follower_hitbox(i); }
static Stage4sSpeed thrown_speed(unsigned i) { return stage4s_thrown_speed(i); }
static Stage4sSpeed boss_flight(unsigned i) { return stage4s_boss_flight(i); }

static void emit(void)
{
    lists();
    tg_print("\nconst Stage4sData stage4s_data = {\n");
    tg_print("    .faller_list = faller_list,\n    .waker_lists = { waker_list_0, waker_list_1 },\n");
    tg_print("    .waker_fall_list = waker_fall_list,\n");
    tg_i16_array("shard_vxs", 128, shard_vx);
    tg_u8_array("shard_waits", 256, shard_wait);
    tg_u8_array("echo_lags", 256, echo_lag);
    tg_u8_array("echo_lag_shadows", 256, echo_lag_shadow);
    tg_print("    .echo_lists = {");
    for (unsigned i = 0; i < 128u; i++)
        if (echo_reached(i))
            tg_print("\n        [%u] = echo_list_%u,", i, i);
    tg_print("\n    },\n");
    hitbox_array("boss_hitboxes", boss_hitbox);
    hitbox_array("follower_hitboxes", follower_hitbox);
    tg_print("    .bobbers = {");
    for (unsigned i = 0; i < 128u; i++)
        tg_print("%s{ %d, 0x%02X },", i % 8 == 0 ? "\n        " : " ", (int)(int16_t)(stage4s_bobber_vx_high(i) << 8), stage4s_bobber_wait(i));
    tg_print("\n    },\n");
    speed_array("thrown_speeds", 64, thrown_speed);
    tg_print("    .thrown_list = thrown_list,\n");

    tg_print("    .boss_lists = {");
    for (unsigned i = 0; i < BOSS_LIST_COUNT; i++)
        tg_print("\n        [%u] = boss_list_%u,", i, i);
    tg_print("\n    },\n");
    tg_u8_array("boss_faces_player", 256, boss_faces_player);
    tg_u8_array("boss_stunnable", 256, boss_stunnable);
    tg_u8_array("boss_helper_kinds", HELPERS, boss_helper_kind);
    tg_i16_array("boss_walk_vxs", 256, boss_walk_vx);
    tg_u8_array("boss_move_states", 256, boss_move_state);
    tg_u8_array("boss_move_waits", 4, boss_move_wait);
    tg_u8_array("boss_move_picks", 256, boss_move_pick);
    speed_array("boss_flights", 8, boss_flight);
    tg_u8_array("boss_bounce_picks", 16, boss_bounce_pick);
    tg_i16_array("boss_return_vxs", 2, boss_return_vx);
    tg_u16_array("boss_swoop_speeds", 4, boss_swoop_speed);
    tg_i16_array("boss_dash_vxs", 2, boss_dash_vx);
    tg_i16_array("boss_dash_slows", 2, boss_dash_slow);
    tg_i16_array("boss_struck_vxs", 2, boss_struck_vx);
    tg_print("    .boss_erase = {");
    for (unsigned table = 0; table < 2u; table++) {
        tg_print("\n        {");
        for (unsigned e = 0; e < ERASE_ENTRIES; e++) {
            tg_print("\n            {");
            for (unsigned w = 0; w < ERASE_WORDS; w++) {
                bool present;
                TileWord t = stage4s_boss_erase_word(table, 2u * e, w, &present);

                tg_print("%s{ { %u, %u }, %u },", w % 4 == 0 ? "\n                " : " ", t.tile, t.word, present ? 1u : 0u);
            }
            tg_print("\n            },");
        }
        tg_print("\n        },");
    }
    tg_print("\n    },\n};\n");
}

TG_UNIT(tg_stage4s, "stage4s_data", "data/stage4s_data.h", load, emit, false);
