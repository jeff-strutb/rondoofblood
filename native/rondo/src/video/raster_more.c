/*
 * raster_more.c: the raster effects past the first stage's, from src/rondo/system/raster.c. As raster.c's: an effect is the handler the
 * raster interrupt ran once for each band, and here its plan: the band whose scroll holds from each picture line, and what else the
 * handler wrote by line. The conventions the record's handlers use and these keep:
 *   - RasterBandThenLine(band, a) and RasterSetNextLine(a): `a` is the next interrupt's compare value, the picture line plus 64. Here every
 *     split is held as its picture line (the compare less 64, shown beside each); a compare below 64 is no line of the picture and a split
 *     there is at line 0, as before (top_clamped).
 *   - a table's "lines" bytes are picture lines (the handler adds $40 to make the compare); a table's Y adds go to the band's Y low.
 *   - the handlers' "background off" cleared bit 6 of the VDC's control, which is the SPRITE enable (bit 7 is the background's):
 *     here the sprites go off or on from the line (split_sprites_off_from).
 *   - the sprite colours flattened ($101 to $10F, the sprite palette 0's colours 1 to 15, to colour 7) are palette changes by line.
 * The frame's own copy of the scroll (bands_copy_start) is what the bands read; the working band 8 is built from them.
 *
 * Which effect a stage uses is the stage's own record: effect 12 is the first stage's (raster.c), 21 the second's; the rest are the later
 * stages' (their entry records name them: the effect byte of each section's record).
 * Effects 26 and 27 read a mark per step of g.raster_marks: $70 and $1C steps, the bytes stage 16's shade (kind $2B) marks and takes.
 * An effect number the table (RasterEffects, 32 words, effects 0 to 31) has but this file has no handler for stops the run.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "data/video_tables.h"
#include "npce/npce.h"
#include "system/state.h"
#include "video/raster.h"
#include "video/raster_more.h"
#include "video/video.h"

#define WORK 8
#define MASK_BYTE 0xFFu
#define FRAME_END_LINE 225u             /* the last split the sprite colours' handlers set, past the picture's last line: compare $121 = 289, less 64 */

#define SPRITE_COLOURS 0x100u           /* the palette numbers of the sprite colours: sprite palette p, colour c is this + 16 * p + c */
#define SPRITE_PALETTE_FIRST (SPRITE_COLOURS + 1u)   /* the colours the sprite flattening changes: sprite palette 0, colours 1 to 15 */
#define SPRITE_PALETTE_COUNT 15u
#define FLAT_COLOUR 0x007u

/* A split line from a value that may lie above the picture: the first line when it does (the compare was below 64). */
static uint32_t top_clamped(int line)
{
    return line > 0 ? (uint32_t)line : 0;
}

/* The split line of an edge byte the original made a compare by adding $40 to it as a byte: the edge itself while the sum fits (edge below
   $C0); from $C0 on the sum wraps to a compare below $40, which is the first line. Same line as the compare form on all 256 edges. */
static uint32_t line_of_edge(uint8_t edge)
{
    return edge < 0xC0u ? edge : 0;
}

static void write_band(uint32_t line, unsigned band)
{
    split_band_from(line, band);
}

/* The working band takes `band`'s X pixel. */
static void work_x(unsigned band)
{
    g.band_x[WORK] = scroll_with_px(g.band_x[WORK], scroll_px(g.band_x[band]));
}

/* The working band's X pixel set, and its Y pixel set (the fraction stays), or the Y's low byte alone. */
static void work_x_px(uint16_t pixel)
{
    g.band_x[WORK] = scroll_with_px(g.band_x[WORK], pixel);
}

static void work_y(uint16_t pixel)
{
    g.band_y[WORK] = scroll_with_px(g.band_y[WORK], pixel);
}

static void work_y_screen(uint8_t screen)
{
    g.band_y[WORK] = scroll_with_screen(g.band_y[WORK], screen);
}

static void work_y_in_screen(uint8_t low)
{
    g.band_y[WORK] = scroll_with_px_in_screen(g.band_y[WORK], low);
}

/* The working band's Y is band `band`'s with `add` added (a byte add's carry into the high byte is the 16-bit add). */
static void work_y_plus(unsigned band, uint16_t add)
{
    work_y((uint16_t)(scroll_px(g.band_y[band]) + add));
}

/* The working band's X is band 1's moved by a wave's word. */
static void work_x_band1_plus_wave(uint16_t wave)
{
    work_x_px((uint16_t)(scroll_px(g.band_x[1]) + wave));
}

/* A band's Y moved by `delta` lines of 256 (the line a band is written at is one further for its band). The original added to the pixel's
   high byte alone, which wraps at 256 with no carry out of it; the pixel is 16 bits, so the whole pixel plus delta * 256 is the same. */
static void band_y_high_add(unsigned band, int delta)
{
    g.band_y[band] = scroll_with_px(g.band_y[band], (uint16_t)(scroll_px(g.band_y[band]) + (unsigned)(delta * 0x100)));
}

/* Where a wave starts: the counter over 2^shift plus the step, to three bits (the word the original indexed at twice it). */
static unsigned wave_phase(uint8_t counter, unsigned shift, unsigned step)
{
    return ((unsigned)(counter >> shift) + step) & 7u;
}

/* A table step of the many-band effects: the working band takes the band the step names, its Y moved on by the step's Y add (a byte in
   some effects' tables, a word in others: one 16-bit add, the same result on every path), and is written at `*line`; the next line comes
   from the step. */
static void table_step(uint32_t *line, RasterStep step)
{
    work_x(step.band);
    work_y_plus(step.band, step.y_add);
    write_band(*line, WORK);
    *line = step.line;
}

/* The original's flatten step (reference system/raster.c:794-826 flatten_colours, a step of effects 8, 23, 25 and 29).
   The sprite palette 0's colours 1 to 15 flattened from `line`, and put back at the frame's end. In the same step the original writes the
   VDC's control as the game's own copy ANDed with FlickerMasks[frame count & 1] (system/raster.c:818-821; masks $BF and $FF): on the frames
   whose count is even the sprite enable (bit 6) is cleared from `line` to the frame's end, on the odd ones it is set again from `line`. */
static void flatten_colours(uint32_t line)
{
    uint16_t saved[SPRITE_PALETTE_COUNT];

    palette_read(SPRITE_PALETTE_FIRST, SPRITE_PALETTE_COUNT, saved);
    for (unsigned i = 0; i < SPRITE_PALETTE_COUNT; i++)
        split_line_event(line + RASTER_FLATTEN_PALETTE_LAG, NPCE_LINE_PALETTE + (int)(SPRITE_PALETTE_FIRST + i), FLAT_COLOUR);
    for (unsigned i = 0; i < SPRITE_PALETTE_COUNT; i++)
        split_line_event(FRAME_END_LINE, NPCE_LINE_PALETTE + (int)(SPRITE_PALETTE_FIRST + i), saved[i]);
    if ((raster_flicker_mask(g.frame_count & 1u) & 0x40u) != 0)
        split_line_event(line + RASTER_FLATTEN_CONTROL_LAG, NPCE_LINE_SPRITES_ON, 1);
    else
        split_line_event(line + RASTER_FLATTEN_CONTROL_LAG, NPCE_LINE_SPRITES_ON, 0);
}

/*
 * @routine 0043:55C RasterEffect3
 * WHAT IT DOES: Raster effect 3: three bands, the first split moving with half of band 3's Y scroll: band 1 from the first line; the
 * split's line is 111 ($6F, compare $AF less 64) less that half; the second band takes band 2 with its Y offset $6F; the last, band 0 at Y $BF, at
 * line 191 less band 3's Y (compare $FF less 64).
 */
static void effect_3(uint32_t first)
{
    uint8_t half = (uint8_t)(scroll_px_in_screen(g.band_y[3]) >> 1);
    uint32_t line;

    write_band(first, 1);
    work_y_in_screen(half);
    line = top_clamped(111 - (int)half);    /* compare (uint8_t)($AF - half), half at most 127: no byte wrap; less 64 is 111 - half */
    work_x(2);
    work_y_plus(2, 0x6F);
    write_band(line, WORK);
    line = top_clamped(191 - (int)scroll_px_in_screen(g.band_y[3]));    /* compare $FF - y, y a byte: no wrap; less 64 is 191 - y */
    work_x(0);
    work_y_in_screen(0xBF);
    write_band(line, WORK);
}

/*
 * @routine 0043:5B1 RasterEffect4
 * WHAT IT DOES: Raster effect 4: band 0's X with band 1's Y, in one step, from the first line.
 */
static void effect_4(uint32_t first)
{
    work_x(0);
    work_y(scroll_px(g.band_y[1]));
    write_band(first, WORK);
}

/*
 * @routine 0043:5CC RasterEffect5
 * WHAT IT DOES: Raster effect 5: four bands, split at lines 31, 63 and 191 (compares $5F, $7F, $FF): band 1, then bands 2, 1 and 0 with Y offsets $1F, $3F, $BF.
 */
static void effect_5(uint32_t first)
{
    write_band(first, 1);
    work_x(2);
    work_y_plus(2, 0x1F);
    write_band(31, WORK);
    work_x(1);
    work_y_plus(1, 0x3F);
    write_band(63, WORK);
    work_x(0);
    work_y_plus(0, 0xBF);
    write_band(191, WORK);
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
    line = 39;                                              /* compare $67 = 103 */
    for (unsigned step = 1; step <= 5; step++)
        table_step(&line, words ? raster_step_effect7(step) : raster_step_effect6(step));
    work_x(1);
    if (words)
        work_y(0x11B);
    else
        work_y_in_screen(0xDB);
    write_band(line, WORK);
}

/*
 * @routine 0043:76A RasterEffect8
 * @routine 0043:73F RasterEffect8Step0
 * @routine 0043:74F RasterEffect8Step3
 * @routine 0043:730 RasterEffect8Step4
 * WHAT IT DOES: Raster effect 8: the most elaborate of the splits: band 5 scrolled one line further for its band, two bands from tables
 * (word Y offsets), band 0 at Y $6F, the sprites off below line 159, the sprite colours flattened (and the sprites off on the frames the
 * flicker mask says) from line 160, and put back at the frame's end.
 */
static void effect_8(uint32_t first)
{
    uint32_t line;

    band_y_high_add(5, 1);
    write_band(first, 5);
    band_y_high_add(5, -1);
    line = 31;                                              /* compare $5F = 95 */
    table_step(&line, raster_step_effect8(1));
    table_step(&line, raster_step_effect8(2));
    work_x(0);
    work_y(0x6F);
    write_band(line, WORK);
    line = 159;                                             /* compare $DF = 223 */
    split_sprites_off_from(line);
    line = 160;                                             /* compare $E0 = 224 */
    flatten_colours(line);
}

/* Effects 9 and 10: two bands of a three-step split, the last at a fixed Y. */
static void three_step(uint32_t first, uint32_t line0, uint8_t y1, uint32_t line1, uint8_t y2)
{
    write_band(first, 0);
    work_x(1);
    work_y_screen(1);
    work_y_in_screen(y1);
    write_band(line0, WORK);
    work_x(0);
    work_y(y2);
    write_band(line1, WORK);
}

/*
 * @routine 0044:03D RasterEffect9
 * WHAT IT DOES: Raster effect 9: three bands, split at lines 63 and 127 (compares $7F, $BF): band 0, band 1 at Y $13F, band 0 at Y $7F.
 */
static void effect_9(uint32_t first)
{
    three_step(first, 63, 0x3F, 127, 0x7F);
}

/*
 * @routine 0044:07F RasterEffect10
 * WHAT IT DOES: Raster effect 10: three bands, split at lines 95 and 159 (compares $9F, $DF): band 0, band 1 at Y $15F, band 0 at Y $9F.
 */
static void effect_10(uint32_t first)
{
    three_step(first, 95, 0x5F, 159, 0x9F);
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

    band_y_high_add(4, 1);
    write_band(first, 4);
    band_y_high_add(4, -1);
    line = 31;                                              /* compare $5F = 95 */
    for (unsigned step = 1; step <= 4; step++)
        table_step(&line, raster_step_effect13(step));
    work_x(0);
    work_y_in_screen(0xCF);
    write_band(line, WORK);
    if (scroll_px_in_screen(g.scroll_x[7]) != 0)
        split_sprites_off_from(line);
}

/*
 * @routine 0044:1D1 RasterEffect14
 * WHAT IT DOES: Raster effect 14: band 4, then band 0 (Y high from band 0's, low $2F) from line 47 (compare $6F), then the sprite colours flattened
 * from line 209 (compare $0111) and put back at the frame's end.
 */
static void effect_14(uint32_t first)
{
    write_band(first, 4);
    work_x(0);
    work_y_screen(scroll_screen(g.band_y[0]));                         /* band 0's Y screen byte, the pixel in the screen $2F */
    work_y_in_screen(0x2F);
    write_band(47, WORK);                                              /* compare $6F = 111 */
    flatten_colours(209);                                              /* compare $111 = 273 */
}

/*
 * @routine 0044:216 RasterEffect15
 * WHAT IT DOES: Raster effect 15: a water wave: band 2, then for 20 steps the band each line pair shifted sideways by a table that moves
 * with the frame's count (X from band 1 plus the wave, Y moving on two lines a step), then band 0 at Y $1B7.
 */
static void effect_15(uint32_t first)
{
    /* The first split's compare is the byte (uint8_t)($CF - water): for water up to $CF no wrap and the line is $8F - water (compare less 64);
       for water from $D0 the byte wraps to $1CF - water, a line of $18F - water. Later splits are two lines apart from it, the sum not a byte. */
    int base = g.water_line <= 0xCFu ? 0x8F - (int)g.water_line : 0x18F - (int)g.water_line;
    uint32_t line = top_clamped(base);

    write_band(first, 2);
    for (unsigned step = 1; step <= 0x14; step++) {
        unsigned doubled = (uint8_t)((step - 1u) << 1);
        /* band 1's Y with the step added to its pixel in the screen, the carry out dropped (the screen stays), then $8F added whole */
        unsigned stepped = scroll_screen(g.band_y[1]) * 256u + (uint8_t)(scroll_px_in_screen(g.band_y[1]) + doubled);

        work_y((uint16_t)(stepped + 0x8F));
        work_x_band1_plus_wave(raster_water_wave(wave_phase(g.frame_tick, 3, step)));
        write_band(line, WORK);
        line = top_clamped(base + (int)(step << 1));
    }
    work_x(0);
    work_y(0x1B7);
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
    line = 23;                                              /* compare $57 = 87 */
    for (unsigned step = 1; step <= 4; step++)
        table_step(&line, raster_step_effect16(step));
    work_x(1);
    work_y_in_screen(0xBF);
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
    line = 39;                                              /* compare $67 = 103 */
    for (unsigned step = 1; step <= 4; step++)
        table_step(&line, raster_step_effect17(step));
    work_x(2);
    work_y_in_screen(0xD7);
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
    line = line_of_edge(scroll_px_in_screen(g.band_y[5]));
    write_band(line, 1);
    split_sprites_on_from(line);
    line = scroll_px_in_screen(g.band_y[6]);
    if (scroll_screen(g.band_y[6]) == 0)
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

    for (;;) {                                  /* the step only goes up (0 to 4) and step 4 returns: at most five rounds */
        uint8_t edge;

        if (step == 0) {
            write_band(line, 3);
            edge = scroll_px_in_screen(g.band_y[5]);
            step = 1;
            if (edge >= 0x60)
                edge = 0x5F;
            else
                step = 2;
            line = line_of_edge(edge);
        } else if (step == 1) {
            write_band(line, 0);
            edge = scroll_px_in_screen(g.band_y[5]);
            if (edge >= 0x77) {
                step = 4;
                line = 0xA7;                      /* compare $E7 */
            } else {
                step = 2;
                line = line_of_edge(edge);
            }
        } else if (step == 2) {
            write_band(line, 1);
            split_sprites_off_from(line);
            step = 3;
            edge = scroll_px_in_screen(g.band_y[6]);
            if (edge == 0xBF)
                return;                         /* no compare is written: the effect ends here */
            if (edge >= 0xA7)
                step = 4;
            line = line_of_edge(edge);
        } else if (step == 3) {
            write_band(line, 6);
            split_sprites_on_from(line);
            step = 4;
            edge = scroll_px_in_screen(g.band_y[6]);
            line = line_of_edge(edge >= 0xA8 ? edge : 0xA7);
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
 * more than band 0's, high 0, from line 39 (compare $67).
 */
static void effect_22(uint32_t first)
{
    work_y(0x110);
    work_x(2);
    write_band(first, WORK);
    work_x(0);
    work_y((uint8_t)(scroll_px_in_screen(g.band_y[0]) + 0x27u));
    write_band(39, WORK);                                  /* compare $67 = 103 */
}

/*
 * @routine 0044:5E1 RasterEffect23
 * @routine 0044:609 RasterEffect29
 * @routine 0044:5FE RasterEffect25
 * WHAT IT DOES: Raster effects 23, 29 and 25: the sprite colours flattened and put back at the frame's end: 23 from line 193 (compare $0101, a first
 * compare, then the colours' steps), 29 from line 216 (compare $0118), 25 at once.
 */
static void effect_23_29_25(uint32_t first, uint32_t line)
{
    flatten_colours(line == 0 ? first : line);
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
    unsigned next_line = 191;                   /* compare $00FF = 255, less 64; the original keeps the compare in band 2's X pixel (nothing reads band 2 in this effect) */

    write_band(first, 0);
    line = next_line;
    for (unsigned step = 1; step <= 0x10; step++) {
        unsigned beat = ((((counter >> 3) + step) & MASK_BYTE) >> 3) & 1u;

        work_y((uint8_t)((step - 1u) * 2u + scroll_px_in_screen(g.band_y[1])));
        work_x_band1_plus_wave(raster_deep_wave(wave_phase((uint8_t)counter, 3, step)));
        write_band(line, WORK);
        next_line += beat + 2u;                 /* at most 191 + 16 * 3: the original's 16-bit compare does not wrap */
        line = next_line;
    }
    write_band(line, 1);
}

/* The mark of a step of the marked effects' table (see the file header). */
static uint8_t mark_of(unsigned step)
{
    if (step >= RASTER_MARKS) {
        fprintf(stderr, "rondo: mark_of: step %u, the marks table has %u\n", step, (unsigned)RASTER_MARKS);
        exit(1);
    }
    return g.raster_marks[step];
}

/* Whether a step of the table is marked (the original's bit 7 of the same byte). */
static bool marked_of(unsigned step)
{
    if (step >= RASTER_MARKS) {
        fprintf(stderr, "rondo: marked_of: step %u, the marks table has %u\n", step, (unsigned)RASTER_MARKS);
        exit(1);
    }
    return g.raster_marked[step];
}

/* Effects 26 and 27: a table of bands in RAM, each marked: bit 7 clear stands still, set follows the deep wave. Each step is a line or eight apart. */
static void marked_bands(uint32_t first, unsigned limit, unsigned shift)
{
    uint32_t line;
    uint8_t counter = g.wave_counter;

    write_band(first, 0);
    line = 1;                                                /* compare $41 = 65 */
    for (unsigned step = 1; step < limit; step++) {
        uint8_t mark = mark_of(step);
        bool marked = marked_of(step);

        uint8_t y_in_screen = (uint8_t)(((step - 1u) << shift) + 1u);

        if (!marked) {
            work_y_screen(0);                                     /* the pixel: screen byte 0, in-screen byte the step's */
            work_y_in_screen(y_in_screen);
            work_x_px(0x100);
        } else {
            unsigned index = (unsigned)(((counter >> 2) + step) & 7u);         /* the word at twice it */

            work_y_screen(1);
            work_y_in_screen(y_in_screen);
            work_x_px(raster_deep_wave(index));
        }
        /* the mark added to the pixel in the screen: the carry out is dropped, the screen stays */
        g.band_x[WORK] = scroll_with_px_in_screen(g.band_x[WORK], (uint8_t)(scroll_px_in_screen(g.band_x[WORK]) + mark));
        write_band(line, WORK);
        line = (step << shift) + 1u;                        /* compare (step << shift) + $41, less 64; at most $121 less 64 = 225, no mask needed */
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
 * WHAT IT DOES: Raster effect 28: a band every two lines from line 103 (compare $A7), each shaking a pixel or two sideways, now and then, at random:
 * band 3, then ten steps with band 3's X (when the frame's count and the step land on zero the random byte's low bit plus one is added),
 * then band 0 at Y $7F.
 */
static void effect_28(uint32_t first)
{
    uint32_t line;

    write_band(first, 3);
    line = 103;                                              /* compare $A7 = 167 */
    for (unsigned step = 1; step < 0x0C; step++) {
        unsigned shake = (((unsigned)(g.frame_tick >> 3) + step) & MASK_BYTE) >> 1;

        uint8_t y_in_screen = (uint8_t)((step << 1) + 0x67u);

        if (step == 1)
            y_in_screen = (uint8_t)(y_in_screen - 2u);
        work_y(y_in_screen);
        work_x(3);
        if ((shake & 0x0Fu) == 0)
            work_x_px((uint16_t)(scroll_px(g.band_x[WORK]) + 1u + ((g.random >> 24) & 1u)));
        write_band(line, WORK);
        line = (step << 1) + 105u;                         /* compare (step << 1) + $A9, less 64; at most $0B * 2 + 105 = 127 */
    }
    work_x(0);
    work_y(0x7F);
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
    line = 79;                                              /* compare $8F = 143 */
    for (unsigned step = 1; step <= 3; step++)
        table_step(&line, raster_step_effect30(step));
    work_x(0);
    work_y(0xAF);
    write_band(line, WORK);
}

/*
 * @routine 0045:09B RasterEffect31
 * WHAT IT DOES: Raster effect 31: the sprites off from the first line and back on from line 23 (compare $57), with band 1's Y low set to $17 for
 * its band; then band 0 at Y $A7 from line 167 (compare $E7).
 */
static void effect_31(uint32_t first)
{
    uint32_t line = 23;                                   /* compare $57 = 87 */

    split_sprites_off_from(first);
    split_sprites_on_from(line);
    g.band_y[1] = scroll_with_px_in_screen(g.band_y[1], 0x17);
    write_band(line, 1);
    work_x(0);
    work_y(0xA7);
    write_band(167, WORK);                                /* compare $E7 = 231 */
}

void plan_more_effects(uint8_t effect, uint32_t first)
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
    case 23: effect_23_29_25(first, 193); break;
    case 24: effect_24(first); break;
    case 25: effect_23_29_25(first, 0); break;
    case 26: effect_26(first); break;
    case 27: effect_27(first); break;
    case 28: effect_28(first); break;
    case 29: effect_23_29_25(first, 216); break;
    case 30: effect_30(first); break;
    case 31: effect_31(first); break;
    default:
        fprintf(stderr, "rondo: plan_more_effects: raster effect %u has no handler here\n", effect);
        exit(1);
    }
}
