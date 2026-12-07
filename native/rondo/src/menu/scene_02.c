/*
 * scene_02.c: the cutscene of scenes $02 and $03 (after the fourth stage): the script engine (cutscene.c) with this overlay's
 * begin and its own kinds, the two descending pictures and the scroll that moves up behind them.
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
    PROGRESS_BIT = 0x01,                /* bit 0 of the progress byte the slot keeps */
    DESCEND_OBJECT_A = 0,
    DESCEND_OBJECT_B = 2,
    CUE_OBJECT = 0x10,                  /* the object that goes on a state when the second picture reaches $B1 */
    LEVEL_CUE = 0xB1,
    LEVEL_FRAME = 0x91,
    LEVEL_STOP = 0x71,
    SCROLL_START = 0xFC,
    SCROLL_STEP = 4,
    SECOND_OBJECT = 1,
    SECOND_STOP = 0x50,
    BOB_VALUE = 15,
    BOB_BASE = 0x50,
    STEPS_A_STATES = 3,                 /* the disc's StepsA table at $8238: three words, the last two the same return */
    STEPS_B_STATES = 5                  /* StepsB's at $8286: five words, the last a return ($82A4) */
};

/*
 * @routine 224B:00B Scene02Begin
 * WHAT IT DOES: Starts the scene of $02 and $03: bit 0 of the progress byte, the script, the frame counter $FFFF, and on to
 * the next sub-mode.
 * WAITS: yes, through the game's reset (the vertical blank).
 */
static WaitRun begin(void)
{
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    g.progress_character |= PROGRESS_BIT;
    cutscene_start(CUTSCENE_02, 0);
    return WAIT_DONE;
}

/* The second object's bob phase: its count of frames, doubled to the sine's angle. */
typedef OBJECT_OWN_VIEW { uint8_t bob_phase; } Scene02Bob;
OBJECT_OWN_FITS(Scene02Bob);
#define BOB_PHASE(o) (OBJECT_OWN(Scene02Bob, o)->bob_phase)

/* An object's Y (16 bits) one up. */
static void rise(Object *o)
{
    object_set_px_y(o, (uint16_t)(object_px_y(o) - 1));
}

/*
 * @routine 224B:23E Scene02Descend
 * WHAT IT DOES: Lowers objects 0 and 2's Y by one a frame (16 bits); at object 2's Y low $B1 object $10 goes on a state, at
 * $91 object 2's frame goes up, at $71 the object goes on.
 */
static void descend(Object *o)
{
    unsigned level;

    rise(&g.objects[DESCEND_OBJECT_A]);
    rise(&g.objects[DESCEND_OBJECT_B]);
    level = object_px_y_in_screen(&g.objects[DESCEND_OBJECT_B]);
    if (level == LEVEL_CUE)
        g.objects[CUE_OBJECT].state++;
    else if (level == LEVEL_FRAME)
        g.objects[DESCEND_OBJECT_B].frame++;
    else if (level == LEVEL_STOP)
        o->state++;
}

/*
 * @routine 224B:226 Scene02StepsA
 * WHAT IT DOES: Goes to the step its state names: the descent.
 */
static void steps_a(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        descend(o);
        break;
    case 1:
    case 2:
        break;                          /* the table's words $8273: a return */
    default:
        menu_stop("Scene02StepsA", o->state, STEPS_A_STATES);
    }
}

/*
 * @routine 224B:290 Scene02ScrollSet
 * @routine 224B:299 Scene02ScrollUp
 * @routine 224B:2A5 Scene02RaiseSecond
 * @routine 224B:2B5 Scene02Bob
 * @routine 224B:274 Scene02StepsB
 * WHAT IT DOES: The second object's steps by its state: the scroll's Y low put at $FC; moved down by four a frame until 0;
 * object 1's Y raised (16 bits) until its low byte is $50; then bobbing on a sine of 15 around Y $50.
 */
static void steps_b(unsigned object)
{
    Object *o = &g.objects[object];
    Object *second = &g.objects[SECOND_OBJECT];

    switch (o->state) {
    case 0:
        /* the original stores the scroll Y's low byte alone */
        g.scroll_y[0] = scroll_with_px_in_screen(g.scroll_y[0], SCROLL_START);
        o->state++;
        break;
    case 1:
        /* the original takes SCROLL_STEP off the scroll Y's low byte alone, and goes on a state at 0 */
        g.scroll_y[0] = scroll_add_px_in_screen(g.scroll_y[0], -SCROLL_STEP);
        if (scroll_px_in_screen(g.scroll_y[0]) == 0)
            o->state++;
        break;
    case 2:
        object_set_px_y(second, (uint16_t)(object_px_y(second) + 1));
        if (object_px_y_in_screen(second) == SECOND_STOP)
            o->state++;
        break;
    case 3: {
        BOB_PHASE(o)++;
        /* the product's two upper bytes are the offset (signed 16 bits); the original adds BOB_BASE to the middle byte and the
           carry to the upper one */
        object_set_px_y(second, (uint16_t)(BOB_BASE + scale_by_sine((uint8_t)(BOB_PHASE(o) << 1), BOB_VALUE)));
        break;
    }
    case 4:
        break;                          /* the table's word $82A4: a return */
    default:
        menu_stop("Scene02StepsB", o->state, STEPS_B_STATES);
    }
}

static void play_list_once(unsigned object)
{
    cutscene_play_list_once(CUTSCENE_02, object);
}

static void slide_for_count(unsigned object)
{
    cutscene_slide_for_count(CUTSCENE_02, object);
}

static const CutsceneKind KINDS[] = { 0, 0, play_list_once, slide_for_count, steps_b, steps_a };

static const CutsceneScene SCENE = { CUTSCENE_02, KINDS, sizeof KINDS / sizeof KINDS[0], begin, false, 0, 17 };

/*
 * @routine 224B:000 Scene02Step
 * WHAT IT DOES: One call of the scene (the overlay's entry 0).
 */
WaitRun scene_02_step(void)
{
    return cutscene_step(&SCENE);
}
