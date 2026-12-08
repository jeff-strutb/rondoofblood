/*
 * terrain_data.h: the stage's terrain as the game holds it: the schema of gen/terrain_data.c, which tools/tablegen (gen_terrain.c)
 * writes from the stage's own data. A terrain KIND is a class of tiles that behave alike on the route: a tile gets the same value
 * (attribute) in every one of the route's records of the stage lists, or the same slot of the route's one rewriter. A route's sections
 * hold their layout (which block set stands at which screen) and the sets hold their blocks' kinds, so the section's terrain is built
 * from this alone, with no picture and no camera. A record's value table says what each kind's value is while that record is the
 * stage's table (ExpandStageLists): a table reload is the record's table again.
 *
 * The world is 16 by 16 screens of 32 by 32 cells; a section's box is the bounding box of the screens its layout stores.
 */
#ifndef RONDO_TERRAIN_DATA_H
#define RONDO_TERRAIN_DATA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "data/stage_id.h"

#define TERRAIN_ROUTES 24
#define TERRAIN_SCREEN_CELLS 32u        /* a screen is 32 by 32 cells */
#define TERRAIN_SET_BLOCKS 64u          /* a block set: 8 by 8 blocks, row by row */
#define TERRAIN_BLOCK_CELLS 16u         /* a block: 4 by 4 cells, row by row */
#define TERRAIN_BLOCKS_ACROSS 8u        /* the blocks across a screen */
#define TERRAIN_BLOCK_SIDE 4u

/* The most cells a section's box holds (route 7 section 1: 12 by 15 screens) and the most kinds a route has (route 9: its kind $39
   rewrites 240 attributes, each its own kind). tools/tablegen/gen_terrain.c writes a static assert of each, so a change in the data
   stops the build. */
#define TERRAIN_GRID_CELLS 184320u
#define TERRAIN_KINDS_MAX 248u

/* The attributes the stage's objects rewrite at run time, by name; each route has at most one. A rewriter sets the value of the kinds
   whose tile stands at its attribute slots (a page and a range of indexes of the stage lists' attribute buffer), slot 0 to count - 1. */
typedef enum TerrainRewriter {
    TERRAIN_NO_REWRITER,
    TERRAIN_REWRITE_STAGE7,             /* stage 7: slot 0 the gate's wall, slots 1 to 8 the eight attributes of tiles $270 to $277 */
    TERRAIN_REWRITE_STAGE10_KEEP,       /* kind $35: 64 slots */
    TERRAIN_REWRITE_STAGE11_COPY,       /* kind $39: 240 slots */
    TERRAIN_REWRITE_STAGE12_RUSH,       /* the rush marks: 8 slots */
    TERRAIN_REWRITE_STAGE14_BLOCKS      /* the sinking block's marks: 4 slots */
} TerrainRewriter;

typedef struct TerrainSlot {
    uint8_t kind;
    uint8_t slot;
} TerrainSlot;

/* One record of the stage lists. `values` has the route's kind count of entries; `slots` are the (kind, slot) pairs the route's
   rewriter changes while this record is the table. */
typedef struct TerrainRecord {
    bool present;                       /* the game uses this record */
    const uint8_t *values;
    const TerrainSlot *slots;
    unsigned slot_count;
} TerrainRecord;

/* A section's layout: its box in screens (rows 0: the record has none, it is a table only) and the map byte of each screen in it, row by row. */
typedef struct TerrainSection {
    uint8_t origin_row, origin_column;
    uint8_t rows, columns;
    const uint8_t *screens;
} TerrainSection;

typedef struct TerrainBlock {
    uint8_t kind[TERRAIN_BLOCK_CELLS];
} TerrainBlock;

typedef struct TerrainSet {
    uint16_t block[TERRAIN_SET_BLOCKS]; /* the route's block of each of the set's 64 places */
} TerrainSet;

typedef struct TerrainRoute {
    StageId stage;
    unsigned kinds;
    uint8_t blank;                      /* the kind of the stage's empty screen (its block set 0): what lies outside every section */
    TerrainRewriter rewriter;
    unsigned rewrite_slots;
    const TerrainRecord *records;
    unsigned record_count;
    const TerrainSection *sections;
    unsigned section_count;
    const TerrainSet *sets;             /* by the screen's map byte */
    unsigned set_count;
    const TerrainBlock *blocks;
} TerrainRoute;

extern const TerrainRoute terrain_routes[TERRAIN_ROUTES];

#endif
