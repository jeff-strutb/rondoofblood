/*
 * gen_video.c: the resident kernel's screen timing and raster effect tables (src/data/video_data.h), from the extraction
 * reader read/data/video_tables.c. No stage context: the kernel is resident.
 *
 * Domains (src/video/raster.c, raster_more.c):
 *   effects 6 and 7: steps 1 to 5 (effect_6_7); effect 8: 1 and 2 (effect_8); effect 12: 1 to 3 (effect_12); effect 13: 1 to 4
 *   (effect_13); effects 16 and 17: 1 to 4; effect 30: 1 to 3. The bands and lines by step; the Y adds by step, a word at twice
 *   the step for effects 7, 8 and 13 (table_step's `words`, work_y_plus_word). Effect 7 shares effect 6's bands and lines.
 *   The flicker masks by frame_count & 1 (effect_8).
 *   The waves: a word at a byte offset ((counter >> shift) + step) & 7, doubled (wave_phase), and in marked_bands
 *   (((counter >> 2) + step) & 7) << 1: eight words each.
 */
#include "data/video_tables.h"
#include "tablegen.h"

#define RASTER_WAVE_WORDS 8u            /* video_data.h */

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;
}

/* An effect's steps 1 to `last` (the original's table symbols stand one byte before their first element, so their entry 0 is a byte of
   the table before: config/rondo/tables.csv "index 1 to 5"; it is no entry of the table and is not kept) as RasterStep rows { band, y_add, line }: the Y add a byte of its table (y_adds) or a word at twice the
   step (y_add_words), as the number it adds whole. */
static void steps(const char *field, RasterTable bands, RasterTable lines, int y_adds, int y_add_words, unsigned last)
{
    tg_print("    .%s = {\n", field);
    for (unsigned s = 1; s <= last; s++) {
        unsigned y_add = y_adds >= 0 ? raster_table_byte((RasterTable)y_adds, s)
                                     : (unsigned)(raster_table_byte((RasterTable)y_add_words, 2u * s) |
                                                  raster_table_byte((RasterTable)y_add_words, 2u * s + 1u) << 8);

        tg_print("        { 0x%02X, 0x%04X, 0x%02X },\n", raster_table_byte(bands, s), y_add, raster_table_byte(lines, s));
    }
    tg_print("    },\n");
}

static void wave(const char *field, RasterTable table)
{
    tg_print("    .%s = {", field);
    for (unsigned w = 0; w < RASTER_WAVE_WORDS; w++)
        tg_print(" 0x%04X,", (unsigned)(raster_table_byte(table, 2u * w) | raster_table_byte(table, 2u * w + 1u) << 8));
    tg_print(" },\n");
}

static const char *const clock_names[] = { "PIXEL_CLOCK_256", "PIXEL_CLOCK_341", "PIXEL_CLOCK_512" };

static void emit(void)
{
    tg_print("\nconst VideoData video_data = {\n    .screens = {\n");
    for (unsigned m = 0; m < SCREEN_MODES; m++) {
        ScreenSetup s = screen_setup(m);

        tg_print("        { %u, %s, %u },\n", s.width, clock_names[s.pixel_clock], s.lines);
    }
    tg_print("    },\n");
    steps("effect6", RASTER_EFFECT6_BANDS, RASTER_EFFECT6_LINES, RASTER_EFFECT6_Y_ADDS, -1, 5);
    steps("effect7", RASTER_EFFECT6_BANDS, RASTER_EFFECT6_LINES, -1, RASTER_EFFECT7_Y_ADDS, 5);
    steps("effect8", RASTER_EFFECT8_BANDS, RASTER_EFFECT8_LINES, -1, RASTER_EFFECT8_Y_ADDS, 2);
    steps("effect12", RASTER_EFFECT12_BANDS, RASTER_EFFECT12_LINES, RASTER_EFFECT12_Y_ADDS, -1, 3);
    steps("effect13", RASTER_EFFECT13_BANDS, RASTER_EFFECT13_LINES, -1, RASTER_EFFECT13_Y_ADDS, 4);
    steps("effect16", RASTER_EFFECT16_BANDS, RASTER_EFFECT16_LINES, RASTER_EFFECT16_Y_ADDS, -1, 4);
    steps("effect17", RASTER_EFFECT17_BANDS, RASTER_EFFECT17_LINES, RASTER_EFFECT17_Y_ADDS, -1, 4);
    steps("effect30", RASTER_EFFECT30_BANDS, RASTER_EFFECT30_LINES, RASTER_EFFECT30_Y_ADDS, -1, 3);
    tg_print("    .flicker_masks = { 0x%02X, 0x%02X },\n", raster_table_byte(RASTER_FLICKER_MASKS, 0),
             raster_table_byte(RASTER_FLICKER_MASKS, 1));
    wave("water_wave", RASTER_WATER_WAVE);
    wave("deep_wave", RASTER_DEEP_WAVE);
    tg_print("};\n");
}

TG_UNIT(tg_video, "video_data", "data/video_data.h", load, emit, false);
