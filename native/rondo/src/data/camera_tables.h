/*
 * camera_tables.h: where a stage's camera overlay (the stage scene's sixth-and-on read, bank 7 at $A000) keeps the tables the layers' drawing
 * reads. The camera code is the same in every stage's overlay; the stages at overlay sectors $12CD and $10BD hold it moved a little ($389 and
 * $390 bytes on), and each overlay has its own block tables, named by the immediates of its SelectBlockTables.
 */
#ifndef RONDO_CAMERA_TABLES_H
#define RONDO_CAMERA_TABLES_H

#include <stdint.h>

typedef struct CameraTables {
    uint16_t offset_table;              /* the scroll plus an offset: low bytes of two words, then their high bytes (OFFSET_TABLE, $A780) */
    uint16_t effect_blocks;             /* the second set-up's column blocks by raster effect ($A994) */
    uint16_t bitmaps;                   /* a screen map byte picks 8 bytes here: the bank bit of each of its 64 blocks (SelectBlockTables) */
    uint16_t numbers;                   /* and 64 bytes here: its block numbers */
} CameraTables;

/* The places in the camera overlay `bank` (its 8 KB, mapped at $A000), found as the original's code reads them: the offset table and the
   effect blocks by the bytes they begin with, the block tables by the immediates of SelectBlockTables' code, which follows the offset table
   at the same distance in every copy. A bank that holds none of it gives the first stage's places. */
CameraTables camera_tables_find(const uint8_t *bank);

#endif
