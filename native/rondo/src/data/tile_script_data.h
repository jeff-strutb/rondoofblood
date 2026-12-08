/*
 * tile_script_data.h: the stages' tile scripts as the game holds them (tile_script_tables.h says what each is): the schema of
 * gen/tile_script_data.c, which tools/tablegen writes from the disc, for each stage route the game runs (index and secret flag, as
 * StageLoad takes them from g.stage). A route's scripts are group 0's table, by item (tools/tablegen/gen_tile_script.c names the
 * domain); a route that has none has a count of 0.
 */
#ifndef RONDO_TILE_SCRIPT_DATA_H
#define RONDO_TILE_SCRIPT_DATA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "data/stage_id.h"

#include "data/tile_script_tables.h"

#define TILE_SCRIPT_ROUTES 24

typedef struct TileScriptRoute {
    StageId stage;                      /* the route: the stage's level, route and secret flag */
    unsigned count;                     /* the items */
    const TileScript *scripts;          /* by item */
} TileScriptRoute;

extern const TileScriptRoute tile_script_routes[TILE_SCRIPT_ROUTES];

#endif
