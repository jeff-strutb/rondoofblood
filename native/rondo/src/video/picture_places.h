/*
 * picture_places.h: the places of the game's own drawings in the pattern store, as tile numbers (the form the store and the engine's
 * tile sets take), defined once. A tile holds 16 words; a block of the stage's cleared pictures is 4 tiles; a row of cells in the
 * boss gauge is 8 tiles.
 */
#ifndef RONDO_PICTURE_PLACES_H
#define RONDO_PICTURE_PLACES_H

#include "data/video_places.h"

#define BLOCK_TILES 4u                  /* a cleared block: 4 tiles (64 words) */

/* The stage's tally board (system/stage_tally.c) */
#define TALLY_DIGIT_TILE 0x5D8u         /* the first ten cells' glyphs: 16 words each, 4 tiles to a row of cells, 16 to the next */
#define TALLY_CELL_TILE 0x500u          /* the other cells: eight words of a tile each, from word 8 of this tile */
#define TALLY_CELL_WORD 8u
#define TALLY_CLEAR_FIRST_TILE 0x500u   /* cleared as the board starts: 0x0E blocks, then 0x0C from the second, then 0x0A from the digits */
#define TALLY_CLEAR_FIRST_BLOCKS 0x0Eu
#define TALLY_CLEAR_SECOND_TILE 0x540u
#define TALLY_CLEAR_SECOND_BLOCKS 0x0Cu
#define TALLY_CLEAR_DIGITS_BLOCKS 0x0Au
#define TALLY_HEALTH_TENS_TILE 0x544u   /* the health's tens place, cleared below 10 */
#define TALLY_HEARTS_TENS_TILE 0x554u   /* the hearts' tens place, cleared below 10 */

/* The boss gauge (hud/gauge.c): the cells of the bar from this tile, 16 cells (words) to a tile, a row of cells 8 tiles on */
#define GAUGE_FIRST_TILE 0x7D4u
#define GAUGE_ROW_TILES 8u
#define GAUGE_SECOND_HALF_TILES 28u

/* The health bar (hud/stage_tick.c) */
#define HEALTH_BAR_FIRST_TILE 0x650u
#define HEALTH_BAR_ROW_TILES 8u

/* The stage's rows of points that dissolve the player (system/standins_done.c): a row's first point, the points 4 tiles apart */
#define DEATH_POINT_FIRST_TILE 0x608u   /* the death's rows, and Maria's dissolve */
#define DEATH_POINT_END_TILE 0x6C0u     /* the death's end row, and the kind $12 pair's */
#define DEATH_POINT_GAP_TILES 4u

/* Maria's item 4 pose (player/maria_item4.c): sixteen tiles copied from the first to the second (the row's byte never wraps: at most 0x7F) */
#define ITEM4_POSE_FROM_TILE 0x6F0u
#define ITEM4_POSE_TO_TILE 0x6C0u

/* The stage's kept pattern words: 512 words from this tile (system/stage_load.c) */
#define KEPT_FIRST_TILE 0x7E0u

/* The last 16 rows of the 64 x 64 map (rows 48 to 63) are the same video words as the patterns of tiles $C0 to $FF in the original
   ($0C00 to $0FFF). Where the reference writes one view and later reads the other, the game writes both at that site (see
   object/stage5_a.c banner_clear_area, banner_write_glyph and system/layers.c copy_block). */
#define LOW_ROWS_FIRST_ROW 48u
#define LOW_ROWS_FIRST_TILE 0xC0u
#define LOW_ROWS_COLUMNS 64u            /* a row of the 64 x 64 map */

#endif
