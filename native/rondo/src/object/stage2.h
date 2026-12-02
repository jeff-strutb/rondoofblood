/*
 * stage2.h: stage 2's object kinds, one function for each handler its table (the objects' overlay at sector 0519, the table at
 * $AB3A) names. The files stage2_*.c hold them; stage2.c is the dispatch. A kind is added here and as a case in stage2.c.
 */
#ifndef RONDO_OBJECT_STAGE2_H
#define RONDO_OBJECT_STAGE2_H

#include "object/object.h"

void stage2_kind_17(unsigned slot);     /* @routine 051A:01D TilePieceObject051A: the tile piece, drawn by tile script */

/* wanted: the tile script a stage runs to redraw part of the map (src/rondo/system/tile_script.c DrawTileScript); weak stand-in in
   object/wanted.c until its owner converts it. */
void draw_tile_script(uint8_t item, uint8_t group);

/* stage2_triggers.c: the stage objects that wait for a hit. */
void stage2_kind_27(unsigned slot);     /* @routine 050E:2A4 StageTriggerObject */
void stage2_kind_28(unsigned slot);     /* @routine 092E:2FC StageTriggerObjectB */

#endif
