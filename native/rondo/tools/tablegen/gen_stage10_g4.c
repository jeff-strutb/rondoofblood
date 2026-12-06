/*
 * gen_stage10_g4.c: the tables of stage 10's objects' overlay that kinds $41 to $4A read (src/data/stage10_g4_data.h), read in
 * stage 10's context (StageLoad of stage 10, not secret: the route object/loop.c objects_stage_bind binds stage10_objects for) with
 * the extraction readers (read/data/stage10_g4_tables.c). The overlay (sector 1019) is loaded by StageLoad itself, so no scene is
 * loaded after it.
 */
#include "data/stage10_g4_tables.h"
#include "tablegen.h"

#define STAGE 10u

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

static int16_t lead_walk_speed(unsigned i) { return g4_lead_walk_speed(i); }
static uint8_t lead_turn(unsigned i) { return g4_lead_turn(i); }
static uint16_t lead_offset(unsigned i) { return g4_lead_offset(i); }
static uint8_t piece_frame(unsigned i) { return g4_piece_frame(i); }
static uint8_t piece_lag(unsigned i) { return g4_piece_lag(i); }
static uint8_t orbit_turn(unsigned i) { return g4_orbit_turn(i); }
static int16_t scout_walk_speed(unsigned i) { return g4_scout_walk_speed(i); }
static uint8_t scout_next_substate(unsigned i) { return g4_scout_next_substate(i); }
static uint8_t scout_next_count(unsigned i) { return g4_scout_next_count(i); }

static void emit(void)
{
    tg_frame_list("lead_land_list", g4_lead_land_list());
    tg_frame_list("lead_walk_list", g4_lead_walk_list());
    tg_frame_list("lead_turn_list", g4_lead_turn_list());
    tg_frame_list("lead_bob_list", g4_lead_bob_list());
    tg_frame_list("circle_list", g4_circle_list());
    tg_frame_list("scout_walk_list", g4_scout_walk_list());
    tg_frame_list("scout_twice_list", g4_scout_twice_list());
    tg_frame_list("scout_end_list", g4_scout_end_list());
    tg_frame_list("scout_frame_list", g4_scout_frame_list());
    tg_print("\nconst Stage10G4Data stage10_g4_data = {\n");
    tg_print("    .lead_land_list = lead_land_list,\n    .lead_walk_list = lead_walk_list,\n    .lead_turn_list = lead_turn_list,\n"
             "    .lead_bob_list = lead_bob_list,\n");
    tg_i16_array("lead_walk_speeds", 128, lead_walk_speed);
    tg_u8_array("lead_turns", 256, lead_turn);
    tg_u16_array("lead_offsets", 128, lead_offset);
    tg_u8_array("piece_frames", 256, piece_frame);
    tg_u8_array("piece_lags", 256, piece_lag);
    tg_print("    .piece_first_moves = {");
    for (unsigned i = 0; i < 128u; i++) {
        G4Move m = g4_piece_first_move((uint8_t)(i + 1u));

        /* the table bytes are the high bytes of speeds; the table holds the whole speed (low byte 0), and the one site that keeps a live low byte
           merges it by arithmetic */
        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", (int)(int16_t)(uint16_t)(m.x_high << 8), (int)(int16_t)(uint16_t)(m.y_high << 8));
    }
    tg_print("\n    },\n");
    tg_u8_array("orbit_turns", 256, orbit_turn);
    tg_print("    .drop_moves = {");
    for (unsigned i = 0; i < 128u; i++) {
        G4Move m = g4_drop_move(i);

        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", (int)(int16_t)(uint16_t)(m.x_high << 8), (int)(int16_t)(uint16_t)(m.y_high << 8));
    }
    tg_print("\n    },\n    .drop_speeds = {");
    for (unsigned i = 0; i < 64u; i++) {
        G4DropSpeed s = g4_drop_speed(i);

        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", s.vx, s.vy);
    }
    tg_print("\n    },\n    .circle_points = {");
    for (unsigned i = 0; i < 64u; i++) {
        G4Point p = g4_circle_point(i);

        tg_print("%s{ 0x%04X, 0x%04X },", i % 4 == 0 ? "\n        " : " ", p.x, p.y);
    }
    tg_print("\n    },\n    .circle_list = circle_list,\n    .scout_boxes = {");
    for (unsigned i = 0; i < 256u; i++) {
        G4Box b = g4_scout_box((uint8_t)(i + 0x74u));

        tg_print("%s{ 0x%02X, 0x%02X },", i % 8 == 0 ? "\n        " : " ", b.half_w, b.half_h);
    }
    tg_print("\n    },\n    .scout_walk_list = scout_walk_list,\n");
    tg_i16_array("scout_walk_speeds", 128, scout_walk_speed);
    tg_u8_array("scout_next_substates", 8, scout_next_substate);
    tg_u8_array("scout_next_counts", 8, scout_next_count);
    tg_print("    .scout_twice_list = scout_twice_list,\n    .scout_end_list = scout_end_list,\n"
             "    .scout_frame_list = scout_frame_list,\n};\n");
}

TG_UNIT(tg_stage10_g4, "stage10_g4_data", "data/stage10_g4_data.h", load, emit, false);
