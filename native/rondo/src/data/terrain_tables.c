/*
 * terrain_tables.c: the readers of the stage's terrain tables (terrain_tables.h).
 */
#include "data/terrain_tables.h"
#include "system/fault.h"

const TerrainRoute *terrain_route_of(StageId stage)
{
    for (unsigned i = 0; i < TERRAIN_ROUTES; i++)
        if (stage_same_route(terrain_routes[i].stage, stage))
            return &terrain_routes[i];
    fault("terrain_route_of", "level", stage.level, TERRAIN_ROUTES);
    return &terrain_routes[0];
}

const TerrainRecord *terrain_record(const TerrainRoute *route, unsigned record)
{
    record = fault_index("terrain_record", "record", record, route->record_count);
    if (!route->records[record].present) {     /* a record the game does not use on this route: the first, which every route has */
        fault("terrain_record", "record not used on the route", record, route->record_count);
        record = 0;
    }
    return &route->records[record];
}

const TerrainSection *terrain_section(const TerrainRoute *route, unsigned section)
{
    section = fault_index("terrain_section", "section", section, route->section_count);
    return &route->sections[section];
}

const TerrainSet *terrain_set(const TerrainRoute *route, uint8_t map)
{
    map = (uint8_t)fault_index("terrain_set", "block set", map, route->set_count);
    return &route->sets[map];
}
