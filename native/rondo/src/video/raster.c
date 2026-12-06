/*
 * raster.c: the raster effects (src/rondo/system/raster.c). An effect is a handler the raster interrupt ran once for
 * each band; step 0 at the first line, then one more for each compare line the last one set. Here an effect is a
 * function of its step that says what the handler wrote: the band whose scroll goes in, and the line of the next step
 * or none. A handler writes only the bands (the game's scroll copied at the frame's start), so the steps can all be
 * run when the frame starts.
 *
 * Effects 0, 1, 2, 12, 18 and 21 are here; 3 to 11, 13 to 17, 19, 20 and 22 to 31 are in raster_more.c (plan_more_effects).
 * An effect number past those prints once and makes no split.
 */
#include <stdio.h>

#include "npce/npce.h"
#include "data/video_tables.h"
#include "system/dev_state.h"
#include "system/state.h"
#include "video/raster.h"
#include "video/raster_more.h"
#include "video/video.h"

#define WORK_BAND 8                     /* band 8 of the tables: where most effects build their next scroll */
#define COMPARE_BASE 64                 /* the compare is the picture's line plus this (api.md 3.6) */
#define PLAN_MAX 160                    /* the most bands an effect writes (effect 26's $70 steps are the most) */
#define EVENT_MAX 48                    /* the most other changes by line an effect makes (the sprite palette's 15 colours twice) */

typedef struct Band {
    uint32_t line;                      /* the picture's line from which the scroll holds */
    int32_t x, y;
} Band;

static Band plan[PLAN_MAX];
STATE_KEEP(plan);
static unsigned plan_count;
STATE_KEEP(plan_count);

/* The other changes an effect's handler made by line: the sprites or the layer off and on, palette entries. */
typedef struct Event {
    uint32_t line;
    int field;
    int32_t value;
} Event;

static Event events[EVENT_MAX];
STATE_KEEP(events);
static unsigned event_count;
STATE_KEEP(event_count);

/* A band of the tables: its scroll as the controller's registers hold it (BXR 10 bits, BYR 9 bits). */
static int32_t band_scroll_x(unsigned band)
{
    return (int32_t)(scroll_px(g.band_x[band]) & 0x3FF);
}

static int32_t band_scroll_y(unsigned band)
{
    return (int32_t)(scroll_px(g.band_y[band]) & 0x1FF);
}

/* The working band takes band `band`'s X pixel. */
static void work_x(unsigned band)
{
    g.band_x[WORK_BAND] = scroll_with_px(g.band_x[WORK_BAND], scroll_px(g.band_x[band]));
}

/* The working band's Y pixel set whole, and its low byte alone. */
static void work_y(uint16_t pixel)
{
    g.band_y[WORK_BAND] = scroll_with_px(g.band_y[WORK_BAND], pixel);
}

static void work_y_in_screen(uint8_t low)
{
    g.band_y[WORK_BAND] = scroll_with_px_in_screen(g.band_y[WORK_BAND], low);
}

/* @routine 0043:2F9 WriteBandScroll, from a handler: band `band`'s scroll holds from picture line `line` on. */
static void band_from(uint32_t line, unsigned band)
{
    if (plan_count < PLAN_MAX) {
        plan[plan_count].line = line;
        plan[plan_count].x = band_scroll_x(band);
        plan[plan_count].y = band_scroll_y(band);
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
 * @routine 0045:0ED RasterSetNextLine
 * @routine 0043:532 RasterEndWorkBand
 * WHAT IT DOES: Effect 2: two bands, split at compare $BF. Step 0 writes band 1 and asks for the next interrupt at
 * compare $BF; step 1 builds the working band from band 0's X scroll, band 0's Y high byte and Y low $7F, and writes it.
 */
static void effect_2(uint32_t first)
{
    band_from(first, 1);
    work_x(0);
    work_y((uint16_t)(scroll_screen(g.band_y[0]) * 256u + 0x7Fu));       /* band 0's Y screen (run-time), the pixel in the screen $7F */
    band_from(line_of_compare(0xBF), WORK_BAND);
}

/* The effects' tables are in the resident kernel (data/video_tables.h). */
/* The working band takes band `band`'s X, and its Y with `add` added to the low byte, the carry into the high. */
static void work_from(unsigned band, uint8_t add)
{
    work_x(band);
    work_y((uint16_t)(scroll_px(g.band_y[band]) + add));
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
        work_from(raster_step_band(RASTER_STEPS_12, step), raster_step_y_add(RASTER_STEPS_12, step));
        band_from(line, WORK_BAND);
        line = raster_step_line(RASTER_STEPS_12, step);
    }
    work_x(5);
    work_y_in_screen(0xB8);                                   /* its Y high stays as the last step left it */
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
    unsigned height = scroll_px_in_screen(g.band_y[2]);
    unsigned low;

    g.band_x[WORK_BAND] = scroll_with_px(g.band_x[WORK_BAND], (uint16_t)(0x100 | scroll_px_in_screen(g.band_x[0])));
    work_y(0x168);
    band_from(first, WORK_BAND);
    low = scroll_px_in_screen(g.band_y[0]) + height;
    g.band_x[1] = scroll_with_px(g.band_x[1], scroll_px(g.band_x[0]));
    g.band_y[1] = scroll_with_px(g.band_y[1], (uint16_t)low);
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
    work_x(0);
    work_y(0xBF);
    band_from(line_of_compare(0xFF), WORK_BAND);
    work_y(0xC7);                        /* the same X from band 0, the last band's Y: the line above set work_y(0xBF), high byte 0, nothing wrote it between */
    band_from(0x107u - COMPARE_BASE, WORK_BAND);
    if (g.raster_stage == 3)
        split_sprites_off_from(0x107u - COMPARE_BASE);       /* the handler cleared the VDC's sprite enable (bit 6 of its control) */
}

void split_plan_begin(uint8_t effect, uint8_t first_line)
{
    plan_count = 0;
    event_count = 0;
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
        if (!plan_more_effects(effect, first_line))
            unconverted("RasterEffect", effect);
        break;
    }
}

void split_plan_send(void)
{
    for (unsigned i = 0; i < plan_count; i++) {
        npce_line(plan[i].line, NPCE_LINE_SCROLL_X, plan[i].x);
        npce_line(plan[i].line, NPCE_LINE_SCROLL_Y, plan[i].y);
    }
    for (unsigned i = 0; i < event_count; i++)
        npce_line(events[i].line, (npce_line_field)events[i].field, events[i].value);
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

void split_work_band(unsigned x_from_band, uint16_t y)
{
    work_x(x_from_band % SCROLL_BANDS);
    work_y(y);
}

void split_line_event(uint32_t line, int field, int32_t value)
{
    if (event_count < EVENT_MAX) {
        events[event_count].line = line;
        events[event_count].field = field;
        events[event_count].value = value;
        event_count++;
    }
}

/* The sprites off from `line` on: the handlers' "background off" cleared bit 6 of the VDC's control, which is the sprite enable (bit 7 is the
   background's; the record's raster.c names it the background's). */
void split_sprites_off_from(uint32_t line)
{
    split_line_event(line, NPCE_LINE_SPRITES_ON, 0);
}

void split_sprites_on_from(uint32_t line)
{
    split_line_event(line, NPCE_LINE_SPRITES_ON, 1);
}

void split_layer_off_from(uint32_t line)
{
    split_line_event(line, NPCE_LINE_LAYER_ON, 0);
}
