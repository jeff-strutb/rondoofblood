/*
 * camera_tables.h: the stage's camera overlay's tables the layers' drawing reads (the stage scene's sixth-and-on read, bank 7 at $A000,
 * and the block graphics' banks). The camera code is the same in every stage's overlay and each overlay has its own offset table,
 * effect blocks and block tables. They are generated at build time for each stage the game runs (camera_data.h,
 * tools/tablegen/gen_camera.c) and each reader gives them for the stage the game holds (g.stage). A reader stops with a message for
 * a stage the game has no tables for.
 */
#ifndef RONDO_CAMERA_TABLES_H
#define RONDO_CAMERA_TABLES_H

#include <stdint.h>

#include "npce/npce.h"

/* The scroll offset word `index` (0 or 1) as the layers add it to a scroll position: its low and its high byte (the table holds the two
   low bytes of its two words, then their high bytes). */
typedef struct CameraOffset {
    uint8_t low, high;
} CameraOffset;
CameraOffset camera_scroll_offset(unsigned index);        /* index 0 or 1 */

/* The column blocks the second set-up of raster effect `effect` draws (the table by effect). */
uint8_t camera_effect_blocks(unsigned effect);            /* effect is the raster effect, a byte */

/* What a screen map byte selects (SelectBlockTables): the bank of each of the screen's 64 blocks as one bit each (8 bytes), and its 64 block
   numbers. */
typedef struct CameraBlockSet {
    uint8_t bank_bits[8];
    uint8_t numbers[64];
} CameraBlockSet;
CameraBlockSet camera_block_set(uint8_t map);

/* The sixteen words of block `block` of the block graphics' bank `bit` (0 or 1), as map words, row by row. */
#define CAMERA_BLOCK_WORDS 16u          /* a block is 4 x 4 map entries */
void camera_block_entries(uint8_t block, unsigned bit, npce_map_entry entries[CAMERA_BLOCK_WORDS]);

#endif
