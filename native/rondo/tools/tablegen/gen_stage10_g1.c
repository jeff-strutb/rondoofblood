/*
 * gen_stage10_g1.c: the tables of stage 10's objects' overlay that kinds $23 to $2E read (src/data/stage10_g1_data.h), read in stage
 * 10's context (StageLoad of stage 10, not secret: the route object/loop.c objects_stage_bind binds stage10_objects for) with the
 * extraction readers (read/data/stage10_g1_tables.c). The overlay (sector 1019) is loaded by StageLoad itself, as the same overlay
 * holds the tables of stage10_tables, so no scene is loaded after it.
 */
#include "data/stage10_g1_tables.h"
#include "tablegen.h"

#define STAGE 10u
#define HALVES 2u                       /* the pieces split_in_two starts: 0 and 1 (object/stage10_g1.c) */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

/* The original table byte is the high byte of an X speed whose low byte is 0 (the scatterer only ever sets that byte, in a slot started
   emptied): the table holds the whole speed. */
static int16_t walk_speed(unsigned i) { return (int16_t)(uint16_t)(stage10_g1_walk_speed_high(i) << 8); }
static int16_t slow_step(unsigned i) { return stage10_g1_slow_step(i); }
static int16_t side_speed(unsigned i) { return stage10_g1_side_speed((uint8_t)(i << 1)); }
static int16_t leap_speed(unsigned i) { return stage10_g1_leap_speed(i); }

/* The rows of the big walker's lists the code plays (object/stage10_g1.c): every list_by_row call passes one of ROW_FIRST_LAND 0,
   ROW_CHOOSE 2, ROW_FACE_TURN 4, ROW_STAND 6, ROW_SLOW_LAND 8, ROW_WATCH_LAND $0C, ROW_LAST $0E, ROW_CHARGE $12, ROW_TURN $14, and
   leap() passes ROW_LEAP_LOW $0A or ROW_LEAP_HIGH $10 (its two calls in stage10_kind_2c). */
static bool row_reached(unsigned row)
{
    return row <= 0x14u && (row & 1u) == 0;
}

/* The start arguments the fish (kind $2D) has: the halves the big walker splits into give them (split_in_two sets start_arg from
   stage10_g1_half); the stage's object stream has no kind $2D record in any of its sections (read from the stream records of
   sections 0 to 12 of stage 10's overlay). Index: the start argument's low seven bits, as the list word is at twice it in a byte. */
static bool fish_reached(unsigned index)
{
    for (unsigned piece = 0; piece < HALVES; piece++)
        if ((stage10_g1_half(piece).start_arg & 0x7Fu) == index)
            return true;
    return false;
}

static void lists(void)
{
    char name[48];

    tg_frame_list("walk_list", stage10_g1_walk_list());
    tg_frame_list("wait_list", stage10_g1_wait_list());
    tg_frame_list("chase_list", stage10_g1_chase_list());
    tg_frame_list("spit_list", stage10_g1_spit_list());
    for (unsigned row = 0; row < 256u; row++)
        if (row_reached(row)) {
            snprintf(name, sizeof name, "row_list_%02X", row);
            tg_frame_list(name, stage10_g1_row_list((uint8_t)row));
        }
    for (unsigned i = 0; i < 2u; i++)
        if (fish_reached(i)) {
            snprintf(name, sizeof name, "fish_list_%02X", i);
            tg_frame_list(name, stage10_g1_fish_list((uint8_t)i));
        }
}

static void emit(void)
{
    lists();
    tg_print("\nconst Stage10G1Data stage10_g1_data = {\n");
    tg_i16_array("walk_speeds", 2, walk_speed);
    tg_print("    .walk_list = walk_list,\n    .wait_list = wait_list,\n");
    tg_print("    .box_offsets = {");
    for (unsigned i = 0; i < 16u; i++) {
        Stage10G1BoxOffset b = stage10_g1_box_offset(i);

        tg_print("%s{ 0x%02X, 0x%02X },", i % 8 == 0 ? "\n        " : " ", b.dx, b.dy);
    }
    tg_print("\n    },\n    .beat_speeds = {");
    for (unsigned i = 0; i < 8u; i++) {
        Stage10G1Speeds s = stage10_g1_beat_speeds((uint8_t)(i << 2));

        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", s.vx, s.vy);
    }
    tg_print("\n    },\n    .chase_list = chase_list,\n    .chase_offsets = {");
    for (unsigned i = 0; i < 8u; i++) {
        Stage10G1ChaseOffset c = stage10_g1_chase_offset(i);

        tg_print("%s{ 0x%04X, 0x%04X },", i % 4 == 0 ? "\n        " : " ", c.x, c.y);
    }
    tg_print("\n    },\n    .row_lists = {");
    for (unsigned row = 0; row < 256u; row++)
        if (row_reached(row))
            tg_print("\n        [0x%02X] = row_list_%02X,", row >> 1, row);
    tg_print("\n    },\n    .frame_boxes = {");
    for (unsigned i = 0; i < 78u; i++) {
        Stage10G1FrameBox b = stage10_g1_frame_box((uint8_t)(i + 0x25u));

        tg_print("%s{ 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X },", i % 4 == 0 ? "\n        " : " ", b.dx, b.dy, b.half_w,
                 b.half_h, b.touch_hit, b.touch_value);
    }
    tg_print("\n    },\n");
    tg_i16_array("slow_steps", 2, slow_step);
    tg_i16_array("side_speeds", 12, side_speed);
    tg_i16_array("leap_speeds", 2, leap_speed);
    tg_print("    .halves = {");
    for (unsigned piece = 0; piece < HALVES; piece++) {
        Stage10G1Half h = stage10_g1_half(piece);

        tg_print("\n        { 0x%02X, 0x%02X, %d, %d },", h.start_arg, h.count, h.vx, h.vy);
    }
    tg_print("\n    },\n    .fish_lists = {");
    for (unsigned i = 0; i < 2u; i++)
        if (fish_reached(i))
            tg_print("\n        [0x%02X] = fish_list_%02X,", i, i);
    tg_print("\n    },\n    .spit_list = spit_list,\n};\n");
}

TG_UNIT(tg_stage10_g1, "stage10_g1_data", "data/stage10_g1_data.h", load, emit, false);
