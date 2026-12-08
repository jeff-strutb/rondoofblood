/*
 * tile_script.h: the stage overlays' tile scripts: byte code that draws text and background tiles straight into the
 * map (src/rondo/system/tile_script.c).
 */
#ifndef RONDO_TILE_SCRIPT_H
#define RONDO_TILE_SCRIPT_H

#include <stdint.h>

#include "system/state.h"

/*
 * @routine 0047:44D DrawTileScript
 * Draws item `item` of group `group` of the stage's tile scripts: the stage overlay's pointer at $8014 leads to a table of
 * groups, each a table of scripts. A script starts with the map entry (counted along the rows) it draws from, then ops: a literal
 * word, a run of one tile, of rising tiles, of two alternating, literal tiles, the palette, the tile number's high bits, a
 * jump, the next map line, a new address, the end. A tile is written with the attribute the script set (it keeps it from
 * one script to the next, as the original's scratch byte did). The script's place is a ring place; the world place it means is the one
 * at `writer`, the object that draws it (terrain_grid.h): its own place in the world is where its terrain is written.
 */
void draw_tile_script(const Object *writer, uint8_t item, uint8_t group);

#endif
