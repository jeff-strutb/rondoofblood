/*
 * gen_stage1_end.c: stage 1's kinds $2B and $2D's tables (src/data/stage1_end_data.h), read in stage 1's context (StageLoad of stage
 * 0, not secret: both routes of stage 0 load the same scenes, 16 and 18, the route object/loop.c objects_stage_bind binds
 * stage1_objects for; the overlay at sector 0259) with the extraction readers (read/data/stage1_end_tables.c).
 */
#include "data/stage1_end_tables.h"
#include "tablegen.h"

#define STAGE 0u
#define STAGE1_FIGURES 5u               /* the figures: $B44E to $B46C, five bytes apart (src/data/stage1_end_tables.h STAGE1_FIGURES) */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
/* the whole pixels: the old readers' screen byte over the low byte */
static uint16_t figure_x(unsigned i) { return (uint16_t)(stage1_figure_x_screen(i) << 8 | stage1_figure_x_low(i)); }
static uint16_t figure_y(unsigned i) { return (uint16_t)(stage1_figure_y_screen(i) << 8 | stage1_figure_y_low(i)); }
/* the whole speeds: the old readers' high byte over a zero fraction (the objects are emptied slots at their state 0, see stage1_end.c) */
static int16_t figure_vx(unsigned i) { return (int16_t)(stage1_figure_vx_high(i) << 8); }
static int16_t figure_vy(unsigned i) { return (int16_t)(stage1_figure_vy_high(i) << 8); }
static uint8_t figure_wait(unsigned i) { return stage1_figure_wait(i); }
static uint8_t shed_count(unsigned i) { return stage1_flyer_shed_count(i); }

static void emit(void)
{
    char name[48];

    for (unsigned i = 0; i < S1F_LISTS; i++) {
        snprintf(name, sizeof name, "flyer_list_%u", i);
        tg_frame_list(name, stage1_flyer_list((Stage1FlyerList)i));
    }
    tg_print("\nconst Stage1EndData stage1_end_data = {\n");
    tg_u16_array("figure_xs", STAGE1_FIGURES, figure_x);
    tg_u16_array("figure_ys", STAGE1_FIGURES, figure_y);
    tg_i16_array("figure_vxs", STAGE1_FIGURES, figure_vx);
    tg_i16_array("figure_vys", STAGE1_FIGURES, figure_vy);
    tg_u8_array("figure_waits", STAGE1_FIGURES, figure_wait);
    tg_print("    .flyer_lists = {");
    for (unsigned i = 0; i < S1F_LISTS; i++)
        tg_print(" flyer_list_%u,", i);
    tg_print(" },\n");
    tg_u8_array("flyer_shed_counts", 8, shed_count);
    tg_print("    .flyer_shed_steps = {");
    for (unsigned i = 0; i < 8u; i++)
        tg_print(" { %d, %d },", (int)(int16_t)(stage1_flyer_shed_vx_high(i) << 8), (int)(int16_t)(stage1_flyer_shed_vy_high(i) << 8));
    tg_print(" },\n};\n");
}

TG_UNIT(tg_stage1_end, "stage1_end_data", "data/stage1_end_data.h", load, emit, false);
