/*
 * stage2_b_water.c: stage 2's water (kind $34, the record's src/rondo/object/stage02_objects_d.c, 051D:4C6 to 051D:5C8): the
 * object that flickers the water's colours with two palette scripts and, each frame, writes the water's moving tiles into the
 * pattern store from the tile rows kept in bank $14 above the first RAM bank.
 */
#include "data/stage2_b_tables.h"
#include "math/math.h"
#include "object/stage2_b.h"
#include "system/channels.h"
#include "video/video.h"

#define SCRIPT_SLOT_COLOURS 8u          /* the palette scripts start in slots 8 and 9 */
#define SCRIPT_KIND_PALETTE 4u
#define SCRIPT_MARK 0x80u
#define WATER_FIRST_TILE 0x180u         /* the water's tiles: a row of eight words (a tile's first half) in each tile from here */
#define WATER_MERGE_FIRST_TILE 0x18Au   /* the second set, written over the low bytes only */
#define ROW_WORDS 8u                    /* a row is eight words, 16 bytes of the tile rows */
#define PLAIN_ROWS 10u                  /* rows 0 to 9 are copied; the first eight come from different rows, the last two repeat the first two */
#define MERGED_ROWS 5u
#define SCROLL_ENTRY_WATER 6u           /* the scroll entry whose movement stirs the waves */
#define SCROLL_ENTRY_CAMERA 4u          /* the scroll entry the object keeps its place from */

/* The water object's own state: the camera entry's X low byte of the frame before (the wave place is picked from it). */
typedef OBJECT_OWN_VIEW { uint8_t camera_x; } Water;
OBJECT_OWN_FITS(Water);
#define WATER_CAMERA_X(o) (OBJECT_OWN(Water, o)->camera_x)

/*
 * @routine 051D:56B CopyEightWordsToVram051B
 * WHAT IT DOES: Copies the eight words at `source` to the first eight words of tile $180 plus `row`.
 * WAITS: no.
 */
static void copy_eight_words(unsigned row, const Stage2WaterRow *source)
{
    tile_words_put(WATER_FIRST_TILE + row, 0, source->words, ROW_WORDS);
}

/*
 * @routine 051D:58F MergeEightWordsToVram051B
 * WHAT IT DOES: Writes the low bytes of the eight words at `source` (every second byte of its sixteen) over the first eight
 * words of tile $18A plus `row`, each word keeping the high byte it had.
 * WAITS: no.
 */
static void merge_eight_words(unsigned row, const Stage2WaterRow *source)
{
    uint16_t words[ROW_WORDS];
    unsigned tile = WATER_MERGE_FIRST_TILE + row;

    for (unsigned i = 0; i < ROW_WORDS; i++)
        words[i] = (uint16_t)((tile_word(tile, i) & 0xFF00u) | (source->words[i] & 0x00FFu));
    tile_words_put(tile, 0, words, ROW_WORDS);
}

/*
 * @routine 051D:4F5 DrawWaterTiles051B
 * @routine 051D:4E8 CopyScrollToTimer
 * WHAT IT DOES: Picks a wave place from the camera's movement and draws the water's tiles: eight and two of the
 * moving rows, then five merged rows.
 * WAITS: no.
 */
static void draw_water_tiles(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t level = WATER_CAMERA_X(o);
    uint8_t wave;

    /* the original tests (low byte xor high byte) != 0 of the step: its two bytes differ */
    if (step_fraction(g.step_x[SCROLL_ENTRY_WATER]) != (uint8_t)step_whole(g.step_x[SCROLL_ENTRY_WATER]))
        level = (uint8_t)((next_random(&g.random) & 0x03u) + level);
    wave = (uint8_t)(((level >> 1) & 0x0Fu) ^ 0x0Fu);
    /* CopyScrollToTimer (051D:4E8): the object's timer takes the camera entry's X low byte for the next frame */
    WATER_CAMERA_X(o) = scroll_px_in_screen(g.scroll_x[SCROLL_ENTRY_CAMERA]);
    for (unsigned row = 0; row < PLAIN_ROWS; row++) {
        copy_eight_words(row, water_wave_row(wave, row));
    }
    for (unsigned row = 0; row < MERGED_ROWS; row++) {
        merge_eight_words(row, water_merge_row(wave));
    }
}

/*
 * @routine 051D:4C6 FlickerColoursThenDrawWater051B
 * WHAT IT DOES: Starts two palette scripts in slots 8 and 9 by the wave counter (a number from a table of sixteen, and the next),
 * then in state 0 loads the record and takes the camera's place, else draws the water.
 * WAITS: no.
 */
void stage2_kind_34(unsigned slot)
{
    uint8_t script = (uint8_t)(flicker_script((g.wave_counter >> 1) & 0x0Fu) | SCRIPT_MARK);

    script_slot_start(SCRIPT_SLOT_COLOURS, SCRIPT_KIND_PALETTE, script);
    script_slot_start(SCRIPT_SLOT_COLOURS + 1, SCRIPT_KIND_PALETTE, (uint8_t)(script + 1));
    if (object_load_if_new(slot)) {
        WATER_CAMERA_X(&g.objects[slot]) = scroll_px_in_screen(g.scroll_x[SCROLL_ENTRY_CAMERA]);
        return;
    }
    draw_water_tiles(slot);
}
