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

#include <stdbool.h>
#include <stdint.h>

#include "npce/npce.h"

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
/* The stage load calls it after the stage's scenes are read; the camera's tables are those of the stage the game holds
   (data/camera_tables.h), so there is nothing to find. */
void layers_select(uint8_t stage);
void scroll_speeds_clear(void);
void scroll_speeds_from_bands(void);
void scroll_y_from_level_word(void);

/* The columns a wide picture's margins show of scroll entry `entry`'s rows, those the map does not hold yet (video/view.h). */
void columns_to_margins(unsigned entry);
/* The map entry of the level's tile at `column`, `row`, whether the map holds it or not; and the same as it stands now, with what the stage
   has changed there. */
npce_map_entry level_entry(int column, int row);
npce_map_entry level_entry_now(int column, int row);
/* The dot of the level that the map holds at its dot `x`, `y`; false when what stands there is none of the level's blocks. */
bool level_dot_of_map(int x, int y, int *level_x, int *level_y);
/* Whether the level goes on along the map's line `y` as the camera moves. If not the line shows what was drawn there at the room's start, and
   goes round. */
bool layers_line_goes_on(int y);
/* The map's entry at `column`, `row` was changed: it is changed in the level (video/video.c calls it for all but the level's own drawing). */
void level_entry_changed(unsigned column, unsigned row, npce_map_entry entry);
/* The map has been cleared: it holds none of the level's blocks. */
void layers_ring_forget(void);

#endif
