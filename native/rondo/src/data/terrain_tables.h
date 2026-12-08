/*
 * terrain_tables.h: the readers of the stage's terrain tables (terrain_data.h, written by tools/tablegen/gen_terrain.c for each stage
 * route the game runs). Each stops with a message on a route, record, section or block set the data does not have.
 */
#ifndef RONDO_TERRAIN_TABLES_H
#define RONDO_TERRAIN_TABLES_H

#include "data/stage_id.h"
#include "data/terrain_data.h"

const TerrainRoute *terrain_route_of(StageId stage);
/* The record `record` of the stage lists: one the game uses (a section's, or one its code names). */
const TerrainRecord *terrain_record(const TerrainRoute *route, unsigned record);
const TerrainSection *terrain_section(const TerrainRoute *route, unsigned section);
/* The block set of a screen's map byte. */
const TerrainSet *terrain_set(const TerrainRoute *route, uint8_t map);

#endif
