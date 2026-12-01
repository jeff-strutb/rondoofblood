/*
 * raster.c: the raster effects (src/rondo/system/raster.c). An effect is a handler the raster interrupt ran once for
 * each band; step 0 at the first line, then one more for each compare line the last one set. Here an effect is a
 * function of its step that says what the handler wrote: the band whose scroll goes in, and the line of the next step
 * or none. A handler writes only the bands (the game's scroll copied at the frame's start), so the steps can all be
 * run when the frame starts.
 *
 * Converted: effects 0, 1 and 2. The others print their number once (stand-in, FRAME.md) until each is converted, in
 * the order the stages use them (BOOT.md section 3).
 */
#include <stdio.h>

#include "npce/npce.h"
#include "system/state.h"
#include "video/raster.h"
#include "video/video.h"

#define WORK_BAND 8                     /* band 8 of the tables: where most effects build their next scroll */
#define COMPARE_BASE 64                 /* the compare is the picture's line plus this (api.md 3.6) */
#define PLAN_MAX 16                     /* the most bands an effect writes (effect 8's steps are the most) */

typedef struct Band {
    uint32_t line;                      /* the picture's line from which the scroll holds */
    int32_t x, y;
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

void raster_plan_begin(uint8_t effect, uint8_t first_line)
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
    default:
        unconverted("RasterEffect", effect);
        break;
    }
}

void raster_plan_send(void)
{
    for (unsigned i = 0; i < plan_count; i++) {
        npce_line(plan[i].line, NPCE_LINE_SCROLL_X, plan[i].x);
        npce_line(plan[i].line, NPCE_LINE_SCROLL_Y, plan[i].y);
    }
}
