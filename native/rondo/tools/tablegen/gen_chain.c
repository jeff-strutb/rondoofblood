/*
 * gen_chain.c: the chain's tables (src/data/chain_data.h), read with the extraction readers (read/data/chain_tables.c).
 *
 * Context: the chain (object/chain.c) runs in two routes, the ones whose dispatch names it and its look (object/stage7_chain.c:
 * overlay 0BF9; object/stage8_chain.c: overlay 0D59): stage 7 (tg_load_stage(7, false)) and stage 8 (tg_load_stage(8, false)), the
 * routes object/loop.c objects_stage_bind binds stage7_objects and stage8_objects for. Each overlay's tables lie in its objects'
 * overlay, which the route's StageLoad loads (no scene is loaded after it that these lie in). The game picks the set by the
 * overlay value the look holds (look->overlay).
 *
 * Domains: the table's own entries in the original, the same in both overlays (chain_data.h gives the reference's routine starts):
 *   chain_sway_row: 4 rows. chain_wait: 4. chain_next_state: 16 steps. chain_speed_target, chain_speed_step: 3 eases.
 *   chain_link_trail_place: 16. chain_link_turn_frames, chain_link_turn_target: 9. chain_link_launch: 9. chain_link_flicker_frame:
 *   bit & 1: 2. chain_piece_count: index % 8: 8.
 * The two frame lists (shot, firing) are single lists.
 */
#include "data/chain_tables.h"
#include "object_stages.h"
#include "tablegen.h"

typedef struct Route {
    unsigned stage;
    ObjectOverlay overlay;
} Route;

static const Route routes[] = {
    { 7, OVERLAY_SECTOR_0BF9 },
    { 8, OVERLAY_SECTOR_0D59 },
};
#define ROUTE_COUNT (sizeof routes / sizeof routes[0])
#define SWAY_ROWS 4u                    /* these counts are src/data/chain_data.h's CHAIN_* (that header says where each ends) */
#define WAITS 4u
#define STEPS 16u
#define EASES 3u
#define TRAIL_PLACES 16u
#define TURNS 9u
#define LAUNCHES 9u
#define FLICKERS 2u

static unsigned the_character;
static uint8_t the_fill;

static void load(unsigned character, uint8_t fill)
{
    the_character = character;
    the_fill = fill;
}

static ObjectOverlay overlay_now;

static uint8_t wait(unsigned i) { return chain_wait(overlay_now, i); }
static uint8_t next_state(unsigned i) { return chain_next_state(overlay_now, i); }
static uint8_t speed_target(unsigned i) { return chain_speed_target(overlay_now, i); }
static uint16_t speed_step(unsigned i) { return chain_speed_step(overlay_now, i); }
static uint8_t trail_place(unsigned i) { return chain_link_trail_place(overlay_now, i); }
static uint8_t turn_frames(unsigned i) { return chain_link_turn_frames(overlay_now, i); }
static uint8_t turn_target(unsigned i) { return chain_link_turn_target(overlay_now, i); }
static uint8_t flicker_frame(unsigned i) { return chain_link_flicker_frame(overlay_now, i); }
static uint8_t piece_count(unsigned i) { return chain_piece_count(overlay_now, i); }

static void emit_route(const Route *r)
{
    char name[48];

    tg_load_stage(r->stage, false, the_character, the_fill);
    overlay_now = r->overlay;
    snprintf(name, sizeof name, "shot_list_%s", object_stage_name(r->overlay)->stem);
    tg_frame_list(name, chain_shot_list(r->overlay));
    snprintf(name, sizeof name, "firing_list_%s", object_stage_name(r->overlay)->stem);
    tg_frame_list(name, chain_firing_list(r->overlay));
    tg_print("static const ChainTables tables_%s = {\n", object_stage_name(r->overlay)->stem);
    tg_print("    .sway_rows = {");
    for (unsigned i = 0; i < SWAY_ROWS; i++) {
        ChainSwayRow s = chain_sway_row(r->overlay, i);

        tg_print("%s{ 0x%04X, 0x%04X },", i % 4 == 0 ? "\n        " : " ", s.phase_step, s.scale);
    }
    tg_print("\n    },\n");
    tg_u8_array("waits", WAITS, wait);
    tg_u8_array("next_states", STEPS, next_state);
    tg_u8_array("speed_targets", EASES, speed_target);
    tg_u16_array("speed_steps", EASES, speed_step);
    tg_u8_array("trail_places", TRAIL_PLACES, trail_place);
    tg_u8_array("turn_frames", TURNS, turn_frames);
    tg_u8_array("turn_targets", TURNS, turn_target);
    tg_print("    .launches = {");
    for (unsigned i = 0; i < LAUNCHES; i++) {
        ChainLaunch l = chain_link_launch(r->overlay, i);

        tg_print("%s{ %d, %d },", i % 4 == 0 ? "\n        " : " ", l.vx, l.vy);
    }
    tg_print("\n    },\n");
    tg_u8_array("flicker_frames", FLICKERS, flicker_frame);
    tg_u8_array("piece_counts", CHAIN_PIECE_COUNTS, piece_count);
    tg_print("    .shot_list = shot_list_%s,\n    .firing_list = firing_list_%s,\n};\n\n", object_stage_name(r->overlay)->stem, object_stage_name(r->overlay)->stem);
}

static void emit(void)
{
    for (unsigned n = 0; n < ROUTE_COUNT; n++)
        emit_route(&routes[n]);
    tg_print("const ChainTables *const chain_tables[OBJECT_TABLES_STAGES] = {");
    for (unsigned n = 0; n < ROUTE_COUNT; n++)
        tg_print("\n    [%s] = &tables_%s,", object_stage_name(routes[n].overlay)->key, object_stage_name(routes[n].overlay)->stem);
    tg_print("\n};\n");
}

TG_UNIT(tg_chain, "chain_data", "data/chain_data.h", load, emit, false);
