/*
 * tally_tables.h: what the stage's tally after the boss reads (system/stage_tally.c): whether the loaded stage overlay holds the
 * tally (the long build: StageSubModeTally12CF and its copies, the same bytes in every long build), the board's 62 cells as they
 * start, and the glyph pictures (the original read them in relative banks $10 and $11, mapped at $A000 and $C000 by MapStageBanks).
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
/* Row `row` (below 8) of cell glyph `glyph` (six bits; the picture at $BF54), and row `row` (below 16) of digit glyph `glyph` (the
   picture at $C034: the high byte, then 16 on the low byte), as the last scene loaded that holds them left them. */
uint8_t tally_cell_glyph_byte(unsigned glyph, unsigned row);
uint16_t tally_digit_glyph_word(unsigned glyph, unsigned row);
/* Says a scene was loaded: if it holds the glyph pictures, the tally shows its from now on. */
void tally_scene_loaded(uint8_t scene);

#endif
