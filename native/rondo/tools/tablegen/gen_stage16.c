/*
 * gen_stage16.c: stage 16's tables, two units, each read in stage 16's context (StageLoad of stage 16, not secret, the route
 * object/loop.c objects_stage_bind binds stage16_objects for). Both lie in the one objects' overlay (sectors 18D9 on) that StageLoad
 * reads: its own kinds' (src/data/stage16_data.h, the extraction readers read/data/stage16_tables.c) and the boss's, kind $24's
 * (src/data/stage16_boss_data.h, read/data/stage16_boss_tables.c). No scene is loaded after StageLoad that touches the overlay: the
 * only scene loaded in a stage's frame is the boss scene (system/stage_modes.c SCENE_BOSS), asked for by bit 0 of g.mode_events, and
 * nothing in stage 16's code sets that bit (only stage 12's rush, object/stage12_more.c).
 */
#include "data/stage16_boss_tables.h"
#include "data/stage16_tables.h"
#include "tablegen.h"

#define STAGE 16u
#define PAIR 2u                         /* STAGE16_PAIR (data/stage16_data.h): a facing, or a slot of the two emitters */
#define SHIELD_BOXES 4u
#define GLOW_LIST_NUMBERS 16u
#define GLOW_BOXES 5u
#define WAVER_HEADINGS 16u
#define DART_ANGLES 8u
#define SPURT_VXS 8u
#define ORBITERS 4u
#define BOSS_CHANNELS 14u               /* $B175: the header's fourteen, then code */
#define BOSS_HIT_TIMES 16u              /* $A27D: sixteen bytes, then code */
#define BUBBLE_PICKS 0x03u              /* object/stage16_kinds.c: kind $32's start argument is a random 0 to 3 (BUBBLE_PICKS) */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
static int16_t emitter_vx_high(unsigned i) { return (int16_t)(stage16_emitter_vx_high(i) << 8); }
static int16_t emitter_vy_high(unsigned i) { return (int16_t)(stage16_emitter_vy_high(i) << 8); }
static int16_t emitter_vx(unsigned i) { return stage16_emitter_vx(i); }
static int16_t emitter_pull(unsigned i) { return stage16_emitter_pull(i); }
static int16_t scatter_vx_high(unsigned i) { return (int16_t)(stage16_scatter_vx_high(i) << 8); }
static int16_t flight_second_pull(unsigned i) { return stage16_flight_second_pull(i); }
static uint8_t glow_list_number(unsigned i) { return stage16_glow_list_number(i); }
static uint8_t flicker_delay(unsigned i) { return stage16_flicker_delay(i); }
static int16_t waver_vx_high(unsigned i) { return (int16_t)(stage16_waver_vx_high(i) << 8); }
static uint8_t waver_heading(unsigned i) { return stage16_waver_heading(i); }
static uint8_t waver_aim(unsigned i) { return stage16_waver_aim(i); }
static int16_t dart_vx_high(unsigned i) { return (int16_t)(stage16_dart_vx_high(i) << 8); }
static uint8_t dart_angle(unsigned i) { return stage16_dart_angle(i); }
static int16_t hopper_vx_high(unsigned i) { return (int16_t)(stage16_hopper_vx_high(i) << 8); }
static int16_t hopper_vx(unsigned i) { return stage16_hopper_vx(i); }
/* The extraction reader takes the byte place: the entry is the word at twice it. */
static int16_t spurt_vx(unsigned i) { return stage16_spurt_vx(i * 2u); }
static uint8_t orbiter_angle(unsigned i) { return stage16_orbiter_angle(i); }
static uint8_t orbiter_side(unsigned i) { return stage16_orbiter_side(i); }

static void box_array(const char *field, unsigned count, Stage16Box (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage16Box b = at(i);

        tg_print("%s{ %u, %u, %u, %u },", i % 4 == 0 ? "\n        " : " ", b.dx, b.dy, b.half_w, b.half_h);
    }
    tg_print("\n    },\n");
}

static Stage16Box shield_box(unsigned i) { return stage16_shield_box(i); }
static Stage16Box glow_box(unsigned i) { return stage16_glow_box(i); }

static void emit(void)
{
    char name[48];

    for (unsigned i = 0; i < S16_LISTS; i++) {
        snprintf(name, sizeof name, "list_%u", i);
        tg_frame_list(name, stage16_list((Stage16List)i));
    }
    for (unsigned i = 0; i <= BUBBLE_PICKS; i++) {
        snprintf(name, sizeof name, "bubble_list_%u", i);
        tg_frame_list(name, stage16_bubble_list(i));
    }
    tg_print("\nconst Stage16Data stage16_data = {\n");
    tg_print("    .lists = {");
    for (unsigned i = 0; i < S16_LISTS; i++)
        tg_print(" list_%u,", i);
    tg_print(" },\n");
    box_array("shield_boxes", SHIELD_BOXES, shield_box);
    tg_i16_array("emitter_first_vxs", PAIR, emitter_vx_high);
    tg_i16_array("emitter_first_vys", PAIR, emitter_vy_high);
    tg_i16_array("emitter_vxs", PAIR, emitter_vx);
    tg_i16_array("emitter_pulls", PAIR, emitter_pull);
    tg_i16_array("scatter_first_vxs", PAIR, scatter_vx_high);
    tg_i16_array("flight_second_pulls", PAIR, flight_second_pull);
    tg_u8_array("glow_list_numbers", GLOW_LIST_NUMBERS, glow_list_number);
    box_array("glow_boxes", GLOW_BOXES, glow_box);
    tg_u8_array("flicker_delays", PAIR, flicker_delay);
    tg_i16_array("waver_first_vxs", PAIR, waver_vx_high);
    tg_u8_array("waver_headings", WAVER_HEADINGS, waver_heading);
    tg_u8_array("waver_aims", PAIR, waver_aim);
    tg_i16_array("dart_first_vxs", PAIR, dart_vx_high);
    tg_u8_array("dart_angles", DART_ANGLES, dart_angle);
    tg_i16_array("hopper_first_vxs", PAIR, hopper_vx_high);
    tg_i16_array("hopper_vxs", PAIR, hopper_vx);
    tg_i16_array("spurt_vxs", SPURT_VXS, spurt_vx);
    tg_u8_array("orbiter_angles", ORBITERS, orbiter_angle);
    tg_print("    .orbiter_places = {");
    for (unsigned i = 0; i < ORBITERS; i++)
        tg_print("%s{ 0x%02X, 0x%02X },", i % 8 == 0 ? "\n        " : " ", stage16_orbiter_x(i), stage16_orbiter_y(i));
    tg_print("\n    },\n");
    tg_u8_array("orbiter_sides", ORBITERS, orbiter_side);
    tg_print("    .bubble_lists = {");
    for (unsigned i = 0; i <= BUBBLE_PICKS; i++)
        tg_print("\n        [%u] = bubble_list_%u,", i, i);
    tg_print("\n    },\n};\n");
}

TG_UNIT(tg_stage16, "stage16_data", "data/stage16_data.h", load, emit, false);

/* ---- the boss ---- */

static uint8_t boss_channel(unsigned i) { return stage16_boss_channel(i); }
static uint8_t boss_hit_time(unsigned i) { return stage16_boss_hit_time(i); }
static uint8_t boss_drop_x(unsigned i) { return stage16_boss_drop_x(i); }
static uint8_t boss_after_cue(unsigned i) { return stage16_boss_after_cue(i); }
static int16_t boss_launch_vx(unsigned i) { return stage16_boss_launch_vx(i); }
static uint8_t boss_cycle_state(unsigned i) { return stage16_boss_cycle_state(i); }
static int16_t boss_hop_vx(unsigned i) { return stage16_boss_hop_vx(i); }
static int16_t boss_walk_vx(unsigned i) { return stage16_boss_walk_vx(i); }
static uint8_t boss_choice(unsigned i) { return stage16_boss_choice(i); }

static void emit_boss(void)
{
    char name[48];

    for (unsigned i = 0; i < S16B_LISTS; i++) {
        snprintf(name, sizeof name, "list_%u", i);
        tg_frame_list(name, stage16_boss_list((Stage16BossList)i));
    }
    tg_print("\nconst Stage16BossData stage16_boss_data = {\n");
    tg_print("    .lists = {");
    for (unsigned i = 0; i < S16B_LISTS; i++)
        tg_print(" list_%u,", i);
    tg_print(" },\n");
    tg_u8_array("channels", BOSS_CHANNELS, boss_channel);
    tg_u8_array("hit_times", BOSS_HIT_TIMES, boss_hit_time);
    tg_u8_array("drop_xs", 8, boss_drop_x);
    tg_u8_array("after_cues", 16, boss_after_cue);
    tg_i16_array("launch_vxs", 2, boss_launch_vx);
    tg_u8_array("cycle_states", 16, boss_cycle_state);
    tg_i16_array("hop_vxs", 2, boss_hop_vx);
    tg_i16_array("walk_vxs", 2, boss_walk_vx);
    tg_u8_array("choices", 8, boss_choice);
    tg_print("};\n");
}

TG_UNIT(tg_stage16_boss, "stage16_boss_data", "data/stage16_boss_data.h", load, emit_boss, false);
