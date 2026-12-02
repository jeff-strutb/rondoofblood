/*
 * scene_0e.c: the cutscene of scenes $0E and $0F (the screen after most stages): the script engine (cutscene.c) with this
 * overlay's begin and its own kinds, the rising scroll, the two pieces that swing apart and the two raster bands that are
 * pulled apart.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/cutscene_tables.h"
#include "math/math.h"
#include "menu/cutscene.h"
#include "menu/menu_internal.h"
#include "system/reset.h"
#include "system/state.h"

enum {
    PROGRESS_BIT = 0x08,                /* bit 3 of the progress byte the slot keeps */
    RASTER_EFFECT = 0x13,
    HALF_DOT = 0x80,
    PIECE_WAIT_A = 0x50,
    PIECE_WAIT_B = 0x60,
    PIECE_LIMIT_A = 0x10,               /* a piece swings while its count is above these */
    PIECE_LIMIT_B = 0x08,
    PIECE_WAVE_VALUE = 2,
    PIECE_ANGLE_BASE = 0xC0,
    PIECE_Y_A = 0x43,
    PIECE_GAP_A = 0x28,                 /* the second piece hangs this far below the first */
    PIECE_Y_B = 0x53,
    BANDS_UPPER = 5,                    /* the two raster bands the scene pulls apart */
    BANDS_LOWER = 6,
    BANDS_A_UPPER_START = 0x47,
    BANDS_A_LOWER_START = 0x97,
    BANDS_A_UPPER_END = 0x2F,
    BANDS_A_LOWER_END = 0xBF,
    BANDS_A_HOLD_LOW = 0xFF,
    BANDS_A_HOLD_HIGH = 0,
    BANDS_B_UPPER_START = 0x3F,
    BANDS_B_LOWER_START = 0x8F,
    BANDS_B_UPPER_END = 0x27,
    BANDS_B_LOWER_END = 0xC7,
    BANDS_B_HOLD_LOW = 0x70,
    BANDS_B_HOLD_HIGH = 1,
    ANGLE_SHIFT = 3
};

/*
 * @routine 1E61:00B EndingBegin1E61
 * WHAT IT DOES: Starts the scene of $0E and $0F: bit 3 of the progress byte, the script of the character, the frame counter
 * $FFFF, and on to the next sub-mode.
 * WAITS: yes, through the game's reset (the vertical blank).
 */
static WaitRun begin(void)
{
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    g.progress_character |= PROGRESS_BIT;
    cutscene_start(cutscene_script(CUTSCENE_0E, g.character));
    return WAIT_DONE;
}

/*
 * @routine 1E61:236 Scene0ERiseScroll
 * WHAT IT DOES: Waits a frame, then scrolls: X low up one and Y (16.8) up half a dot a frame until X low wraps.
 */
static void rise_scroll(unsigned object)
{
    Object *o = &g.objects[object];
    unsigned total;

    if (o->state == 0) {
        o->state++;
        return;
    }
    if (o->state != 1)
        return;
    g.scroll_x_lo[0]++;
    total = (unsigned)g.scroll_y_frac[0] + HALF_DOT;
    g.scroll_y_frac[0] = (uint8_t)total;
    g.scroll_y_lo[0] = (uint8_t)(g.scroll_y_lo[0] + (total > 0xFF ? 1 : 0));
    if ((uint8_t)(g.scroll_x_lo[0] + 1) == 0)
        o->state++;
}

/*
 * @routine 1E61:277 Scene0EPieceStart
 * @routine 1E61:2D2 Scene0EPieceStartB
 * WHAT IT DOES: Sets the work count and goes on.
 */
static void piece_start(Object *o, unsigned wait)
{
    o->work_d = (uint8_t)wait;
    o->state++;
}

/* The two pieces, objects 0 and 1: object 0's X up and object 1's X down a frame. */
static void pieces_apart(void)
{
    if (++g.objects[0].x_lo == 0)
        g.objects[0].x_hi++;
}

/*
 * @routine 1E61:280 Scene0EPieceSwingA
 * @routine 1E61:2DB Scene0EPieceSwingB
 * WHAT IT DOES: Counts down; above the limit the two pieces swing on a sine and move apart (the first sets the second
 * $28 below it, the second sets them level).
 */
static void piece_swing(Object *o, unsigned limit, unsigned base, bool gap)
{
    if ((uint8_t)(--o->work_d) == 0xFF) {
        o->state++;
        return;
    }
    if (o->work_d >= limit) {
        uint8_t angle = (uint8_t)((uint8_t)(o->work_d << ANGLE_SHIFT) + PIECE_ANGLE_BASE);
        uint8_t y = (uint8_t)(base + ((scale_by_sine(angle, PIECE_WAVE_VALUE) >> 8) & 0xFF));

        g.objects[0].y_lo = y;
        g.objects[1].y_lo = gap ? (uint8_t)(y + PIECE_GAP_A) : y;
        pieces_apart();
    }
    g.objects[1].x_lo--;
}

/*
 * @routine 1E61:25F Scene0EStepsA
 * WHAT IT DOES: Goes to the step its state names: the piece's start, its swing.
 */
static void steps_a(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0)
        piece_start(o, PIECE_WAIT_A);
    else if (o->state == 1)
        piece_swing(o, PIECE_LIMIT_A, PIECE_Y_A, true);
}

/*
 * @routine 1E61:2BA Scene0EStepsB
 * WHAT IT DOES: As StepsA with the other start and swing.
 */
static void steps_b(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0)
        piece_start(o, PIECE_WAIT_B);
    else if (o->state == 1)
        piece_swing(o, PIECE_LIMIT_B, PIECE_Y_B, false);
}

/*
 * @routine 1E61:312 Scene0EBandsA
 * @routine 1E61:37E Scene0EBandsB
 * WHAT IT DOES: Starts raster effect $13, then after a count pulls two raster bands apart by half a dot a frame until the
 * lower reaches its end ($BF, or $C7 for the second).
 */
static void bands(Object *o, unsigned upper_start, unsigned lower_start, unsigned upper_end, unsigned lower_end,
                  unsigned hold_low, unsigned hold_high)
{
    unsigned total;

    switch (o->state) {
    case 0:
        g.raster_effect = RASTER_EFFECT;
        g.scroll_y_hi[0]++;
        g.scroll_y_lo[BANDS_UPPER] = (uint8_t)upper_start;
        g.scroll_y_lo[BANDS_LOWER] = (uint8_t)lower_start;
        g.scroll_x_hi[2]++;
        o->work_e = (uint8_t)hold_high;
        o->work_d = (uint8_t)hold_low;
        o->state++;
        break;
    case 1:
        if ((uint8_t)(--o->work_d) != 0)
            break;
        if (((uint8_t)(--o->work_e) & 0x80) == 0)
            break;
        o->state++;
        break;
    case 2:
        if (g.scroll_y_lo[BANDS_UPPER] != upper_end) {
            unsigned frac = g.scroll_y_frac[BANDS_UPPER];

            g.scroll_y_frac[BANDS_UPPER] = (uint8_t)(frac - HALF_DOT);
            g.scroll_y_lo[BANDS_UPPER] = (uint8_t)(g.scroll_y_lo[BANDS_UPPER] - (frac >= HALF_DOT ? 0 : 1));
        }
        total = (unsigned)g.scroll_y_frac[BANDS_LOWER] + HALF_DOT;
        g.scroll_y_frac[BANDS_LOWER] = (uint8_t)total;
        g.scroll_y_lo[BANDS_LOWER] = (uint8_t)(g.scroll_y_lo[BANDS_LOWER] + (total > 0xFF ? 1 : 0));
        if (g.scroll_y_lo[BANDS_LOWER] == lower_end)
            o->state++;
        break;
    default:
        break;
    }
}

static void bands_a(unsigned object)
{
    bands(&g.objects[object], BANDS_A_UPPER_START, BANDS_A_LOWER_START, BANDS_A_UPPER_END, BANDS_A_LOWER_END,
          BANDS_A_HOLD_LOW, BANDS_A_HOLD_HIGH);
}

static void bands_b(unsigned object)
{
    bands(&g.objects[object], BANDS_B_UPPER_START, BANDS_B_LOWER_START, BANDS_B_UPPER_END, BANDS_B_LOWER_END,
          BANDS_B_HOLD_LOW, BANDS_B_HOLD_HIGH);
}

static void play_list_once(unsigned object)
{
    cutscene_play_list_once(CUTSCENE_0E, object);
}

static void slide_for_count(unsigned object)
{
    cutscene_slide_for_count(CUTSCENE_0E, object);
}

static const CutsceneKind KINDS[] = {
    0, 0, play_list_once, slide_for_count, bands_b, bands_a, steps_b, rise_scroll, steps_a
};

static const CutsceneScene SCENE = { CUTSCENE_0E, KINDS, sizeof KINDS / sizeof KINDS[0], begin, false, 0 };

/*
 * @routine 1E61:000 Scene0EStep
 * WHAT IT DOES: One call of the scene (the overlay's entry 0).
 */
WaitRun scene_0e_step(void)
{
    return cutscene_step(&SCENE);
}
