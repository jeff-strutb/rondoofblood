/*
 * layers.h: the stage's background: the level's blocks drawn into the map as the camera scrolls
 * (src/rondo/system/layers.c, layer_columns.c, vram_update.c).
 *
 * The level is a grid of 16 x 16 screens (the stage's screen map); each screen is 8 x 8 blocks, a block 4 x 4 tiles
 * (16 map words) from the stage's block graphics. A scroll entry (g.scroll_*, g.x_hi_screen, ...) says where on the level
 * a layer is; a column or a row of blocks is drawn into the 64 x 64 word map where the scroll has reached.
 * Written for the first stage's overlay (the record's 0255/0256 set): its tables are in the camera overlay's bank.
 */
#ifndef RONDO_LAYERS_H
#define RONDO_LAYERS_H

#include <stdint.h>

/* @routine 0256:180 ScrollXAddWrap: adds `amount` to entry `entry`'s scroll X and moves its screen back by two plus the carry,
   wrapping within sixteen screens. */
void scroll_x_add_wrap(uint8_t amount, unsigned entry);
/* @routine 0255:6F4 AdvanceScrollX and the Y form: the entry's scroll moved on by its step. */
void scroll_x_advance(unsigned entry);
void scroll_y_advance(unsigned entry);
/*
 * @routine 0255:7A5 DrawBlockColumn
 * Draws a column of the layer's tile blocks for scroll entry `entry`: as many blocks as g.column_blocks' low seven bits,
 * from the place the entry has reached (its scroll X plus the overlay's offset of word `index`, and its scroll Y, plus the
 * second offset when the count's bit 7 is set), down the map and on into the screen below.
 */
void draw_block_column(unsigned entry, unsigned index);

/*
 * @routine 0256:0D5 DrawBlockRow
 * Draws a row of the layer's tile blocks for scroll entry `entry`, across the map from the place the scroll has reached (its scroll Y
 * plus the overlay's offset of word `index`).
 */
void draw_block_row(unsigned entry, unsigned index);
/* @routine 0256:0B4 RowDueUp, 0256:0C7 RowDueAt: draws the row the entry has crossed, if it has (`index` 0 moving up, 1 moving down). */
void row_due(unsigned entry, unsigned index);

/* @routine 0256:14C StageSetUpScroll: the section's first set-up: the first layer drawn in columns across the screen. */
void stage_setup_scroll_first(void);
void stage_setup_scroll_second(void);
/* The camera overlay of the stage just loaded: where its offset table, effect blocks and block tables lie (data/camera_tables.h); the
   stage load calls it after the stage's scenes are read. */
void layers_select(uint8_t stage);
void scroll_speeds_clear(void);
void scroll_speeds_from_bands(void);
void scroll_y_from_level_word(void);

#endif
