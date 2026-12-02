/*
 * stage2_b_water.c: stage 2's water (kind $34, the record's src/rondo/object/stage02_objects_d.c, 051D:4C6 to 051D:5C8): the
 * object that flickers the water's colours with two palette scripts and, each frame, writes the water's moving tiles into video
 * memory from the tile rows kept in bank $14 above the first RAM bank.
 */
#include "data/stage2_b_tables.h"
#include "math/math.h"
#include "object/stage2_b.h"
#include "system/channels.h"
#include "video/video.h"

#define SCRIPT_SLOT_COLOURS 8u          /* the palette scripts start in slots 8 and 9 */
#define SCRIPT_KIND_PALETTE 4u
#define SCRIPT_MARK 0x80u
#define WATER_VRAM 0x1800u              /* the water's tiles: rows of eight words from here, 16 words apart */
#define WATER_MERGE_VRAM 0x18A0u        /* the second set, written over the low bytes only */
#define ROW_WORDS 8u                    /* a row is eight words, 16 bytes of the tile rows */
#define ROW_STEP 16u                    /* and its place in video memory steps 16 words */
#define PLAIN_ROWS 10u                  /* rows 0 to 9 are copied; the first eight come from different rows, the last two repeat the first two */
#define MERGED_ROWS 5u
#define WAVE_PAGE 0x80u                 /* the water's tile rows lie from $8000 of their bank */
#define MERGE_PAGE 0x90u                /* and the merged ones from $9000 */
#define SCROLL_ENTRY_WATER 6u           /* the scroll entry whose movement stirs the waves */
#define SCROLL_ENTRY_CAMERA 4u          /* the scroll entry the object keeps its place from */

/*
 * @routine 051D:56B CopyEightWordsToVram051B
 * WHAT IT DOES: Copies the eight words at `source` to video memory $1800 plus 16 times `row`.
 * WAITS: no.
 */
static void copy_eight_words(unsigned row, const uint8_t *source)
{
    uint16_t words[ROW_WORDS];

    for (unsigned i = 0; i < ROW_WORDS; i++)
        words[i] = (uint16_t)(source[2 * i] | source[2 * i + 1] << 8);
    vram_write((uint16_t)(WATER_VRAM + row * ROW_STEP), words, ROW_WORDS);
}

/*
 * @routine 051D:58F MergeEightWordsToVram051B
 * WHAT IT DOES: Writes the low bytes of the eight words at `source` (every second byte of its sixteen) over video memory $18A0
 * plus 16 times `row`, each word keeping the high byte it had.
 * WAITS: no.
 */
static void merge_eight_words(unsigned row, const uint8_t *source)
{
    uint16_t words[ROW_WORDS];
    uint16_t address = (uint16_t)(WATER_MERGE_VRAM + row * ROW_STEP);

    for (unsigned i = 0; i < ROW_WORDS; i++)
        words[i] = (uint16_t)((vram_read((uint16_t)(address + i)) & 0xFF00u) | source[2 * i]);
    vram_write(address, words, ROW_WORDS);
}

/*
 * @routine 051D:4F5 DrawWaterTiles051B
 * WHAT IT DOES: Picks a wave place from the camera's movement and draws the water's tiles into video memory: eight and two of the
 * moving rows, then five merged rows.
 * WAITS: no.
 */
static void draw_water_tiles(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t level = o->work_d;
    uint8_t wave;

    if (g.step_x_lo[SCROLL_ENTRY_WATER] != g.step_x_hi[SCROLL_ENTRY_WATER])
        level = (uint8_t)((next_random(g.random) & 0x03u) + level);
    wave = (uint8_t)(((level >> 1) & 0x0Fu) ^ 0x0Fu);
    /* CopyScrollToTimer (051D:4E8): the object's timer takes the camera entry's X low byte for the next frame */
    o->work_d = g.scroll_x_lo[SCROLL_ENTRY_CAMERA];
    for (unsigned row = 0; row < PLAIN_ROWS; row++) {
        uint16_t at = (uint16_t)((WAVE_PAGE + wave) << 8 | (uint8_t)((row & 0x07u) << 5));

        copy_eight_words(row, water_tiles(at));
    }
    for (unsigned row = 0; row < MERGED_ROWS; row++) {
        uint16_t at = (uint16_t)(MERGE_PAGE << 8 | (uint8_t)((wave & 0x03u) << 5));

        merge_eight_words(row, water_tiles(at));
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
        g.objects[slot].work_d = g.scroll_x_lo[SCROLL_ENTRY_CAMERA];
        return;
    }
    draw_water_tiles(slot);
}
