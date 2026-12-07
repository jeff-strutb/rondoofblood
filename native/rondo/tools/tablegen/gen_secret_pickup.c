/*
 * gen_secret_pickup.c: the secret stages' pickup's tables (src/data/secret_pickup_data.h), read with the extraction readers
 * (read/data/secret_pickup_tables.c).
 *
 * Context: the pickup (kind and piece) runs in the twelve routes whose dispatch names it (object/stage2s.c to stage14s.c, and
 * stage16.c: kinds $30 and $31 of stage 16's main route, which carries the secret routes' pickup): one StageLoad each
 * (tg_load_stage of the route's index and secret flag, the routes object/loop.c objects_stage_bind binds objects for), with the
 * overlay the route's dispatch passes. The tables lie in the objects' overlay, which the StageLoad loads (no scene is loaded
 * after it that these lie in). The game picks the set by the overlay value the caller passes.
 *
 * Domains:
 *   secret_piece_vx, secret_piece_vy: the pick is masked, pick & 3: 4 each.
 *   secret_pickup_pattern_word: the pattern is masked, pattern & 7: 8 patterns; the word is the erosion loop's n, 0 to 63
 *     (object/secret_pickup.c erode: SECRET_PICKUP_PATTERN_WORDS): 64 words.
 * The three lists (wait, fall, fly) are single lists.
 */
#include "data/secret_pickup_tables.h"
#include "object_stages.h"
#include "tablegen.h"

typedef struct Route {
    unsigned stage;
    bool secret;
    ObjectOverlay overlay;
} Route;

static const Route routes[] = {
    { 2, true, OVERLAY_SECTOR_05C9 },
    { 3, true, OVERLAY_SECTOR_0729 },
    { 4, true, OVERLAY_SECTOR_0889 },
    { 5, true, OVERLAY_SECTOR_09E9 },
    { 6, true, OVERLAY_SECTOR_0B49 },
    { 7, true, OVERLAY_SECTOR_0CA9 },
    { 8, true, OVERLAY_SECTOR_0E09 },
    { 9, true, OVERLAY_SECTOR_0F69 },
    { 10, true, OVERLAY_SECTOR_10C9 },
    { 12, true, OVERLAY_SECTOR_13F9 },
    { 14, true, OVERLAY_SECTOR_16C9 },
    { 16, false, OVERLAY_SECTOR_18D9 },
};
#define ROUTE_COUNT (sizeof routes / sizeof routes[0])
#define SPEEDS 4u

static unsigned the_character;
static uint8_t the_fill;
static ObjectOverlay overlay_now;

static void load(unsigned character, uint8_t fill)
{
    the_character = character;
    the_fill = fill;
}

static int16_t piece_vx(unsigned i) { return secret_piece_vx(overlay_now, i); }
static int16_t piece_vy(unsigned i) { return secret_piece_vy(overlay_now, i); }

static void emit_route(const Route *r)
{
    char name[48];

    tg_load_stage(r->stage, r->secret, the_character, the_fill);
    overlay_now = r->overlay;
    snprintf(name, sizeof name, "wait_list_%s", object_stage_name(r->overlay)->stem);
    tg_frame_list(name, secret_pickup_wait_list(r->overlay));
    snprintf(name, sizeof name, "fall_list_%s", object_stage_name(r->overlay)->stem);
    tg_frame_list(name, secret_pickup_fall_list(r->overlay));
    snprintf(name, sizeof name, "fly_list_%s", object_stage_name(r->overlay)->stem);
    tg_frame_list(name, secret_piece_fly_list(r->overlay));
    tg_print("static const SecretPickupTables tables_%s = {\n", object_stage_name(r->overlay)->stem);
    tg_print("    .wait_list = wait_list_%s,\n    .fall_list = fall_list_%s,\n    .fly_list = fly_list_%s,\n", object_stage_name(r->overlay)->stem, object_stage_name(r->overlay)->stem,
             object_stage_name(r->overlay)->stem);
    tg_i16_array("piece_vx", SPEEDS, piece_vx);
    tg_i16_array("piece_vy", SPEEDS, piece_vy);
    tg_print("    .pattern_words = {");
    for (unsigned pattern = 0; pattern < SECRET_PICKUP_PATTERNS; pattern++) {
        tg_print("\n        {");
        for (unsigned word = 0; word < SECRET_PICKUP_PATTERN_WORDS; word++) {
            TileWord t = secret_pickup_pattern_word(r->overlay, pattern, word);

            tg_print("%s{ %u, %u },", word % 4 == 0 ? "\n            " : " ", t.tile, t.word);
        }
        tg_print("\n        },");
    }
    tg_print("\n    },\n};\n\n");
}

static void emit(void)
{
    for (unsigned n = 0; n < ROUTE_COUNT; n++)
        emit_route(&routes[n]);
    tg_print("const SecretPickupTables *const secret_pickup_tables[OBJECT_TABLES_STAGES] = {");
    for (unsigned n = 0; n < ROUTE_COUNT; n++)
        tg_print("\n    [%s] = &tables_%s,", object_stage_name(routes[n].overlay)->key, object_stage_name(routes[n].overlay)->stem);
    tg_print("\n};\n");
}

TG_UNIT(tg_secret_pickup, "secret_pickup_data", "data/secret_pickup_data.h", load, emit, false);
