/*
 * raster_more.c: the raster effects past the first stage's, from src/rondo/system/raster.c. As raster.c's: an effect is the handler the
 * raster interrupt ran once for each band, and here its plan: the band whose scroll holds from each picture line, and what else the
 * handler wrote by line. The conventions the record's handlers use and these keep:
 *   - RasterBandThenLine(band, a) and RasterSetNextLine(a): `a` is the next interrupt's compare value; its picture line is a less 64.
 *   - a table's "lines" bytes are picture lines (the handler adds $40 to make the compare); a table's Y adds go to the band's Y low.
 *   - the handlers' "background off" cleared bit 6 of the VDC's control, which is the SPRITE enable (bit 7 is the background's):
 *     here the sprites go off or on from the line (split_sprites_off_from).
 *   - the sprite colours flattened ($101 to $10F, the sprite palette 0's colours 1 to 15, to colour 7) are palette changes by line.
 * The frame's own copy of the scroll (bands_copy_start) is what the bands read; the working band 8 is built from them.
 *
 * Which effect a stage uses is the stage's own record: effect 12 is the first stage's (raster.c), 21 the second's; the rest are the later
 * stages' (their entry records name them: the effect byte of each section's record).
 * Not ported faithfully: effects 26 and 27 read a mark per step of a table in RAM ($3F8F on, $70 and $1C bytes: the record's RasterMarkTable
 * is 17 bytes, g.raster_marks 11), so past the game's own table the marks read as 0 (a band that stands still).
 */
#include <stdint.h>

#include "data/video_tables.h"
#include "npce/npce.h"
#include "system/state.h"
#include "video/raster.h"
#include "video/raster_more.h"
#include "video/video.h"

#define WORK 8
#define MASK_BYTE 0xFFu
#define FRAME_END_COMPARE 0x121u        /* the last compare the sprite colours' handlers set: past the picture's last line */

/* The tables the effects read (the resident kernel's bytes, by their addresses). */
#define EFFECT6_BANDS 0x46A6u
#define EFFECT6_Y_ADDS 0x46ABu
#define EFFECT6_LINES 0x46B0u
#define EFFECT7_Y_ADDS 0x4724u          /* words */
#define EFFECT8_BANDS 0x4832u
#define EFFECT8_Y_ADDS 0x4833u          /* words */
#define EFFECT8_LINES 0x4838u
#define FLICKER_MASKS 0x483Bu           /* the VDC control's mask by an even or odd frame */
#define EFFECT13_BANDS 0x49C0u
#define EFFECT13_Y_ADDS 0x49C3u         /* words */
#define EFFECT13_LINES 0x49CCu
#define WATER_WAVE 0x4AA1u              /* words by wave phase */
#define EFFECT16_BANDS 0x4B14u
#define EFFECT16_Y_ADDS 0x4B18u
#define EFFECT16_LINES 0x4B1Cu
#define EFFECT17_BANDS 0x4B84u
#define EFFECT17_Y_ADDS 0x4B89u
#define EFFECT17_LINES 0x4B8Au
#define DEEP_WAVE 0x4EA0u               /* words by wave phase */
#define EFFECT30_BANDS 0x5093u
#define EFFECT30_Y_ADDS 0x5096u
#define EFFECT30_LINES 0x5097u

#define SPRITE_PALETTE_FIRST 0x101u     /* the colours the sprite flattening changes: $101 to $10F */
#define SPRITE_PALETTE_COUNT 15u
#define FLAT_COLOUR 0x007u

static uint8_t tb(unsigned address)
{
    return band_effect_byte(address);
}

static uint32_t loc(unsigned compare)
{
    return split_line_of_compare(compare);
}

static void write_band(uint32_t line, unsigned band)
{
    split_band_from(line, band);
}

/* The working band takes `band`'s X scroll. */
static void work_x(unsigned band)
{
    g.band_bgx_lo[WORK] = g.band_bgx_lo[band];
    g.band_bgx_hi[WORK] = g.band_bgx_hi[band];
}

/* The working band's Y low and high, as constants. */
static void work_y(uint8_t low, uint8_t high)
{
    g.band_bgy_lo[WORK] = low;
    g.band_bgy_hi[WORK] = high;
}

/* The working band's Y is band `band`'s with `add` added to the low byte, the carry into the high. */
static void work_y_plus(unsigned band, uint8_t add)
{
    unsigned low = (unsigned)g.band_bgy_lo[band] + add;

    g.band_bgy_lo[WORK] = (uint8_t)low;
    g.band_bgy_hi[WORK] = (uint8_t)(g.band_bgy_hi[band] + (low > MASK_BYTE));
}

/* The same with a word added: low, then high with the carry. */
static void work_y_plus_word(unsigned band, unsigned table, unsigned step)
{
    unsigned low = (unsigned)g.band_bgy_lo[band] + tb(table + 2u * step);

    g.band_bgy_lo[WORK] = (uint8_t)low;
    g.band_bgy_hi[WORK] = (uint8_t)(g.band_bgy_hi[band] + tb(table + 2u * step + 1u) + (low > MASK_BYTE));
}

/* The working band's X is band 1's moved by a word of a wave table. */
static void work_x_band1_plus_wave(unsigned table, unsigned phase)
{
    unsigned low = (unsigned)tb(table + phase) + g.band_bgx_lo[1];

    g.band_bgx_lo[WORK] = (uint8_t)low;
    g.band_bgx_hi[WORK] = (uint8_t)(tb(table + phase + 1u) + g.band_bgx_hi[1] + (low > MASK_BYTE));
}

/* Where a wave starts: the counter over 2^shift plus the step, to three bits, doubled (a word's index). */
static unsigned wave_phase(uint8_t counter, unsigned shift, unsigned step)
{
    return (((unsigned)(counter >> shift) + step) & 7u) << 1;
}

/* A table step of the many-band effects: the working band takes the band the table names for `step`, its Y moved on by the Y adds, and is
   written at `*line`; the next line comes from the lines table. `words` selects Y adds of a word each. */
static void table_step(uint32_t *line, unsigned step, unsigned bands, unsigned y_adds, unsigned lines, int words)
{
    unsigned band = tb(bands + step);

    work_x(band);
    if (words)
        work_y_plus_word(band, y_adds, step);
    else
        work_y_plus(band, tb(y_adds + step));
    write_band(*line, WORK);
    *line = tb(lines + step);
}

/* The sprite palette 0's colours 1 to 15 flattened from `line`, and put back at the frame's end. */
static void flatten_colours(uint32_t line)
{
    uint16_t saved[SPRITE_PALETTE_COUNT];

    palette_read(SPRITE_PALETTE_FIRST, SPRITE_PALETTE_COUNT, saved);
    for (unsigned i = 0; i < SPRITE_PALETTE_COUNT; i++)
        split_line_event(line, NPCE_LINE_PALETTE + (int)(SPRITE_PALETTE_FIRST + i), FLAT_COLOUR);
    for (unsigned i = 0; i < SPRITE_PALETTE_COUNT; i++)
        split_line_event(loc(FRAME_END_COMPARE), NPCE_LINE_PALETTE + (int)(SPRITE_PALETTE_FIRST + i), saved[i]);
}

/*
 * @routine 0043:55C RasterEffect3
 * WHAT IT DOES: Raster effect 3: three bands, the first split moving with half of band 3's Y scroll: band 1 from the first line; the
 * split's compare is $AF less that half; the second band takes band 2 with its Y offset $6F; the last, band 0 at Y $BF, after compare $FF
 * less band 3's Y.
 */
static void effect_3(uint32_t first)
{
    uint8_t half = (uint8_t)(g.band_bgy_lo[3] >> 1);
    uint32_t line;

    write_band(first, 1);
    g.band_bgy_lo[WORK] = half;
    line = loc((uint8_t)(0xAF - half));
    work_x(2);
    work_y_plus(2, 0x6F);
    write_band(line, WORK);
    line = loc((uint8_t)(0xFF - g.band_bgy_lo[3]));
    work_x(0);
    g.band_bgy_lo[WORK] = 0xBF;
    write_band(line, WORK);
}

/*
 * @routine 0043:5B1 RasterEffect4
 * WHAT IT DOES: Raster effect 4: band 0's X with band 1's Y, in one step, from the first line.
 */
static void effect_4(uint32_t first)
{
    work_x(0);
    work_y(g.band_bgy_lo[1], g.band_bgy_hi[1]);
    write_band(first, WORK);
}

/*
 * @routine 0043:5CC RasterEffect5
 * WHAT IT DOES: Raster effect 5: four bands, split at compare $5F, $7F and $FF: band 1, then bands 2, 1 and 0 with Y offsets $1F, $3F, $BF.
 */
static void effect_5(uint32_t first)
{
    write_band(first, 1);
    work_x(2);
    work_y_plus(2, 0x1F);
    write_band(loc(0x5F), WORK);
    work_x(1);
    work_y_plus(1, 0x3F);
    write_band(loc(0x7F), WORK);
    work_x(0);
    work_y_plus(0, 0xBF);
    write_band(loc(0xFF), WORK);
}

/*
 * @routine 0043:643 RasterEffect6
 * @routine 0043:6B6 RasterEffect7
 * WHAT IT DOES: Raster effects 6 and 7: seven bands from tables: band 4 from the first line, five steps from the tables (byte Y offsets
 * in 6, words in 7), then band 1 at Y $DB (6) or $11B (7).
 */
static void effect_6_7(uint32_t first, int words)
{
    uint32_t line;

    write_band(first, 4);
    line = loc(0x67);
    for (unsigned step = 1; step <= 5; step++)
        table_step(&line, step, EFFECT6_BANDS, words ? EFFECT7_Y_ADDS : EFFECT6_Y_ADDS, EFFECT6_LINES, words);
    work_x(1);
    if (words)
        work_y(0x1B, 0x01);
    else
        g.band_bgy_lo[WORK] = 0xDB;
    write_band(line, WORK);
}

/*
 * @routine 0043:76A RasterEffect8
 * @routine 0043:73F RasterEffect8Step0
 * @routine 0043:74F RasterEffect8Step3
 * @routine 0043:730 RasterEffect8Step4
 * WHAT IT DOES: Raster effect 8: the most elaborate of the splits: band 5 scrolled one line further for its band, two bands from tables
 * (word Y offsets), band 0 at Y $6F, the sprites off below compare $DF, the sprite colours flattened (and the sprites off on the frames the
 * flicker mask says) from compare $E0, and put back at the frame's end.
 */
static void effect_8(uint32_t first)
{
    uint32_t line;
    uint8_t mask;

    g.band_bgy_hi[5]++;
    write_band(first, 5);
    g.band_bgy_hi[5]--;
    line = loc(0x5F);
    table_step(&line, 1, EFFECT8_BANDS, EFFECT8_Y_ADDS, EFFECT8_LINES, 1);
    table_step(&line, 2, EFFECT8_BANDS, EFFECT8_Y_ADDS, EFFECT8_LINES, 1);
    work_x(0);
    work_y(0x6F, 0);
    write_band(line, WORK);
    line = loc(0xDF);
    split_sprites_off_from(line);
    line = loc(0xE0);
    flatten_colours(line);
    mask = tb(FLICKER_MASKS + (g.frame_count & 1u));
    if (!(mask & 0x40u))
        split_sprites_off_from(line);
}

/* Effects 9 and 10: two bands of a three-step split, the last at a fixed Y. */
static void three_step(uint32_t first, unsigned compare0, uint8_t y1, unsigned compare1, uint8_t y2)
{
    write_band(first, 0);
    work_x(1);
    work_y(y1, 0x01);
    write_band(loc(compare0), WORK);
    work_x(0);
    work_y(y2, 0);
    write_band(loc(compare1), WORK);
}

/*
 * @routine 0044:03D RasterEffect9
 * WHAT IT DOES: Raster effect 9: three bands, split at compare $7F and $BF: band 0, band 1 at Y $13F, band 0 at Y $7F.
 */
static void effect_9(uint32_t first)
{
    three_step(first, 0x7F, 0x3F, 0xBF, 0x7F);
}

/*
 * @routine 0044:07F RasterEffect10
 * WHAT IT DOES: Raster effect 10: three bands, split at compare $9F and $DF: band 0, band 1 at Y $15F, band 0 at Y $9F.
 */
static void effect_10(uint32_t first)
{
    three_step(first, 0x9F, 0x5F, 0xDF, 0x9F);
}

/*
 * @routine 0044:0C1 RasterEffect11
 * WHAT IT DOES: Raster effect 11: the sprites off from the line.
 */
static void effect_11(uint32_t first)
{
    split_sprites_off_from(first);
}

/*
 * @routine 0044:139 RasterEffect13
 * WHAT IT DOES: Raster effect 13: six bands from tables, the first scrolled one line further for its band, the last with the sprites off
 * at the game's say (scroll entry 7's X low not zero).
 */
static void effect_13(uint32_t first)
{
    uint32_t line;

    g.band_bgy_hi[4]++;
    write_band(first, 4);
    g.band_bgy_hi[4]--;
    line = loc(0x5F);
    for (unsigned step = 1; step <= 4; step++)
        table_step(&line, step, EFFECT13_BANDS, EFFECT13_Y_ADDS, EFFECT13_LINES, 1);
    work_x(0);
    g.band_bgy_lo[WORK] = 0xCF;
    write_band(line, WORK);
    if (g.scroll_x_lo[7] != 0)
        split_sprites_off_from(line);
}

/*
 * @routine 0044:1D1 RasterEffect14
 * WHAT IT DOES: Raster effect 14: band 4, then band 0 (Y high from band 0's, low $2F) from compare $6F, then the sprite colours flattened
 * from compare $0111 and put back at the frame's end.
 */
static void effect_14(uint32_t first)
{
    write_band(first, 4);
    work_x(0);
    work_y(0x2F, g.band_bgy_hi[0]);
    write_band(loc(0x6F), WORK);
    flatten_colours(loc(0x111));
}

/*
 * @routine 0044:216 RasterEffect15
 * WHAT IT DOES: Raster effect 15: a water wave: band 2, then for 20 steps the band each line pair shifted sideways by a table that moves
 * with the frame's count (X from band 1 plus the wave, Y moving on two lines a step), then band 0 at Y $1B7.
 */
static void effect_15(uint32_t first)
{
    unsigned base = (uint8_t)(0xCF - g.water_line);
    uint32_t line = loc(base);

    write_band(first, 2);
    for (unsigned step = 1; step <= 0x14; step++) {
        unsigned doubled = (uint8_t)((step - 1u) << 1);
        unsigned sum = (uint8_t)(doubled + g.band_bgy_lo[1]);
        unsigned low = sum + 0x8F;

        g.band_bgy_lo[WORK] = (uint8_t)low;
        g.band_bgy_hi[WORK] = (uint8_t)(g.band_bgy_hi[1] + (low > MASK_BYTE));
        work_x_band1_plus_wave(WATER_WAVE, wave_phase(g.frame_tick, 3, step));
        write_band(line, WORK);
        line = loc(base + (step << 1));
    }
    work_x(0);
    work_y(0xB7, 0x01);
    write_band(line, WORK);
}

/*
 * @routine 0044:2B1 RasterEffect16
 * WHAT IT DOES: Raster effect 16: six bands from tables: band 5 from the first line, four steps from the tables, then band 1 at Y $BF.
 */
static void effect_16(uint32_t first)
{
    uint32_t line;

    write_band(first, 5);
    line = loc(0x57);
    for (unsigned step = 1; step <= 4; step++)
        table_step(&line, step, EFFECT16_BANDS, EFFECT16_Y_ADDS, EFFECT16_LINES, 0);
    work_x(1);
    g.band_bgy_lo[WORK] = 0xBF;
    write_band(line, WORK);
}

/*
 * @routine 0044:321 RasterEffect17
 * WHAT IT DOES: Raster effect 17: six bands from tables: band 4 from the first line, four steps from the tables, then band 2 at Y $D7.
 */
static void effect_17(uint32_t first)
{
    uint32_t line;

    write_band(first, 4);
    line = loc(0x67);
    for (unsigned step = 1; step <= 4; step++)
        table_step(&line, step, EFFECT17_BANDS, EFFECT17_Y_ADDS, EFFECT17_LINES, 0);
    work_x(2);
    g.band_bgy_lo[WORK] = 0xD7;
    write_band(line, WORK);
}

/*
 * @routine 0044:415 RasterEffect19
 * WHAT IT DOES: Raster effect 19: a stretch of screen with the sprites off, its edges set by two bytes the game moves: band 0 and the
 * sprites off from the first line to scroll entry 5's Y (as a compare); band 1 and the sprites on to band 6's Y (a picture line); band 2,
 * the sprites off again when band 6's Y high is zero.
 */
static void effect_19(uint32_t first)
{
    uint32_t line;

    write_band(first, 0);
    split_sprites_off_from(first);
    line = loc((uint8_t)(g.band_bgy_lo[5] + 0x40u));
    write_band(line, 1);
    split_sprites_on_from(line);
    line = g.band_bgy_lo[6];
    if (g.band_bgy_hi[6] == 0)
        split_sprites_off_from(line);
    write_band(line, 2);
}

/*
 * @routine 0044:479 RasterEffect20
 * WHAT IT DOES: Raster effect 20: as effect 19 with the edges allowed to meet: steps skip when a moving edge passes a fixed line ($60, $77,
 * $A7 or $BF): band 3, band 0 and band 6 up to those lines, band 1 with the sprites off, band 4 with them on.
 */
static void effect_20(uint32_t first)
{
    uint32_t line = first;
    unsigned step = 0;
    unsigned guard;

    for (guard = 0; guard < 8; guard++) {
        uint8_t edge;

        if (step == 0) {
            write_band(line, 3);
            edge = g.band_bgy_lo[5];
            step = 1;
            if (edge >= 0x60)
                edge = 0x5F;
            else
                step = 2;
            line = loc((uint8_t)(edge + 0x40u));
        } else if (step == 1) {
            write_band(line, 0);
            edge = g.band_bgy_lo[5];
            if (edge >= 0x77) {
                step = 4;
                line = loc((uint8_t)(0xA7 + 0x40u));
            } else {
                step = 2;
                line = loc((uint8_t)(edge + 0x40u));
            }
        } else if (step == 2) {
            write_band(line, 1);
            split_sprites_off_from(line);
            step = 3;
            edge = g.band_bgy_lo[6];
            if (edge == 0xBF)
                return;                         /* no compare is written: the effect ends here */
            if (edge >= 0xA7)
                step = 4;
            line = loc((uint8_t)(edge + 0x40u));
        } else if (step == 3) {
            write_band(line, 6);
            split_sprites_on_from(line);
            step = 4;
            edge = g.band_bgy_lo[6];
            line = loc((uint8_t)((edge >= 0xA8 ? edge : 0xA7) + 0x40u));
        } else {
            split_sprites_on_from(line);
            write_band(line, 4);
            return;
        }
    }
}

/*
 * @routine 0044:5A4 RasterEffect22
 * WHAT IT DOES: Raster effect 22: two bands: the working band at Y $110 (X from band 2) from the first line, then band 0 with Y low $27
 * more than band 0's, high 0, from compare $67.
 */
static void effect_22(uint32_t first)
{
    work_y(0x10, 0x01);
    work_x(2);
    write_band(first, WORK);
    work_x(0);
    g.band_bgy_lo[WORK] = (uint8_t)(g.band_bgy_lo[0] + 0x27u);
    g.band_bgy_hi[WORK] = 0;
    write_band(loc(0x67), WORK);
}

/*
 * @routine 0044:5E1 RasterEffect23
 * @routine 0044:609 RasterEffect29
 * @routine 0044:5FE RasterEffect25
 * WHAT IT DOES: Raster effects 23, 29 and 25: the sprite colours flattened and put back at the frame's end: 23 from compare $0101 (a first
 * compare, then the colours' steps), 29 from compare $0118, 25 at once.
 */
static void effect_23_29_25(uint32_t first, unsigned compare)
{
    flatten_colours(compare == 0 ? first : loc(compare));
}

/*
 * @routine 0044:626 RasterEffect24
 * WHAT IT DOES: Raster effect 24: water under a line with a wave that moves on its own counter, for 16 steps: band 0, then each step's X
 * from band 1 plus the deep wave, Y two lines a step on from band 1's. The next compare is kept in band 2's X bytes, moved on two or three
 * a step by a slower wave. A last band 1.
 */
static void effect_24(uint32_t first)
{
    uint32_t line;
    unsigned counter = g.wave_counter;

    g.band_bgx_lo[2] = 0xFF;
    g.band_bgx_hi[2] = 0;
    write_band(first, 0);
    line = loc(0xFF);
    for (unsigned step = 1; step <= 0x10; step++) {
        unsigned beat = ((((counter >> 3) + step) & MASK_BYTE) >> 3) & 1u;
        unsigned low;

        g.band_bgy_lo[WORK] = (uint8_t)((step - 1u) * 2u + g.band_bgy_lo[1]);
        g.band_bgy_hi[WORK] = 0;
        work_x_band1_plus_wave(DEEP_WAVE, wave_phase((uint8_t)counter, 3, step));
        write_band(line, WORK);
        low = beat + 2u + g.band_bgx_lo[2];
        g.band_bgx_lo[2] = (uint8_t)low;
        g.band_bgx_hi[2] = (uint8_t)(g.band_bgx_hi[2] + (low > MASK_BYTE));
        line = loc((unsigned)g.band_bgx_lo[2] | (unsigned)g.band_bgx_hi[2] << 8);
    }
    write_band(line, 1);
}

/* The mark of a step of the marked effects' table (see the file header). */
static uint8_t mark_of(unsigned step)
{
    return step < RASTER_MARKS ? g.raster_marks[step] : 0;
}

/* Effects 26 and 27: a table of bands in RAM, each marked: bit 7 clear stands still, set follows the deep wave. Each step is a line or eight apart. */
static void marked_bands(uint32_t first, unsigned limit, unsigned shift)
{
    uint32_t line;
    uint8_t counter = g.wave_counter;

    write_band(first, 0);
    line = loc(0x41);
    for (unsigned step = 1; step < limit; step++) {
        uint8_t mark = mark_of(step);

        g.band_bgy_lo[WORK] = (uint8_t)(((step - 1u) << shift) + 1u);
        if (!(mark & 0x80u)) {
            g.band_bgx_lo[WORK] = 0;
            g.band_bgy_hi[WORK] = 0;
            g.band_bgx_hi[WORK] = 0x01;
        } else {
            unsigned index = ((unsigned)(((counter >> 2) + step) & 7u)) << 1;

            g.band_bgy_hi[WORK] = 0x01;
            g.band_bgx_lo[WORK] = tb(DEEP_WAVE + index);
            g.band_bgx_hi[WORK] = tb(DEEP_WAVE + index + 1u);
        }
        g.band_bgx_lo[WORK] = (uint8_t)(g.band_bgx_lo[WORK] + (mark & 0x7Fu));
        write_band(line, WORK);
        line = loc(((step << shift) + 0x41u) & 0x1FFu);
    }
    write_band(line, 1);
}

/*
 * @routine 0044:6B0 RasterEffect26
 * WHAT IT DOES: Raster effect 26: a marked band every two lines, for $70 steps.
 */
static void effect_26(uint32_t first)
{
    marked_bands(first, 0x71, 1);
}

/*
 * @routine 0044:726 RasterEffect27
 * WHAT IT DOES: Raster effect 27: a marked band every eight lines, for $1C steps.
 */
static void effect_27(uint32_t first)
{
    marked_bands(first, 0x1D, 3);
}

/*
 * @routine 0044:7A0 RasterEffect28
 * WHAT IT DOES: Raster effect 28: a band every two lines from compare $A7, each shaking a pixel or two sideways, now and then, at random:
 * band 3, then ten steps with band 3's X (when the frame's count and the step land on zero the random byte's low bit plus one is added),
 * then band 0 at Y $7F.
 */
static void effect_28(uint32_t first)
{
    uint32_t line;

    write_band(first, 3);
    line = loc(0xA7);
    for (unsigned step = 1; step < 0x0C; step++) {
        unsigned shake = (((unsigned)(g.frame_tick >> 3) + step) & MASK_BYTE) >> 1;

        g.band_bgy_lo[WORK] = (uint8_t)((step << 1) + 0x67u);
        if (step == 1)
            g.band_bgy_lo[WORK] = (uint8_t)(g.band_bgy_lo[WORK] - 2u);
        g.band_bgy_hi[WORK] = 0;
        work_x(3);
        if ((shake & 0x0Fu) == 0) {
            unsigned low = (unsigned)g.band_bgx_lo[WORK] + 1u + (g.random[3] & 1u);

            g.band_bgx_lo[WORK] = (uint8_t)low;
            g.band_bgx_hi[WORK] = (uint8_t)(g.band_bgx_hi[WORK] + (low > MASK_BYTE));
        }
        write_band(line, WORK);
        line = loc(((step << 1) + 0xA9u) & 0x1FFu);
    }
    work_x(0);
    work_y(0x7F, 0);
    write_band(line, WORK);
}

/*
 * @routine 0045:02D RasterEffect30
 * WHAT IT DOES: Raster effect 30: five bands from tables: band 1 from the first line, three steps from the tables, then band 0 at Y $AF.
 */
static void effect_30(uint32_t first)
{
    uint32_t line;

    write_band(first, 1);
    line = loc(0x8F);
    for (unsigned step = 1; step <= 3; step++)
        table_step(&line, step, EFFECT30_BANDS, EFFECT30_Y_ADDS, EFFECT30_LINES, 0);
    work_x(0);
    work_y(0xAF, 0);
    write_band(line, WORK);
}

/*
 * @routine 0045:09B RasterEffect31
 * WHAT IT DOES: Raster effect 31: the sprites off from the first line and back on from compare $57, with band 1's Y low set to $17 for
 * its band; then band 0 at Y $A7 from compare $E7.
 */
static void effect_31(uint32_t first)
{
    uint32_t line = loc(0x57);

    split_sprites_off_from(first);
    split_sprites_on_from(line);
    g.band_bgy_lo[1] = 0x17;
    write_band(line, 1);
    work_x(0);
    work_y(0xA7, 0);
    write_band(loc(0xE7), WORK);
}

bool plan_more_effects(uint8_t effect, uint32_t first)
{
    switch (effect) {
    case 3: effect_3(first); break;
    case 4: effect_4(first); break;
    case 5: effect_5(first); break;
    case 6: effect_6_7(first, 0); break;
    case 7: effect_6_7(first, 1); break;
    case 8: effect_8(first); break;
    case 9: effect_9(first); break;
    case 10: effect_10(first); break;
    case 11: effect_11(first); break;
    case 13: effect_13(first); break;
    case 14: effect_14(first); break;
    case 15: effect_15(first); break;
    case 16: effect_16(first); break;
    case 17: effect_17(first); break;
    case 19: effect_19(first); break;
    case 20: effect_20(first); break;
    case 22: effect_22(first); break;
    case 23: effect_23_29_25(first, 0x101); break;
    case 24: effect_24(first); break;
    case 25: effect_23_29_25(first, 0); break;
    case 26: effect_26(first); break;
    case 27: effect_27(first); break;
    case 28: effect_28(first); break;
    case 29: effect_23_29_25(first, 0x118); break;
    case 30: effect_30(first); break;
    case 31: effect_31(first); break;
    default: return false;
    }
    return true;
}
