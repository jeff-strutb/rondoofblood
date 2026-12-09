/*
 * hud_tables.c: the readers of the stage's HUD tables (hud_tables.h), over the tables as the game holds them (hud_data.h, written
 * by tools/tablegen for each stage the game runs). They are those of the stage the game holds: g.stage's index and secret bit, as
 * StageLoad takes them. Each reader takes the indexes its callers give (tools/tablegen/gen_hud.c names them); one outside them
 * is a fault (system/fault.h), and the reader reads the table's first entry.
 */
#include "data/data_internal.h"
#include "data/hud_data.h"
#include "data/hud_tables.h"
#include "system/stage.h"
#include "system/state.h"
#include "system/fault.h"


/* The tables of the stage the game holds. */
static const HudData *hud(void)
{
    for (unsigned i = 0; i < HUD_ROUTES; i++)
        if (stage_same_route(hud_routes[i].stage, g.stage))
            return &hud_routes[i].data;
    fault("hud", "level", g.stage.level, HUD_ROUTES);
    return &hud_routes[0].data;
}

uint8_t hud_wave_script(unsigned x)
{
    return hud()->wave_scripts[fault_index("hud_wave_script", "wave script", x, WAVE_SCRIPTS)];
}

uint8_t hud_frame_for_state(uint8_t state)
{
    return hud()->frames_for_state[fault_index("hud_frame_for_state", "frame for state", state, HUD_ITEM_FRAMES)];
}

uint8_t hud_sequence_first_script(unsigned step)
{
    return hud()->sequence[fault_index("hud_sequence_first_script", "sequence", step, SEQUENCE_STEPS)].first_script;
}

uint8_t hud_sequence_second_script(unsigned step)
{
    return hud()->sequence[fault_index("hud_sequence_second_script", "sequence", step, SEQUENCE_STEPS)].second_script;
}

uint8_t hud_sequence_frame(unsigned step)
{
    return hud()->sequence[fault_index("hud_sequence_frame", "sequence", step, SEQUENCE_STEPS)].frame;
}

uint8_t hud_sequence_list(unsigned step)
{
    return hud()->sequence[fault_index("hud_sequence_list", "sequence", step, SEQUENCE_STEPS)].list;
}

TileWord hud_tile_step_word(unsigned pair)
{
    return hud()->tile_step_words[fault_index("hud_tile_step_word", "tile step", pair, HUD_TILE_STEP_PAIRS)];
}

uint8_t hud_tile_row_value(unsigned row, unsigned entry)
{
    return hud()->tile_rows[fault_index("hud_tile_row_value", "tile row", row, HUD_TILE_ROWS)][fault_index("hud_tile_row_value", "tile row entry", entry, TILE_ROW_ENTRIES)];
}

TileWord hud_boss_flash_cell(unsigned index)
{
    return hud()->boss_flash_cells[fault_index("hud_boss_flash_cell", "boss flash cell", index, BOSS_FLASH_CELLS)];
}

uint8_t hud_boss_flash_mask(unsigned step)
{
    return hud()->boss_flash_masks[data_index(step, 8u, __func__)];
}

uint8_t hud_walk_scroll_step(unsigned route)
{
    return hud()->walk_scroll_steps[fault_index("hud_walk_scroll_step", "walk route", route, HUD_ROUTE_COUNT)];
}

uint8_t hud_walk_player_step(unsigned route)
{
    return hud()->walk_player_steps[fault_index("hud_walk_player_step", "walk route", route, HUD_ROUTE_COUNT)];
}

uint8_t hud_walk_stop_x(unsigned index)
{
    return hud()->walk_stop_xs[fault_index("hud_walk_stop_x", "walk stop", index, HUD_WALK_STOPS)];
}
