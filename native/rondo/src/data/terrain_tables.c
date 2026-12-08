/*
 * terrain_tables.c: the readers of the stage's terrain tables (terrain_tables.h).
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/terrain_tables.h"

static void stop(const char *what, unsigned a, unsigned b)
{
    fprintf(stderr, "rondo: terrain tables: %s %u, the route has %u\n", what, a, b);
    exit(1);
}

const TerrainRoute *terrain_route_of(StageId stage)
{
    for (unsigned i = 0; i < TERRAIN_ROUTES; i++)
        if (stage_same_route(terrain_routes[i].stage, stage))
            return &terrain_routes[i];
    fprintf(stderr, "rondo: terrain tables: no terrain for level %u%s%s\n", (unsigned)stage.level, stage.route_second ? " second route" : "",
            stage.secret ? " (secret)" : "");
    exit(1);
}

const TerrainRecord *terrain_record(const TerrainRoute *route, unsigned record)
{
    if (record >= route->record_count)
        stop("record", record, route->record_count);
    if (!route->records[record].present) {
        fprintf(stderr, "rondo: terrain tables: record %u of the stage lists is one the game does not use on this route\n", record);
        exit(1);
    }
    return &route->records[record];
}

const TerrainSection *terrain_section(const TerrainRoute *route, unsigned section)
{
    if (section >= route->section_count)
        stop("section", section, route->section_count);
    return &route->sections[section];
}

const TerrainSet *terrain_set(const TerrainRoute *route, uint8_t map)
{
    if (map >= route->set_count)
        stop("block set", map, route->set_count);
    return &route->sets[map];
}
