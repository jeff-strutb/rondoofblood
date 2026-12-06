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
    BANDS_A_HOLD = 0x00FF,
    BANDS_B_UPPER_START = 0x3F,
    BANDS_B_LOWER_START = 0x8F,
    BANDS_B_UPPER_END = 0x27,
    BANDS_B_LOWER_END = 0xC7,
    BANDS_B_HOLD = 0x0170,
    ANGLE_SHIFT = 3
};

/* The scene's objects' own state. The two pieces: the frames they have left to swing. The raster bands' object: its hold, two
   counters (the fine one runs through zero for each count of the coarse one). */
typedef OBJECT_OWN_VIEW {
    union {
        uint8_t piece_count;
        uint16_t hold;                  /* the bands' hold in frames (the original's two counters, columns 0 and 1) */
    };
} Scene0EObject;
OBJECT_OWN_FITS(Scene0EObject);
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
static void rise_scroll(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        o->state++;
        return;
    }
    if (o->state != 1)
        return;
    /* X low goes up from its start to $FF and the state ends there, so it never wraps: a whole +1 is the same. Y low goes up one
       every other frame from 0 (nothing writes entry 0's Y before) for at most 255 frames, so it stays below $100 and the fraction's
       carry into it is the 24-bit add of half a dot. */
    g.scroll_x[0] = (g.scroll_x[0] + 0x100) & OBJ_POS_MASK;
    g.scroll_y[0] = (g.scroll_y[0] + HALF_DOT) & OBJ_POS_MASK;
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

/* The two pieces, objects 0 and 1: object 0's X up and object 1's X down a frame. */
static void pieces_apart(void)
{
    object_set_px_x(&g.objects[0], (uint16_t)(object_px_x(&g.objects[0]) + 1));
}

/*
 * @routine 1E61:280 Scene0EPieceSwingA
 * @routine 1E61:2DB Scene0EPieceSwingB
 * WHAT IT DOES: Counts down; above the limit the two pieces swing on a sine and move apart (the first sets the second
 * $28 below it, the second sets them level).
 */
static void piece_swing(Object *o, unsigned limit, unsigned base, bool gap)
{
    if ((uint8_t)(--PIECE_COUNT(o)) == 0xFF) {
        o->state++;
        return;
    }
    if (PIECE_COUNT(o) >= limit) {
        uint8_t angle = (uint8_t)((uint8_t)(PIECE_COUNT(o) << ANGLE_SHIFT) + PIECE_ANGLE_BASE);
        uint8_t y = (uint8_t)(base + ((scale_by_sine(angle, PIECE_WAVE_VALUE) >> 8) & 0xFF));

        /* both pieces' places (both scripts of the scene: Y $50, $40 or $68) have Y screen 0 and only this sets their Y: the pixel is the byte */
        object_set_px_y(&g.objects[0], y);
        object_set_px_y(&g.objects[1], gap ? (uint8_t)(y + PIECE_GAP_A) : y);
        pieces_apart();
    }
    g.objects[1].x -= 0x100;        /* object 1 is placed at X $98 (script 0, kind 6; it is placed again at $59 after $40 frames) or $C0 (script 1, kind 8) and moves at most $61 times left from there: its X stays above $37, so no borrow out of the low byte */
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
                  unsigned hold)
{
    switch (o->state) {
    case 0:
        g.raster_effect = RASTER_EFFECT;
        g.scroll_y[0] += 0x10000;       /* the screen one on (it is 0 or 1 here: no wrap) */
        /* entries 5 and 6 have no screen (nothing writes their high byte after game_reset): the pixel is the low byte; the fraction stays */
        g.scroll_y[BANDS_UPPER] = scroll_with_px(g.scroll_y[BANDS_UPPER], (uint16_t)upper_start);
        g.scroll_y[BANDS_LOWER] = scroll_with_px(g.scroll_y[BANDS_LOWER], (uint16_t)lower_start);
        g.scroll_x[2] += 0x10000;
        HOLD(o) = (uint16_t)hold;
        o->state++;
        break;
    case 1:
        /* the original's low counter ran through zero for each count of the high one and the state ended when the high one went
           negative: for the low byte $FF (high 0) and $70 (high 1) that is low + 256 * high frames, the 16-bit count to 0 */
        if (--HOLD(o) != 0)
            break;
        o->state++;
        break;
    case 2:
        /* the upper band's pixel runs from $47 or $3F down to $2F or $27 and the lower's from $97 or $8F up to $BF or $C7 (the
           screen byte is 0 throughout), so a byte step with the fraction's borrow or carry is the 24-bit subtract or add of half a dot */
        if (scroll_px_in_screen(g.scroll_y[BANDS_UPPER]) != upper_end)
            g.scroll_y[BANDS_UPPER] = (g.scroll_y[BANDS_UPPER] - HALF_DOT) & OBJ_POS_MASK;
        g.scroll_y[BANDS_LOWER] = (g.scroll_y[BANDS_LOWER] + HALF_DOT) & OBJ_POS_MASK;
        if (scroll_px_in_screen(g.scroll_y[BANDS_LOWER]) == lower_end)
            o->state++;
        break;
    default:
        break;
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

static const CutsceneScene SCENE = { CUTSCENE_0E, KINDS, sizeof KINDS / sizeof KINDS[0], begin, false, 0 };

/*
 * @routine 1E61:000 Scene0EStep
 * WHAT IT DOES: One call of the scene (the overlay's entry 0).
 */
WaitRun scene_0e_step(void)
{
    return cutscene_step(&SCENE);
}
