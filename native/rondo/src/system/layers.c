/*
 * layers.c: scroll steps and the drawing of the level's blocks into the background map (layers.h).
 */
#include <string.h>

#include "data/data.h"
#include "system/layers.h"
#include "system/scene.h"
#include "system/state.h"
#include "video/video.h"

/* The first stage's camera overlay (bank 7 above the RAM base, run at $A000): its tables, by the addresses its code read them at. */
#define CAMERA_BANK 7
#define CAMERA_BASE (40u * 1024u)
#define OFFSET_TABLE 0xA780u            /* the scroll X plus an offset: low bytes of two words, then their high bytes */
#define BLOCK_BITMAPS 0xAAACu           /* a screen map byte picks 8 bytes here: the bank bit of each of the screen's 64 blocks */
#define BLOCK_NUMBERS 0xA9ECu           /* and 64 bytes here: the screen's block numbers */
#define BLOCK_BANK 0x0B                 /* the first of the two banks of block graphics, above the RAM base */
#define BLOCK_BYTES 32u                 /* a block's 16 words */
#define BLOCK_ROWS 4u
#define BLOCK_ROW_WORDS 4u
#define MAP_ROW_WORDS 64u
#define MAP_WRAP 0x0FFFu                /* the map's 4,096 words */
#define BLOCK_ROW_STEP 0x100u           /* a block row down the map: four rows of 64 words */
#define SCREEN_MASK 0x0F
#define COLUMN_COUNT_MASK 0x7F
#define COLUMN_SECOND_OFFSET 0x80
#define COLUMN_ROWS 0x40                /* blocks in a screen */
#define COLUMN_NARROW_A 0x0D            /* the camera modes with a narrow set-up */
#define COLUMN_NARROW_B 0x11
#define COLUMNS_NARROW 5
#define COLUMNS_WIDE 0x0C
#define WIDE_SHIFT 0x80
#define FIRST_COLUMN_BLOCKS 0x90
#define COLUMN_STEP 0x20
#define SECOND_SHIFT 0xC0
#define COLUMNS_SECOND 0x0F
#define EFFECT_COLUMN_BLOCKS 0xA994u    /* the second set-up's column blocks by raster effect */

static const uint8_t *camera_at(unsigned address)
{
    return data_bank(CAMERA_BANK) + (address - CAMERA_BASE);
}

/*
 * @routine 0256:180 ScrollXAddWrap
 * WHAT IT DOES: Adds A to entry X of the scroll X the game wants, and moves its screen back by two plus the carry, wrapping
 * within sixteen screens.
 */
void scroll_x_add_wrap(uint8_t amount, unsigned entry)
{
    unsigned sum = amount + g.scroll_x_lo[entry];
    unsigned screen = g.x_hi_screen[entry] + 0xFEu + (sum > 0xFF);

    g.scroll_x_lo[entry] = (uint8_t)sum;
    screen &= SCREEN_MASK;
    g.x_hi_screen[entry] = (uint8_t)screen;
    g.scroll_x_hi[entry] = (uint8_t)screen;
}

/* One axis of the scroll moved on by its step: the fraction and the low byte take the step's two bytes, and the carry and the
   step's sign (an all-zero or all-one byte) go into the high byte and the level position's screen, kept to four bits. */
static void advance(uint8_t *step_lo, const uint8_t *step_hi, uint8_t *fraction, uint8_t *low, uint8_t *high,
                    uint8_t *screen)
{
    unsigned sign = *step_hi >> 7;
    unsigned f = *step_lo + *fraction;
    unsigned l = *step_hi + *low + (f > 0xFF);
    unsigned spread = (sign ? 0xFFu : 0u) + (l > 0xFF);

    *fraction = (uint8_t)f;
    *low = (uint8_t)l;
    spread &= 0xFF;
    *high = (uint8_t)(*high + spread);
    *screen = (uint8_t)((*screen + spread) & SCREEN_MASK);
}

void scroll_x_advance(unsigned entry)
{
    advance(&g.step_x_lo[entry], &g.step_x_hi[entry], &g.scroll_x_frac[entry], &g.scroll_x_lo[entry],
            &g.scroll_x_hi[entry], &g.x_hi_screen[entry]);
}

void scroll_y_advance(unsigned entry)
{
    advance(&g.step_y_lo[entry], &g.step_y_hi[entry], &g.scroll_y_frac[entry], &g.scroll_y_lo[entry],
            &g.scroll_y_hi[entry], &g.y_hi_screen[entry]);
}

/* @routine 0255:6E2 ScreenMapAt: the level map's byte for the screen at row `row`, column `column` (the stage's buffer). */
static uint8_t screen_map(unsigned row, unsigned column)
{
    return g.stage_vram_buffer[(((row & SCREEN_MASK) << 4) | (column & SCREEN_MASK)) & 0xFF];
}

/* The two tables a screen map byte selects (SelectBlockTables): the screen's bank bits and its block numbers. */
typedef struct BlockSet {
    const uint8_t *bank_bits;
    const uint8_t *numbers;
} BlockSet;

static BlockSet block_set(uint8_t map)
{
    BlockSet set;

    set.bank_bits = camera_at((BLOCK_BITMAPS + 8u * map) & 0xFFFFu);
    set.numbers = camera_at((BLOCK_NUMBERS + 64u * map) & 0xFFFFu);
    return set;
}

/* @routine 0256:078 BitmapBitShifted: bit (index and 7) of byte index / 8 of the screen's bank bits. */
static unsigned bank_bit(const BlockSet *set, unsigned index)
{
    return (set->bank_bits[(index >> 3) & 7u] >> (index & 7u)) & 1u;
}

/*
 * @routine 0255:000 CopyTileBlockToVram
 * WHAT IT DOES: Copies one 4 by 4 tile block's sixteen words to the map, four to a row, from the block graphics, starting at map
 * word `at` and going down a row (64 words) after each four.
 */
static void copy_block(uint8_t block, unsigned bit, unsigned at)
{
    const uint8_t *source = data_bank((uint8_t)(BLOCK_BANK + bit)) + block * BLOCK_BYTES;

    for (unsigned row = 0; row < BLOCK_ROWS; row++) {
        uint16_t words[BLOCK_ROW_WORDS];

        for (unsigned i = 0; i < BLOCK_ROW_WORDS; i++) {
            const uint8_t *w = source + (row * BLOCK_ROW_WORDS + i) * 2u;

            words[i] = (uint16_t)(w[0] | w[1] << 8);
        }
        vram_write((uint16_t)((at + row * MAP_ROW_WORDS) & MAP_WRAP), words, BLOCK_ROW_WORDS);
    }
}

void draw_block_column(unsigned entry, unsigned index)
{
    const uint8_t *offset = camera_at(OFFSET_TABLE);
    unsigned count = g.column_blocks[entry] & COLUMN_COUNT_MASK;
    unsigned sum = g.scroll_x_lo[entry] + offset[index];
    unsigned x_low = sum & 0xFF;
    unsigned x_screen = (g.x_hi_screen[entry] + offset[2 + index] + (sum > 0xFF)) & SCREEN_MASK;
    unsigned y_low = g.scroll_y_lo[entry];
    unsigned y_row = g.y_hi_screen[entry];
    unsigned block_row, block_column, block_index, at, bit;
    BlockSet set;

    if (g.column_blocks[entry] & COLUMN_SECOND_OFFSET) {
        sum = y_low + offset[1];
        y_row = (y_row + offset[3] + (sum > 0xFF)) & SCREEN_MASK;
        y_low = sum & 0xFF;
    }
    block_column = ((x_screen & 1u) << 3) | (x_low >> 5);
    block_row = ((y_row & 1u) << 3) | (y_low >> 5);
    at = (block_row << 8) | (block_column << 2);
    set = block_set(screen_map(y_row, x_screen));
    block_index = (((y_low >> 5) & 7u) << 3) | (x_low >> 5);
    bit = bank_bit(&set, block_index);
    for (;;) {
        copy_block(set.numbers[block_index], bit, at);
        at = (at + BLOCK_ROW_STEP) & MAP_WRAP;
        if (--count == 0)
            return;
        block_index = (block_index + 8u) & 0xFF;
        if (block_index < COLUMN_ROWS) {
            bit = bank_bit(&set, block_index);
            continue;
        }
        y_row = (y_row + 1u) & SCREEN_MASK;                     /* on into the screen below */
        set = block_set(screen_map(y_row, x_screen));
        block_index = x_low >> 5;
        bit = bank_bit(&set, block_index);
    }
}

/* The set-ups' shared end: entry 0's X step, then `columns` columns drawn, the scroll moved on by the step after each, and one more. */
static void draw_columns_from_entry(unsigned columns)
{
    g.step_x_hi[0] = COLUMN_STEP;
    do {
        draw_block_column(0, 0);
        scroll_x_advance(0);
    } while (--columns != 0);
    draw_block_column(0, 0);
}

/*
 * @routine 0256:14C StageSetUpScroll
 * WHAT IT DOES: The section's first set-up: layer entry 0 drawn in columns of $10 blocks with the offset, five columns for the
 * narrow camera modes, else twelve with the scroll first moved back $80.
 * HOW: The column blocks of entry 0 $90; then the columns: draw_block_column and scroll_x_advance by turns, and one more.
 */
void stage_setup_scroll_first(void)
{
    unsigned columns;

    g.column_blocks[0] = FIRST_COLUMN_BLOCKS;
    if (g.camera_mode == COLUMN_NARROW_A || g.camera_mode == COLUMN_NARROW_B) {
        columns = COLUMNS_NARROW;
    } else {
        columns = COLUMNS_WIDE;
        scroll_x_add_wrap(WIDE_SHIFT, 0);
    }
    draw_columns_from_entry(columns);
}

/*
 * @routine 0256:1B1 StageSetUpScrollByEffect
 * WHAT IT DOES: The section's second set-up, when its raster effect has one: layer entry 0's column blocks from the camera overlay's
 * table by the effect, the scroll moved back $C0, its screen Y counted on but for effects 6, 7, $0C, $10 and $18, and fifteen
 * columns drawn.
 * HOW: As the first set-up's end (draw_columns_from_entry); the column count of 16 the original stored first for effects $0C,
 * $0F and $18 was overwritten by 15 before any column was drawn.
 */
void stage_setup_scroll_second(void)
{
    const uint8_t *blocks = camera_at(EFFECT_COLUMN_BLOCKS);
    unsigned effect = g.raster_effect;

    g.column_blocks[0] = blocks[effect];
    scroll_x_add_wrap(SECOND_SHIFT, 0);
    if (effect != 0x18 && effect != 0x0C && effect != 0x06 && effect != 0x07 && effect != 0x10)
        g.y_hi_screen[0]++;
    draw_columns_from_entry(COLUMNS_SECOND);
}

/*
 * @routine 0256:0D5 DrawBlockRow
 * WHAT IT DOES: Draws a row of the layer's tile blocks for scroll entry `entry`: as many blocks as entry 0's column blocks' low
 * seven bits, from the place the entry has reached (its scroll Y plus the overlay's offset of word `index`, and its scroll X,
 * plus the second offset when that byte's bit 7 is set), across the map and on into the next screen.
 */
void draw_block_row(unsigned entry, unsigned index)
{
    const uint8_t *offset = camera_at(OFFSET_TABLE);
    unsigned count = g.column_blocks[0] & COLUMN_COUNT_MASK;
    unsigned sum = g.scroll_y_lo[entry] + offset[index];
    unsigned y_low = sum & 0xFF;
    unsigned y_row = (g.y_hi_screen[entry] + offset[2 + index] + (sum > 0xFF)) & SCREEN_MASK;
    unsigned x_low = g.scroll_x_lo[entry];
    unsigned x_screen = g.x_hi_screen[entry];
    unsigned block_row, block_column, block_index, bit;
    BlockSet set;

    if (g.column_blocks[0] & COLUMN_SECOND_OFFSET) {
        sum = x_low + offset[1];
        x_screen = (x_screen + offset[3] + (sum > 0xFF)) & SCREEN_MASK;
        x_low = sum & 0xFF;
    }
    block_column = ((x_screen & 1u) << 3) | (x_low >> 5);
    block_row = ((y_row & 1u) << 3) | (y_low >> 5);
    block_index = (((y_low >> 5) & 7u) << 3) | (x_low >> 5);
    set = block_set(screen_map(y_row, x_screen));
    bit = bank_bit(&set, block_index);
    for (;;) {
        copy_block(set.numbers[block_index], bit, (block_row << 8) | ((block_column & 0x0F) << 2));
        block_column = (block_column + 1u) & 0x0F;              /* a block along the row, within the 64 words */
        if (--count == 0)
            return;
        block_index++;
        if ((block_index & 7u) != 0) {
            bit = bank_bit(&set, block_index);
            continue;
        }
        x_screen = (x_screen + 1u) & SCREEN_MASK;               /* on into the next screen */
        set = block_set(screen_map(y_row, x_screen));
        block_index = ((y_low >> 2) & 0x38u);
        bit = bank_bit(&set, block_index);
    }
}

/*
 * @routine 0256:0B4 RowDueUp
 * @routine 0256:0C7 RowDueAt
 * WHAT IT DOES: Draws the row an entry has crossed, if it has: moving up (`index` 0): when one less than its scroll Y and one less
 * than its band's have bit 5 different; else (moving down) when its scroll Y and its band's differ in bit 5.
 */
void row_due(unsigned entry, unsigned index)
{
    unsigned wanted = g.scroll_y_lo[entry];
    unsigned band = g.band_bgy_lo[entry];

    if (index == 0) {
        wanted = (wanted - 1u) & 0xFF;
        band = (band - 1u) & 0xFF;
    }
    if ((wanted ^ band) & 0x20u)
        draw_block_row(entry, index);
}

/*
 * @routine 0255:067 ClearScrollSpeeds
 * WHAT IT DOES: Stops every layer's scroll: the eight X speeds and the eight Y speeds go to zero.
 */
void scroll_speeds_clear(void)
{
    memset(g.speed_x, 0, sizeof g.speed_x);
    memset(g.speed_y, 0, sizeof g.speed_y);
}

/*
 * @routine 0255:073 ScrollSpeedsFromBands
 * WHAT IT DOES: Sets each layer's scroll speed this frame to how far the game's wanted scroll is from the band's: X and Y, for all
 * eight entries (the low bytes' difference, as a byte).
 */
void scroll_speeds_from_bands(void)
{
    for (unsigned entry = 0; entry < SCROLL_ENTRIES; entry++) {
        g.speed_x[entry] = (uint8_t)(g.scroll_x_lo[entry] - g.band_bgx_lo[entry]);
        g.speed_y[entry] = (uint8_t)(g.scroll_y_lo[entry] - g.band_bgy_lo[entry]);
    }
}

/*
 * @routine 0255:122 ScrollYFromLevelWord
 * WHAT IT DOES: Takes the level's own scroll Y word as the scroll Y the game wants: entry 0's, low byte then high.
 */
void scroll_y_from_level_word(void)
{
    g.scroll_y_lo[0] = (uint8_t)g.level_y_word;
    g.scroll_y_hi[0] = (uint8_t)(g.level_y_word >> 8);
}
