/*
 * camera_tables.h: the stage's camera overlay's tables the layers' drawing reads (the stage scene's sixth-and-on read, bank 7 at $A000).
 * The camera code is the same in every stage's overlay; the stages at overlay sectors $12CD and $10BD hold it moved a little ($389 and
 * $390 bytes on), and each overlay has its own block tables, named by the immediates of its SelectBlockTables. Where each table lies is
 * found once the stage is loaded and written only in camera_tables.c.
 */
#ifndef RONDO_CAMERA_TABLES_H
#define RONDO_CAMERA_TABLES_H

#include <stdint.h>

#include "npce/npce.h"

/* Finds the tables of the camera overlay the stage's scene just read: the offset table and the effect blocks by the bytes they begin with,
   the block tables by the immediates of SelectBlockTables' code, which follows the offset table at the same distance in every copy. An
   overlay that holds none of it gives the first stage's places. The readers below find them at their first use if this was not called. */
void camera_tables_select(void);

/* The scroll offset word `index` (0 or 1) as the layers add it to a scroll position: its low and its high byte (the table holds the two
   low bytes of its two words, then their high bytes). */
typedef struct CameraOffset {
    uint8_t low, high;
} CameraOffset;
CameraOffset camera_scroll_offset(unsigned index);

/* The column blocks the second set-up of raster effect `effect` draws (the table by effect). */
uint8_t camera_effect_blocks(unsigned effect);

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
