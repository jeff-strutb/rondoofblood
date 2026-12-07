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
#define BOSS_LIST_COUNT 11u             /* $AF72 eleven words (the code at $AF88); the indices object/stage4s_boss.c passes to step_list: 0 to 10, each by a constant */
#define ERASE_ENTRIES 18u               /* the address words $BD0B to $BD2F: the table's own extent (36 bytes), where 088C:52F ErodePatterns088C52F begins
                                           (reference object/pickup_b.c). The erase (088C:472 DotsRowByA088C, object/calls_b44.c) reads the word at
                                           ((place >> 2) & $1C) + 0 or 2 from $BD0B or, by the step's bit 7, from $BD1B: the second table is eight words on, so
                                           the one array of 18 words serves both. */
#define ERASE_SECOND 8u                 /* the second table's start, in words */
#define ERASE_WORDS 64u                 /* a row's low nibble plus sixteen a quarter, a quarter 0 to 3 */

/* Each table's entry count: the table's own extent on the disc (the next table or code begins where it ends: the dumps of the
   overlay at the readers' addresses) and, for the frames, the highest frame the boss's lists give. */
#define SHARDS 4u                       /* $AD21 four words, $AD29 four waits, the code at $AD2D; the shards are numbered 0 to 2 (stage4s_kinds.c send_shards) */
#define ECHOES 4u                       /* $B736 four lags, $B73A four shadow lags, $B73E four list words, the first list at $B746 */
#define HITBOXES 58u                    /* $B8F7 to $B9DF the boss's, $B9DF to $BAC7 the follower's (the first boss list begins there), four bytes each; the highest frame
                                           of the boss's lists is $3A */
#define BOBBERS 3u                      /* $B82F three pairs, the code at $B835 */
#define THROWNS 16u                     /* $B8A8 sixteen pieces of four bytes, the list at $B8E8 */
#define STATES 24u                      /* $ADC0 and $ADF8 by the boss's state: 24 bytes each (the code at $ADD8 and after $AE10) */
#define WALKS 2u                        /* $AF63 two bytes (the code at $AF65) */
#define MOVE_STATES 8u                  /* $AFDA eight bytes, the waits at $AFE2 */
#define MOVE_PICKS 48u                  /* $AFE6 three rows of sixteen, the code at $B016 */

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

/* The echoes (kind $26) are started only as the boss's helpers, in the slot its entry of the helper-kind table names it for; an echo's
   number is its slot less $12. The table holds four echoes' lists, so every echo helper's number must be under four. */
static void echoes_check(void)
{
    for (unsigned i = 0; i < HELPERS; i++)
        if (stage4s_boss_helper_kind(i) == ECHO_KIND && (uint8_t)(HELPER_FIRST + i - ECHO_FIRST) >= ECHOES)
            tg_fail("the boss's helper %u is an echo of number %u, past the table's %u echoes", i, (unsigned)(uint8_t)(HELPER_FIRST + i - ECHO_FIRST), ECHOES);
}

static void list_refs(const char *field, const char *prefix, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print(" %s_%u,", prefix, i);
    tg_print(" },\n");
}

/* The pairs of a boss list before its end mark (the mark's hold is 0). */
static unsigned real_pairs(unsigned index)
{
    const uint8_t *bytes = stage4s_boss_list(index);
    unsigned n = 0;

    while (n < 128u && bytes[2u * n] != 0)
        n++;
    if (n == 128u)
        tg_fail("boss list %u has no end mark within 128 pairs", index);
    return n;
}

/* Boss list 0 (the walk, $BAD8) with the bytes the original reads past its end mark. The boss keeps its animation step when a hit
   throws it back from state 7 (list 4, 15 pairs) or from state 6 (list 1) or $B and $C (list 3): state $11, then land_or_check to
   state 3 and the walk, state 4, none restarting the list (stage4s_boss.c, @routine 088A:765 StepListByIndex088A reads the pair at
   list + 2 * step with no bound). The largest step carried is the real pairs of the longest of those lists, less 1; the list's steps
   from its end mark on read $BAD8 + 2 * step on, which are the bytes of the lists after it. */
static void boss_list_0(void)
{
    const uint8_t *bytes = stage4s_boss_list(0);
    unsigned real0 = real_pairs(0), carried = real_pairs(4), total;

    if (real_pairs(1) > carried)
        carried = real_pairs(1);
    if (real_pairs(3) > carried)
        carried = real_pairs(3);
    total = carried;                    /* the longest list's real pairs: its steps 0 to carried - 1, the largest carried step being carried - 1 */
    if (total < real0 + 1u)
        total = real0 + 1u;
    /* the pairs after the end mark (steps real0 + 1 to total - 1) are the bytes the original reads past it ($BAD8 + 2 * step) */
    tg_frame_list_past("boss_list_0", bytes, real0, total - real0 - 1u);
}

static void lists(void)
{
    char name[48];

    tg_frame_list("faller_list", stage4s_faller_list());
    tg_frame_list("waker_list_0", stage4s_waker_list(false));
    tg_frame_list("waker_list_1", stage4s_waker_list(true));
    tg_frame_list("waker_fall_list", stage4s_waker_fall_list());
    tg_frame_list("thrown_list", stage4s_thrown_list());
    echoes_check();
    for (unsigned i = 0; i < ECHOES; i++) {
        snprintf(name, sizeof name, "echo_list_%u", i);
        tg_frame_list(name, stage4s_echo_list(i));
    }
    boss_list_0();
    for (unsigned i = 1; i < BOSS_LIST_COUNT; i++) {
        snprintf(name, sizeof name, "boss_list_%u", i);
        tg_frame_list(name, stage4s_boss_list(i));
    }
}

static void hitbox_array(const char *field, Stage4sHitbox (*at)(uint8_t i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < HITBOXES; i++) {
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
    tg_i16_array("shard_vxs", SHARDS, shard_vx);
    tg_u8_array("shard_waits", SHARDS, shard_wait);
    tg_u8_array("echo_lags", ECHOES, echo_lag);
    tg_u8_array("echo_lag_shadows", ECHOES, echo_lag_shadow);
    list_refs("echo_lists", "echo_list", ECHOES);
    hitbox_array("boss_hitboxes", boss_hitbox);
    hitbox_array("follower_hitboxes", follower_hitbox);
    tg_print("    .bobbers = {");
    for (unsigned i = 0; i < BOBBERS; i++)
        tg_print("%s{ %d, 0x%02X },", i % 8 == 0 ? "\n        " : " ", (int)(int16_t)(stage4s_bobber_vx_high(i) << 8), stage4s_bobber_wait(i));
    tg_print("\n    },\n");
    speed_array("thrown_speeds", THROWNS, thrown_speed);
    tg_print("    .thrown_list = thrown_list,\n");

    tg_print("    .boss_lists = {");
    for (unsigned i = 0; i < BOSS_LIST_COUNT; i++)
        tg_print("\n        [%u] = boss_list_%u,", i, i);
    tg_print("\n    },\n");
    tg_u8_array("boss_faces_player", STATES, boss_faces_player);
    tg_u8_array("boss_stunnable", STATES, boss_stunnable);
    tg_u8_array("boss_helper_kinds", HELPERS, boss_helper_kind);
    tg_i16_array("boss_walk_vxs", WALKS, boss_walk_vx);
    tg_u8_array("boss_move_states", MOVE_STATES, boss_move_state);
    tg_u8_array("boss_move_waits", 4, boss_move_wait);
    tg_u8_array("boss_move_picks", MOVE_PICKS, boss_move_pick);
    speed_array("boss_flights", 8, boss_flight);
    tg_u8_array("boss_bounce_picks", 16, boss_bounce_pick);
    tg_i16_array("boss_return_vxs", 2, boss_return_vx);
    tg_u16_array("boss_swoop_speeds", 4, boss_swoop_speed);
    tg_i16_array("boss_dash_vxs", 2, boss_dash_vx);
    tg_i16_array("boss_dash_slows", 2, boss_dash_slow);
    tg_i16_array("boss_struck_vxs", 2, boss_struck_vx);
    tg_print("    .boss_erase = {");
    for (unsigned i = 0; i < ERASE_ENTRIES; i++) {
        unsigned table = i >= ERASE_SECOND ? 1u : 0u;
        unsigned entry = 2u * (i - table * ERASE_SECOND);

        tg_print("\n        {");
        for (unsigned w = 0; w < ERASE_WORDS; w++) {
            bool present;
            TileWord t = stage4s_boss_erase_word(table, entry, w, &present);

            tg_print("%s{ { %u, %u }, %u },", w % 4 == 0 ? "\n            " : " ", t.tile, t.word, present ? 1u : 0u);
        }
        tg_print("\n        },");
    }
    tg_print("\n    },\n};\n");
}

TG_UNIT(tg_stage4s, "stage4s_data", "data/stage4s_data.h", load, emit, false);
