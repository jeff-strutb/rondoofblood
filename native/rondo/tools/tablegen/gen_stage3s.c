/*
 * gen_stage3s.c: the tables of stage 3's secret route's objects (src/data/stage3s_data.h), read in the secret route's context
 * (StageLoad of stage 3, secret: the route object/loop.c objects_stage_bind binds stage3s_objects for) with the extraction readers
 * (read/data/stage3s_tables.c). The route loads the long build of the stage overlay at $8000; these tables are in the objects'
 * overlay at $A000 and on, which that StageLoad leaves loaded.
 */
#include "data/stage3s_tables.h"
#include "tablegen.h"

#define STAGE 3u
#define BREAK_PIECES 3u                 /* object/stage3s_kinds.c: slots $3D to $3F, one piece each */

/* Each table's entry count: the table's own extent on the disc (the next table or code starts where it ends, as the dump of the overlay
   shows; the addresses are in read/data/stage3s_tables.c). */
#define BLOCKS 4u                       /* B144 to B14C and B1A2 to B1AA: the start arguments 0 to 3 of kinds $27 and $28 (the stream gives no other) */
#define SEGMENTS 22u                    /* the chain's segments (object/stage3s_chain.c); SEGMENT_FRAME BE39 to BE4F has one each */
#define SEGMENT_LAGS 21u                /* SEGMENT_LAG BE24 to BE39 and SEGMENT_LAG_SHORT BE99 to BEAE: the 22nd segment reads the byte after each */
#define HALF_SIZES 7u                   /* SEGMENT_HALF_SIZE BE4F to BE56: the frames 1 to 7 */
#define THROWN 4u                       /* THROWN_VX BFA2 to BFAA: four words, the throw starts at most four pieces (object/stage3s_chain.c) */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, true, character, fill);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
static uint16_t rising_block_y(unsigned i) { return stage3s_rising_block_y(i); }
static uint16_t level_block_y(unsigned i) { return stage3s_level_block_y(i); }
static uint8_t chain_attr_by_height(unsigned i) { return stage3s_chain_attr_by_height(i); }
static uint8_t chain_pick(unsigned i) { return stage3s_chain_pick(i); }
static int16_t chain_orbit_vx_add(unsigned i) { return stage3s_chain_orbit_vx_add(i); }
static uint8_t chain_orbit_turn(unsigned i) { return stage3s_chain_orbit_turn(i); }
static int16_t chain_shift(unsigned i) { return stage3s_chain_shift(i); }
static uint8_t chain_hitbox_by_sign(unsigned i) { return stage3s_chain_hitbox_by_sign(i); }
static uint8_t chain_leap_x(unsigned i) { return stage3s_chain_leap_x(i); }
static uint16_t chain_leap_vx(unsigned i) { return (uint16_t)(stage3s_chain_leap_vx_high(i) << 8); }
static int16_t chain_leap_vx_add(unsigned i) { return stage3s_chain_leap_vx_add(i); }
static uint8_t segment_lag(unsigned i) { return stage3s_segment_lag(i); }
static uint8_t segment_lag_short(unsigned i) { return stage3s_segment_lag_short(i); }
static uint8_t segment_frame(unsigned i) { return stage3s_segment_frame(i); }
static uint8_t segment_half_size(unsigned i) { return stage3s_segment_half_size(i); }
static uint8_t segment_lag_past(unsigned i) { return stage3s_segment_lag(SEGMENT_LAGS + i); }
static uint8_t segment_lag_short_past(unsigned i) { return stage3s_segment_lag_short(SEGMENT_LAGS + i); }
static int16_t thrown_vx(unsigned i) { return stage3s_thrown_vx(i); }

static void lists(void)
{
    char name[48];

    tg_frame_list("rising_piece_list", stage3s_rising_piece_list());
    for (unsigned i = 0; i < CHAIN_LISTS; i++) {
        snprintf(name, sizeof name, "chain_list_%u", i);
        tg_frame_list(name, stage3s_chain_list((Stage3sChainList)i));
    }
}

/* A segment's frame picks its half size by the frame less 1: every segment's frame is one of the table's seven. */
static void frames_check(void)
{
    for (unsigned i = 0; i < SEGMENTS; i++)
        if (stage3s_segment_frame(i) < 1u || stage3s_segment_frame(i) > HALF_SIZES)
            tg_fail("stage 3's segment %u has frame %u, outside the half size table's frames 1 to %u", i, stage3s_segment_frame(i), HALF_SIZES);
}

static void emit(void)
{
    frames_check();
    lists();
    tg_print("\nconst Stage3sData stage3s_data = {\n");
    tg_u16_array("rising_block_ys", BLOCKS, rising_block_y);
    tg_u16_array("level_block_ys", BLOCKS, level_block_y);
    tg_print("    .rising_piece_list = rising_piece_list,\n    .break_speeds = {");
    for (unsigned i = 0; i < BREAK_PIECES; i++)
        tg_print(" { %d, %d },", stage3s_break_vx(i), stage3s_break_vy(i));
    tg_print(" },\n");

    tg_print("    .chain_lists = {");
    for (unsigned i = 0; i < CHAIN_LISTS; i++)
        tg_print(" chain_list_%u,", i);
    tg_print(" },\n");
    tg_u8_array("chain_attr_by_height", 16, chain_attr_by_height);
    tg_u8_array("chain_picks", 8, chain_pick);
    tg_print("    .chain_orbit_places = {");
    for (unsigned side = 0; side < 2u; side++)
        tg_print(" { 0x%04X, 0x%04X },", stage3s_chain_orbit_x(side), stage3s_chain_orbit_y(side));
    tg_print(" },\n");
    tg_i16_array("chain_orbit_vx_adds", 2, chain_orbit_vx_add);
    tg_u8_array("chain_orbit_turns", 2, chain_orbit_turn);
    tg_i16_array("chain_shifts", 2, chain_shift);
    tg_print("    .chain_dives = {");
    for (unsigned pick = 0; pick < 4u; pick++)
        tg_print(" { %d, %d },", stage3s_chain_dive_vx(pick), stage3s_chain_dive_vy(pick));
    tg_print(" },\n");
    tg_u8_array("chain_hitbox_by_sign", 2, chain_hitbox_by_sign);
    tg_u8_array("chain_leap_xs", 2, chain_leap_x);
    tg_u16_array("chain_leap_vxs", 2, chain_leap_vx);
    tg_i16_array("chain_leap_vx_adds", 2, chain_leap_vx_add);
    tg_print("    .chain_patterns = {");
    for (unsigned p = 0; p < STAGE3S_CHAIN_PATTERNS; p++) {
        tg_print("\n        {");
        for (unsigned w = 0; w < STAGE3S_CHAIN_PATTERN_WORDS; w++) {
            TileWord t = stage3s_chain_pattern_word(p, w);

            tg_print("%s{ %u, %u },", w % 8 == 0 ? "\n            " : " ", t.tile, t.word);
        }
        tg_print("\n        },");
    }
    tg_print("\n    },\n");
    tg_u8_array("segment_lags", SEGMENT_LAGS, segment_lag);
    tg_u8_array("segment_lags_past", 1, segment_lag_past);
    tg_u8_array("segment_lags_short", SEGMENT_LAGS, segment_lag_short);
    tg_u8_array("segment_lags_short_past", 1, segment_lag_short_past);
    tg_u8_array("segment_frames", SEGMENTS, segment_frame);
    tg_u8_array("segment_half_sizes", HALF_SIZES, segment_half_size);
    tg_i16_array("thrown_vxs", THROWN, thrown_vx);
    tg_print("};\n");
}

TG_UNIT(tg_stage3s, "stage3s_data", "data/stage3s_data.h", load, emit, false);
