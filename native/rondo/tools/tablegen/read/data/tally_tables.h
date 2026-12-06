/*
 * tally_tables.h: what the stage's tally after the boss reads (system/stage_tally.c): whether the loaded stage overlay holds the
 * tally (the long build: StageSubModeTally12CF and its copies, the same bytes in every long build), the board's 62 cells as they
 * start, and the bytes of the glyph pictures in the stage's two banks (relative banks $10 and $11, mapped at $A000 and $C000 by
 * MapStageBanks).
 */
#ifndef RONDO_DATA_TALLY_TABLES_H
#define RONDO_DATA_TALLY_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#define TALLY_CELLS 0x3Eu               /* the board's cells */

/* True when the stage overlay is the long build, whose sub-mode 6 is the tally (12CF:33F); in the first build that entry of the
   sub-mode table is SaveAndMapStageBanks (024F:33F). */
bool tally_present(void);
/* The board's cell `cell` (below TALLY_CELLS) as it starts: a glyph number in the low six bits, 0 an empty cell (12CF:613). */
uint8_t tally_cell_start(unsigned cell);
/* A byte of the stage's banks as MapStageBanks maps them: `address` $A000 to $DFFF. */
uint8_t tally_picture_byte(uint16_t address);

#endif
