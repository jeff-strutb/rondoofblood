/*
 * gen_stage2s.c: the tables of stage 2's secret route's objects (src/data/stage2s_data.h), read in the secret route's context
 * (StageLoad of stage 2, secret: the route object/loop.c objects_stage_bind binds stage2s_objects for) with the extraction readers
 * (read/data/stage2s_tables.c). The route loads the long build of the stage overlay at $8000; these tables are in the objects'
 * overlay at $A000 and on, which that StageLoad leaves loaded.
 */
#include "data/stage2s_tables.h"
#include "tablegen.h"

#define STAGE 2u

/* Each table's entry count: the table's own extent on the disc (the next table or code starts where it ends, as the dump of the overlay
   shows; the addresses are in read/data/stage2s_tables.c), which the readers' callers stay under (object/stage2s_kinds.c, stage2s_boss.c). */
#define FOLLOW_PLACES 4u                /* BA90 to BA94: the follower's slot less the first, doubled, plus its leader's facing */
#define FACINGS 2u                      /* B92E, B930, BBB6 (and the two after), BBF7, B462, B532: a facing or a side */
#define BOSS_FRAMES 64u                 /* B169 to B1A9: frames 1 to $40 */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, true, character, fill);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
/* the whole speeds: the old readers' high byte over a zero fraction (every user starts in an emptied slot and only ever wrote the high byte) */
static int16_t follow_vx(unsigned i) { return (int16_t)(stage2s_follow_vx_high(i) << 8); }
static int16_t bouncer_launch_vx(unsigned i) { return (int16_t)(stage2s_bouncer_launch_vx_high(i) << 8); }
static int16_t bouncer_vx_after(unsigned i) { return stage2s_bouncer_vx_after(i); }
static int16_t bouncer_vx(unsigned i) { return stage2s_bouncer_vx(i); }
static int16_t bouncer_vy(unsigned i) { return stage2s_bouncer_vy(i); }
static int16_t launch_vx(unsigned i) { return (int16_t)(stage2s_launch_vx_high(i) << 8); }
static int16_t launch_vx_after(unsigned i) { return (int16_t)(stage2s_launch_vx_high_after(i) << 8); }   /* its low byte was cleared after */
static int16_t turn_speed(unsigned i) { return (int16_t)(stage2s_turn_speed_byte(i) << 8 | stage2s_turn_speed_byte(i)); }
static uint8_t boss_frame_list(unsigned i) { return stage2s_boss_frame_list((uint8_t)i); }
static int16_t boss_walk_speed(unsigned i) { return (int16_t)(stage2s_boss_walk_speed_byte(i) << 8 | stage2s_boss_walk_speed_byte(i)); }
static int16_t boss_jump_vx(unsigned i) { return stage2s_boss_jump_vx(i); }
static uint8_t boss_attack_pick(unsigned i) { return stage2s_boss_attack_pick(i); }
static uint8_t boss_attr_count(unsigned i) { return stage2s_boss_attr_count(i); }
static uint8_t boss_attr(unsigned i) { return stage2s_boss_attr(i); }
static uint8_t boss_throw_count(unsigned i) { return stage2s_boss_throw_count(i); }
static uint8_t aim_step(unsigned i) { return stage2s_aim_step(i != 0); }

static void lists(void)
{
    char name[48];

    tg_frame_list("bouncer_list", stage2s_bouncer_list());
    tg_frame_list("bouncer_fall_list", stage2s_bouncer_fall_list());
    tg_frame_list("bouncer_end_list", stage2s_bouncer_end_list());
    tg_frame_list("struck_list", stage2s_struck_list());
    tg_frame_list("fall_list", stage2s_fall_list());
    tg_frame_list("run_list", stage2s_run_list());
    for (unsigned i = 0; i < BOSS_LISTS; i++) {
        snprintf(name, sizeof name, "boss_list_%u", i);
        tg_frame_list(name, stage2s_boss_list((Stage2sBossList)i));
    }
}

static void flings(void)
{
    tg_print("    .flings = {");
    for (unsigned i = 0; i < 8u; i++) {
        Stage2sSpeed s = stage2s_fling(i);

        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", s.vx, s.vy);
    }
    tg_print("\n    },\n");
}

/* The boss's frames come from its lists (and frame 5, object/stage2s_boss.c): each has an entry in the frame table's 64. */
static void boss_frames_check(void)
{
    for (unsigned i = 0; i < BOSS_LISTS; i++) {
        const uint8_t *list = stage2s_boss_list((Stage2sBossList)i);

        for (unsigned pair = 0; pair < 128u && list[2u * pair] != 0; pair++)
            if (list[2u * pair + 1u] > BOSS_FRAMES)
                tg_fail("stage 2's secret boss list %u shows frame $%02X, past the frame table's %u entries", i, list[2u * pair + 1u], BOSS_FRAMES);
    }
}

static void emit(void)
{
    boss_frames_check();
    lists();
    tg_print("\nconst Stage2sData stage2s_data = {\n");
    tg_i16_array("follow_vxs", FOLLOW_PLACES, follow_vx);
    tg_u8_array("aim_steps", 2, aim_step);
    tg_i16_array("bouncer_launch_vxs", FACINGS, bouncer_launch_vx);
    tg_i16_array("bouncer_vx_afters", FACINGS, bouncer_vx_after);
    tg_print("    .bouncer_list = bouncer_list,\n");
    tg_i16_array("bouncer_vxs", 16, bouncer_vx);
    tg_i16_array("bouncer_vys", 8, bouncer_vy);
    tg_print("    .bouncer_fall_list = bouncer_fall_list,\n    .bouncer_end_list = bouncer_end_list,\n    .struck_list = struck_list,\n");
    tg_i16_array("launch_vxs", FACINGS, launch_vx);
    tg_i16_array("launch_vxs_after", FACINGS, launch_vx_after);
    tg_print("    .fall_list = fall_list,\n");
    tg_i16_array("turn_speeds", FACINGS, turn_speed);
    tg_print("    .run_list = run_list,\n");
    flings();

    tg_print("    .boss_lists = {");
    for (unsigned i = 0; i < BOSS_LISTS; i++)
        tg_print(" boss_list_%u,", i);
    tg_print(" },\n");
    tg_u8_array("boss_frame_lists", BOSS_FRAMES, boss_frame_list);
    tg_i16_array("boss_walk_speeds", FACINGS, boss_walk_speed);
    tg_i16_array("boss_jump_vxs", FACINGS, boss_jump_vx);
    tg_u8_array("boss_attack_picks", 8, boss_attack_pick);
    tg_u8_array("boss_attr_counts", STAGE2S_BOSS_ATTR_STEPS, boss_attr_count);
    tg_u8_array("boss_attrs", STAGE2S_BOSS_ATTR_STEPS, boss_attr);
    tg_u8_array("boss_throw_counts", STAGE2S_BOSS_THROWS, boss_throw_count);
    tg_print("    .boss_throw_speeds = {");
    for (unsigned i = 0; i < STAGE2S_BOSS_THROWS; i++)
        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", (int)(int16_t)(stage2s_boss_throw_vx_high(i) << 8),
                 (int)(int16_t)(stage2s_boss_throw_vy_high(i) << 8));
    tg_print("\n    },\n    .boss_patterns = {");
    for (unsigned p = 0; p < STAGE2S_BOSS_PATTERNS; p++) {
        tg_print("\n        {");
        for (unsigned w = 0; w < STAGE2S_BOSS_PATTERN_WORDS; w++) {
            TileWord t = stage2s_boss_pattern_word(p, w);

            tg_print("%s{ %u, %u },", w % 8 == 0 ? "\n            " : " ", t.tile, t.word);
        }
        tg_print("\n        },");
    }
    tg_print("\n    },\n};\n");
}

TG_UNIT(tg_stage2s, "stage2s_data", "data/stage2s_data.h", load, emit, false);
