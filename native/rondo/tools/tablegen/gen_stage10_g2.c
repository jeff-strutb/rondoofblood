/*
 * gen_stage10_g2.c: the tables of stage 10's objects' overlay that kinds $2F, $30, $31, $32, $33, $34, $36 and $37 read
 * (src/data/stage10_g2_data.h), read in stage 10's context (StageLoad of stage 10, not secret: the route object/loop.c
 * objects_stage_bind binds stage10_objects for) with the extraction readers (read/data/stage10_g2_tables.c). The overlay (sector
 * 1019) is loaded by StageLoad itself, so no scene is loaded after it.
 */
#include "data/stage10_g2_tables.h"
#include "tablegen.h"

#define STAGE 10u
#define WAVER_PICKS 8u                  /* kind $33's pick, masked to 0 to 7 (object/stage10_g2.c stage10_kind_33) */
#define CROSSER_LISTS 2u                /* kind $37's list: 0, then 1 once (list++ at the end of its crossings), and 0 again on turning */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

static uint8_t signal_slot(unsigned i) { return stage10_g2_signal_slot(i); }
/* The original table bytes are the high bytes of the shot's first step, taken in a slot started emptied (both speeds 0): the tables hold
   the whole speeds. */
static int16_t shot_start_vx(unsigned i) { return (int16_t)(uint16_t)(stage10_g2_shot_start_vx_high(i) << 8); }
static int16_t shot_start_vy(unsigned i) { return (int16_t)(uint16_t)(stage10_g2_shot_start_vy_high(i) << 8); }
static uint8_t drift_y(unsigned i) { return stage10_g2_drift_y((uint8_t)i); }
static uint8_t pick_substate(unsigned i) { return stage10_g2_shooter_pick_substate(i); }
static uint8_t pick_wait(unsigned i) { return stage10_g2_shooter_pick_wait(i); }
static uint8_t waver_list_number(unsigned i) { return stage10_g2_waver_list_number(i); }
static int16_t shooter_walk_vx(unsigned i) { return stage10_g2_shooter_walk_vx(i); }
static int16_t shot_vx(unsigned i) { return stage10_g2_shot_vx(i); }
static int16_t shot_struck_vx(unsigned i) { return stage10_g2_shot_struck_vx(i); }
static int16_t drift_vx(unsigned i) { return stage10_g2_drift_vx(i); }
static int16_t waver_offset(unsigned i) { return stage10_g2_waver_offset(i); }
static int16_t cross_vx(unsigned i) { return stage10_g2_cross_vx(i); }
static int16_t cross_step(unsigned i) { return stage10_g2_cross_step(i); }
static uint16_t drift_place(unsigned i) { return stage10_g2_drift_place(i); }
static uint16_t waver_step(unsigned i) { return stage10_g2_waver_step(i); }
static uint16_t homing_offset(unsigned i) { return stage10_g2_homing_offset(i); }
static uint16_t cross_x(unsigned i) { return stage10_g2_cross_x(i); }

/* The list numbers the waver lists are read at (stage10_g2_waver_list): the numbers kind $33 takes from its table by its pick (0 to
   7, the table's own values), and kind $37's list, 0 or 1. The index is the number's low seven bits, as the word is at twice it in a
   byte. */
static bool waver_reached(unsigned index)
{
    for (unsigned pick = 0; pick < WAVER_PICKS; pick++)
        if ((stage10_g2_waver_list_number(pick) & 0x7Fu) == index)
            return true;
    return index < CROSSER_LISTS;
}

static void lists(void)
{
    char name[48];

    tg_frame_list("shooter_walk_list", stage10_g2_shooter_walk_list());
    tg_frame_list("shooter_fire_twice_list", stage10_g2_shooter_fire_twice_list());
    tg_frame_list("shooter_fire_end_list", stage10_g2_shooter_fire_end_list());
    tg_frame_list("shooter_fire_frame_list", stage10_g2_shooter_fire_frame_list());
    for (unsigned i = 0; i < 128u; i++)
        if (waver_reached(i)) {
            snprintf(name, sizeof name, "waver_list_%02X", i);
            tg_frame_list(name, stage10_g2_waver_list(i));
        }
}

static void emit(void)
{
    lists();
    tg_print("\nconst Stage10G2Data stage10_g2_data = {\n");
    tg_print("    .shooter_boxes = {");
    for (unsigned i = 0; i < 256u; i++) {
        Stage10G2Box b = stage10_g2_shooter_box((uint8_t)(i + 0x74u));

        tg_print("%s{ 0x%02X, 0x%02X },", i % 8 == 0 ? "\n        " : " ", b.half_w, b.half_h);
    }
    tg_print("\n    },\n    .shooter_walk_list = shooter_walk_list,\n");
    tg_i16_array("shooter_walk_vxs", 128, shooter_walk_vx);
    tg_u8_array("shooter_pick_substates", 8, pick_substate);
    tg_u8_array("shooter_pick_waits", 8, pick_wait);
    tg_print("    .shooter_fire_twice_list = shooter_fire_twice_list,\n    .shooter_fire_end_list = shooter_fire_end_list,\n"
             "    .shooter_fire_frame_list = shooter_fire_frame_list,\n");
    tg_u8_array("signal_slots", 256, signal_slot);
    tg_i16_array("shot_start_vxs", 256, shot_start_vx);
    tg_i16_array("shot_start_vys", 256, shot_start_vy);
    tg_i16_array("shot_vxs", 128, shot_vx);
    tg_i16_array("shot_struck_vxs", 128, shot_struck_vx);
    tg_u8_array("drift_ys", 256, drift_y);
    tg_i16_array("drift_vxs", 4, drift_vx);
    tg_u16_array("drift_places", 128, drift_place);
    tg_u8_array("waver_list_numbers", WAVER_PICKS, waver_list_number);
    tg_i16_array("waver_offsets", WAVER_PICKS, waver_offset);
    tg_u16_array("waver_steps", WAVER_PICKS, waver_step);
    tg_print("    .waver_lists = {");
    for (unsigned i = 0; i < 128u; i++)
        if (waver_reached(i))
            tg_print("\n        [0x%02X] = waver_list_%02X,", i, i);
    tg_print("\n    },\n    .segment_boxes = {");
    for (unsigned i = 0; i < 64u; i++) {
        Stage10G2SegmentBox b = stage10_g2_segment_box((uint8_t)i);

        tg_print("%s{ 0x%02X, 0x%02X, 0x%02X, 0x%02X },", i % 4 == 0 ? "\n        " : " ", b.dx, b.dy, b.half_w, b.half_h);
    }
    tg_print("\n    },\n    .signal_points = {");
    for (unsigned i = 0; i < 64u; i++) {
        Stage10G2Point p = stage10_g2_signal_point(i);

        tg_print("%s{ 0x%04X, 0x%04X },", i % 4 == 0 ? "\n        " : " ", p.x, p.y);
    }
    tg_print("\n    },\n");
    tg_u16_array("homing_offsets", 2, homing_offset);
    tg_i16_array("cross_vxs", 128, cross_vx);
    tg_u16_array("cross_xs", 128, cross_x);
    tg_i16_array("cross_steps", 128, cross_step);
    tg_print("};\n");
}

TG_UNIT(tg_stage10_g2, "stage10_g2_data", "data/stage10_g2_data.h", load, emit, false);
