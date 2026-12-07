/*
 * scene_0a.c: the cutscene of scenes $0A and $0B (after the stage that the game's seventh stage number names): the script
 * engine (cutscene.c) with this overlay's begin and its own kinds, the orbit and the swoop of the pictures and the scene's
 * slow scroll.
 */
#include <stdint.h>

#include "data/cutscene_tables.h"
#include "math/math.h"
#include "menu/cutscene.h"
#include "menu/menu_internal.h"
#include "system/reset.h"
#include "system/state.h"

enum {
    PROGRESS_BIT = 0x02,                /* bit 1 of the progress byte the slot keeps */
    SPRITE_SET = 3,
    ORBIT_FRAME = 0x0D,
    ORBIT_START_ANGLE = 0x60,
    ORBIT_SPEED = 0x5F00,
    ORBIT_CENTRE_X = 0xCE,
    ORBIT_CENTRE_Y = 0xB1,
    ORBIT_WAIT = 8,
    FLY_SPEED_X = 0xFC00,
    FLY_SPEED_Y = 0x0200,
    SWOOP_FRAME = 0x12,
    SWOOP_START_ANGLE = 0x80,
    SWOOP_SPEED = 0x4F00,
    SWOOP_CENTRE_X = 0x90,
    SWOOP_CENTRE_Y = 0xFF,
    SWOOP_TURN = 0xB0,                  /* the angle at which the swoop pauses and turns back */
    SWOOP_BACK_STEP = 3,
    SWOOP_END = 0x98,
    SWOOP_WAIT = 1,
    ORBIT_END_ANGLE = 0x80,             /* the orbit's angle at which it stops growing (the original tests the byte's bit 7) */
    SCROLL_START_LOW = 0x80,
    SCROLL_STEP = 0x180,                /* 1.5 pixels (16.8): the fraction takes $80, the pixel byte 1 and the fraction's carry */
    STEP_SCROLL_START = 0,
    STEP_SCROLL_RIGHT = 1,
    STEP_SCROLL_DONE = 2,               /* the disc's table at $8370 has three words; the third ($839B) is a return */
    STEP_STATES = 3
};

/*
 * @routine 23F6:00B Scene0ABegin
 * WHAT IT DOES: Starts the scene of $0A and $0B: bit 1 of the progress byte, the script of the character, the frame counter
 * $FFFF, and on to the next sub-mode.
 * WAITS: yes, through the game's reset (the vertical blank).
 */
static WaitRun begin(void)
{
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    g.progress_character |= PROGRESS_BIT;
    cutscene_start(CUTSCENE_0A, g.character);
    return WAIT_DONE;
}

/* The orbit's and the swoop's object: its angle count (the angle, then the waits). */
typedef OBJECT_OWN_VIEW { uint8_t angle_count; } Scene0AOrbit;
OBJECT_OWN_FITS(Scene0AOrbit);
#define ANGLE_COUNT(o) (OBJECT_OWN(Scene0AOrbit, o)->angle_count)

/*
 * @routine 23F6:234 Scene0AOrbit
 * WHAT IT DOES: Shows an object, swings it on a growing circle from ($CE, $B1), then after pauses flies it off.
 */
static void orbit(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        o->sprite_set = SPRITE_SET;
        o->frame = ORBIT_FRAME;
        ANGLE_COUNT(o) = ORBIT_START_ANGLE;
        o->state++;
        break;
    case 1:
        ANGLE_COUNT(o)++;
        object_set_velocity_from_angle(o, ANGLE_COUNT(o), ORBIT_SPEED);
        /* the original stores the sums in X's and Y's low bytes only; the angles run $61 to $80, so the speed's whole part is
           -$5F to 0 on X and 0 to $43 on Y, and the sums stay within a byte ($6F to $CE, $B1 to $F4) */
        object_set_px_x_in_screen(o, (uint8_t)(ORBIT_CENTRE_X + step_whole(o->vx)));
        object_set_px_y_in_screen(o, (uint8_t)(ORBIT_CENTRE_Y + step_whole(o->vy)));
        if (ANGLE_COUNT(o) >= ORBIT_END_ANGLE) {
            ANGLE_COUNT(o) = ORBIT_WAIT;
            o->state++;
        }
        break;
    case 2:
        if (--ANGLE_COUNT(o) != 0)
            break;
        ANGLE_COUNT(o) = ORBIT_WAIT;
        o->vx = (int16_t)FLY_SPEED_X;
        o->vy = (int16_t)FLY_SPEED_Y;
        o->state++;
        break;
    case 3:
        object_apply_velocity(object);
        if (--ANGLE_COUNT(o) == 0)
            o->state++;
        break;
    default:
        break;                          /* the reference Scene0AOrbit: after its state 3 nothing is done */
    }
}

/* The swoop's place: the speed of angle ANGLE_COUNT, then X $90 plus its high byte, Y $FF plus the Y speed's high byte as a
   signed 16-bit place. */
static void swoop_place(Object *o)
{
    object_set_velocity_from_angle(o, ANGLE_COUNT(o), SWOOP_SPEED);
    /* the original stores X's low byte alone (the whole part of the X speed is -$4F to $4F, so the sum stays in a byte) and Y as
       the 16-bit sum of $FF and the Y speed's whole part, sign extended */
    object_set_px_x_in_screen(o, (uint8_t)(SWOOP_CENTRE_X + step_whole(o->vx)));
    object_set_px_y(o, (uint16_t)(SWOOP_CENTRE_Y + step_whole(o->vy)));
}

/*
 * @routine 23F6:2AE Scene0ASwoop
 * WHAT IT DOES: Shows an object and swoops it on a circle from ($90, $FF) one way, then, after a pause, back the other,
 * until its angle count is $98.
 */
static void swoop(unsigned object)
{
    Object *o = &g.objects[object];

    switch (o->state) {
    case 0:
        o->sprite_set = SPRITE_SET;
        o->frame = SWOOP_FRAME;
        ANGLE_COUNT(o) = SWOOP_START_ANGLE;
        o->state++;
        break;
    case 1:
        ANGLE_COUNT(o)++;
        swoop_place(o);
        if (ANGLE_COUNT(o) == SWOOP_TURN) {
            ANGLE_COUNT(o) = SWOOP_WAIT;
            o->state++;
        }
        break;
    case 2:
        if (--ANGLE_COUNT(o) != 0)
            break;
        ANGLE_COUNT(o) = SWOOP_TURN;
        o->state++;
        break;
    case 3:
        ANGLE_COUNT(o) -= SWOOP_BACK_STEP;       /* from $B0 by 3 to $98: no wrap */
        swoop_place(o);
        if (ANGLE_COUNT(o) == SWOOP_END)
            o->state++;
        break;
    default:
        break;                          /* the reference Scene0ASwoop: after its state 3 nothing is done */
    }
}

/*
 * @routine 23F6:35E Scene0ASteps
 * @routine 23F6:376 Scene0AScrollStart
 * @routine 23F6:37F Scene0AScrollRight
 * WHAT IT DOES: The scroll object's steps by its state: the scroll's X low put at $80; then scrolled right by a dot and a
 * half a frame, until the carry out of the low byte, when the low byte goes to zero, the high byte up and the object goes on.
 */
static void steps(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == STEP_SCROLL_START) {
        /* the original stores the scroll X's low byte alone */
        g.scroll_x[0] = scroll_with_px_in_screen(g.scroll_x[0], SCROLL_START_LOW);
        o->state++;
    } else if (o->state == STEP_SCROLL_RIGHT) {
        uint32_t scrolled = (g.scroll_x[0] + SCROLL_STEP) & OBJ_POS_MASK;

        /* a carry out of the low byte is the screen byte going up: the original then sets the low byte to 0 (not the sum's
           remainder, which is 0 or 1) and goes on a state */
        if (scroll_screen(scrolled) != scroll_screen(g.scroll_x[0])) {
            scrolled = scroll_with_px_in_screen(scrolled, 0);
            o->state++;
        }
        g.scroll_x[0] = scrolled;
    } else if (o->state != STEP_SCROLL_DONE) {
        menu_stop("Scene0ASteps", o->state, STEP_STATES);
    }
}

static void play_list_once(unsigned object)
{
    cutscene_play_list_once(CUTSCENE_0A, object);
}

static void slide_for_count(unsigned object)
{
    cutscene_slide_for_count(CUTSCENE_0A, object);
}

static const CutsceneKind KINDS[] = { 0, 0, play_list_once, slide_for_count, 0, steps, orbit, swoop };

static const CutsceneScene SCENE = { CUTSCENE_0A, KINDS, sizeof KINDS / sizeof KINDS[0], begin, false, 0, 17 };

/*
 * @routine 23F6:000 Scene0AStep
 * WHAT IT DOES: One call of the scene (the overlay's entry 0).
 */
WaitRun scene_0a_step(void)
{
    return cutscene_step(&SCENE);
}
