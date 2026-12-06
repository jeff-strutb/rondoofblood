/*
 * gen_stage10.c: the tables of stage 10's objects' overlay that no kind group owns (src/data/stage10_data.h), read in stage 10's
 * context (StageLoad of stage 10, not secret: the route object/loop.c objects_stage_bind binds stage10_objects for) with the
 * extraction readers (read/data/stage10_tables.c). The overlay (sector 1019) is loaded by StageLoad itself, so no scene is loaded
 * after it.
 */
#include "data/stage10_tables.h"
#include "tablegen.h"

#define STAGE 10u

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

static uint8_t burst_next_kind(unsigned i) { return stage10_burst_next_kind(i); }
static uint8_t shift_limit(unsigned i) { return stage10_shift_limit(i); }
static uint8_t shift_first_script(unsigned i) { return stage10_shift_first_script(i); }

static void emit(void)
{
    tg_print("const Stage10Data stage10_data = {\n");
    tg_u8_array("burst_next_kinds", 8, burst_next_kind);
    tg_u8_array("shift_limits", 256, shift_limit);
    tg_u8_array("shift_first_scripts", 256, shift_first_script);
    tg_print("};\n");
}

TG_UNIT(tg_stage10, "stage10_data", "data/stage10_data.h", load, emit, false);
