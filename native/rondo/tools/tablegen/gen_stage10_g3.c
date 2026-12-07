/*
 * gen_stage10_g3.c: the tables of stage 10's objects' overlay that kinds $38 to $40 read (src/data/stage10_g3_data.h), read in
 * stage 10's context (StageLoad of stage 10, not secret: the route object/loop.c objects_stage_bind binds stage10_objects for) with
 * the extraction readers (read/data/stage10_g3_tables.c). The overlay (sector 1019) is loaded by StageLoad itself, so no scene is
 * loaded after it.
 */
#include "data/stage10_g3_tables.h"
#include "tablegen.h"

#define STAGE 10u

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

/* The original table byte is the high byte of the X speed written in state 0 of a slot started emptied (low byte 0): the table holds the
   whole speed. */
static int16_t fire_speed(unsigned i) { return (int16_t)(uint16_t)(stage10_g3_fire_speed(i) << 8); }
static int16_t away_speed(unsigned i) { return stage10_g3_away_speed(i); }
static int16_t pull_step(unsigned i) { return stage10_g3_pull_step(i); }

static void move_array(const char *field, int16_t (*at)(unsigned index, unsigned axis))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < 9u; i++)
        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", at(i << 2, 0), at(i << 2, 1));
    tg_print("\n    },\n");
}

static void emit(void)
{
    tg_frame_list("shoot_list", stage10_g3_shoot_list());
    tg_frame_list("door_list", stage10_g3_door_list());
    tg_frame_list("orbit_list", stage10_g3_orbit_list());
    tg_frame_list("away_list", stage10_g3_away_list());
    tg_frame_list("swallow_list", stage10_g3_swallow_list());
    tg_frame_list("fall_list", stage10_g3_fall_list());
    tg_print("\nconst Stage10G3Data stage10_g3_data = {\n    .shoot_list = shoot_list,\n");
    tg_i16_array("fire_speeds", 2, fire_speed);
    tg_print("    .door_list = door_list,\n    .orbit_list = orbit_list,\n    .away_list = away_list,\n"
             "    .swallow_list = swallow_list,\n");
    tg_i16_array("away_speeds", 2, away_speed);
    tg_i16_array("pull_steps", 2, pull_step);
    tg_print("    .fall_list = fall_list,\n");
    move_array("start_moves", stage10_g3_start_move);
    move_array("start_speeds", stage10_g3_start_speed);
    tg_print("};\n");
}

TG_UNIT(tg_stage10_g3, "stage10_g3_data", "data/stage10_g3_data.h", load, emit, false);
