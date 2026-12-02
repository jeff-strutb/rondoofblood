/*
 * stage2_b_water.c: stage 2's kind $34, the water (the record's FlickerColoursThenDrawWater, 051D:4C6, and DrawWaterTiles, 051D:4F5):
 * the colours that flicker and the tiles of the water's surface drawn into video memory each frame.
 */
#include "data/stage2_b_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/stage2_b.h"
#include "system/channels.h"
#include "system/scene.h"
#include "video/video.h"

#define WATER_BANK 0x14u                /* the bank of the water's tiles, counted from the game's first RAM bank */
#define WATER_TILES_VRAM 0x1800u        /* where the moving rows go; the merged rows go $A0 words on */
#define WATER_MERGED_VRAM 0x18A0u
#define WORDS_A_ROW 8u
#define ROWS_MOVING 8u
#define ROWS_STILL 10u
#define ROWS_MERGED 5u
#define MERGED_SOURCE 0x1000u           /* the merged rows' tiles lie this far into the bank */
#define SCRIPT_SLOT_FIRST 8u
#define SCRIPT_KIND 4u

/* A row of eight words of the water's tiles, from the bank's bytes (low byte first). */
static void write_row(uint16_t address, const uint8_t *source)
{
    uint16_t words[WORDS_A_ROW];

    for (unsigned i = 0; i < WORDS_A_ROW; i++)
        words[i] = (uint16_t)(source[2u * i] | source[2u * i + 1u] << 8);
    vram_write(address, words, WORDS_A_ROW);
}

/* The same bytes into the low bytes of the words already there (the high bytes stay). */
static void merge_row(uint16_t address, const uint8_t *source)
{
    for (unsigned i = 0; i < WORDS_A_ROW; i++) {
        uint16_t word = (uint16_t)((vram_read((uint16_t)(address + i)) & 0xFF00u) | source[2u * i]);

        vram_write((uint16_t)(address + i), &word, 1);
    }
}

/*
 * @routine 051D:4F5 DrawWaterTiles051B
 * @routine 051D:56B CopyEightWordsToVram051B
 * @routine 051D:58F MergeEightWordsToVram051B
 * @routine 051D:4E8 CopyScrollToTimer
 * WHAT IT DOES: Picks a wave place from the camera's movement (the timer, plus a random 0 to 3 when the layer 6 scroll moves) and
 * draws the water's tiles into video memory from the water's bank: eight rows and two more of the moving tiles, then five merged
 * rows. The object's timer then takes the scroll's X low of layer 4.
 * WAITS: no.
 */
static void draw_water_tiles(Object *o)
{
    const uint8_t *bank = data_bank(WATER_BANK);
    unsigned level, place, row;

    if ((g.step_x_lo[6] ^ g.step_x_hi[6]) != 0)
        level = (unsigned)((next_random(g.random) & 0x03u) + o->work_d);
    else
        level = o->work_d;
    place = (uint8_t)((((level & 0xFFu) >> 1) & 0x0Fu) ^ 0x0Fu);
    o->work_d = g.scroll_x_lo[4];
    for (row = 0; row < ROWS_MOVING; row++)
        write_row((uint16_t)(WATER_TILES_VRAM + (row << 4)), bank + (place << 8) + (uint8_t)(row << 5));
    for (; row < ROWS_STILL; row++)
        write_row((uint16_t)(WATER_TILES_VRAM + (row << 4)), bank + (place << 8) + (uint8_t)((row & 0x07u) << 5));
    for (row = 0; row < ROWS_MERGED; row++)
        merge_row((uint16_t)(WATER_MERGED_VRAM + (row << 4)), bank + MERGED_SOURCE + (uint8_t)((place & 0x03u) << 5));
}

/*
 * @routine 051D:4C6 FlickerColoursThenDrawWater051B
 * WHAT IT DOES: Starts two scripts in slots 8 and 9 by the wave counter (a script of a table of sixteen and the next one), then in
 * state 0 loads the record and keeps the layer 4 scroll's X low in its timer, else draws the water.
 * WAITS: no.
 */
void stage2_kind_34(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t script = (uint8_t)(stage2_b_bytes(S2B_WATER_SCRIPTS)[(g.wave_counter >> 1) & 0x0Fu] | 0x80u);

    script_slot_start(SCRIPT_SLOT_FIRST, SCRIPT_KIND, script);
    script_slot_start(SCRIPT_SLOT_FIRST + 1u, SCRIPT_KIND, (uint8_t)(script + 1u));
    if (o->state != 0) {
        draw_water_tiles(o);
        return;
    }
    object_load_record(slot);
    o->work_d = g.scroll_x_lo[4];
}
