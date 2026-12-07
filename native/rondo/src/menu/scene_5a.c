/*
 * scene_5a.c: the cutscene of scenes $5A and $5B (the other screen after a stage, the staff text over the scrolling layer): the
 * script engine (cutscene.c, with the end that waits for RUN) with this overlay's begin and its kinds, among them the quake
 * and the jitter of the screen's scroll. The handlers it shares with the $58 overlay are in scene_after_stage.c and
 * scene_after_text.c.
 *
 * What it expects of the mode handlers (system/mode.c): the sub-mode 0 begin, the frame in sub-mode 1, and, once the end
 * command has set sub-mode 2, a RUN press that makes g.mode_done go on (cutscene_step does that, CutsceneScene.wait_for_run).
 */
#include <stdint.h>

#include "data/scene_after_tables.h"
#include "math/math.h"
#include "menu/cutscene.h"
#include "menu/scene_after.h"
#include "object/object.h"
#include "system/reset.h"
#include "system/state.h"

enum {
    CYCLE_LISTS_DELAY = 0x11,           /* the list cycle's lists are $0C to $0F, one every $11 frames */
    CYCLE_LISTS_LIMIT = 0x10,
    LAYERS_RASTER_EFFECT = 0x1F,        /* the one scrolling layer is 1 */
    LAYERS_END = 2,
    SPARKLE_BASE = 0x33,
    QUAKE_FRAMES = 0xA1,                /* the quake's count, and the count its shake is measured from */
    QUAKE_FRAMES_FULL = 0xA0,
    QUAKE_REST_Y = 0x50,                /* what the shake rides on once the quake has run out */
    QUAKE_COUNTING = 1,                 /* the quake's states: 0 start, 1 counting down, 2 on */
    SHAKE_STEP_MASK = 0x0F
};

/* Object $10's six X speeds (8.8): -6, -$10, -8, +8, -8, then away to the left at -$60. */
static const int16_t SWING_SPEED[6] = { -6, -16, -8, 8, -8, -96 };

/*
 * @routine 2703:014 Scene5ABegin
 * WHAT IT DOES: Sub-mode 0: starts the scene: the game state wiped, the script, its frame counter $FFFF, the sub-mode on.
 * WAITS: yes, through the game's reset (the vertical blank).
 */
static WaitRun begin(void)
{
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    cutscene_start(AFTER_5A, 0);
    return WAIT_DONE;
}

/*
 * @routine 2703:287 Scene5AJitterScroll
 * WHAT IT DOES: Kind 14: sets the scroll's Y low to a step the overlay's table gives for a random value, every frame.
 */
static void jitter_scroll(unsigned object)
{
    (void)object;
    /* the original stores the step in the scroll Y's low byte alone */
    g.scroll_y[0] = scroll_with_px_in_screen(g.scroll_y[0], scene_after_quake_step(next_random(&g.random) & SHAKE_STEP_MASK));
}

/*
 * @routine 2703:248 Scene5AQuakeScroll
 * WHAT IT DOES: Kind 15: state 0 sets a count of $A1 and goes on; in state 1 the count runs down, the scroll's Y low set to a
 * random shake step plus half of $A0 less the count (the quake builds up), and at zero the state goes on; after that the shake
 * rides on $50.
 */
static void quake_scroll(unsigned object)
{
    Object *o = &g.objects[object];
    unsigned step;

    if (o->state == 0) {
        SCENE_TIMER(o) = QUAKE_FRAMES;
        o->state++;
        return;
    }
    if (o->state == QUAKE_COUNTING) {
        if (--SCENE_TIMER(o) == 0) {
            o->state++;
            return;
        }
        step = scene_after_quake_step(next_random(&g.random) & SHAKE_STEP_MASK);
        /* the original stores the sum in the scroll Y's low byte: the shake step (0 to 4 on the disc) plus half of $A0 less the
           count (the count runs $A0 to 1, so that is 0 to $4F): at most $53, no wrap */
        g.scroll_y[0] = scroll_with_px_in_screen(g.scroll_y[0], (uint8_t)(step + (QUAKE_FRAMES_FULL - SCENE_TIMER(o)) / 2));
    } else {
        /* any state past 1: the reference's chain has no further test, the shake rides on $50 (at most $54) */
        step = scene_after_quake_step(next_random(&g.random) & SHAKE_STEP_MASK);
        g.scroll_y[0] = scroll_with_px_in_screen(g.scroll_y[0], (uint8_t)(step + QUAKE_REST_Y));
    }
}

static void text(unsigned object)
{
    after_text_object(AFTER_5A, object);
}

static void play_list_once(unsigned object)
{
    after_play_list_once(AFTER_5A, object);
}

static void slide(unsigned object)
{
    after_slide(AFTER_5A, object);
}

static void slide_then_list(unsigned object)
{
    after_slide_then_list(AFTER_5A, object);
}

static void shake(unsigned object)
{
    (void)object;
    after_shake(AFTER_5A);
}

static void cycle_lists(unsigned object)
{
    after_cycle_lists(object, CYCLE_LISTS_DELAY, CYCLE_LISTS_LIMIT);
}

static void sparkles(unsigned object)
{
    after_sparkles(AFTER_5A, SPARKLE_BASE, object);
}

static void scroll_layers(unsigned object)
{
    after_scroll_layers(AFTER_5A, LAYERS_RASTER_EFFECT, LAYERS_END, object);
}

static void spawn_cycle(unsigned object)
{
    after_spawn_cycle(AFTER_5A, AFTER_CYCLE_FIRST, object);
}

static void swing(unsigned object)
{
    after_swing(object, SWING_SPEED);
}

/* The kinds, by number: 1 text, 2 play a list once, 3 slide, 4 slide then list, 5 shake, 6 cycle the lists, 7 sparkles, 8 a
   sparkle falling, 9 scroll the layer, 10 the spawn cycle, 11 show objects and clear, 12 swing, 13 load patterns, 14 jitter
   the scroll, 15 quake the scroll. */
static const CutsceneKind KINDS[] = {
    0, text, play_list_once, slide, slide_then_list, shake, cycle_lists, sparkles, after_sparkle_fall, scroll_layers,
    spawn_cycle, after_show_objects_and_clear, swing, after_load_patterns, jitter_scroll, quake_scroll
};

static const CutsceneScene SCENE = { AFTER_5A, KINDS, sizeof KINDS / sizeof KINDS[0], begin, true, 0, 17 };

/*
 * (the overlay's entry 0 is the same bytes as Scene58Step at $8000: the reference has no routine for it in this overlay, and
 * scene_58.c has the tag)
 * WHAT IT DOES: One call of the scene (the overlay's entry 0): the handler of the sub-mode (0 begins, 1 runs a frame, 2 waits
 * for RUN).
 * WAITS: yes, through the begin.
 */
WaitRun scene_5a_step(void)
{
    return cutscene_step(&SCENE);
}
