/*
 * gen_stage9.c: zStage 9's objects' tables (src/data/stage9_data.h), read in stage 9's context (StageLoad of stage 9, not secret,
 * the route object/loop.c objects_stage_bind binds stage9_objects for) with the extraction readers (read/data/stage9_tables.c). The
 * water's ripple columns and the message banner's texts lie in the stage's bank 12 (the old readers' object_bank_window), which
 * the same load maps and fills; they are read here in the same context.
 *
 * Domains. Each table holds its own entries only (its count is the table's real extent: where the next table or code starts in the
 * overlay, or the game's own range of the index: a facing is 0 or 1, a pick 0 to 3, and so on, as stage9_data.h says). The one read
 * past a table is the bell's path 0, whose entry (path - 1) in a byte reads the word at the path table's offset $FE (word 127):
 * bell_path_end_before_first. Where an index has no bound of its own, the callers give it (object/stage9*.c):
 *   shards: stage9_chain.c chain_shatter's loop, piece 0 to SHARDS less one (stride 6, so no byte count of its own);
 *   rider speeds: the row is the facing's byte (facing in a byte, the table's first row) plus 4 a hop; the hop (stage9_walkers.c
 *     Stage9Rider.act) is 0 to 4: the constants of choose_act (2, 4) and the values choose_by_distance and
 *     choose_by_distance_and_facing return (0 to 3), and the act table's own values only pick among those;
 *   ripple columns: stage9_water.c RippleSet.columns, 23 (kind $31) and 20 (kind $33), the loop bound of every call;
 *   message texts: the start argument of kind $4A, which only stage9_switch.c switch_platform starts it with: its switches
 *     counter, 0 to SWITCH_SWITCHES_MOST (3), so 4 texts; the stream of every section of the stage holds no record of kind $4A
 *     (the stage's other starts are scripts, which do not start kind $4A in the code read).
 * Lists picked by a word table: only the entries the game reaches (toss_lists from the diver's six pieces' list bytes, the diver's
 * lists 0 to 3, the hopper's hops 0 and 1, the swooper's picks 0, 1, 2 and 4: stage9_flyers.c's SwooperList, whose pick 3 is never
 * given); the rest stay NULL, and the reader stops with a message on NULL.
 */
#include "data/stage9_tables.h"
#include "tablegen.h"

#define STAGE 9u
#define BURST_PIECES 6u                 /* object/stage9_diver.c diver_burst */
#define SHARDS 11u
#define RIDER_ACTS 5u
#define MESSAGES 4u
#define SET_A_COLUMNS 23u
#define SET_B_COLUMNS 20u
#define GLYPHS_MAX 128u                 /* the longest text the extraction reads for its end pair */
#define GLYPHS 16u                      /* a message's glyphs: every text holds 16 pairs before its end pair */
#define NAME_MAX_LEN 48

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, false, character, fill);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
static uint8_t shard_frame(unsigned i) { return stage9_shard_frame(i); }
static uint8_t hanger_shed_kind(unsigned i) { return stage9_hanger_shed_kind(i); }
static int16_t walker_vx(unsigned i) { return stage9_walker_vx(i); }
static uint8_t side_wait(unsigned i) { return stage9_side_wait(i); }
static int16_t side_rise_speed(unsigned i) { return (int16_t)(uint16_t)(stage9_side_rise_high(i) << 8); }
static int16_t raft_wave_step(unsigned i) { return stage9_raft_wave_step(i); }
static uint8_t raft_bob_step(unsigned i) { return stage9_raft_bob_step(i); }
static uint16_t raft_swing_amplitude(unsigned i) { return stage9_raft_swing_amplitude(i); }
static uint16_t raft_swing_rate(unsigned i) { return stage9_raft_swing_rate(i); }
static uint16_t bell_slope(unsigned i) { return stage9_bell_slope(i); }
static uint16_t bell_path_end(unsigned i) { return stage9_bell_path_end(i); }
static uint8_t walker_height(unsigned i) { return stage9_walker_height(i); }
static uint8_t rider_act(unsigned i) { return stage9_rider_act(i); }
static uint8_t rider_frame(unsigned i) { return stage9_rider_frame(i); }
static uint8_t door_frame(unsigned i) { return stage9_door_frame(i); }
static int16_t leap_vx(unsigned i) { return stage9_leap_vx(i); }
static uint16_t diver_spot_x(unsigned i) { return stage9_diver_spot_x(i); }
/* The original table bytes are the high bytes of speeds whose low byte is 0 at every site that uses them (see the sites in
   src/object/stage9_diver.c); the table holds the whole speed. */
static int16_t diver_pace_speed(unsigned i) { return (int16_t)(uint16_t)(stage9_diver_pace_high(i) << 8); }
static int16_t diver_turn_speed(unsigned i) { return (int16_t)(uint16_t)(stage9_diver_turn_high(i) << 8); }
static int16_t diver_hop_speed(unsigned i) { return (int16_t)(uint16_t)(stage9_diver_hop_high(i) << 8); }
static int16_t diver_dive_speed(unsigned i) { return (int16_t)(uint16_t)(stage9_diver_dive_high(i) << 8); }
static int16_t diver_drift_speed(unsigned i) { return (int16_t)(uint16_t)(stage9_diver_drift_high(i) << 8); }
static uint8_t diver_wait(unsigned i) { return stage9_diver_wait(i); }
static int16_t diver_leap_speed(unsigned i) { return (int16_t)(uint16_t)(stage9_diver_leap_high(i) << 8); }
static uint8_t hopper_phase(unsigned i) { return stage9_hopper_phase(i); }
static uint8_t swooper_state(unsigned i) { return stage9_swooper_state(i); }
static int16_t swooper_pull(unsigned i) { return stage9_swooper_pull(i); }
static int16_t swooper_away(unsigned i) { return stage9_swooper_away(i); }
static uint8_t swooper_delay(unsigned i) { return stage9_swooper_delay(i); }
static uint8_t hoverer_y(unsigned i) { return stage9_hoverer_y(i); }
static uint8_t riser_weave(unsigned i) { return stage9_riser_weave(i); }
static uint8_t riser_x(unsigned i) { return stage9_riser_x(i); }
static uint8_t riser_y(unsigned i) { return stage9_riser_y(i); }
static int16_t riser_drift(unsigned i) { return stage9_riser_drift(i); }
static uint16_t riser_long_wait(unsigned i) { return stage9_riser_long_wait(i << 1); }
static int16_t riser_walk_vx(unsigned i) { return stage9_riser_walk_vx(i); }
static uint8_t riser_choice(unsigned i) { return stage9_riser_choice(i); }
static int16_t riser_slide_vx(unsigned i) { return stage9_riser_slide_vx(i); }
static int16_t riser_bounce_vy(unsigned i) { return stage9_riser_bounce_vy(i); }
static int16_t riser_drag(unsigned i) { return stage9_riser_drag(i); }
static uint16_t side_hopper_x(unsigned i) { return stage9_side_hopper_x(i); }
static int16_t side_hopper_drag(unsigned i) { return stage9_side_hopper_drag(i); }
static uint8_t switch_release_kind(unsigned i) { return stage9_switch_release_kind(i); }
static uint8_t switch_release_by_item(unsigned i) { return stage9_switch_release_by_item(i); }
static uint8_t piece_kind(unsigned i) { return stage9_piece_kind(i); }

static void list_field(const char *field, const char *name)
{
    tg_print("    .%s = %s,\n", field, name);
}

/* One list, named, as a static array, and the field that points at it. */
static void single_list(const char *name, const uint8_t *bytes)
{
    tg_frame_list(name, bytes);
}

/* ---- the lists, first, as static arrays the struct points at ---- */

static bool toss_reached(unsigned at)
{
    for (unsigned i = 0; i < BURST_PIECES; i++)
        if ((stage9_diver_piece(i).list & 0x7Fu) == at)
            return true;
    return false;
}

static bool swooper_reached(unsigned pick)
{
    return pick == 0 || pick == 1 || pick == 2 || pick == 4;     /* LIST_WATCH, LIST_FLY, LIST_RUN, LIST_GONE */
}

static void lists(void)
{
    char name[NAME_MAX_LEN];

    for (unsigned at = 0; at < 4u; at++)
        if (toss_reached(at)) {
            snprintf(name, sizeof name, "toss_list_%u", at);
            tg_frame_list(name, stage9_toss_list(at));
        }
    single_list("chain_hang_list", stage9_chain_hang_list());
    single_list("chain_end_list", stage9_chain_end_list());
    single_list("chain_swing_list", stage9_chain_swing_list());
    single_list("hanger_list", stage9_hanger_list());
    single_list("walker_list", stage9_walker_list());
    single_list("side_list", stage9_side_list());
    single_list("bell_list", stage9_bell_list());
    single_list("flyer_spin_list", stage9_flyer_spin_list());
    single_list("flyer_wait_list", stage9_flyer_wait_list());
    single_list("walker_end_list", stage9_walker_end_list());
    single_list("rider_watch_list", stage9_rider_watch_list());
    single_list("leap_list", stage9_leap_list());
    single_list("diver_pace_list_plain", stage9_diver_pace_list(false));
    single_list("diver_pace_list_argued", stage9_diver_pace_list(true));
    for (unsigned i = 0; i < 4u; i++) {
        snprintf(name, sizeof name, "diver_list_%u", i);
        tg_frame_list(name, stage9_diver_list(i));
    }
    single_list("ambusher_list", stage9_ambusher_list());
    single_list("hopper_watch_list", stage9_hopper_watch_list());
    for (unsigned i = 0; i < 2u; i++) {
        snprintf(name, sizeof name, "hopper_air_list_%u", i);
        tg_frame_list(name, stage9_hopper_air_list(i));
        snprintf(name, sizeof name, "hopper_rest_list_%u", i);
        tg_frame_list(name, stage9_hopper_rest_list(i));
    }
    for (unsigned pick = 0; pick < 5u; pick++)
        if (swooper_reached(pick)) {
            snprintf(name, sizeof name, "swooper_list_%u", pick);
            tg_frame_list(name, stage9_swooper_list(pick));
        }
    single_list("hoverer_list", stage9_hoverer_list());
    single_list("fall_clear_list", stage9_fall_clear_list());
    single_list("riser_weave_list", stage9_riser_weave_list());
    single_list("riser_rise_list", stage9_riser_rise_list());
    single_list("riser_walk_list", stage9_riser_walk_list());
    single_list("riser_spawn_list", stage9_riser_spawn_list());
    single_list("side_hopper_list", stage9_side_hopper_list());
    single_list("switch_step_list", stage9_switch_step_list());
    single_list("ring_list", stage9_ring_list());
}

/* ---- the message texts: the pairs of a text through the one whose high byte is 0 ---- */

static void texts(void)
{
    for (unsigned t = 0; t < MESSAGES; t++) {
        uint16_t place = stage9_message_text((uint8_t)t);
        unsigned n = 0;

        tg_print("static const uint16_t text_%u[] = {", t);
        for (;;) {
            uint16_t code = stage9_message_code(place);

            tg_print("%s0x%04X,", n % 8 == 0 ? "\n    " : " ", code);
            n++;
            if ((code >> 8) == 0)
                break;
            if (n >= GLYPHS_MAX)
                tg_fail("stage 9's message text %u has no end within %u glyphs", t, GLYPHS_MAX);
            place = stage9_message_next(place);
        }
        tg_print("\n};\n");
    }
}

/* ---- the printing helpers for records ---- */

static void speed_pair(unsigned i, int16_t (*vx)(unsigned), int16_t (*vy)(unsigned))
{
    tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", vx(i), vy(i));
}

static int16_t swooper_row_vx(unsigned i) { return stage9_swooper_row_vx(i); }
static int16_t swooper_row_vy(unsigned i) { return stage9_swooper_row_vy(i); }
static int16_t hoverer_swoop_vx(unsigned i) { return stage9_hoverer_swoop_vx(i); }
static int16_t hoverer_swoop_vy(unsigned i) { return stage9_hoverer_swoop_vy(i); }

static void ripple_set(const char *field, bool second, unsigned columns)
{
    tg_print("    .%s = {", field);
    for (unsigned c = 0; c < columns; c++) {
        uint16_t words[STAGE9_RIPPLE_CELLS_MAX];
        unsigned up = stage9_ripple_cells(second, true, c, words, STAGE9_RIPPLE_CELLS_MAX);

        tg_print("\n        { %d, %d, { %u, { ", (int16_t)stage9_ripple_dx(second, c), (int16_t)stage9_ripple_dy(second, c), up);
        for (unsigned i = 0; i < up; i++)
            tg_print("0x%04X, ", words[i]);
        tg_print("}, { ");
        for (unsigned i = 0; i < up; i++)
            tg_print("%u, ", tg_terrain_kind(STAGE, false, words[i] & 0x0FFFu));
        tg_print("} }, ");
        up = stage9_ripple_cells(second, false, c, words, STAGE9_RIPPLE_CELLS_MAX);
        tg_print("{ %u, { ", up);
        for (unsigned i = 0; i < up; i++)
            tg_print("0x%04X, ", words[i]);
        tg_print("}, { ");
        for (unsigned i = 0; i < up; i++)
            tg_print("%u, ", tg_terrain_kind(STAGE, false, words[i] & 0x0FFFu));
        tg_print("} } },");
    }
    tg_print("\n    },\n");
}

static void emit(void)
{
    lists();
    texts();
    tg_print("\nconst Stage9Data stage9_data = {\n");
    tg_print("    .toss_lists = {");
    for (unsigned at = 0; at < 4u; at++)
        if (toss_reached(at))
            tg_print("\n        [%u] = toss_list_%u,", at, at);
    tg_print("\n    },\n");
    list_field("chain_hang_list", "chain_hang_list");
    list_field("chain_end_list", "chain_end_list");
    list_field("chain_swing_list", "chain_swing_list");
    tg_print("    .shards = {");
    for (unsigned i = 0; i < SHARDS; i++) {
        Stage9Shard s = stage9_shard(i);

        tg_print("\n        { 0x%02X, 0x%02X, %d, %d },", s.choice, s.life, s.vx, s.vy);
    }
    tg_print("\n    },\n");
    tg_u8_array("shard_frames", SHARDS, shard_frame);
    list_field("hanger_list", "hanger_list");
    tg_u8_array("hanger_shed_kinds", 16, hanger_shed_kind);
    tg_i16_array("walker_vxs", 2, walker_vx);
    list_field("walker_list", "walker_list");
    tg_u8_array("side_waits", 4, side_wait);
    tg_i16_array("side_rise_speeds", 4, side_rise_speed);
    list_field("side_list", "side_list");
    tg_i16_array("raft_wave_steps", 16, raft_wave_step);
    tg_u8_array("raft_bob_steps", 16, raft_bob_step);
    tg_u16_array("raft_swing_amplitudes", 2, raft_swing_amplitude);
    tg_u16_array("raft_swing_rates", 2, raft_swing_rate);
    list_field("bell_list", "bell_list");
    tg_u16_array("bell_slopes", 20, bell_slope);
    tg_u16_array("bell_path_ends", 20, bell_path_end);
    /* The word the original reads for path 0 (entry (path - 1) in a byte = 255, word 127 of the table): past the 20 words, read by the game. */
    tg_print("    .bell_path_end_before_first = 0x%04X,\n", stage9_bell_path_end(127));
    list_field("flyer_spin_list", "flyer_spin_list");
    list_field("flyer_wait_list", "flyer_wait_list");
    list_field("walker_end_list", "walker_end_list");
    tg_print("    .walker_sides = { { 0x%04X, %d }, { 0x%04X, %d } },\n", stage9_walker_side_x(0), stage9_walker_side_vx(0),
             stage9_walker_side_x(1), stage9_walker_side_vx(1));
    tg_u8_array("walker_heights", 8, walker_height);
    list_field("rider_watch_list", "rider_watch_list");
    tg_u8_array("rider_acts", 16, rider_act);
    tg_print("    .rider_speeds = {");
    for (unsigned f = 0; f < 2u; f++) {
        tg_print("\n        {");
        for (unsigned a = 0; a < RIDER_ACTS; a++)
            tg_print(" { %d, %d },", stage9_rider_vx(f, a), stage9_rider_vy(f, a));
        tg_print(" },");
    }
    tg_print("\n    },\n");
    tg_u8_array("rider_frames", 2, rider_frame);
    tg_u8_array("door_frames", 4, door_frame);
    tg_i16_array("leap_vxs", 8, leap_vx);
    list_field("leap_list", "leap_list");
    tg_u16_array("diver_spots", 4, diver_spot_x);
    tg_print("    .diver_pace_lists = { diver_pace_list_plain, diver_pace_list_argued },\n");
    tg_print("    .diver_boxes = {");
    for (unsigned i = 0; i < 4u; i++)
        tg_print("%s{ 0x%02X, 0x%02X },", i % 8 == 0 ? "\n        " : " ", stage9_diver_box_dx(i), stage9_diver_box_dy(i));
    tg_print("\n    },\n");
    tg_i16_array("diver_pace_speeds", 2, diver_pace_speed);
    tg_i16_array("diver_turn_speeds", 2, diver_turn_speed);
    tg_i16_array("diver_hop_speeds", 29, diver_hop_speed);
    tg_i16_array("diver_dive_speeds", 4, diver_dive_speed);
    tg_i16_array("diver_drift_speeds", 2, diver_drift_speed);
    tg_print("    .diver_lists = { diver_list_0, diver_list_1, diver_list_2, diver_list_3 },\n");
    tg_u8_array("diver_waits", 4, diver_wait);
    tg_i16_array("diver_leap_speeds", 2, diver_leap_speed);
    tg_print("    .diver_pieces = {");
    for (unsigned i = 0; i < BURST_PIECES; i++) {
        Stage9Piece p = stage9_diver_piece(i);

        tg_print("%s{ 0x%02X, 0x%02X, %d, %d },", i % 4 == 0 ? "\n        " : " ", p.list, p.frames, p.vx, p.vy);
    }
    tg_print("\n    },\n");
    list_field("ambusher_list", "ambusher_list");
    tg_print("    .hopper_boxes = {");
    for (unsigned i = 0; i < 7u; i++) {
        Stage9Box b = stage9_hopper_box(i);

        tg_print("%s{ 0x%02X, 0x%02X, 0x%02X, 0x%02X },", i % 4 == 0 ? "\n        " : " ", b.dx, b.dy, b.half_w, b.half_h);
    }
    tg_print("\n    },\n");
    list_field("hopper_watch_list", "hopper_watch_list");
    tg_u8_array("hopper_phases", 16, hopper_phase);
    tg_print("    .hopper_air_lists = { [0] = hopper_air_list_0, [1] = hopper_air_list_1 },\n");
    tg_print("    .hopper_rest_lists = { hopper_rest_list_0, hopper_rest_list_1 },\n");
    tg_print("    .swooper_sparks = {");
    for (unsigned i = 0; i < 6u; i++) {
        Stage9Spark s = stage9_swooper_spark(i);

        tg_print("%s{ 0x%02X, 0x%02X, %d, %d },", i % 4 == 0 ? "\n        " : " ", s.wait, s.life,
                 (int)(int16_t)(uint16_t)(s.vx_high << 8), (int)(int16_t)(uint16_t)(s.vy_high << 8));
    }
    tg_print("\n    },\n    .swooper_lists = {");
    for (unsigned pick = 0; pick < 5u; pick++)
        if (swooper_reached(pick))
            tg_print("\n        [%u] = swooper_list_%u,", pick, pick);
    tg_print("\n    },\n");
    tg_u8_array("swooper_states", 16, swooper_state);
    tg_print("    .swooper_rows = {");
    for (unsigned i = 0; i < 16u; i++)
        speed_pair(i, swooper_row_vx, swooper_row_vy);
    tg_print("\n    },\n");
    tg_i16_array("swooper_pulls", 2, swooper_pull);
    tg_i16_array("swooper_aways", 2, swooper_away);
    tg_u8_array("swooper_delays", 8, swooper_delay);
    tg_print("    .hoverer_sides = { { 0x%04X, %d }, { 0x%04X, %d } },\n", stage9_hoverer_x(0), stage9_hoverer_vx(0),
             stage9_hoverer_x(1), stage9_hoverer_vx(1));
    tg_u8_array("hoverer_heights", 4, hoverer_y);
    list_field("hoverer_list", "hoverer_list");
    tg_print("    .hoverer_swoops = {");
    for (unsigned i = 0; i < 8u; i++)
        speed_pair(i, hoverer_swoop_vx, hoverer_swoop_vy);
    tg_print("\n    },\n");
    list_field("fall_clear_list", "fall_clear_list");
    tg_u8_array("riser_weaves", 4, riser_weave);
    tg_u8_array("riser_xs", 8, riser_x);
    tg_u8_array("riser_ys", 4, riser_y);
    tg_i16_array("riser_drifts", 2, riser_drift);
    tg_u16_array("riser_long_waits", 8, riser_long_wait);
    list_field("riser_weave_list", "riser_weave_list");
    list_field("riser_rise_list", "riser_rise_list");
    list_field("riser_walk_list", "riser_walk_list");
    tg_i16_array("riser_walk_vxs", 2, riser_walk_vx);
    tg_u8_array("riser_choices", 16, riser_choice);
    tg_i16_array("riser_slide_vxs", 2, riser_slide_vx);
    list_field("riser_spawn_list", "riser_spawn_list");
    tg_i16_array("riser_bounce_vys", 2, riser_bounce_vy);
    tg_i16_array("riser_drags", 2, riser_drag);
    list_field("side_hopper_list", "side_hopper_list");
    tg_u16_array("side_hopper_xs", 2, side_hopper_x);
    tg_i16_array("side_hopper_drags", 2, side_hopper_drag);
    list_field("switch_step_list", "switch_step_list");
    tg_u8_array("switch_release_kinds", MESSAGES, switch_release_kind);
    tg_u8_array("switch_release_by_item", 2, switch_release_by_item);
    ripple_set("ripple_a", false, SET_A_COLUMNS);
    ripple_set("ripple_b", true, SET_B_COLUMNS);
    tg_print("    .message_texts = {");
    for (unsigned t = 0; t < MESSAGES; t++)
        tg_print("\n        [%u] = { text_%u },", t, t);
    tg_print("\n    },\n    .message_glyph_places = {");
    for (unsigned g = 0; g < GLYPHS; g++) {
        TileWord w = stage9_message_glyph_place((uint8_t)g);

        tg_print("%s{ %u, %u },", g % 8 == 0 ? "\n        " : " ", w.tile, w.word);
    }
    tg_print("\n    },\n");
    list_field("ring_list", "ring_list");
    tg_u8_array("piece_kinds", 8, piece_kind);
    tg_print("};\n");
}

TG_UNIT(tg_stage9, "stage9_data", "data/stage9_data.h", load, emit, false);
