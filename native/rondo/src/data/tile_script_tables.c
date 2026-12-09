/*
 * tile_script_tables.c: the reader of the stage's tile scripts (tile_script_tables.h), over the scripts as the game holds them
 * (tile_script_data.h, written by tools/tablegen). They are those of the stage the game holds: g.stage's index and secret bit, as
 * StageLoad takes them.
 */
#include "data/tile_script_data.h"
#include "data/tile_script_tables.h"
#include "system/fault.h"
#include "system/stage.h"
#include "system/state.h"

/* The script a lookup gives where the tables have none: it draws nothing. */
static const TileOp no_ops[1] = { { TILE_OP_END, 0, 0, 0, NULL, { 0 }, NULL } };
static const TileScript no_script = { { 0 }, no_ops };

const TileScript *tile_script_find(uint8_t group, uint8_t item)
{
    if (group != 0)                                     /* the game's calls all pass group 0 (tools/tablegen/gen_tile_script.c) */
        fault("tile_script_find", "group", group, 1u);     /* and group 0's tables are read */
    for (unsigned i = 0; i < TILE_SCRIPT_ROUTES; i++) {
        const TileScriptRoute *route = &tile_script_routes[i];
        unsigned at = item;                             /* the item's number: the table's entry */

        if (!stage_same_route(route->stage, g.stage))
            continue;
        if (at >= route->count) {
            fault("tile_script_find", "item", at, route->count);
            return route->count != 0 ? &route->scripts[0] : &no_script;
        }
        return &route->scripts[at];
    }
    fault("tile_script_find", "level", g.stage.level, TILE_SCRIPT_ROUTES);
    return &no_script;
}
