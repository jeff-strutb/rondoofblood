/*
 * gen_stage10s.c: zStage 10's secret route's objects' tables (src/data/stage10s_data.h), read in the secret route's context
 * (StageLoad of stage 10 with the secret flag, the route object/loop.c objects_stage_bind binds stage10s_objects for) with the
 * extraction readers (read/data/stage10s_tables.c). The route loads the long build of the stage overlay at $8000; none of these
 * tables is in it: they all lie in the objects' overlay at $A000 to $DFFF (sector 10C9).
 */
#include "data/stage10s_tables.h"
#include "tablegen.h"

#define STAGE 10u
#define RISE_CUES 0x16u                 /* object/stage10s_boss.c rise_cues: n = 0 to $15 */
#define ROAR_CUES 8u                    /* roar_cues: n = 0 to 7 */
#define LIST_SLOTS 2u                   /* the risers' list words ($C4C1 to $C4C5): stage10s_data.h STAGE10S_LIST_SLOTS */
#define BOSS_CUES 169u                  /* the boss's cue bytes ($B1A9 to $B252): STAGE10S_BOSS_CUES */
#define BOSS_CUES_PAST 4u               /* the four bytes after them its frames $AA to $AD index: STAGE10S_BOSS_CUES_PAST */
#define BOSS_BOXES 26u                  /* frames $94 to $AD ($B958 to $B9C0): STAGE10S_BOSS_BOXES */
#define BOSS_PATTERNS 14u               /* g.stream_count is set to $000E (object/stage10s_boss.c): patterns 0 to 13 */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, true, character, fill);
}

static int16_t hopper_vx(unsigned i) { return stage10s_hopper_vx(i); }
/* The original table bytes are the high bytes of first-step speeds written into slots started emptied (low byte 0): the tables hold the
   whole speeds. */
static int16_t chip_step_x(unsigned i) { return (int16_t)(uint16_t)(stage10s_chip_step_x(i) << 8); }
static uint8_t chip_angle_base(unsigned i) { return stage10s_chip_angle_base(i); }
static uint8_t bat_angle_base(unsigned i) { return stage10s_bat_angle_base(i); }
static uint8_t bat_count(unsigned i) { return stage10s_bat_count(i); }
static uint8_t bat_count_armed(unsigned i) { return stage10s_bat_count_armed(i); }
static uint16_t bat_speed(unsigned i) { return stage10s_bat_speed(i); }
static uint16_t spore_speed(unsigned i) { return stage10s_spore_speed(i); }
static uint8_t riser_list_number(unsigned i) { return stage10s_riser_list_number(i); }
static int16_t riser_dx(unsigned i) { return stage10s_riser_dx(i); }
static uint16_t riser_turn(unsigned i) { return stage10s_riser_turn(i); }
static uint8_t boss_cue(unsigned i) { return stage10s_boss_cue((uint8_t)i); }
static uint8_t boss_cue_past(unsigned i) { return stage10s_boss_cue((uint8_t)(BOSS_CUES + i)); }
static uint8_t boss_rise_cue(unsigned i) { return stage10s_boss_rise_cue(i); }
static uint8_t boss_roar_cue(unsigned i) { return stage10s_boss_roar_cue(i); }
static uint16_t boss_target_x(unsigned i) { return stage10s_boss_target_x(i); }
static uint16_t boss_target_y(unsigned i) { return stage10s_boss_target_y(i); }
static uint8_t boss_landing_x(unsigned i) { return stage10s_boss_landing_x(i); }
static int16_t boss_walk_vx(unsigned i) { return stage10s_boss_walk_vx(i); }
static int16_t boss_leap_vx(unsigned i) { return stage10s_boss_leap_vx(i); }
static int16_t boss_stomp_vx(unsigned i) { return stage10s_boss_stomp_vx(i); }

static void box_array(const char *field, unsigned count, Stage10sBox (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage10sBox b = at(i);

        tg_print("%s{ %u, %u, %u, %u },", i % 4 == 0 ? "\n        " : " ", b.dx, b.dy, b.half_w, b.half_h);
    }
    tg_print("\n    },\n");
}

static Stage10sBox arm_box(unsigned i) { return stage10s_arm_box(i); }
static Stage10sBox boss_box(unsigned i) { return stage10s_boss_box((uint8_t)i); }

/* The risers' list numbers: a riser (kind $24) takes its list number from the numbers table by its pick, masked to 0 to 7
   (object/stage10s_kinds.c stage10s_kind_24: pick = r->pick & 7), and steps only that list: the lists reached are the numbers
   the table gives for the eight picks, read here from the table. */
static bool riser_reached[LIST_SLOTS];

static void risers_reached(void)
{
    for (unsigned pick = 0; pick < 8u; pick++) {
        unsigned n = stage10s_riser_list_number(pick);

        if (n >= LIST_SLOTS)
            tg_fail("stage 10's secret route's riser names list %u", n);
        riser_reached[n] = true;
    }
}

static void lists(void)
{
    char name[48];

    for (unsigned i = 0; i < S10_LISTS; i++) {
        snprintf(name, sizeof name, "list_%u", i);
        tg_frame_list(name, stage10s_list((Stage10sList)i));
    }
    risers_reached();
    for (unsigned n = 0; n < LIST_SLOTS; n++)
        if (riser_reached[n]) {
            snprintf(name, sizeof name, "riser_list_%u", n);
            tg_frame_list(name, stage10s_riser_list(n));
        }
    for (unsigned i = 0; i < S10B_LISTS; i++) {
        snprintf(name, sizeof name, "boss_list_%u", i);
        tg_frame_list(name, stage10s_boss_list((Stage10sBossList)i));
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
    tg_print("\nconst Stage10sData stage10s_data = {\n");
    list_refs("lists", "list", S10_LISTS);
    tg_i16_array("hopper_vx", 2, hopper_vx);
    box_array("arm_boxes", 8, arm_box);
    tg_i16_array("chip_step_x", 2, chip_step_x);
    tg_u8_array("chip_angle_base", 2, chip_angle_base);
    tg_u8_array("bat_angle_base", 2, bat_angle_base);
    tg_u8_array("bat_counts", 4, bat_count);
    tg_u8_array("bat_counts_armed", 4, bat_count_armed);
    tg_u16_array("bat_speeds", 4, bat_speed);
    tg_u16_array("spore_speeds", 4, spore_speed);
    tg_print("    .seekers = {");
    for (unsigned i = 0; i < 6u; i++)
        tg_print("%s{ %d, %d, 0x%02X },", i % 4 == 0 ? "\n        " : " ", (int)(int16_t)(uint16_t)(stage10s_seeker_step_x(i) << 8),
                 (int)(int16_t)(uint16_t)(stage10s_seeker_step_y(i) << 8), stage10s_seeker_angle(i));
    tg_print("\n    },\n");
    tg_u8_array("riser_list_numbers", 8, riser_list_number);
    tg_i16_array("riser_dx", 8, riser_dx);
    tg_u16_array("riser_turns", 8, riser_turn);
    tg_print("    .riser_lists = {");
    for (unsigned n = 0; n < LIST_SLOTS; n++)
        if (riser_reached[n])
            tg_print("\n        [%u] = riser_list_%u,", n, n);
    tg_print("\n    },\n");

    list_refs("boss_lists", "boss_list", S10B_LISTS);
    tg_u8_array("boss_cues", BOSS_CUES, boss_cue);
    tg_u8_array("boss_cues_past", BOSS_CUES_PAST, boss_cue_past);
    tg_u8_array("boss_rise_cues", RISE_CUES, boss_rise_cue);
    tg_u8_array("boss_roar_cues", ROAR_CUES, boss_roar_cue);
    tg_u16_array("boss_target_x", 8, boss_target_x);
    tg_u16_array("boss_target_y", 8, boss_target_y);
    tg_u8_array("boss_landing_x", 2, boss_landing_x);
    box_array("boss_boxes", BOSS_BOXES, boss_box);
    tg_i16_array("boss_walk_vx", 4, boss_walk_vx);
    tg_i16_array("boss_leap_vx", 2, boss_leap_vx);
    tg_i16_array("boss_stomp_vx", 2, boss_stomp_vx);
    tg_print("    .boss_patterns = {");
    for (unsigned p = 0; p < BOSS_PATTERNS; p++) {
        tg_print("\n        {");
        for (unsigned w = 0; w < STAGE10S_BOSS_PATTERN_WORDS; w++) {
            TileWord t = stage10s_boss_pattern_word(p, w);

            tg_print("%s{ %u, %u },", w % 8 == 0 ? "\n            " : " ", t.tile, t.word);
        }
        tg_print("\n        },");
    }
    tg_print("\n    },\n};\n");
}

TG_UNIT(tg_stage10s, "stage10s_data", "data/stage10s_data.h", load, emit, false);
