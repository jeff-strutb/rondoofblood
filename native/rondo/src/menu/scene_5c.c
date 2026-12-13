/*
 * scene_5c.c: the cutscene of scenes $5C and $5D (loaded after the bonus stage): the script engine (cutscene.c) with this
 * overlay's begin and its own kinds, the screen's scroll that carries objects away and the first object's attribute.
 */
#include <stdint.h>

#include "data/cutscene_tables.h"
#include "menu/cutscene.h"
#include "menu/menu_internal.h"
#include "system/reset.h"
#include "system/state.h"

enum {
    SHOWN_OBJECT = 0,                   /* the scene's first object, which this cue shows */
    FIRST_OBJECT_ATTRIBUTE = 0x10,
    SCROLL_UP_FRAMES = 0x20,
    SCROLL_UP_STEP = 8,
    DRIFT_START = 0xA0,                 /* the drift's scroll X low byte starts here */
    DRIFT_FRAMES = 0x60,
    DRIFT_OBJECTS = 5,
    DRIFT_SPEED_X = -0x60               /* the objects' speed (8.8): the original's bytes $FF and $A0 */
};

/*
 * @routine 25D3:00B Scene5CBegin
 * WHAT IT DOES: Starts the scene: the game state wiped, the script, its frame counter $FFFF, the state goes on.
 * WAITS: yes, through the game's reset (the vertical blank).
 */
static WaitRun begin(void)
{
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    cutscene_start(CUTSCENE_5C, 0);
    return WAIT_DONE;
}

/*
 * @routine 25D3:220 Scene5CShowFirstObject
 * WHAT IT DOES: Gives object 0 attribute $10.
 */
static void show_first_object(unsigned object)
{
    (void)object;
    g.objects[SHOWN_OBJECT].sprite_attr = FIRST_OBJECT_ATTRIBUTE;
}

/*
 * @routine 25D3:226 Scene5CScrollUpAndClear
 * WHAT IT DOES: Scrolls the screen's X by eight a frame for 32 frames, then puts the scroll's high byte back and clears the
 * object.
 */
static void scroll_up_and_clear(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        SCENE_TIMER(o) = SCROLL_UP_FRAMES;
        o->state++;
        return;
    }
    /* the original adds the step to the scroll X's low byte alone and, when the count has run out, stores 0 in its screen byte */
    g.scroll_x[0] = scroll_add_px_in_screen(g.scroll_x[0], SCROLL_UP_STEP);
    if (--SCENE_TIMER(o) != 0)
        return;
    g.scroll_x[0] = scroll_with_screen(g.scroll_x[0], 0);
    object_clear(object);
}

/*
 * @routine 25D3:249 Scene5CDriftFiveObjects
 * WHAT IT DOES: Drifts five objects left at three eighths of a dot a frame over a scrolling screen for 96 frames, then puts the scroll back
 * and clears itself.
 */
static void drift_five_objects(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        g.scroll_x[0] = scroll_with_px_in_screen(g.scroll_x[0], DRIFT_START);      /* the low byte alone */
        SCENE_TIMER(o) = DRIFT_FRAMES;
        o->state++;
        return;
    }
    g.scroll_x[0] = scroll_add_px_in_screen(g.scroll_x[0], 1);      /* the low byte up one: a byte INC */
    for (unsigned i = 0; i < DRIFT_OBJECTS; i++) {
        unsigned slot = cutscene_5c_drifter(i);

        g.objects[slot].vx = DRIFT_SPEED_X;
        object_apply_velocity_x(slot);
    }
    if (--SCENE_TIMER(o) != 0)
        return;
    g.scroll_x[0] = scroll_with_screen(g.scroll_x[0], 0);       /* the screen byte alone */
    object_clear(object);
}

static void play_list_once(unsigned object)
{
    cutscene_play_list_once(CUTSCENE_5C, object);
}

static void slide_for_count(unsigned object)
{
    cutscene_slide_for_count(CUTSCENE_5C, object);
}

static const CutsceneKind KINDS[] = {
    0, 0, play_list_once, slide_for_count, drift_five_objects, scroll_up_and_clear, show_first_object
};

static const CutsceneScene SCENE = { CUTSCENE_5C, KINDS, sizeof KINDS / sizeof KINDS[0], begin, false, 0, 17 };

/*
 * @routine 25D3:000 Scene5CStep
 * WHAT IT DOES: One call of the scene (the overlay's entry 0).
 */
WaitRun scene_5c_step(void)
{
    return cutscene_step(&SCENE);
}
