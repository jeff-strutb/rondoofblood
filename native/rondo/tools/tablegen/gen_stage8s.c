/*
 * gen_stage8s.c: zStage 8's secret route's objects' tables (src/data/stage8s_data.h), read in the secret route's context
 * (StageLoad of stage 8 with the secret flag, the route object/loop.c objects_stage_bind binds stage8s_objects for) with the
 * extraction readers (read/data/stage8s_tables.c). The route loads the long build of the stage overlay at $8000; none of these
 * tables is in it: they all lie in the objects' overlay at $A000 to $DFFF (sector 0E09).
 */
#include "data/stage8s_tables.h"
#include "tablegen.h"

#define STAGE 8u
#define THROW_COUNTS 3u                 /* object/stage8s_boss.c throw_swingers: n = 0 to 2 */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, true, character, fill);
}

static int16_t swing_step(unsigned i) { return (int16_t)((unsigned)stage8s_swing_step(i) << 8); }
static int16_t swing_vx(unsigned i) { return (int16_t)((unsigned)stage8s_swing_vx_high(i) << 8); }
static uint16_t swing_y(unsigned i) { return stage8s_swing_y(i); }
static uint8_t rain_frame(unsigned i) { return stage8s_rain_frame(i); }
static uint8_t rain_size(unsigned i) { return stage8s_rain_size(i); }
static int16_t rain_vx(unsigned i) { return stage8s_rain_vx(i); }
static uint8_t bat_angle(unsigned i) { return stage8s_bat_angle(i); }
static int16_t shard_bounce(unsigned i) { return stage8s_shard_bounce(i); }
static uint8_t boss_faces_in(unsigned i) { return stage8s_boss_faces_in(i); }
static int16_t boss_walk_vx(unsigned i) { return stage8s_boss_walk_vx(i); }
static uint8_t boss_walk_turn(unsigned i) { return stage8s_boss_walk_turn(i); }
static uint8_t boss_walk_wait(unsigned i) { return stage8s_boss_walk_wait(i); }
static uint8_t boss_attack_pick(unsigned i) { return stage8s_boss_attack_pick(i); }
static uint8_t boss_attack_step(unsigned i) { return stage8s_boss_attack_step(i); }
static int16_t boss_lunge_vx(unsigned i) { return (int16_t)((unsigned)stage8s_boss_lunge_vx_high(i) << 8); }
static uint8_t boss_throw_count(unsigned i) { return stage8s_boss_throw_count(i); }
static uint8_t boss_drop_x(unsigned i) { return stage8s_boss_drop_x(i); }
static uint16_t boss_quake_y(unsigned i) { return stage8s_boss_quake_y(i); }

static void box_array(const char *field, unsigned count, Stage8sHitbox (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage8sHitbox b = at(i);

        tg_print("%s{ %u, %u, %u, %u },", i % 4 == 0 ? "\n        " : " ", b.dx, b.dy, b.half_w, b.half_h);
    }
    tg_print("\n    },\n");
}

static Stage8sHitbox boss_box(unsigned i) { return stage8s_boss_box((uint8_t)i); }
/* The frame less 1 doubled in a byte, added twice: the box is the one at the frame's low seven bits. */
static Stage8sHitbox boss_own_box(unsigned i) { return stage8s_boss_own_box((uint8_t)i); }

static void speed_array(const char *field, unsigned count, Stage8sSpeed (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage8sSpeed s = at(i);

        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", s.vx, s.vy);
    }
    tg_print("\n    },\n");
}

static Stage8sSpeed shard_speed(unsigned i) { return stage8s_shard_speed(i); }
static Stage8sSpeed boss_leap(unsigned i) { return stage8s_boss_leap(i); }

static void lists(void)
{
    char name[48];

    for (unsigned i = 0; i < S8_LISTS; i++) {
        snprintf(name, sizeof name, "list_%u", i);
        tg_frame_list(name, stage8s_list((Stage8sList)i));
    }
}

static void emit(void)
{
    lists();
    tg_print("\nconst Stage8sData stage8s_data = {\n");
    tg_print("    .lists = {");
    for (unsigned i = 0; i < S8_LISTS; i++)
        tg_print(" list_%u,", i);
    tg_print(" },\n");
    tg_i16_array("swing_steps", 256, swing_step);
    tg_i16_array("swing_vx", 256, swing_vx);
    tg_u16_array("swing_ys", 128, swing_y);
    tg_u8_array("rain_frames", 4, rain_frame);
    tg_u8_array("rain_sizes", 4, rain_size);
    tg_i16_array("rain_vx", 16, rain_vx);
    box_array("boss_boxes", 256, boss_box);
    tg_u8_array("bat_angles", 256, bat_angle);
    tg_print("    .shard_steps = {");
    for (unsigned i = 0; i < 128u; i++)
        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", (int)(int8_t)stage8s_shard_step_x(i) * 256, (int)(int8_t)stage8s_shard_step_y(i) * 256);
    tg_print("\n    },\n");
    speed_array("shard_speeds", 64, shard_speed);
    tg_i16_array("shard_bounces", 128, shard_bounce);

    tg_u8_array("boss_faces", 256, boss_faces_in);
    box_array("boss_own_boxes", 128, boss_own_box);
    tg_i16_array("boss_walk_vx", 128, boss_walk_vx);
    tg_u8_array("boss_walk_turns", 256, boss_walk_turn);
    tg_u8_array("boss_walk_waits", 4, boss_walk_wait);
    tg_u8_array("boss_attack_picks", 256, boss_attack_pick);
    tg_u8_array("boss_attack_steps", 256, boss_attack_step);
    tg_i16_array("boss_lunge_vx", 256, boss_lunge_vx);
    speed_array("boss_leaps", 64, boss_leap);
    tg_u8_array("boss_throw_counts", THROW_COUNTS, boss_throw_count);
    tg_u8_array("boss_drop_xs", 16, boss_drop_x);
    tg_u16_array("boss_quake_ys", 8, boss_quake_y);
    /* The patterns its dissolve walks: g.stream_count is set to $0012 (object/stage8s_boss.c), the walk going from 0 up to that. */
    tg_print("    .boss_patterns = {");
    for (unsigned p = 0; p < STAGE8S_BOSS_PATTERNS; p++) {
        tg_print("\n        {");
        for (unsigned w = 0; w < STAGE8S_BOSS_PATTERN_WORDS; w++) {
            TileWord t = stage8s_boss_pattern_word(p, w);

            tg_print("%s{ %u, %u },", w % 8 == 0 ? "\n            " : " ", t.tile, t.word);
        }
        tg_print("\n        },");
    }
    tg_print("\n    },\n};\n");
}

TG_UNIT(tg_stage8s, "stage8s_data", "data/stage8s_data.h", load, emit, false);
