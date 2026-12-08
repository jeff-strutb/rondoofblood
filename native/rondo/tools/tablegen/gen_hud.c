/*
 * gen_hud.c: the stage HUD's tables (src/data/hud_data.h) for every stage the game runs, read with the extraction readers
 * (read/data/hud_tables.c).
 *
 * Context: the tables lie in the stage's overlay (bank 3, the code's addresses in its window), so they are those of the stage's own
 * StageLoad (tg_load_stage of its index and secret flag); the tile rows lie in the stage's second bank (relative bank $11, mapped
 * at $C000 by MapStageBanks), which the common scene (scene 5, loaded before every StageEnter: system/stage_modes.c, system/mode.c)
 * reads together with bank $10. No stage scene (the scenes StageLoad reads) writes banks $10 and $11, so tg_load_scene(5) after
 * tg_load_stage gives the game's order. The one scene loaded in a stage afterwards, the boss scene, is followed by no frame.
 * The old readers take every table at one set of overlay addresses whichever stage is loaded, so each route's table is what they
 * read in that route's context. A table is written for each route object/loop.c objects_stage_bind binds objects for: stages 0, 2,
 * 4 to 12, 14 and 16, and the secret stages 2 to 10, 12 and 14. The game picks the one of the stage it holds (g.stage).
 *
 * Domains (the callers' values; the readers' own byte arithmetic where the index is a byte):
 *   wave script: x is the wave counter's low three bits ANDed with the item ready (hud/stage_tick.c), 8 entries.
 *   frame by state: the state is g.item_in_hand, 0 to 8 (the table's nine bytes; the byte after is code): 9 entries.
 *   sequence: step is the count halved at an even count below $1A (hud/stage_sequence.c): 0 to 12, 13 entries.
 *   tile step word: the step rounded down to even indexes it. Steps used (hud/number_blend.c): 0 and 1 (stock), 1, 3, 5 with the
 *     one after (score: 1 to 6), 3 and 5 with the one after (score added), 8 and 9 with the one after (hearts: 8 to 10): the
 *     pairs 0, 2, 4, 6, 8, 10 so 6 entries by step / 2.
 *   tile row value: the row is a nibble of a byte or the constant 5, the entry is 0 to 4 (the blend's five values and the window
 *     over two rows): 16 rows of 5.
 *   boss flash cell: the cell is (wave counter & 1) + 0, 2, 4, 6 (hud/gauge.c): 0 to 7. The mask is by the step & 7: 8 entries.
 *   walks: the route is (g.exit_route - 1) & 1 (system/stage_substeps.c): the scroll and player steps have 2, the stop X is read
 *     at route + 0, 2, 4 and 6: 8 entries.
 */
#include "data/hud_tables.h"
#include "tablegen.h"

#define HUD_TILE_STEP_PAIRS 6u          /* src/data/hud_data.h */
#define HUD_TILE_ROWS 16u
#define HUD_ITEM_FRAMES 9u              /* src/data/hud_data.h: the item in hand, 0 to 8 */
#define SCENE_COMMON 5u                 /* system/mode.c: the scene loaded before every StageEnter, its banks $10 and $11 the stage's two */

typedef struct Route {
    unsigned stage;
    bool secret;
} Route;

/* The stages objects_stage_bind binds objects for. */
static const Route routes[] = {
    { 0, false }, { 2, false }, { 4, false }, { 5, false }, { 6, false }, { 7, false }, { 8, false }, { 9, false },
    { 10, false }, { 11, false }, { 12, false }, { 14, false }, { 16, false },
    { 2, true }, { 3, true }, { 4, true }, { 5, true }, { 6, true }, { 7, true }, { 8, true }, { 9, true }, { 10, true },
    { 12, true }, { 14, true },
};
#define ROUTE_COUNT (sizeof routes / sizeof routes[0])

static unsigned the_character;
static uint8_t the_fill;

static void load(unsigned character, uint8_t fill)
{
    the_character = character;
    the_fill = fill;
}

static uint8_t wave_script(unsigned i) { return hud_wave_script(i); }
static uint8_t frame_for_state(unsigned i) { return hud_frame_for_state((uint8_t)i); }
static uint8_t mask(unsigned i) { return hud_boss_flash_mask(i); }
static uint8_t scroll_step(unsigned i) { return hud_walk_scroll_step(i); }
static uint8_t player_step(unsigned i) { return hud_walk_player_step(i); }
static uint8_t stop_x(unsigned i) { return hud_walk_stop_x(i); }

static void emit(void)
{
    tg_print("const HudRoute hud_routes[HUD_ROUTES] = {\n");
    for (unsigned n = 0; n < ROUTE_COUNT; n++) {
        const Route *r = &routes[n];

        tg_load_stage(r->stage, r->secret, the_character, the_fill);
        tg_load_scene(SCENE_COMMON);
        tg_print("{ ");
        tg_stage_id(r->stage, r->secret, false);
        tg_print(", {\n");
        tg_u8_array("wave_scripts", WAVE_SCRIPTS, wave_script);
        tg_u8_array("frames_for_state", HUD_ITEM_FRAMES, frame_for_state);
        tg_print("    .sequence = {");
        for (unsigned s = 0; s < SEQUENCE_STEPS; s++)
            tg_print("\n        { 0x%02X, 0x%02X, 0x%02X, 0x%02X },", hud_sequence_first_script(s), hud_sequence_second_script(s),
                     hud_sequence_frame(s), hud_sequence_list(s));
        tg_print("\n    },\n    .tile_step_words = {");
        for (unsigned s = 0; s < HUD_TILE_STEP_PAIRS; s++) {
            TileWord t = hud_tile_step_word(s * 2u);

            tg_print(" { %u, %u },", t.tile, t.word);
        }
        tg_print(" },\n    .tile_rows = {");
        for (unsigned row = 0; row < HUD_TILE_ROWS; row++) {
            tg_print("\n        {");
            for (unsigned e = 0; e < TILE_ROW_ENTRIES; e++)
                tg_print(" 0x%02X,", hud_tile_row_value(row, e));
            tg_print(" },");
        }
        tg_print("\n    },\n    .boss_flash_cells = {");
        for (unsigned c = 0; c < BOSS_FLASH_CELLS; c++) {
            TileWord t = hud_boss_flash_cell(c);

            tg_print(" { %u, %u },", t.tile, t.word);
        }
        tg_print(" },\n");
        tg_u8_array("boss_flash_masks", 8, mask);
        tg_u8_array("walk_scroll_steps", 2, scroll_step);
        tg_u8_array("walk_player_steps", 2, player_step);
        tg_u8_array("walk_stop_xs", 8, stop_x);
        tg_print("} },\n");
    }
    tg_print("};\n");
}

TG_UNIT(tg_hud, "hud_data", "data/hud_data.h", load, emit, false);
