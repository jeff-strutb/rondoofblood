/*
 * tile_script_tables.h: the stage overlays' tile scripts (the record's OverlayTileScripts, src/rondo/system/tile_script.c) as typed
 * ops. The original's scripts are bytes in the stage overlay's bank and the objects' banks, reached through a table of groups, each
 * a table of scripts; they are generated at build time for each stage that has them (tile_script_data.h,
 * tools/tablegen/gen_tile_script.c), each script as its start place and its ops to the end op ($FF), the jump op followed.
 */
#ifndef RONDO_TILE_SCRIPT_TABLES_H
#define RONDO_TILE_SCRIPT_TABLES_H

#include <stdint.h>

#include "data/video_tables.h"

/* What an op does (the original's op byte: $00 a literal word; $01-$1F a tile repeated; $20-$3F tiles ascending; $40-$5F two tiles
   alternating, the second the first plus one; $60-$7F the second the first less one; $80-$BF literal tiles; $C0-$CF the palette;
   $D0 and on (but $E0, $F0, $FE) the attribute's low nibble; $F0 next line; $FE a new map place; $FF the end). */
typedef enum TileOpKind {
    TILE_OP_LITERAL,                    /* value the tile's low byte, high its attribute byte: one entry */
    TILE_OP_REPEAT,                     /* count entries of tile `value` */
    TILE_OP_ASCENDING,                  /* count entries from tile `value` up (a byte, wrapping) */
    TILE_OP_ALTERNATE_UP,               /* count entries: tile `value`, `value` + 1, `value`... */
    TILE_OP_ALTERNATE_DOWN,             /* count entries: tile `value`, `value` - 1, `value`... */
    TILE_OP_TILES,                      /* count entries, the tiles in `tiles` */
    TILE_OP_PALETTE,                    /* the attribute's high nibble takes the low nibble of the op byte `value` */
    TILE_OP_ATTRIBUTE_LOW,              /* the attribute's low nibble takes `value` (0 to 15) */
    TILE_OP_NEXT_LINE,                  /* drawing goes on at the start of the next map line */
    TILE_OP_SET_ADDRESS,                /* a new map place `place`, which is also the line's start */
    TILE_OP_END
} TileOpKind;

typedef struct TileOp {
    uint8_t kind;                       /* a TileOpKind */
    uint16_t count;                     /* a run's entries (1 to 256) */
    uint8_t value;
    uint8_t high;
    const uint8_t *tiles;               /* TILE_OP_TILES: `count` tiles */
    MapPlace place;
    const uint8_t *kinds;               /* an op that writes entries: the terrain kind of each tile it writes (`count` of them, 1 for a literal) */
} TileOp;

typedef struct TileScript {
    MapPlace start;                     /* the map entry it draws from (the original's first two bytes) */
    const TileOp *ops;                  /* to and with TILE_OP_END */
} TileScript;

/* The script `item` of group `group` of the stage's tile scripts (the stage the game holds, g.stage). Every call of the game passes group 0;
   a call for a group or an item the stage's tables have none of stops with a message. */
const TileScript *tile_script_find(uint8_t group, uint8_t item);

#endif
