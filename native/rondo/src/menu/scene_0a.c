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
    SCROLL_START_LOW = 0x80,
    SCROLL_STEP_FRACTION = 0x80,
    STEP_SCROLL_START = 0,
    STEP_SCROLL_RIGHT = 1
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
    cutscene_start(cutscene_script(CUTSCENE_0A, g.character));
    return WAIT_DONE;
}

/* The object's speed set along an angle, at a speed. */
static void speed_along(Object *o, uint8_t angle, uint16_t speed)
{
    AngleVelocity v = velocity_from_angle(angle, speed);

    o->vx_hi = (uint8_t)(v.x >> 8);
    o->vx_lo = (uint8_t)v.x;
    o->vy_hi = (uint8_t)(v.y >> 8);
    o->vy_lo = (uint8_t)v.y;
}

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
        o->work_d = ORBIT_START_ANGLE;
        o->state++;
        break;
    case 1:
        o->work_d++;
        speed_along(o, o->work_d, ORBIT_SPEED);
        o->x_lo = (uint8_t)(ORBIT_CENTRE_X + o->vx_hi);
        o->y_lo = (uint8_t)(ORBIT_CENTRE_Y + o->vy_hi);
        if (o->work_d & 0x80) {
            o->work_d = ORBIT_WAIT;
            o->state++;
        }
        break;
    case 2:
        if (--o->work_d != 0)
            break;
        o->work_d = ORBIT_WAIT;
        o->vx_lo = (uint8_t)FLY_SPEED_X;
        o->vy_lo = (uint8_t)FLY_SPEED_Y;
        o->vx_hi = (uint8_t)(FLY_SPEED_X >> 8);
        o->vy_hi = (uint8_t)(FLY_SPEED_Y >> 8);
        o->state++;
        break;
    case 3:
        object_apply_velocity(object);
        if (--o->work_d == 0)
            o->state++;
        break;
    default:
        break;
    }
}

/* The swoop's place: the speed of angle work_d, then X $90 plus its high byte, Y $FF plus the Y speed's high byte as a
   signed 16-bit place. */
static void swoop_place(Object *o)
{
    unsigned y;

    speed_along(o, o->work_d, SWOOP_SPEED);
    o->x_lo = (uint8_t)(SWOOP_CENTRE_X + o->vx_hi);
    y = (unsigned)(SWOOP_CENTRE_Y + (int8_t)o->vy_hi) & 0xFFFF;
    o->y_lo = (uint8_t)y;
    o->y_hi = (uint8_t)(y >> 8);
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
        o->work_d = SWOOP_START_ANGLE;
        o->state++;
        break;
    case 1:
        o->work_d++;
        swoop_place(o);
        if (o->work_d == SWOOP_TURN) {
            o->work_d = SWOOP_WAIT;
            o->state++;
        }
        break;
    case 2:
        if (--o->work_d != 0)
            break;
        o->work_d = SWOOP_TURN;
        o->state++;
        break;
    case 3:
        o->work_d = (uint8_t)(o->work_d - SWOOP_BACK_STEP);
        swoop_place(o);
        if (o->work_d == SWOOP_END)
            o->state++;
        break;
    default:
        break;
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
    unsigned total;

    if (o->state == STEP_SCROLL_START) {
        g.scroll_x_lo[0] = SCROLL_START_LOW;
        o->state++;
    } else if (o->state == STEP_SCROLL_RIGHT) {
        total = (unsigned)SCROLL_STEP_FRACTION + g.scroll_x_frac[0];
        g.scroll_x_frac[0] = (uint8_t)total;
        total = 1u + g.scroll_x_lo[0] + (total > 0xFF ? 1u : 0u);
        g.scroll_x_lo[0] = (uint8_t)total;
        if (total > 0xFF) {
            g.scroll_x_lo[0] = 0;
            g.scroll_x_hi[0]++;
            o->state++;
        }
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

static const CutsceneScene SCENE = { CUTSCENE_0A, KINDS, sizeof KINDS / sizeof KINDS[0], begin, false, 0 };

/*
 * @routine 23F6:000 Scene0AStep
 * WHAT IT DOES: One call of the scene (the overlay's entry 0).
 */
WaitRun scene_0a_step(void)
{
    return cutscene_step(&SCENE);
}
