/*
 * gen_stage6s.c: the tables of stage 6's secret route's objects (src/data/stage6s_data.h), read in the secret route's context
 * (StageLoad of stage 6, secret: the route object/loop.c objects_stage_bind binds stage6s_objects for) with the extraction readers
 * (read/data/stage6s_tables.c). The route loads the long build of the stage overlay at $8000; these tables are in the objects'
 * overlay at $A000 and on, which that StageLoad leaves loaded.
 */
#include "data/stage6s_tables.h"
#include "tablegen.h"

#define STAGE 6u
#define WAKE_STEPS 18u                  /* the 17 steps and the end mark's row (frame $FF): the wake loop reads that frame after the last step */
#define COLLAPSE_SCRIPTS 3u             /* object/stage6s_boss.c: asked only when (frame - $48) in a byte is below 3 */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, true, character, fill);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
static uint16_t shake(unsigned i) { return stage6s_shake(i); }
static uint16_t column_shake(unsigned i) { return stage6s_column_shake(i); }
/* A speed the original wrote as its high byte alone (the whole part): the whole 8.8 value, the fraction 0 (object/stage6s_*.c give the
   proof at each writer). */
static int16_t whole_speed(uint8_t high) { return (int16_t)((uint16_t)high << 8); }
static int16_t wall_piece_vx(unsigned i) { return whole_speed(stage6s_wall_piece_vx_high(i)); }
static int16_t flame_vx(unsigned i) { return whole_speed(stage6s_flame_vx_high(i)); }
static int16_t leap_vx(unsigned i) { return whole_speed(stage6s_leap_vx_high(i)); }
static uint8_t column_frame(unsigned i) { return stage6s_column_frame(i); }
static uint8_t block_wait(unsigned i) { return stage6s_block_wait(i); }
static uint8_t boss_faces(unsigned i) { return stage6s_boss_faces((uint8_t)i); }
static uint8_t boss_damage_row(unsigned i) { return stage6s_boss_damage_row((uint8_t)i); }
static uint8_t boss_staggers(unsigned i) { return stage6s_boss_staggers((uint8_t)i); }
static int8_t boss_walk_speed(unsigned i) { return (int8_t)stage6s_boss_walk_vx_high(i); }
static uint8_t boss_walk_length(unsigned i) { return stage6s_boss_walk_length(i); }
static uint8_t boss_move_state(unsigned i) { return stage6s_boss_move_state(i); }
static uint8_t boss_move_pick(unsigned i) { return stage6s_boss_move_pick((uint8_t)i); }
static int8_t boss_charge_step(unsigned i) { return (int8_t)stage6s_boss_charge_step(i); }
static int16_t boss_charge_run_vx(unsigned i) { return whole_speed(stage6s_boss_charge_run(i)); }
static int16_t boss_stomp_hop_vx(unsigned i) { return whole_speed(stage6s_boss_stomp_hop(i)); }
static int8_t boss_jab_step(unsigned i) { return (int8_t)stage6s_boss_jab_step(i); }
static int16_t boss_struck_vx(unsigned i) { return stage6s_boss_struck_vx(i); }
static int16_t boss_stagger_vx(unsigned i) { return whole_speed(stage6s_boss_stagger_vx_high(i)); }
static int16_t boss_topple_vx(unsigned i) { return whole_speed(stage6s_boss_topple_vx_high(i)); }
static int16_t boss_throw_vx(unsigned i) { return whole_speed(stage6s_boss_throw_vx_high(i)); }
static int16_t boss_throw_vy(unsigned i) { return whole_speed(stage6s_boss_throw_vy_high(i)); }
static int16_t boss_bounce_vy(unsigned i) { return stage6s_boss_bounce_vy(i); }
static uint8_t boss_throw_count(unsigned i) { return stage6s_boss_throw_count(i); }
static uint8_t boss_collapse_script(unsigned i) { return stage6s_boss_collapse_script(i); }

static void lists(void)
{
    char name[48];

    for (unsigned i = 0; i < S6_LISTS; i++) {
        snprintf(name, sizeof name, "list_%u", i);
        tg_frame_list(name, stage6s_list((Stage6sList)i));
    }
    for (unsigned i = 0; i < S6B_LISTS; i++) {
        snprintf(name, sizeof name, "boss_list_%u", i);
        tg_frame_list(name, stage6s_boss_list((Stage6sBossList)i));
    }
}

static void hitbox_array(const char *field, Stage6sHitbox (*at)(uint8_t i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < 64u; i++) {
        Stage6sHitbox b = at((uint8_t)i);

        tg_print("%s{ %u, %u, %u, %u },", i % 4 == 0 ? "\n        " : " ", b.dx, b.dy, b.half_w, b.half_h);
    }
    tg_print("\n    },\n");
}

static void speed_array(const char *field, unsigned count, Stage6sSpeed (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage6sSpeed s = at(i);

        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", s.vx, s.vy);
    }
    tg_print("\n    },\n");
}

static void place_array(const char *field, unsigned count, MapPlace (*at)(uint8_t i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        MapPlace p = at((uint8_t)i);

        tg_print("%s{ %u, %u },", i % 8 == 0 ? "\n        " : " ", p.column, p.row);
    }
    tg_print("\n    },\n");
}

static Stage6sHitbox follower_hitbox(uint8_t i) { return stage6s_follower_hitbox(i); }
static Stage6sHitbox boss_hitbox(uint8_t i) { return stage6s_boss_hitbox(i); }
static Stage6sSpeed leap_speed(unsigned i) { return stage6s_leap_speed(i); }
static Stage6sSpeed boss_leap(unsigned i) { return stage6s_boss_leap(i); }
static MapPlace floor_place(uint8_t i) { return stage6s_floor_place(i); }
static MapPlace slam_place(uint8_t i) { return stage6s_slam_place(i); }

static void emit(void)
{
    lists();
    tg_print("\nconst Stage6sData stage6s_data = {\n    .lists = {");
    for (unsigned i = 0; i < S6_LISTS; i++)
        tg_print(" list_%u,", i);
    tg_print(" },\n    .scatters = {");
    for (unsigned i = 0; i < 24u; i++) {
        Stage6sScatter s = stage6s_scatter(i);

        tg_print("\n        { 0x%02X, %d, %d, %d, %d },", s.index, whole_speed(s.step_vx_high), whole_speed(s.step_vy_high), s.vx, s.vy);
    }
    tg_print("\n    },\n");
    tg_u16_array("shakes", 4, shake);
    tg_u16_array("column_shakes", 4, column_shake);
    tg_print("    .wall_cracks = {");
    for (unsigned i = 0; i < 3u; i++)
        tg_print("%s{ 0x%02X, 0x%02X },", i % 8 == 0 ? "\n        " : " ", stage6s_wall_dy(i), stage6s_wall_frame(i));
    tg_print("\n    },\n");
    tg_i16_array("wall_piece_vxs", 2, wall_piece_vx);
    tg_i16_array("flame_vxs", 2, flame_vx);
    tg_print("    .flame_sizes = {");
    for (unsigned i = 0; i < 2u; i++)
        tg_print("%s{ 0x%02X, 0x%02X },", i % 8 == 0 ? "\n        " : " ", stage6s_flame_half_w((uint8_t)i),
                 stage6s_flame_half_h((uint8_t)i));
    tg_print("\n    },\n");
    tg_i16_array("leap_vxs", 2, leap_vx);
    speed_array("leap_speeds", 5, leap_speed);
    hitbox_array("follower_hitboxes", follower_hitbox);
    tg_u8_array("column_frames", 2, column_frame);
    tg_u8_array("block_waits", 13, block_wait);
    tg_print("    .dissolve = {");
    for (unsigned p = 0; p < STAGE6S_DISSOLVE_PATTERNS; p++) {
        tg_print("\n        {");
        for (unsigned w = 0; w < STAGE6S_DISSOLVE_WORDS; w++) {
            TileWord t = stage6s_dissolve_word(p, w);

            tg_print("%s{ %u, %u },", w % 8 == 0 ? "\n            " : " ", t.tile, t.word);
        }
        tg_print("\n        },");
    }
    tg_print("\n    },\n");
    place_array("floor_places", 256u, floor_place);

    tg_print("    .boss_lists = {");
    for (unsigned i = 0; i < S6B_LISTS; i++)
        tg_print(" boss_list_%u,", i);
    tg_print(" },\n");
    tg_u8_array("boss_faces", 24, boss_faces);
    tg_u8_array("boss_damage_rows", 16, boss_damage_row);
    tg_u8_array("boss_staggers", 16, boss_staggers);
    hitbox_array("boss_hitboxes", boss_hitbox);
    tg_print("    .boss_wake_steps = {");
    for (unsigned i = 0; i < WAKE_STEPS; i++)
        tg_print("%s{ 0x%02X, 0x%02X, 0x%02X },", i % 4 == 0 ? "\n        " : " ", stage6s_boss_wake_frame(i),
                 stage6s_boss_wake_script(i), stage6s_boss_wake_wait(i));
    tg_print("\n    },\n");
    tg_i8_array("boss_walk_speeds", 2, boss_walk_speed);
    tg_u8_array("boss_walk_lengths", 4, boss_walk_length);
    tg_u8_array("boss_move_states", 5, boss_move_state);
    tg_u8_array("boss_move_picks", 53, boss_move_pick);
    speed_array("boss_leaps", 8, boss_leap);
    tg_i8_array("boss_charge_steps", 2, boss_charge_step);
    tg_i16_array("boss_charge_run_vxs", 2, boss_charge_run_vx);
    tg_i16_array("boss_stomp_hop_vxs", 2, boss_stomp_hop_vx);
    tg_i8_array("boss_jab_steps", 2, boss_jab_step);
    tg_i16_array("boss_struck_vxs", 2, boss_struck_vx);
    tg_i16_array("boss_stagger_vxs", 2, boss_stagger_vx);
    tg_i16_array("boss_topple_vxs", 2, boss_topple_vx);
    tg_i16_array("boss_bounce_vys", 3, boss_bounce_vy);
    tg_u8_array("boss_throw_counts", STAGE6S_BOSS_THROWS, boss_throw_count);
    tg_i16_array("boss_throw_vxs", STAGE6S_BOSS_THROWS, boss_throw_vx);
    tg_i16_array("boss_throw_vys", STAGE6S_BOSS_THROWS, boss_throw_vy);
    tg_u8_array("boss_collapse_scripts", COLLAPSE_SCRIPTS, boss_collapse_script);
    place_array("slam_places", 64u, slam_place);
    /* the terrain kinds of the tiles the stage writes into the map: the slam's mark (map word $518F, object/stage6s_boss.c slam_mark: tile
       $18F) and the burnt floor's blank entry (object/stage6s_kinds.c burn_floor: tile 0) */
    tg_print("    .slam_mark_kind = %u,\n    .floor_blank_kind = %u,\n", tg_terrain_kind(STAGE, true, 0x18Fu), tg_terrain_kind(STAGE, true, 0u));
    tg_print("};\n");
}

TG_UNIT(tg_stage6s, "stage6s_data", "data/stage6s_data.h", load, emit, false);
