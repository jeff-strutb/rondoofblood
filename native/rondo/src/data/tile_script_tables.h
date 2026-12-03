/*
 * tile_script_tables.h: where the stage overlay's tile scripts are (the record's OverlayTileScripts, src/rondo/system/tile_script.c):
 * the overlay's table of groups, each a table of scripts, and the bytes of a script, which lie in the stage overlay's bank or in the
 * objects' banks wherever the tables' pointers lead. A script is read through a TileScript, which only data/ looks inside.
 */
#ifndef RONDO_TILE_SCRIPT_TABLES_H
#define RONDO_TILE_SCRIPT_TABLES_H

#include <stdint.h>

#include "data/video_tables.h"

/* A place in a tile script: where the next byte is. Opaque outside data/. */
typedef struct TileScript {
    uint16_t at;
} TileScript;

/* The script `item` of group `group` of the stage's tile scripts (the overlay's pointer at $8014 leads to the table of groups, each a
   table of scripts), at its first byte. */
TileScript tile_script_find(uint8_t group, uint8_t item);
/* The script's next byte, and the script on past it. */
uint8_t tile_script_next(TileScript *script);
/* The script's next two bytes taken as the map entry it draws from (a script draws background tiles into the map: the stage 5 walls it
   redraws are the entries the objects read, $0331 and $0390 of the 64 wide map), low byte first. */
MapPlace tile_script_map_place(TileScript *script);
/* The script's next two bytes taken as the place the script goes on at (the jump op), which the script is moved to. */
void tile_script_jump(TileScript *script);

#endif
