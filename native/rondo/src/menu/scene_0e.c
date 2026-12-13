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
#include "system/fault.h"
#include "system/reset.h"
#include "system/state.h"

enum {
    PROGRESS_BIT = 0x08,                /* bit 3 of the progress byte the slot keeps */
    PIECE_A_OBJECT = 0,                 /* the scene's two swinging pieces (StepsA's and StepsB's) */
    PIECE_B_OBJECT = 1,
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
    BANDS_A_HOLD = 0x00FF,
    BANDS_B_UPPER_START = 0x3F,
    BANDS_B_LOWER_START = 0x8F,
    BANDS_B_UPPER_END = 0x27,
    BANDS_B_LOWER_END = 0xC7,
    BANDS_B_HOLD = 0x0170,
    ANGLE_SHIFT = 3,
    STEPS_STATES = 3                    /* the disc's StepsA ($8271) and StepsB ($82CC) tables: three words each, the third a return */
};

#include "menu/scene_0e_own.h"   /* its own state's view: Scene0EObject */

#define PIECE_COUNT(o) (OBJECT_OWN(Scene0EObject, o)->piece_count)
#define HOLD(o) (OBJECT_OWN(Scene0EObject, o)->hold)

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
    cutscene_start(CUTSCENE_0E, g.character);
    return WAIT_DONE;
}

/*
 * @routine 1E61:236 Scene0ERiseScroll
 * WHAT IT DOES: Waits a frame, then scrolls: X low up one and Y (16.8) up half a dot a frame until X low wraps.
 */
/* A scroll moved by `step` (up or down) in its pixel's low byte and fraction alone: the original's chain (the fraction's carry
   or borrow into the low byte) stops there, so the screen byte is put back. */
static uint32_t scroll_low_by_fraction(uint32_t pos, uint8_t step, bool up)
{
    uint32_t moved = up ? pos + step : pos - step;

    return scroll_with_screen(moved, scroll_screen(pos));
}

static void rise_scroll(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        o->state++;
        return;
    }
    if (o->state != 1)
        return;
    /* the original counts the scroll X's low byte up, adds half a dot to the scroll Y's fraction and its carry to the Y low byte
       (neither goes on into the screen byte), and ends the state when the X low byte has reached $FF */
    g.scroll_x[0] = scroll_add_px_in_screen(g.scroll_x[0], 1);
    g.scroll_y[0] = scroll_low_by_fraction(g.scroll_y[0], HALF_DOT, true);
    if (scroll_px_in_screen(g.scroll_x[0]) == 0xFF)
        o->state++;
}

/*
 * @routine 1E61:277 Scene0EPieceStart
 * @routine 1E61:2D2 Scene0EPieceStartB
 * WHAT IT DOES: Sets the work count and goes on.
 */
static void piece_start(Object *o, unsigned wait)
{
    PIECE_COUNT(o) = (uint8_t)wait;
    o->state++;
}

/*
 * @routine 1E61:280 Scene0EPieceSwingA
 * @routine 1E61:2DB Scene0EPieceSwingB
 * WHAT IT DOES: Counts down; above the limit the two pieces swing on a sine and move apart (the first sets the second
 * $28 below it, the second sets them level).
 */
static void piece_swing(Object *o, unsigned limit, unsigned base, bool gap)
{
    /* the original counts the count down in a byte and goes on a state when it passes 0 (to $FF) */
    if (PIECE_COUNT(o) == 0) {
        o->state++;
        return;
    }
    PIECE_COUNT(o)--;
    if (PIECE_COUNT(o) >= limit) {
        uint8_t angle = (uint8_t)(PIECE_COUNT(o) * (1u << ANGLE_SHIFT) + PIECE_ANGLE_BASE);     /* an angle is a byte turn */
        int offset = (int8_t)step_fraction(scale_by_sine(angle, PIECE_WAVE_VALUE));     /* the product's middle byte, signed */
        uint8_t y = (uint8_t)(base + offset);

        /* the original sets the Y low bytes alone (the second piece's the first's plus $28 for StepsA's piece, level for StepsB's) and
           takes the first piece's X up with the carry on (a 16-bit add) */
        object_set_px_y_in_screen(&g.objects[PIECE_A_OBJECT], y);
        object_set_px_y_in_screen(&g.objects[PIECE_B_OBJECT], gap ? (uint8_t)(y + PIECE_GAP_A) : y);
        object_set_px_x(&g.objects[PIECE_A_OBJECT], (uint16_t)(object_px_x(&g.objects[PIECE_A_OBJECT]) + 1));
    }
    /* the second piece's X within its screen one down (no borrow into the screen), after the swing for both pieces */
    object_add_px_x_in_screen(&g.objects[PIECE_B_OBJECT], -1);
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
    else if (o->state != 2)
        fault("Scene0EStepsA", "state", o->state, STEPS_STATES);     /* state 2: the table's word $82B9, a return */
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
    else if (o->state != 2)
        fault("Scene0EStepsB", "state", o->state, STEPS_STATES);     /* state 2: the table's word $8311, a return */
}

/*
 * @routine 1E61:312 Scene0EBandsA
 * @routine 1E61:37E Scene0EBandsB
 * WHAT IT DOES: Starts raster effect $13, then after a count pulls two raster bands apart by half a dot a frame until the
 * lower reaches its end ($BF, or $C7 for the second).
 */
static void bands(Object *o, unsigned upper_start, unsigned lower_start, unsigned upper_end, unsigned lower_end,
                  unsigned hold)
{
    switch (o->state) {
    case 0:
        g.raster_effect = RASTER_EFFECT;
        g.scroll_y[0] = scroll_add_screen(g.scroll_y[0], 1);     /* the original counts the screen byte up */
        g.scroll_y[BANDS_UPPER] = scroll_with_px_in_screen(g.scroll_y[BANDS_UPPER], (uint8_t)upper_start);    /* the low bytes alone */
        g.scroll_y[BANDS_LOWER] = scroll_with_px_in_screen(g.scroll_y[BANDS_LOWER], (uint8_t)lower_start);
        g.scroll_x[2] = scroll_add_screen(g.scroll_x[2], 1);
        HOLD(o) = (uint16_t)hold;
        o->state++;
        break;
    case 1:
        /* the reference keeps two counters, low in work_d and high in work_e, started $FF and 0 (BandsA) or $70 and 1 (BandsB):
           the low one is counted down each frame and, on reaching 0, the high one down, the state ending when the high one goes
           below 0. The low one reaches 0 after its start's frames the first time and after 256 more for each count of the high
           one, so the state ends on frame low + 256 * high: 255 and $170, the 16-bit count in `hold` counted down to 0. */
        if (--HOLD(o) != 0)
            break;
        o->state++;
        break;
    case 2:
        /* each band moves by half a dot (the fraction, its carry or borrow into the low byte alone); the upper stops at its end */
        if (scroll_px_in_screen(g.scroll_y[BANDS_UPPER]) != upper_end)
            g.scroll_y[BANDS_UPPER] = scroll_low_by_fraction(g.scroll_y[BANDS_UPPER], HALF_DOT, false);
        g.scroll_y[BANDS_LOWER] = scroll_low_by_fraction(g.scroll_y[BANDS_LOWER], HALF_DOT, true);
        if (scroll_px_in_screen(g.scroll_y[BANDS_LOWER]) == lower_end)
            o->state++;
        break;
    default:
        break;                          /* the reference Scene0EBandsA and Scene0EBandsB: after state 2 nothing is done */
    }
}

static void bands_a(unsigned object)
{
    bands(&g.objects[object], BANDS_A_UPPER_START, BANDS_A_LOWER_START, BANDS_A_UPPER_END, BANDS_A_LOWER_END,
          BANDS_A_HOLD);
}

static void bands_b(unsigned object)
{
    bands(&g.objects[object], BANDS_B_UPPER_START, BANDS_B_LOWER_START, BANDS_B_UPPER_END, BANDS_B_LOWER_END,
          BANDS_B_HOLD);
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

static const CutsceneScene SCENE = { CUTSCENE_0E, KINDS, sizeof KINDS / sizeof KINDS[0], begin, false, 0, 17 };

/*
 * @routine 1E61:000 Scene0EStep
 * WHAT IT DOES: One call of the scene (the overlay's entry 0).
 */
WaitRun scene_0e_step(void)
{
    return cutscene_step(&SCENE);
}
