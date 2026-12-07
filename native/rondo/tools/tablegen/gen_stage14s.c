/*
 * gen_stage14s.c: zStage 14's secret route's objects' tables (src/data/stage14s_data.h), read in the secret route's context
 * (StageLoad of stage 14 with the secret flag, the route object/loop.c objects_stage_bind binds stage14s_objects for) with the
 * extraction readers (read/data/stage14s_tables.c). The route loads the long build of the stage overlay at $8000; none of these
 * tables is in it: they all lie in the objects' overlay at $A000 to $DFFF (sector 16C9).
 */
#include "data/stage14s_tables.h"
#include "tablegen.h"

#define STAGE 14u
#define CRIES 5u                        /* object/stage14s_boss.c: the cry cues' loop, n = 0 to 4 */
#define POINTS 8u                       /* STAGE14S_POINTS (data/stage14s_data.h) */
#define CALL_KINDS 4u
#define PAIR 2u
#define ARM_STEPS 10u
#define SEGMENTS 5u
#define SHARDS 6u
#define BOSS_PATTERNS 10u               /* g.stream_count is set to $000A (object/stage14s_boss.c): patterns 0 to 9 */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, true, character, fill);
}

static uint8_t boss_cry_count(unsigned i) { return stage14s_boss_cry_count(i); }
static uint8_t boss_cry_script(unsigned i) { return stage14s_boss_cry_script(i); }
static uint8_t boss_call_kind(unsigned i) { return stage14s_boss_call_kind(i); }
static int16_t boss_recoil_vx(unsigned i) { return stage14s_boss_recoil_vx(i); }
static int16_t spit_vx(unsigned i) { return stage14s_spit_vx(i); }
static int16_t spit_vy(unsigned i) { return stage14s_spit_vy(i); }
static uint8_t arm_step(unsigned i) { return stage14s_arm_step(i); }
static uint8_t segment_wait(unsigned i) { return stage14s_segment_wait(i); }
static uint8_t segment_frame(unsigned i) { return stage14s_segment_frame(i); }
/* The original's byte is the speed's high byte (the hand's X speed has no low byte): the whole speed is it << 8. */
static int16_t hand_step(unsigned i) { return (int16_t)(stage14s_hand_step(i) << 8); }
static uint8_t pull_ease(unsigned i) { return stage14s_pull_ease(i); }
static uint8_t shard_frame(unsigned i) { return stage14s_shard_frame(i); }

static void lists(void)
{
    char name[48];

    for (unsigned i = 0; i < S14B_LISTS; i++) {
        snprintf(name, sizeof name, "boss_list_%u", i);
        tg_frame_list(name, stage14s_boss_list((Stage14sBossList)i));
    }
    for (unsigned i = 0; i < S14_LISTS; i++) {
        snprintf(name, sizeof name, "list_%u", i);
        tg_frame_list(name, stage14s_list((Stage14sList)i));
    }
}

static void list_refs(const char *field, const char *prefix, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print(" %s_%u,", prefix, i);
    tg_print(" },\n");
}

static void emit(void)
{
    lists();
    tg_print("\nconst Stage14sData stage14s_data = {\n");
    list_refs("boss_lists", "boss_list", S14B_LISTS);
    tg_u8_array("boss_cry_counts", CRIES, boss_cry_count);
    tg_u8_array("boss_cry_scripts", CRIES, boss_cry_script);
    tg_print("    .boss_points = {");
    for (unsigned i = 0; i < POINTS; i++)
        tg_print("%s{ 0x%04X, 0x%04X },", i % 4 == 0 ? "\n        " : " ", stage14s_boss_point_x(i), stage14s_boss_point_y(i));
    tg_print("\n    },\n");
    tg_u8_array("boss_call_kinds", CALL_KINDS, boss_call_kind);
    tg_i16_array("boss_recoil_vx", PAIR, boss_recoil_vx);
    tg_print("    .boss_patterns = {");
    for (unsigned p = 0; p < BOSS_PATTERNS; p++) {
        tg_print("\n        {");
        for (unsigned w = 0; w < STAGE14S_BOSS_PATTERN_WORDS; w++) {
            TileWord t = stage14s_boss_pattern_word(p, w);

            tg_print("%s{ %u, %u },", w % 8 == 0 ? "\n            " : " ", t.tile, t.word);
        }
        tg_print("\n        },");
    }
    tg_print("\n    },\n");

    list_refs("lists", "list", S14_LISTS);
    tg_i16_array("spit_vx", 4, spit_vx);
    tg_i16_array("spit_vy", 4, spit_vy);
    tg_u8_array("arm_steps", ARM_STEPS, arm_step);
    tg_u8_array("segment_waits", SEGMENTS, segment_wait);
    tg_u8_array("segment_frames", SEGMENTS, segment_frame);
    tg_i16_array("hand_steps", PAIR, hand_step);
    tg_u8_array("pull_ease", 2, pull_ease);
    tg_u8_array("shard_frames", SHARDS, shard_frame);
    tg_print("    .shard_speeds = {");
    for (unsigned i = 0; i < SHARDS; i++)
        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", stage14s_shard_vx(i), stage14s_shard_vy(i));
    tg_print("\n    },\n};\n");
}

TG_UNIT(tg_stage14s, "stage14s_data", "data/stage14s_data.h", load, emit, false);
