/*
 * layers.c: scroll steps and the drawing of the level's blocks into the background map (layers.h).
 */
#include <string.h>

#include "data/camera_tables.h"
#include "object/banner.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/layers.h"
#include "system/state.h"
#include "video/picture_places.h"
#include "video/video.h"
#include "video/view.h"
#include "world/place.h"

#define BLOCK_ROWS 4u
#define SCREEN_TILES 32u                /* a screen of the level is 32 tiles each way, and the level 16 screens */
#define LEVEL_TILES 512u
#define BLOCK_ROW_WORDS 4u
#define MAP_ROWS 64u                    /* the stage's map is 64 tiles across and 64 rows */
#define BLOCK_ROW_STEP 4u               /* a block row down the map: four tile rows */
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

/* The level position (the level's screen and the pixel within it, scroll_level_x / _y) moved on by an offset word: the original added the
   offset's low byte to the pixel within the screen and its high byte, with the carry out of that add, to the screen. As one sum of the
   whole position and the whole offset word: (screen + high + carry) * 256 + ((pixel + low) mod 256), the carry being (pixel + low) / 256,
   which is 0 or 1 as both are bytes. Same screen and pixel on every input; the screen is then kept to four bits. */
static unsigned level_moved(unsigned level, uint16_t offset)
{
    return level + offset;
}

#define LEVEL_SCREEN(level) (((level) / 0x100u) & SCREEN_MASK)  /* the screen of a moved position, kept to four bits */
#define LEVEL_PIXEL(level) ((level) % 0x100u)                   /* its pixel within the screen */

/*
 * @routine 0256:180 ScrollXAddWrap
 * WHAT IT DOES: Adds A to entry X of the scroll X the game wants, and moves its screen back by two plus the carry, wrapping
 * within sixteen screens.
 * HOW: The original added A to the pixel's byte and $FE (two screens back) plus the carry to the screen byte, then kept the screen to four
 * bits. The whole level position plus A plus $FE00 is that sum: its screen byte is screen + $FE + carry and its low byte (pixel + A) mod 256.
 */
void scroll_x_add_wrap(uint8_t amount, unsigned entry)
{
    unsigned moved = scroll_level_x(entry) + amount + 0xFE00u;

    g.x_hi_screen[entry] = (uint8_t)LEVEL_SCREEN(moved);
    /* the whole pixel (screen over the pixel within it) written at once, the fraction kept as the original left it */
    g.scroll_x[entry] = scroll_with_px(g.scroll_x[entry], (uint16_t)(moved % 0x1000u));
}

/* One axis of the scroll moved on by its step: the 16.8 position takes the 8.8 step (its sign carried into the high byte), and the
   level position's screen takes what the high byte took, kept to four bits. */
static void advance(uint32_t *position, int16_t step, uint8_t *screen)
{
    uint32_t before = *position;
    uint32_t after = (before + (uint32_t)(int32_t)step) & OBJ_POS_MASK;
    unsigned spread = (uint8_t)(scroll_screen(after) - scroll_screen(before));

    *position = after;
    *screen = (uint8_t)((*screen + spread) & SCREEN_MASK);
}

/*
 * @routine 10C6:284 AdvanceScrollXB
 * @routine 12D6:27D AdvanceScrollXC
 */
void scroll_x_advance(unsigned entry)
{
    advance(&g.scroll_x[entry], g.step_x[entry], &g.x_hi_screen[entry]);
}

/*
 * @routine 0725:729 AdvanceScrollY
 * @routine 10C6:2B9 AdvanceScrollYB
 */
void scroll_y_advance(unsigned entry)
{
    advance(&g.scroll_y[entry], g.step_y[entry], &g.y_hi_screen[entry]);
}

/* @routine 0255:6E2 ScreenMapAt: the level map's byte for the screen at row `row`, column `column` (the stage's buffer).
   @routine 10C6:272 ScreenMapAtB */
static uint8_t screen_map(unsigned row, unsigned column)
{
    return g.screen_map[row & SCREEN_MASK][column & SCREEN_MASK];
}

/* The two tables a screen map byte selects (SelectBlockTables): the screen's bank bits and its block numbers. */
typedef CameraBlockSet BlockSet;

/* ---- the ring's blocks, for a wide picture ----
   The map is a ring of 16 by 16 blocks. The original draws a column of blocks each time the scroll crosses into one, 32 dots past the
   screen's edge. A wide picture shows more of the level than the ring has room for. So each place of the ring remembers which of the
   level's blocks it holds: the picture finds by it where in the level a line of the map is, and takes what is past the ring from the level
   itself. What the stage has changed (a broken wall) is remembered by its place in the level and stays changed, in the ring or out of it.
   The ring is kept full about the screen, so that what changes near its edges changes where it stands. */
#define RING_BLOCKS 16u
#define BLOCK_DOTS 32

typedef struct RingBlock {
    bool held;
    uint8_t column, row;                /* the level's block: 16 screens of 8 each way */
} RingBlock;

static RingBlock ring[RING_BLOCKS][RING_BLOCKS];
STATE_KEEP(ring);

#define RING_MARGIN 96                  /* so far past the screen's edges the ring is full: 14 or 15 of its 16 blocks */
#define LEVEL_BLOCKS 128u               /* the level's blocks each way */
#define CHANGED_MOST 2048u

/* An entry the stage has changed. */
typedef struct Changed {
    uint16_t column, row;               /* the level's tile */
    npce_map_entry entry;
} Changed;

static Changed changed[CHANGED_MOST];
STATE_KEEP(changed);
static unsigned changed_count;
STATE_KEEP(changed_count);
static uint8_t block_changed[LEVEL_BLOCKS][LEVEL_BLOCKS / 8u];      /* a bit for each block with any of them in it */
STATE_KEEP(block_changed);
static bool row_goes_on[RING_BLOCKS];   /* the camera draws on along the row of blocks */
STATE_KEEP(row_goes_on);
static bool drawing_level;              /* what is written to the map now is the level's own */

static bool any_changed(unsigned column, unsigned row)
{
    unsigned block = column / BLOCK_ROW_WORDS;

    return changed_count != 0 && (block_changed[row / BLOCK_ROWS][block / 8u] >> (block % 8u) & 1u) != 0;
}

static Changed *changed_at(unsigned column, unsigned row)
{
    if (any_changed(column, row))
        for (unsigned i = 0; i < changed_count; i++)
            if (changed[i].column == column && changed[i].row == row)
                return &changed[i];
    return NULL;
}

/* The ring's place that has the map's entry `column`, `row`. */
static const RingBlock *ring_at(unsigned column, unsigned row)
{
    return &ring[row / BLOCK_ROWS % RING_BLOCKS][column / BLOCK_ROW_WORDS % RING_BLOCKS];
}

void level_entry_changed(unsigned column, unsigned row, npce_map_entry entry)
{
    const RingBlock *at = ring_at(column, row);
    unsigned x = at->column * BLOCK_ROW_WORDS + column % BLOCK_ROW_WORDS, y = at->row * BLOCK_ROWS + row % BLOCK_ROWS;
    Changed *c;

    if (drawing_level || view_margin() == 0 || !at->held)
        return;
    c = changed_at(x, y);
    if (!c) {
        c = &changed[fault_index("level_entry_changed", "changed entry", changed_count, CHANGED_MOST)];
        if (changed_count < CHANGED_MOST)
            changed_count++;
        block_changed[y / BLOCK_ROWS][x / BLOCK_ROW_WORDS / 8u] |= (uint8_t)(1u << (x / BLOCK_ROW_WORDS % 8u));
    }
    *c = (Changed){ (uint16_t)x, (uint16_t)y, entry };
}

bool layers_line_goes_on(int y)
{
    return row_goes_on[(unsigned)y / BLOCK_DOTS % RING_BLOCKS];
}

bool level_dot_of_map(int x, int y, int *level_x, int *level_y)
{
    const RingBlock *at = ring_at((unsigned)x / 8u, (unsigned)y / 8u);

    *level_x = at->column * BLOCK_DOTS + x % BLOCK_DOTS;
    *level_y = at->row * BLOCK_DOTS + y % BLOCK_DOTS;
    return at->held;
}

void layers_ring_forget(void)
{
    memset(ring, 0, sizeof ring);
    memset(block_changed, 0, sizeof block_changed);
    memset(row_goes_on, 0, sizeof row_goes_on);
    changed_count = 0;
}

/* Takes the ring's place for the level's block at `column`, `row`; false when it is there already and must not be drawn again. */
static bool ring_take(unsigned column, unsigned row)
{
    RingBlock *at = &ring[row % RING_BLOCKS][column % RING_BLOCKS];
    bool there = at->held && at->column == column && at->row == row;

    *at = (RingBlock){ true, (uint8_t)column, (uint8_t)row };
    return !there || view_margin() == 0;
}

static bool going_on;                   /* the columns drawn now are the camera's */

static BlockSet block_set(uint8_t map)
{
    return camera_block_set(map);
}

/* @routine 0256:078 BitmapBitShifted: bit (index and 7) of byte index / 8 of the screen's bank bits. */
static unsigned bank_bit(const BlockSet *set, unsigned index)
{
    return (set->bank_bits[(index >> 3) & 7u] >> (index & 7u)) & 1u;
}

/* A map row kept to the map's 64 rows. This is the original's own wrap, not a guard: CopyTileBlockToVram adds $40 (a row of 64 entries) to the
   write address after each row of four entries and keeps the address's high byte to four bits (reference system/vram_update.c:83-87,
   `sum.value & 0x0F`), so the address stays inside $0000-$0FFF, 64 rows of 64 entries. A block's start row and its steps are all in tile
   rows, so the wrap per step is the same as one wrap of the row number. */
static unsigned map_row_of(unsigned row)
{
    return row % MAP_ROWS;
}

/*
 * @routine 0255:000 CopyTileBlockToVram
 * WHAT IT DOES: Copies one 4 by 4 tile block's sixteen entries to the map, four to a row, from the block graphics, starting at the
 * map's column and row given and going down a row after each four (the map's 64 rows wrap). The picture only: the stage's terrain
 * is its own (object/terrain_grid.h) and is not written from here.
 */
static void copy_block(uint8_t block, unsigned bit, unsigned column, unsigned row)
{
    npce_map_entry entries[CAMERA_BLOCK_WORDS];

    camera_block_entries(block, bit, entries);
    drawing_level = true;
    for (unsigned y = 0; y < BLOCK_ROWS; y++) {
        unsigned at_row = map_row_of(row + y);

        map_put_row(column, at_row, entries + y * BLOCK_ROW_WORDS, BLOCK_ROW_WORDS);
        if (at_row >= LOW_ROWS_FIRST_ROW && banner_alive()) {
            /* rows 48 to 63 are the words $0C00..$0FFF, which are also the patterns of tiles $C0..$FF: the stage banner's glyphs (stage 5
               kind $33, stage 9 kind $4A) while a banner is alive, and the reference's block copy (vram_update.c:14-90) writes the
               words over them; scoped to a live banner (NOTES.md Pass 4, point 3) */
            uint16_t words[BLOCK_ROW_WORDS];
            unsigned first = (at_row - LOW_ROWS_FIRST_ROW) * LOW_ROWS_COLUMNS + column;

            for (unsigned i = 0; i < BLOCK_ROW_WORDS; i++)
                words[i] = map_entry_word(entries[y * BLOCK_ROW_WORDS + i]);
            tile_words_put(LOW_ROWS_FIRST_TILE + first / TILE_WORDS, first % TILE_WORDS, words, BLOCK_ROW_WORDS);
        }
    }
    drawing_level = false;
}

/* What the stage has changed in the level's block `level_column`, `level_row`, over the block just drawn at the map's `column`, `row`. */
static void changes_again(unsigned level_column, unsigned level_row, unsigned column, unsigned row)
{
    unsigned x = level_column % LEVEL_BLOCKS * BLOCK_ROW_WORDS, y = level_row % LEVEL_BLOCKS * BLOCK_ROWS;

    if (view_margin() == 0 || !any_changed(x, y))
        return;
    drawing_level = true;
    for (unsigned i = 0; i < changed_count; i++) {
        const Changed *c = &changed[i];

        if (c->column / BLOCK_ROW_WORDS == x / BLOCK_ROW_WORDS && c->row / BLOCK_ROWS == y / BLOCK_ROWS)
            map_put(column + c->column % BLOCK_ROW_WORDS, map_row_of(row + c->row % BLOCK_ROWS), c->entry);
    }
    drawing_level = false;
}

/*
 * @routine 0255:75C ScrollXPlusOffset
 * @routine 0726:092 ScrollYPlusOffset
 * @routine 10C6:2EC ScrollXPlusOffsetB
 * @routine 10C6:422 ScrollYPlusOffsetB
 * @routine 12D6:2E5 ScrollXPlusOffsetC
 * @routine 0256:03D BlockIndexForPlace
 */
static void draw_block_column_at(unsigned entry, uint16_t offset)
{
    uint8_t count = (uint8_t)(g.column_blocks[entry] & COLUMN_COUNT_MASK);   /* a byte as the original's counter: a count of 0 runs 256 blocks, never forever */
    unsigned x_moved = level_moved(scroll_level_x(entry), offset);
    unsigned x_in_screen = LEVEL_PIXEL(x_moved);
    unsigned x_screen = LEVEL_SCREEN(x_moved);
    unsigned y_in_screen = scroll_px_in_screen(g.scroll_y[entry]);
    unsigned y_row = g.y_hi_screen[entry];
    unsigned block_row, block_column, block_index, column, row, bit;
    BlockSet set;

    if (g.column_blocks[entry] & COLUMN_SECOND_OFFSET) {
        uint16_t second = camera_scroll_offset(1);

        unsigned y_moved = level_moved(scroll_level_y(entry), second);

        y_row = LEVEL_SCREEN(y_moved);
        y_in_screen = LEVEL_PIXEL(y_moved);
    }
    block_column = ((x_screen & 1u) << 3) | (x_in_screen >> 5);
    block_row = ((y_row & 1u) << 3) | (y_in_screen >> 5);
    column = block_column << 2;                                 /* a block is four tiles across and four rows */
    row = block_row << 2;
    set = block_set(screen_map(y_row, x_screen));
    block_index = (((y_in_screen >> 5) & 7u) << 3) | (x_in_screen >> 5);
    bit = bank_bit(&set, block_index);
    for (;;) {
        unsigned level_column = x_screen * 8u + (x_in_screen >> 5), level_row = y_row % 16u * 8u + (block_index >> 3);

        if (going_on)
            row_goes_on[level_row % RING_BLOCKS] = true;
        if (ring_take(level_column, level_row)) {
            copy_block(set.numbers[block_index], bit, column, row);
            changes_again(level_column, level_row, column, row);
        }
        row = map_row_of(row + BLOCK_ROW_STEP);
        if (--count == 0)
            return;
        block_index += 8u;                                      /* below COLUMN_ROWS (0x40) here, so at most 0x47: it never wraps a byte */
        if (block_index < COLUMN_ROWS) {
            bit = bank_bit(&set, block_index);
            continue;
        }
        y_row = (y_row + 1u) & SCREEN_MASK;                     /* on into the screen below */
        set = block_set(screen_map(y_row, x_screen));
        block_index = x_in_screen >> 5;
        bit = bank_bit(&set, block_index);
    }
}

npce_map_entry level_entry(int column, int row)
{
    npce_map_entry entries[CAMERA_BLOCK_WORDS];
    unsigned x = (unsigned)column % LEVEL_TILES, y = (unsigned)row % LEVEL_TILES;
    BlockSet set = block_set(screen_map(y / SCREEN_TILES, x / SCREEN_TILES));
    unsigned index = y % SCREEN_TILES / BLOCK_ROWS * 8u + x % SCREEN_TILES / BLOCK_ROW_WORDS;

    camera_block_entries(set.numbers[index], bank_bit(&set, index), entries);
    return entries[y % BLOCK_ROWS * BLOCK_ROW_WORDS + x % BLOCK_ROW_WORDS];
}

npce_map_entry level_entry_now(int column, int row)
{
    unsigned x = (unsigned)column % LEVEL_TILES, y = (unsigned)row % LEVEL_TILES;
    const RingBlock *at = ring_at(x, y);
    const Changed *c;

    if (at->held && at->column == x / BLOCK_ROW_WORDS && at->row == y / BLOCK_ROWS)
        return map_get(x % MAP_ROWS, y % MAP_ROWS);
    c = changed_at(x, y);
    return c ? c->entry : level_entry(column, row);
}

void draw_block_column(unsigned entry, unsigned index)
{
    draw_block_column_at(entry, camera_scroll_offset(index));
}

void columns_to_margins(unsigned entry)
{
    int margin = view_margin() > RING_MARGIN ? RING_MARGIN : view_margin();
    int in_block = (int)(scroll_px_in_screen(g.scroll_x[entry]) % BLOCK_DOTS);

    if (margin == 0)
        return;
    going_on = true;
    /* from the block the left margin starts in to the one the right margin ends in */
    for (int at = -((margin + BLOCK_DOTS - 1) / BLOCK_DOTS) * BLOCK_DOTS; at < VIEW_SCREEN_WIDTH + margin + in_block; at += BLOCK_DOTS)
        if (at + BLOCK_DOTS > -margin + in_block)
            draw_block_column_at(entry, (uint16_t)at);
    going_on = false;
}

/* The set-ups' shared end: entry 0's X step, then `columns` columns drawn, the scroll moved on by the step after each, and one more. */
static void draw_columns_from_entry(unsigned columns)
{
    /* @routine 0256:14C StageSetUpScroll, from $A96B: the original stores $20 in the step's high byte (step_x_hi[0]) only */
    g.step_x[0] = step_with_whole(g.step_x[0], COLUMN_STEP);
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
    unsigned effect = g.raster_effect;

    g.column_blocks[0] = camera_effect_blocks(effect);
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
    uint16_t offset = camera_scroll_offset(index);
    uint8_t count = (uint8_t)(g.column_blocks[0] & COLUMN_COUNT_MASK);   /* a byte as the original's counter: a count of 0 runs 256 blocks, never forever */
    unsigned y_moved = level_moved(scroll_level_y(entry), offset);
    unsigned y_in_screen = LEVEL_PIXEL(y_moved);
    unsigned y_row = LEVEL_SCREEN(y_moved);
    unsigned x_in_screen = scroll_px_in_screen(g.scroll_x[entry]);
    unsigned x_screen = g.x_hi_screen[entry];
    unsigned block_row, block_column, block_index, bit;
    BlockSet set;

    if (g.column_blocks[0] & COLUMN_SECOND_OFFSET) {
        uint16_t second = camera_scroll_offset(1);

        unsigned x_moved = level_moved(scroll_level_x(entry), second);

        x_screen = LEVEL_SCREEN(x_moved);
        x_in_screen = LEVEL_PIXEL(x_moved);
    }
    block_column = ((x_screen & 1u) << 3) | (x_in_screen >> 5);
    block_row = ((y_row & 1u) << 3) | (y_in_screen >> 5);
    block_index = (((y_in_screen >> 5) & 7u) << 3) | (x_in_screen >> 5);
    set = block_set(screen_map(y_row, x_screen));
    bit = bank_bit(&set, block_index);
    for (;;) {
        unsigned level_column = x_screen * 8u + (block_index & 7u), level_row = y_row * 8u + (block_index >> 3);

        if (ring_take(level_column, level_row)) {
            copy_block(set.numbers[block_index], bit, (block_column & 0x0F) << 2, block_row << 2);
            changes_again(level_column, level_row, (block_column & 0x0F) << 2, block_row << 2);
        }
        block_column = (block_column + 1u) & 0x0F;              /* a block along the row, within the 64 tiles */
        if (--count == 0)
            return;
        block_index++;
        if ((block_index & 7u) != 0) {
            bit = bank_bit(&set, block_index);
            continue;
        }
        x_screen = (x_screen + 1u) & SCREEN_MASK;               /* on into the next screen */
        set = block_set(screen_map(y_row, x_screen));
        block_index = ((y_in_screen >> 2) & 0x38u);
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
    unsigned wanted = scroll_px_in_screen(g.scroll_y[entry]);
    unsigned band = scroll_px_in_screen(g.band_y[entry]);

    if (index == 0) {
        wanted -= 1u;                                           /* only bit 5 of each is compared, and bit 5 of v - 1 is the same */
        band -= 1u;                                             /* whether the byte wraps at 0 or not */
    }
    if ((wanted ^ band) & 0x20u)
        draw_block_row(entry, index);
}


/* What of this is a room's own (world/place.h). */
void layers_place_parts(void)
{
    place_part(&ring, sizeof ring);
    place_part(&changed, sizeof changed);
    place_part(&changed_count, sizeof changed_count);
    place_part(&block_changed, sizeof block_changed);
    place_part(&row_goes_on, sizeof row_goes_on);
}
