/*
 * hud_tables.c: the readers of the stage's HUD tables (hud_tables.h), over the tables as the game holds them (hud_data.h, written
 * by tools/tablegen for each stage the game runs). They are those of the stage the game holds: g.stage's index and secret bit, as
 * StageLoad takes them. Each reader takes the indexes its callers give (tools/tablegen/gen_hud.c names them); one outside them
 * is a stop with a message, not a read of something else.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/hud_data.h"
#include "data/hud_tables.h"
#include "system/stage.h"
#include "system/state.h"

#define STEP_PAIR_MASK 0xFEu            /* the step's address is by the step rounded down to even */
#define WAVE_MASK 7u                    /* the boss flash's mask is by the flash's step, its low three bits */

/* The tables of the stage the game holds. */
static const HudData *hud(void)
{
    unsigned stage = g.stage & STAGE_INDEX_MASK;
    bool secret = (g.stage & STAGE_SECRET_BIT) != 0;

    for (unsigned i = 0; i < HUD_ROUTES; i++)
        if (hud_routes[i].stage == stage && hud_routes[i].secret == secret)
            return &hud_routes[i].data;
    fprintf(stderr, "rondo: the HUD has no tables for stage %u%s\n", stage, secret ? " (secret)" : "");
    exit(1);
}

/* An index a table has no entry for: an index no caller of the game gives. */
static unsigned within(unsigned index, unsigned count, const char *what)
{
    if (index >= count) {
        fprintf(stderr, "rondo: the HUD's %s has no entry %u\n", what, index);
        exit(1);
    }
    return index;
}

uint8_t hud_wave_script(unsigned x)
{
    return hud()->wave_scripts[within(x, WAVE_SCRIPTS, "wave script")];
}

uint8_t hud_frame_for_state(uint8_t state)
{
    return hud()->frames_for_state[state];
}

uint8_t hud_sequence_first_script(unsigned step)
{
    return hud()->sequence[within(step, SEQUENCE_STEPS, "sequence")].first_script;
}

uint8_t hud_sequence_second_script(unsigned step)
{
    return hud()->sequence[within(step, SEQUENCE_STEPS, "sequence")].second_script;
}

uint8_t hud_sequence_frame(unsigned step)
{
    return hud()->sequence[within(step, SEQUENCE_STEPS, "sequence")].frame;
}

uint8_t hud_sequence_list(unsigned step)
{
    return hud()->sequence[within(step, SEQUENCE_STEPS, "sequence")].list;
}

TileWord hud_tile_step_word(unsigned step)
{
    return hud()->tile_step_words[within((step & STEP_PAIR_MASK) >> 1, HUD_TILE_STEP_PAIRS, "tile step")];
}

uint8_t hud_tile_row_value(unsigned row, unsigned entry)
{
    return hud()->tile_rows[within(row, HUD_TILE_ROWS, "tile row")][within(entry, TILE_ROW_ENTRIES, "tile row entry")];
}

TileWord hud_boss_flash_cell(unsigned index)
{
    return hud()->boss_flash_cells[within(index, BOSS_FLASH_CELLS, "boss flash cell")];
}

uint8_t hud_boss_flash_mask(unsigned step)
{
    return hud()->boss_flash_masks[step & WAVE_MASK];
}

uint8_t hud_walk_scroll_step(unsigned route)
{
    return hud()->walk_scroll_steps[within(route, HUD_ROUTE_COUNT, "walk route")];
}

uint8_t hud_walk_player_step(unsigned route)
{
    return hud()->walk_player_steps[within(route, HUD_ROUTE_COUNT, "walk route")];
}

uint8_t hud_walk_stop_x(unsigned index)
{
    return hud()->walk_stop_xs[within(index, HUD_WALK_STOPS, "walk stop")];
}
