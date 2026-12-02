/*
 * raster.c: the raster effects (src/rondo/system/raster.c). An effect is a handler the raster interrupt ran once for
 * each band; step 0 at the first line, then one more for each compare line the last one set. Here an effect is a
 * function of its step that says what the handler wrote: the band whose scroll goes in, and the line of the next step
 * or none. A handler writes only the bands (the game's scroll copied at the frame's start), so the steps can all be
 * run when the frame starts.
 *
 * Converted: effects 0, 1, 2, 12, 18 and 21. The others print their number once (stand-in, FRAME.md) until each is converted, in
 * the order the stages use them (BOOT.md section 3).
 */
#include <stdio.h>

#include "npce/npce.h"
#include "data/video_tables.h"
#include "system/state.h"
#include "video/raster.h"
#include "video/video.h"

#define WORK_BAND 8                     /* band 8 of the tables: where most effects build their next scroll */
#define COMPARE_BASE 64                 /* the compare is the picture's line plus this (api.md 3.6) */
#define PLAN_MAX 16                     /* the most bands an effect writes (effect 8's steps are the most) */

typedef struct Band {
    uint32_t line;                      /* the picture's line from which the scroll holds */
    int32_t x, y;
    uint8_t layer_off;                  /* the background switched off from this line (the effect's handler cleared its enable) */
} Band;

static Band plan[PLAN_MAX];
static unsigned plan_count;

/* A band of the tables: its scroll as the controller's registers hold it (BXR 10 bits, BYR 9 bits). */
static int32_t band_x(unsigned band)
{
    return (int32_t)((g.band_bgx_lo[band] | (g.band_bgx_hi[band] << 8)) & 0x3FF);
}

static int32_t band_y(unsigned band)
{
    return (int32_t)((g.band_bgy_lo[band] | (g.band_bgy_hi[band] << 8)) & 0x1FF);
}

/* @routine 0043:2F9 WriteBandScroll, from a handler: band `band`'s scroll holds from picture line `line` on. */
static void band_from(uint32_t line, unsigned band)
{
    if (plan_count < PLAN_MAX) {
        plan[plan_count].line = line;
        plan[plan_count].x = band_x(band);
        plan[plan_count].y = band_y(band);
        plan[plan_count].layer_off = 0;
        plan_count++;
    }
}

static uint32_t line_of_compare(unsigned compare)
{
    return compare >= COMPARE_BASE ? compare - COMPARE_BASE : 0;
}

static void unconverted(const char *name, unsigned effect)
{
    static uint32_t seen;

    if (effect < 32 && !(seen >> effect & 1u)) {
        seen |= 1u << effect;
        fprintf(stderr, "rondo: raster effect %u (%s) is not converted: no split\n", effect, name);
    }
}

/*
 * @routine 0043:529 RasterEndBand1
 * WHAT IT DOES: Effect 1: one band: from the first line, band 1's scroll, and no more lines.
 */
static void effect_1(uint32_t first)
{
    band_from(first, 1);
}

/*
 * @routine 0043:536 RasterEffect2
 * @routine 0045:0F0 RasterBandThenLine
 * @routine 0043:532 RasterEndWorkBand
 * WHAT IT DOES: Effect 2: two bands, split at compare $BF. Step 0 writes band 1 and asks for the next interrupt at
 * compare $BF; step 1 builds the working band from band 0's X scroll, band 0's Y high byte and Y low $7F, and writes it.
 */
static void effect_2(uint32_t first)
{
    band_from(first, 1);
    g.band_bgx_lo[WORK_BAND] = g.band_bgx_lo[0];
    g.band_bgx_hi[WORK_BAND] = g.band_bgx_hi[0];
    g.band_bgy_hi[WORK_BAND] = g.band_bgy_hi[0];
    g.band_bgy_lo[WORK_BAND] = 0x7F;
    band_from(line_of_compare(0xBF), WORK_BAND);
}

/* The effects' tables are in the resident kernel (data/video_tables.h). */
#define EFFECT12_BANDS 0x4931u
#define EFFECT12_Y_ADDS 0x4934u
#define EFFECT12_LINES 0x4935u

/* The working band takes band `band`'s X, and its Y with `add` added to the low byte, the carry into the high. */
static void work_from(unsigned band, uint8_t add)
{
    unsigned low = g.band_bgy_lo[band] + add;

    g.band_bgx_lo[WORK_BAND] = g.band_bgx_lo[band];
    g.band_bgx_hi[WORK_BAND] = g.band_bgx_hi[band];
    g.band_bgy_lo[WORK_BAND] = (uint8_t)low;
    g.band_bgy_hi[WORK_BAND] = (uint8_t)(g.band_bgy_hi[band] + (low > 0xFF));
}

/*
 * @routine 0044:0CE RasterEffect12
 * WHAT IT DOES: Raster effect 12: five bands from tables. Band 2 from the first line, three steps from the tables (the working
 * band built from a band by step and its Y moved on, the next line by step), then band 5 at Y $B8.
 */
static void effect_12(uint32_t first)
{
    uint32_t line;

    band_from(first, 2);
    line = line_of_compare(0x7F);
    for (unsigned step = 1; step <= 3; step++) {
        work_from(band_effect_byte(EFFECT12_BANDS + step), band_effect_byte(EFFECT12_Y_ADDS + step));
        band_from(line, WORK_BAND);
        line = band_effect_byte(EFFECT12_LINES + step);
    }
    g.band_bgx_lo[WORK_BAND] = g.band_bgx_lo[5];
    g.band_bgx_hi[WORK_BAND] = g.band_bgx_hi[5];
    g.band_bgy_lo[WORK_BAND] = 0xB8;                    /* its Y high stays as the last step left it */
    band_from(line, WORK_BAND);
}

/*
 * @routine 0044:38F RasterEffect18
 * WHAT IT DOES: Raster effect 18: a band whose height the game sets (band 2's Y low), then the rest of the screen following it.
 * HOW: The fixed band (band 0's X low, X high 1, Y $168) to the line in band 2's Y, then band 1 built from band 0 moved down by
 * that height, then the fixed band again at line $E0 less that height.
 */
static void effect_18(uint32_t first)
{
    unsigned height = g.band_bgy_lo[2];
    unsigned low;

    g.band_bgx_lo[WORK_BAND] = g.band_bgx_lo[0];
    g.band_bgx_hi[WORK_BAND] = 0x01;
    g.band_bgy_lo[WORK_BAND] = 0x68;
    g.band_bgy_hi[WORK_BAND] = 0x01;
    band_from(first, WORK_BAND);
    low = g.band_bgy_lo[0] + height;
    g.band_bgx_lo[1] = g.band_bgx_lo[0];
    g.band_bgx_hi[1] = g.band_bgx_hi[0];
    g.band_bgy_lo[1] = (uint8_t)low;
    g.band_bgy_hi[1] = (uint8_t)(low > 0xFF);
    band_from(height, 1);
    band_from((0xE0u - height) & 0xFFu, WORK_BAND);
}

/*
 * @routine 0044:532 RasterEffect21
 * WHAT IT DOES: Raster effect 21: five bands split at compare $7F, $87, $FF and a late one ($0107): band 2 from the first line, band 1,
 * band 3, then band 0 with Y $BF and again with Y $C7, the background off from the last when the stage value is 3.
 */
static void effect_21(uint32_t first)
{
    band_from(first, 2);
    band_from(line_of_compare(0x7F), 1);
    band_from(line_of_compare(0x87), 3);
    g.band_bgx_lo[WORK_BAND] = g.band_bgx_lo[0];
    g.band_bgx_hi[WORK_BAND] = g.band_bgx_hi[0];
    g.band_bgy_lo[WORK_BAND] = 0xBF;
    g.band_bgy_hi[WORK_BAND] = 0;
    band_from(line_of_compare(0xFF), WORK_BAND);
    g.band_bgy_lo[WORK_BAND] = 0xC7;                    /* the same X from band 0, the last band's Y */
    band_from(0x107u - COMPARE_BASE, WORK_BAND);
    if (g.raster_stage == 3)
        plan[plan_count - 1].layer_off = 1;
}

void split_plan_begin(uint8_t effect, uint8_t first_line)
{
    plan_count = 0;
    switch (effect) {
    case 0:
        break;
    case 1:
        effect_1(first_line);
        break;
    case 2:
        effect_2(first_line);
        break;
    case 12:
        effect_12(first_line);
        break;
    case 18:
        effect_18(first_line);
        break;
    case 21:
        effect_21(first_line);
        break;
    default:
        unconverted("RasterEffect", effect);
        break;
    }
}

void split_plan_send(void)
{
    for (unsigned i = 0; i < plan_count; i++) {
        npce_line(plan[i].line, NPCE_LINE_SCROLL_X, plan[i].x);
        npce_line(plan[i].line, NPCE_LINE_SCROLL_Y, plan[i].y);
        if (plan[i].layer_off)
            npce_line(plan[i].line, NPCE_LINE_LAYER_ON, 0);
    }
}

/* ---- what a stage's own raster effect needs to write its plan (the effects of the stages past the first are in system/ files of
   their owners; each calls these) ---- */

void split_band_from(uint32_t line, unsigned band)
{
    band_from(line, band % SCROLL_BANDS);
}

uint32_t split_line_of_compare(unsigned compare)
{
    return line_of_compare(compare);
}

void split_work_band(unsigned x_from_band, uint8_t y_lo, uint8_t y_hi)
{
    x_from_band %= SCROLL_BANDS;
    g.band_bgx_lo[WORK_BAND] = g.band_bgx_lo[x_from_band];
    g.band_bgx_hi[WORK_BAND] = g.band_bgx_hi[x_from_band];
    g.band_bgy_lo[WORK_BAND] = y_lo;
    g.band_bgy_hi[WORK_BAND] = y_hi;
}

void split_layer_off_from(uint32_t line)
{
    if (plan_count == 0)
        return;
    if (plan[plan_count - 1].line == line) {
        plan[plan_count - 1].layer_off = 1;
    } else if (plan_count < PLAN_MAX) {
        plan[plan_count] = plan[plan_count - 1];
        plan[plan_count].line = line;
        plan[plan_count].layer_off = 1;
        plan_count++;
    }
}
