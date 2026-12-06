/*
 * gen_stage7.c: zStage 7's objects' tables (src/data/stage7_data.h), read in stage 7's context (StageLoad of stage 7, the route
 * object/loop.c objects_stage_bind binds stage7_objects for) with the extraction readers (read/data/stage7_tables.c).
 */
#include "data/stage7_tables.h"
#include "tablegen.h"

#define STAGE 7u
#define FALLING_PICK 1u                 /* object/stage7_thrown.c: the trail's pick */
#define SPAWNED_PICK 0u                 /* a thrown kind started with its own state cleared: pick 0 */
#define STAGE7_LIST_COUNT 8u              /* Stage7List's lists (src/data/stage7_data.h STAGE7_LISTS) */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
static uint8_t sink_full_height(unsigned i) { return stage7_sink_full_height(i); }
static uint8_t sink_width(unsigned i) { return stage7_sink_width(i); }
static uint8_t sink_first_drop(unsigned i) { return stage7_sink_first_drop(i); }
static int16_t shove_speed(unsigned i) { return stage7_shove_speed(i); }
static uint8_t swing_frame_step(unsigned i) { return stage7_swing_frame_step(i); }
static uint16_t thrower_wait(unsigned i) { return stage7_thrower_wait(i); }
static int16_t crawler_lunge(unsigned i) { return (int16_t)((unsigned)stage7_crawler_lunge(i) << 8); }
static int16_t crawler_walk_speed(unsigned i) { return stage7_crawler_walk_speed(i); }
static int16_t thrower_step_speed(unsigned i) { return (int16_t)((unsigned)stage7_thrower_step_speed(i) << 8); }
static uint8_t thrower_rest(unsigned i) { return stage7_thrower_rest(i); }
static int16_t thrower_leap_speed(unsigned i) { return (int16_t)((unsigned)stage7_thrower_leap_speed(i) << 8); }
static int16_t hopper_wobble(unsigned i) { return (int16_t)((unsigned)stage7_hopper_wobble(i) << 8); }
static int16_t hopper_leap_speed(unsigned i) { return stage7_hopper_leap_speed(i << 5); }
static uint8_t column_hitbox_dx(unsigned i) { return stage7_column_hitbox_dx((uint8_t)(i + 0x5Cu)); }
static int16_t column_side_step(unsigned i) { return (int16_t)((unsigned)stage7_column_side_step(i) << 8); }
static uint16_t column_wait(unsigned i) { return stage7_column_wait(i); }
static uint16_t column_steps(unsigned i) { return stage7_column_steps(i); }
static uint8_t column_throw_pick(unsigned i) { return stage7_column_throw_pick(i); }
static uint8_t column_throw_repeats(unsigned i) { return stage7_column_throw_repeats(i); }
static uint8_t column_throw_way(unsigned i) { return stage7_column_throw_way(i); }
static uint8_t column_thrown_kind(unsigned i) { return stage7_column_thrown_kind(i); }
static int16_t boxed_step(unsigned i) { return (int16_t)((unsigned)stage7_boxed_step(i) << 8); }
static uint8_t knight_faces(unsigned i) { return stage7_knight_faces_player(i) ? 1u : 0u; }
static int16_t knight_step_speed(unsigned i) { return (int16_t)((unsigned)stage7_knight_step_speed(i) << 8); }
static uint8_t knight_phase_substate(unsigned i) { return stage7_knight_phase_substate(i); }
static uint8_t knight_phase_count(unsigned i) { return stage7_knight_phase_count(i); }
static int16_t knight_slide_speed(unsigned i) { return stage7_knight_slide_speed(i); }
static int16_t knight_slide_slowing(unsigned i) { return stage7_knight_slide_slowing(i); }
static int16_t knight_hop(unsigned i) { return stage7_knight_hop_speed(i << 5); }
static uint8_t knight_air_frame(unsigned i) { return stage7_knight_air_frame(i); }
static uint8_t tile_swap_frame(unsigned i) { return stage7_tile_swap_frame(i); }
static uint8_t guard_piece_count(unsigned i) { return stage7_guard_piece_count(i); }
static uint8_t orbit_start_angle(unsigned i) { return stage7_orbit_start_angle(i); }
static uint16_t spawn_wait(unsigned i) { return stage7_spawn_wait(i); }
static uint8_t piece_count(unsigned i) { return stage7_piece_count(i); }

/* The picks kind $3D flies with (object/stage7_thrown.c): those of the column's throw picks whose thrown kind is $3D, and 0 (one
   started from the stage's list, its own state cleared). */
#define KIND_FLIER 0x3Du
static bool flight_pick(unsigned pick)
{
    if (pick == SPAWNED_PICK)
        return true;
    for (unsigned i = 0; i < 16u; i++)
        if (stage7_column_throw_pick(i) == pick && stage7_column_thrown_kind(pick) == KIND_FLIER)
            return true;
    return false;
}

/* The picks a trail (kind $3F) has: 0, as start_trail finds its slot cleared, or the falling pick kind $3E gives its trail. */
static bool trail_pick(unsigned pick)
{
    return pick == SPAWNED_PICK || pick == FALLING_PICK;
}

/* The byte offsets of the throw lists a column's pick and way reach: twice a throw pick plus a throw way, in a byte. */
static bool throw_reached(unsigned at)
{
    for (unsigned i = 0; i < 16u; i++)
        for (unsigned w = 0; w < 2u; w++)
            if ((uint8_t)((stage7_column_throw_pick(i) << 1) + stage7_column_throw_way(w)) == at)
                return true;
    return false;
}

static void pair_array(const char *field, unsigned count, void (*at)(unsigned i, unsigned *a, unsigned *b), const char *fmt)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        unsigned a, b;

        at(i, &a, &b);
        tg_print(i % 8 == 0 ? "\n        " : " ");
        tg_print(fmt, a, b);
    }
    tg_print("\n    },\n");
}

static void swing_phase(unsigned i, unsigned *a, unsigned *b)
{
    *a = stage7_swing_angle_step(i);
    *b = stage7_swing_scale(i);
}

static void crawler_box(unsigned i, unsigned *a, unsigned *b)
{
    *a = stage7_crawler_half_width((uint8_t)(i + 0x2Au));
    *b = stage7_crawler_half_height((uint8_t)(i + 0x2Au));
}

static void guard_offset(unsigned i, unsigned *a, unsigned *b)
{
    *a = (unsigned)((int)stage7_guard_offset_x(i) * 256);   /* whole pixels as a speed (8.8) */
    *b = (unsigned)((int)stage7_guard_offset_y(i) * 256);
}

static void piece_speed(unsigned i, unsigned *a, unsigned *b)
{
    *a = (unsigned)((int)stage7_piece_speed_x(i) * 256);
    *b = (unsigned)((int)stage7_piece_speed_y(i) * 256);
}

static void launch_array(const char *field, unsigned count, Stage7Launch (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage7Launch l = at(i);

        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", l.vx, l.vy);
    }
    tg_print("\n    },\n");
}

static Stage7Launch launch_speed(unsigned i) { return stage7_launch_speeds(i >> 1, i & 1u); }
static Stage7Launch knight_jump(unsigned i) { return stage7_knight_jump(i << 5); }

static void box_array(const char *field, unsigned count, Stage7Box (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage7Box b = at(i);

        tg_print("%s{ %u, %u, %u, %u },", i % 4 == 0 ? "\n        " : " ", b.dx, b.dy, b.half_w, b.half_h);
    }
    tg_print("\n    },\n");
}

static Stage7Box boxed_box(unsigned i) { return stage7_boxed_box((uint8_t)(i + 0x6Eu)); }
static Stage7Box weapon_box(unsigned i) { return stage7_knight_weapon_box(i); }

/* ---- the lists, first, as static arrays the struct points at ---- */

static void lists(void)
{
    char name[48];

    for (unsigned i = 0; i < STAGE7_LIST_COUNT; i++) {
        snprintf(name, sizeof name, "list_%u", i);
        tg_frame_list(name, stage7_list((Stage7List)i));
    }
    for (unsigned i = 0; i < 4u; i++) {
        snprintf(name, sizeof name, "thrower_list_%u", i);
        tg_frame_list(name, stage7_thrower_list((Stage7ThrowerList)i));
    }
    tg_frame_list("hopper_list", stage7_hopper_list());
    for (unsigned i = 0; i < 2u; i++) {
        snprintf(name, sizeof name, "column_stand_list_%u", i);
        tg_frame_list(name, stage7_column_stand_list(i));
        snprintf(name, sizeof name, "column_leave_list_%u", i);
        tg_frame_list(name, stage7_column_leave_list(i));
    }
    for (unsigned at = 0; at < 256u; at++)
        if (throw_reached(at)) {
            snprintf(name, sizeof name, "column_throw_list_%02X", at);
            tg_frame_list(name, stage7_column_throw_list(at >> 1, at & 1u));
        }
    for (unsigned pick = 0; pick < 128u; pick++) {
        if (flight_pick(pick)) {
            snprintf(name, sizeof name, "flight_list_%u", pick);
            tg_frame_list(name, stage7_flight_list(pick));
        }
        if (trail_pick(pick)) {
            snprintf(name, sizeof name, "trail_list_%u", pick);
            tg_frame_list(name, stage7_trail_list(pick));
        }
    }
    tg_frame_list("boxed_list", stage7_boxed_list());
    for (unsigned i = 0; i < 6u; i++) {
        snprintf(name, sizeof name, "knight_list_%u", i);
        tg_frame_list(name, stage7_knight_list((Stage7KnightList)i));
        snprintf(name, sizeof name, "wall_list_%u", i);
        tg_frame_list(name, stage7_wall_list((Stage7WallList)i));
    }
}

static void list_refs(const char *field, const char *prefix, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print(" %s_%u,", prefix, i);
    tg_print(" },\n");
}

static unsigned guard_starts(void)
{
    Stage7Start s;
    unsigned n = 0;

    tg_print("static const Stage7Start guard_starts[] = {");
    while (stage7_guard_start(n, &s)) {
        tg_print("\n    { 0x%02X, 0x%02X, 0x%02X },", s.slot, s.kind, s.start_arg);
        if (++n == 64u)
            tg_fail("stage 7's guard list has no end within 64 records");
    }
    tg_print("\n};\n");
    return n;
}

static void emit(void)
{
    unsigned starts;

    lists();
    starts = guard_starts();
    tg_print("\nconst Stage7Data stage7_data = {\n");
    tg_u8_array("sink_full_heights", 256, sink_full_height);
    tg_u8_array("sink_widths", 256, sink_width);
    tg_u8_array("sink_first_drops", 8, sink_first_drop);
    tg_i16_array("shove_speeds", 2, shove_speed);
    tg_u8_array("swing_frame_steps", 256, swing_frame_step);
    pair_array("swing_phases", 128, swing_phase, "{ 0x%02X, 0x%02X },");
    list_refs("lists", "list", STAGE7_LIST_COUNT);
    tg_u16_array("thrower_waits", 4, thrower_wait);
    tg_i16_array("crawler_lunges", 8, crawler_lunge);
    tg_i16_array("crawler_walk_speeds", 4, crawler_walk_speed);
    pair_array("crawler_boxes", 128, crawler_box, "{ 0x%02X, 0x%02X },");
    tg_print("    .crawler_pieces = {");
    for (unsigned i = 0; i < 32u; i++) {
        Stage7PieceStart p = stage7_crawler_piece(i);

        tg_print("\n        { %d, 0x%02X, %d, %d },", p.first_rise * 256, p.frame, p.vx, p.vy);
    }
    tg_print("\n    },\n");
    list_refs("thrower_lists", "thrower_list", 4);
    tg_i16_array("thrower_step_speeds", 256, thrower_step_speed);
    tg_u8_array("thrower_rests", 4, thrower_rest);
    tg_i16_array("thrower_leap_speeds", 256, thrower_leap_speed);
    tg_print("    .thrower_pieces = {");
    for (unsigned i = 0; i < 32u; i++) {
        Stage7Burst b = stage7_thrower_piece(i);

        tg_print("\n        { 0x%02X, 0x%02X, %d, %d },", b.first, b.second, b.vx, b.vy);
    }
    tg_print("\n    },\n");
    tg_i16_array("hopper_wobbles", 8, hopper_wobble);
    tg_i16_array("hopper_leap_speeds", 128, hopper_leap_speed);
    tg_print("    .hopper_list = hopper_list,\n");
    tg_u8_array("column_hitbox_dx", 256, column_hitbox_dx);
    tg_i16_array("column_side_steps", 2, column_side_step);
    tg_u16_array("column_waits", 4, column_wait);
    tg_u16_array("column_steps", 4, column_steps);
    list_refs("column_stand_lists", "column_stand_list", 2);
    tg_u8_array("column_throw_picks", 16, column_throw_pick);
    tg_u8_array("column_throw_repeats", 256, column_throw_repeats);
    tg_u8_array("column_throw_ways", 2, column_throw_way);
    tg_u8_array("column_thrown_kinds", 256, column_thrown_kind);
    tg_print("    .column_throw_lists = {");
    for (unsigned at = 0; at < 256u; at++)
        if (throw_reached(at))
            tg_print("\n        [0x%02X] = column_throw_list_%02X,", at, at);
    tg_print("\n    },\n");
    list_refs("column_leave_lists", "column_leave_list", 2);
    launch_array("launch_speeds", 64, launch_speed);
    tg_print("    .flight_lists = {");
    for (unsigned pick = 0; pick < 128u; pick++)
        if (flight_pick(pick))
            tg_print("\n        [%u] = flight_list_%u,", pick, pick);
    tg_print("\n    },\n");
    tg_i16_array("boxed_steps", 256, boxed_step);
    tg_print("    .boxed_list = boxed_list,\n");
    box_array("boxed_boxes", 64, boxed_box);
    tg_print("    .trail_lists = {");
    for (unsigned pick = 0; pick < 128u; pick++)
        if (trail_pick(pick))
            tg_print("\n        [%u] = trail_list_%u,", pick, pick);
    tg_print("\n    },\n");
    tg_u8_array("knight_faces_player", 256, knight_faces);
    list_refs("knight_lists", "knight_list", 6);
    tg_i16_array("knight_step_speeds", 256, knight_step_speed);
    tg_u8_array("knight_phase_substates", 4, knight_phase_substate);
    tg_u8_array("knight_phase_counts", 4, knight_phase_count);
    tg_i16_array("knight_slide_speeds", 128, knight_slide_speed);
    tg_i16_array("knight_slide_slowing", 128, knight_slide_slowing);
    launch_array("knight_jumps", 64, knight_jump);
    tg_i16_array("knight_hops", 128, knight_hop);
    tg_u8_array("knight_air_frames", 2, knight_air_frame);
    box_array("knight_weapon_boxes", 3, weapon_box);
    tg_print("    .tile_anim_destinations = {");
    for (unsigned r = 0; r < 8u; r++) {
        TileWord t = stage7_tile_anim_destination(r);

        tg_print(" { %u, %u },", t.tile, t.word);
    }
    tg_print(" },\n    .tile_anim_sources = {");
    for (unsigned run = 0; run < 8u; run++) {
        tg_print("\n        {");
        for (unsigned r = 0; r < 8u; r++) {
            TileWord t = stage7_tile_anim_source(run, r);

            tg_print(" { %u, %u },", t.tile, t.word);
        }
        tg_print(" },");
    }
    tg_print("\n    },\n");
    tg_u8_array("tile_swap_frames", 256, tile_swap_frame);
    list_refs("wall_lists", "wall_list", 6);
    tg_u8_array("guard_piece_counts", STAGE7_PIECE_COUNTS, guard_piece_count);
    tg_u8_array("orbit_start_angles", 256, orbit_start_angle);
    tg_u16_array("spawn_waits", 128, spawn_wait);
    tg_print("    .guard_starts = guard_starts,\n    .guard_start_count = %u,\n", starts);
    pair_array("guard_offsets", 3, guard_offset, "{ %d, %d },");
    tg_u8_array("piece_counts", STAGE7_PIECE_COUNTS, piece_count);
    pair_array("piece_speeds", STAGE7_PIECE_COUNTS, piece_speed, "{ %d, %d },");
    tg_print("};\n");
}

TG_UNIT(tg_stage7, "stage7_data", "data/stage7_data.h", load, emit, false);
