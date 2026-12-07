/*
 * gen_stage12s.c: zStage 12's secret route's objects' tables (src/data/stage12s_data.h), read in the secret route's context
 * (StageLoad of stage 12 with the secret flag, the route object/loop.c objects_stage_bind binds stage12s_objects for) with the
 * extraction readers (read/data/stage12s_tables.c). The route loads the long build of the stage overlay at $8000; none of these
 * tables is in it: they all lie in the objects' overlay at $A000 to $DFFF (sector 13F9).
 */
#include "data/data_internal.h"
#include "data/stage12s_tables.h"
#include "tablegen.h"

#define STAGE 12u
#define BOSS_PATTERNS 6u                /* g.stream_count is set to $0006 (object/stage12s_boss.c): patterns 0 to 5 */
#define TWIN_POINTS 9u                  /* $BBBB to $BBDE, four bytes a point, then code */
#define TWIN_DYING_COUNT 4u             /* STAGE12S_LIST_SLOTS (data/stage12s_data.h) */
#define TWIN_DYING_LISTS 0xC0B1u        /* the twins' dying lists' pointer table (stage12s_tables.c TWIN_DYING_LISTS): the lists follow it */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, true, character, fill);
}

/* The original's byte is the X speed's high byte; every site that uses it has the low byte 0 (object/stage12s_kinds.c): the whole speed. */
static int16_t scatter_step_x(unsigned i) { return (int16_t)(stage12s_scatter_step_x(i) << 8); }
static int16_t scatter_vy(unsigned i) { return stage12s_scatter_vy(i); }
static uint8_t glow_raster(unsigned i) { return stage12s_glow_raster(i); }
static int16_t boss_walk_vx(unsigned i) { return stage12s_boss_walk_vx(i); }
static int16_t boss_leap_vx(unsigned i) { return stage12s_boss_leap_vx(i); }
static int16_t boss_hop_vx(unsigned i) { return stage12s_boss_hop_vx(i); }
static uint8_t boss_roar_pick(unsigned i) { return stage12s_boss_roar_pick(i); }
static uint8_t boss_roar_sound(unsigned i) { return stage12s_boss_roar_sound(i); }
static uint8_t twin_attack_step(unsigned i) { return stage12s_twin_attack_step(i); }
static int16_t twin_dive_dx(unsigned i) { return stage12s_twin_dive_dx(i); }
static uint8_t twin_orbit_offset(unsigned i) { return stage12s_twin_orbit_offset(i); }

/* The twins (kinds $3F and $40) pick their dying list by their start argument: twin A's is 1 (object/stage12s_twins.c twin_frame),
   twin B's is the stage's list's, which the code does not bound. The table is followed by its lists (the first list's place is the
   table's end): it has as many words as lie between, the number of lists a start argument can pick. */
static unsigned dying_lists_count(void)
{
    ptrdiff_t bytes = stage12s_twin_dying_list(0) - overlay_bytes(TWIN_DYING_LISTS);

    if (bytes <= 0 || bytes > 256 || (bytes & 1) != 0)
        tg_fail("stage 12's secret route's twin dying lists do not follow their table");
    return (unsigned)bytes / 2u;
}

static void lists(unsigned dying)
{
    char name[48];

    tg_frame_list("scatter_list", stage12s_scatter_list());
    for (unsigned i = 0; i < S12B_LISTS; i++) {
        snprintf(name, sizeof name, "boss_list_%u", i);
        tg_frame_list(name, stage12s_boss_list((Stage12sBossList)i));
    }
    for (unsigned i = 0; i < S12T_LISTS; i++) {
        snprintf(name, sizeof name, "twin_list_%u", i);
        tg_frame_list(name, stage12s_twin_list((Stage12sTwinList)i));
    }
    for (unsigned a = 0; a < dying; a++) {
        snprintf(name, sizeof name, "twin_dying_list_%u", a);
        tg_frame_list(name, stage12s_twin_dying_list(a));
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
    unsigned dying = dying_lists_count();

    if (dying != TWIN_DYING_COUNT)
        tg_fail("stage 12's secret route's twin dying list table is not the four words stage12s_data.h declares");
    lists(dying);
    tg_print("\nconst Stage12sData stage12s_data = {\n");
    tg_print("    .spew_steps = {");
    for (unsigned d = 0; d < 8u; d++)
        tg_print(" { %d, %d },", (int)(int16_t)(stage12s_spew_step_x(d) << 8), (int)(int16_t)(stage12s_spew_step_y(d) << 8));
    tg_print(" },\n");
    tg_i16_array("scatter_step_x", 2, scatter_step_x);
    tg_i16_array("scatter_vy", 4, scatter_vy);
    tg_print("    .scatter_list = scatter_list,\n");
    tg_u8_array("glow_raster", 2, glow_raster);

    list_refs("boss_lists", "boss_list", S12B_LISTS);
    tg_i16_array("boss_walk_vx", 2, boss_walk_vx);
    tg_i16_array("boss_leap_vx", 2, boss_leap_vx);
    tg_i16_array("boss_hop_vx", 2, boss_hop_vx);
    tg_u8_array("boss_roar_picks", 8, boss_roar_pick);
    tg_u8_array("boss_roar_sounds", 3, boss_roar_sound);
    tg_print("    .boss_patterns = {");
    for (unsigned p = 0; p < BOSS_PATTERNS; p++) {
        tg_print("\n        {");
        for (unsigned w = 0; w < STAGE12S_BOSS_PATTERN_WORDS; w++) {
            TileWord t = stage12s_boss_pattern_word(p, w);

            tg_print("%s{ %u, %u },", w % 8 == 0 ? "\n            " : " ", t.tile, t.word);
        }
        tg_print("\n        },");
    }
    tg_print("\n    },\n");

    list_refs("twin_lists", "twin_list", S12T_LISTS);
    tg_print("    .twin_dying_lists = {");
    for (unsigned a = 0; a < dying; a++)
        tg_print("\n        [%u] = twin_dying_list_%u,", a, a);
    tg_print("\n    },\n");
    tg_print("    .twin_points = {");
    for (unsigned i = 0; i < TWIN_POINTS; i++)
        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", stage12s_twin_point_dx(i), stage12s_twin_point_dy(i));
    tg_print("\n    },\n");
    tg_u8_array("twin_attack_steps", 4, twin_attack_step);
    tg_i16_array("twin_dive_dx", 2, twin_dive_dx);
    tg_u8_array("twin_orbit_offsets", 2, twin_orbit_offset);
    tg_print("};\n");
}

TG_UNIT(tg_stage12s, "stage12s_data", "data/stage12s_data.h", load, emit, false);
