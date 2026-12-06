/*
 * tile_script_tables.c: the reader of the stage's tile scripts (tile_script_tables.h), over the scripts as the game holds them
 * (tile_script_data.h, written by tools/tablegen). They are those of the stage the game holds: g.stage's index and secret bit, as
 * StageLoad takes them.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/tile_script_data.h"
#include "data/tile_script_tables.h"
#include "system/stage.h"
#include "system/state.h"

const TileScript *tile_script_find(uint8_t group, uint8_t item)
{
    unsigned stage = g.stage & STAGE_INDEX_MASK;
    bool secret = (g.stage & STAGE_SECRET_BIT) != 0;

    if (group != 0) {                                   /* the game's calls all pass group 0 (tools/tablegen/gen_tile_script.c) */
        fprintf(stderr, "rondo: tile script group %u: only group 0 has tables\n", group);
        exit(1);
    }
    for (unsigned i = 0; i < TILE_SCRIPT_ROUTES; i++) {
        const TileScriptRoute *route = &tile_script_routes[i];
        unsigned at = (uint8_t)(item << 1) >> 1;        /* the table's word is at twice the item, in a byte: an item's low seven bits */

        if (route->stage != stage || route->secret != secret)
            continue;
        if (at >= route->count) {
            fprintf(stderr, "rondo: stage %u%s has no tile script %u\n", stage, secret ? " (secret)" : "", item);
            exit(1);
        }
        return &route->scripts[at];
    }
    fprintf(stderr, "rondo: no tile scripts for stage %u%s\n", stage, secret ? " (secret)" : "");
    exit(1);
}
