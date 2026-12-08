/*
 * hud_data.h: the stage HUD's tables as the game holds them (hud_tables.h says what each is): the schema of gen/hud_data.c, which
 * tools/tablegen writes from the disc, one table set for each stage route the game runs (index and secret flag, as StageLoad
 * takes them from g.stage). An array's length is every index its reader can give (tools/tablegen/gen_hud.c names the callers'
 * values).
 */
#ifndef RONDO_HUD_DATA_H
#define RONDO_HUD_DATA_H

#include <stdbool.h>
#include <stdint.h>

#include "data/stage_id.h"

#include "data/hud_tables.h"
#include "data/video_tables.h"

#define HUD_ROUTES 24
#define HUD_TILE_STEP_PAIRS 6           /* tile steps 0 to 10 in pairs (a step's word is by the step rounded down to even) */
#define HUD_TILE_ROWS 16                /* a row is a nibble */
#define HUD_ITEM_FRAMES 9               /* by the item in hand, 0 to 8 (system/state.h item_in_hand); the byte after the table is code */
#define HUD_WALK_STOPS 8
#define HUD_ROUTE_COUNT 2               /* a walk's route: 0 or 1 */

typedef struct HudSequence {
    uint8_t first_script, second_script, frame, list;
} HudSequence;

typedef struct HudData {
    uint8_t wave_scripts[WAVE_SCRIPTS];
    uint8_t frames_for_state[HUD_ITEM_FRAMES];
    HudSequence sequence[SEQUENCE_STEPS];
    TileWord tile_step_words[HUD_TILE_STEP_PAIRS];  /* by the step / 2 */
    uint8_t tile_rows[HUD_TILE_ROWS][TILE_ROW_ENTRIES];
    TileWord boss_flash_cells[BOSS_FLASH_CELLS];
    uint8_t boss_flash_masks[8];
    uint8_t walk_scroll_steps[HUD_ROUTE_COUNT];
    uint8_t walk_player_steps[HUD_ROUTE_COUNT];
    uint8_t walk_stop_xs[HUD_WALK_STOPS];
} HudData;

typedef struct HudRoute {
    StageId stage;                      /* the route: the stage's level, route and secret flag */
    HudData data;
} HudRoute;

extern const HudRoute hud_routes[HUD_ROUTES];

#endif
