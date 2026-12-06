/*
 * gen_stage5s.c: the tables of stage 5's secret route's objects (src/data/stage5s_data.h), read in the secret route's context
 * (StageLoad of stage 5, secret: the route object/loop.c objects_stage_bind binds stage5s_objects for) with the extraction readers
 * (read/data/stage5s_tables.c). The route loads the long build of the stage overlay at $8000; these tables are in the objects'
 * overlay at $A000 and on, which that StageLoad leaves loaded.
 */
#include "data/stage5s_tables.h"
#include "tablegen.h"

#define STAGE 5u
#define SWIMMER_PHASES 3u               /* object/stage5s_kinds.c kind $26: its phase is 0 (state 1), 1 (states 2 and 4), 2 (state 3) */
#define SPIT_TIMERS 22u                 /* object/stage5s_boss.c spit_scripts: indices 0 to 7 and 8 to 21 */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, true, character, fill);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
static uint8_t standing_is_b(unsigned i) { return stage5s_standing_list((uint8_t)i) == S5_LIST_STANDING_B ? 1u : 0u; }
static uint16_t shake(unsigned i) { return stage5s_shake(i); }
static int16_t spark_vx(unsigned i) { return stage5s_spark_vx(i); }
static uint8_t bubble_wait(unsigned i) { return stage5s_bubble_wait(i); }
static uint8_t tail_wait(unsigned i) { return stage5s_tail_wait(i); }
static uint16_t tail_turn(unsigned i) { return stage5s_tail_turn(i); }
/* A speed the original wrote as its high byte alone (the whole part): the whole 8.8 value, its fraction 0 (object/stage5s_*.c give the
   proof at each writer). */
static int16_t whole_speed(uint8_t high) { return (int16_t)((uint16_t)high << 8); }
static int16_t tail_lead_vx(unsigned i) { return whole_speed(stage5s_tail_lead_vx_high(i)); }
static int16_t drop_vx(unsigned i) { return whole_speed(stage5s_drop_vx_high(i)); }
static uint8_t bit_wait(unsigned i) { return stage5s_bit_wait(i); }
static int16_t swimmer_vx(unsigned i) { return stage5s_swimmer_vx(i >> 1, i & 1u); }   /* the word at 4 * phase + 2 * facing = 2 * i */
static uint8_t boss_faces(unsigned i) { return stage5s_boss_faces((uint8_t)i); }
static uint8_t boss_hit_row(unsigned i) { return stage5s_boss_hit_row((uint8_t)i); }
static uint8_t boss_hit_state(unsigned i) { return stage5s_boss_hit_state((uint8_t)i); }
static uint8_t boss_health_mark(unsigned i) { return stage5s_boss_health_mark(i); }
static uint8_t boss_health_state(unsigned i) { return stage5s_boss_health_state(i); }
static uint8_t boss_move_wait(unsigned i) { return stage5s_boss_move_wait(i); }
static uint8_t boss_spit_timer(unsigned i) { return stage5s_boss_spit_timer(i); }
static uint8_t boss_swim_pick(unsigned i) { return stage5s_boss_swim_pick(i); }
static int16_t boss_swim_vx(unsigned i) { return stage5s_boss_swim_vx(i); }
static uint8_t boss_throw_count(unsigned i) { return stage5s_boss_throw_count(i); }

static void lists(void)
{
    char name[48];

    for (unsigned i = 0; i < S5_LISTS; i++) {
        snprintf(name, sizeof name, "list_%u", i);
        tg_frame_list(name, stage5s_list((Stage5sList)i));
    }
    for (unsigned i = 0; i < SWIMMER_PHASES; i++) {
        snprintf(name, sizeof name, "swimmer_list_%u", i);
        tg_frame_list(name, stage5s_swimmer_list(i));
    }
    for (unsigned i = 0; i < S5B_LISTS; i++) {
        snprintf(name, sizeof name, "boss_list_%u", i);
        tg_frame_list(name, stage5s_boss_list((Stage5sBossList)i));
    }
}

static void pair_array(const char *field, unsigned count, uint8_t (*first)(unsigned i), uint8_t (*second)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print("%s{ 0x%02X, 0x%02X },", i % 8 == 0 ? "\n        " : " ", first(i), second(i));
    tg_print("\n    },\n");
}

/* Two whole speeds an entry (X then Y), from the two high bytes the original's entries hold. */
static void whole_pair_array(const char *field, unsigned count, uint8_t (*first)(unsigned i), uint8_t (*second)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", (int16_t)((uint16_t)first(i) << 8), (int16_t)((uint16_t)second(i) << 8));
    tg_print("\n    },\n");
}

static void speed_array(const char *field, unsigned count, Stage5sSpeed (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage5sSpeed s = at(i);

        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", s.vx, s.vy);
    }
    tg_print("\n    },\n");
}

static void hitbox_array(const char *field, Stage5sHitbox (*at)(uint8_t i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < 64u; i++) {
        Stage5sHitbox b = at((uint8_t)i);

        tg_print("%s{ %u, %u, %u, %u },", i % 4 == 0 ? "\n        " : " ", b.dx, b.dy, b.half_w, b.half_h);
    }
    tg_print("\n    },\n");
}

static uint8_t waker_vx_high(unsigned i) { return stage5s_waker_vx_high(i); }
static uint8_t waker_vy_high(unsigned i) { return stage5s_waker_vy_high(i); }
static uint8_t shard_step_x(unsigned i) { return stage5s_shard_step_x(i); }
static uint8_t shard_step_y(unsigned i) { return stage5s_shard_step_y(i); }
static uint8_t boss_move_state(unsigned i) { return stage5s_boss_move_state(i); }
static uint8_t boss_move_sound(unsigned i) { return stage5s_boss_move_sound(i); }
static uint8_t boss_throw_vx_high(unsigned i) { return stage5s_boss_throw_vx_high(i); }
static uint8_t boss_throw_vy_high(unsigned i) { return stage5s_boss_throw_vy_high(i); }
static Stage5sSpeed tail_fall(unsigned i) { return stage5s_tail_fall(i); }
static Stage5sSpeed shard_speed(unsigned i) { return stage5s_shard_speed(i); }
static Stage5sSpeed scatter_speed(unsigned i) { return stage5s_scatter_speed(i); }
static Stage5sHitbox follower_hitbox(uint8_t i) { return stage5s_follower_hitbox(i); }
static Stage5sHitbox boss_hitbox(uint8_t i) { return stage5s_boss_hitbox(i); }

static void emit(void)
{
    lists();
    tg_print("\nconst Stage5sData stage5s_data = {\n    .lists = {");
    for (unsigned i = 0; i < S5_LISTS; i++)
        tg_print(" list_%u,", i);
    tg_print(" },\n");
    tg_u8_array("standing_is_b", 256, standing_is_b);
    tg_u16_array("shakes", 4, shake);
    whole_pair_array("waker_steps", 128, waker_vx_high, waker_vy_high);
    tg_print("    .waker_swings = {");
    for (unsigned i = 0; i < 64u; i++) {
        Stage5sSwing s = stage5s_waker_swing(i);

        tg_print("%s{ 0x%02X, 0x%02X, 0x%02X, 0x%02X },", i % 4 == 0 ? "\n        " : " ", s.speed, s.angle, s.slow, s.turn);
    }
    tg_print("\n    },\n");
    tg_i16_array("spark_vxs", 256, spark_vx);
    hitbox_array("follower_hitboxes", follower_hitbox);
    tg_u8_array("bubble_waits", 256, bubble_wait);
    tg_u8_array("tail_waits", 256, tail_wait);
    tg_u16_array("tail_turns", 8, tail_turn);
    tg_i16_array("tail_lead_vxs", 256, tail_lead_vx);
    speed_array("tail_falls", 64, tail_fall);
    tg_i16_array("drop_vxs", 256, drop_vx);
    tg_u8_array("bit_waits", 256, bit_wait);
    whole_pair_array("shard_steps", 128, shard_step_x, shard_step_y);
    speed_array("shard_speeds", 64, shard_speed);
    speed_array("scatter_speeds", 16, scatter_speed);
    tg_print("    .swimmer_lists = {");
    for (unsigned i = 0; i < SWIMMER_PHASES; i++)
        tg_print("\n        [%u] = swimmer_list_%u,", i, i);
    tg_print("\n    },\n");
    tg_i16_array("swimmer_vxs", 128, swimmer_vx);

    tg_print("    .boss_lists = {");
    for (unsigned i = 0; i < S5B_LISTS; i++)
        tg_print(" boss_list_%u,", i);
    tg_print(" },\n");
    tg_u8_array("boss_faces", 256, boss_faces);
    tg_u8_array("boss_hit_rows", 256, boss_hit_row);
    tg_u8_array("boss_hit_states", 256, boss_hit_state);
    tg_u8_array("boss_health_marks", 256, boss_health_mark);
    tg_u8_array("boss_health_states", 256, boss_health_state);
    hitbox_array("boss_hitboxes", boss_hitbox);
    tg_u8_array("boss_move_waits", 4, boss_move_wait);
    pair_array("boss_moves", 2, boss_move_state, boss_move_sound);
    tg_u8_array("boss_spit_timers", SPIT_TIMERS, boss_spit_timer);
    tg_u8_array("boss_swim_picks", 16, boss_swim_pick);
    tg_i16_array("boss_swim_vxs", 4, boss_swim_vx);
    tg_print("    .boss_waves = {");
    for (unsigned i = 0; i < 4u; i++)
        tg_print(" { 0x%04X, 0x%04X },", stage5s_boss_wave_speed(i), stage5s_boss_wave_step(i));
    tg_print(" },\n");
    tg_u8_array("boss_throw_counts", STAGE5S_BOSS_THROWS, boss_throw_count);
    whole_pair_array("boss_throw_speeds", STAGE5S_BOSS_THROWS, boss_throw_vx_high, boss_throw_vy_high);
    tg_print("};\n");
}

TG_UNIT(tg_stage5s, "stage5s_data", "data/stage5s_data.h", load, emit, false);
