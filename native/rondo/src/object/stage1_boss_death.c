/*
 * stage1_boss_death.c: the boss's state $0B, which goes by the object's sub-state to twelve routines of the overlay at sector 025C
 * (the record's JumpByPhaseTable025C068, its table at $B87A read from the disc; the routines are in
 * src/rondo/object/stage_pickups.c and enemies_l8_st13.c): the drop of the pickup, the flight, the spin out and the end of the
 * boss, which hands the stage on.
 */
#include "audio/audio.h"
#include "data/object_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "system/channels.h"

#define PICKUP_SLOT 0x50u
#define PICKUP_KIND 0x29u
#define WATCHED_SLOT 0x10u

static void list_ends_step(unsigned slot, BossList list)
{
    (void)object_step_frames(slot, boss_list(list));
}

static void animation_reset(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 025C:0B6 StageDropPickup
 * WHAT IT DOES: Orders the pickup in slot $50: if one of kind $29 is there, order 2 (work_f); else, unless this object has its
 * spawn-held byte (work_m) set, a kind $29 started at this object's place with order 1.
 * WAITS: no.
 */
static void drop_pickup(unsigned slot)
{
    if (g.objects[PICKUP_SLOT].kind == PICKUP_KIND) {
        g.objects[PICKUP_SLOT].work_f = 2;
        return;
    }
    if (g.objects[slot].work_m != 0)
        return;
    object_clear(PICKUP_SLOT);
    object_start_at_place(PICKUP_KIND, slot, PICKUP_SLOT);
    g.objects[PICKUP_SLOT].work_f = 1;
}

/*
 * @routine 025C:092 StageDropStart
 * WHAT IT DOES: Starts the thing flying: the pickup ordered, list $83 on channel 5, no hitbox, its animation reset, speed 3 along X
 * (high byte 3, low byte 0), work_i 0 and the next sub-state.
 * WAITS: no.
 */
static void sub_0(unsigned slot)
{
    Object *o = &g.objects[slot];

    drop_pickup(slot);
    list_channel_start(5, 2, 0x83);
    o->hitbox_on = 0;
    animation_reset(o);
    o->vx_hi = 3;
    o->vx_lo = 0;
    o->work_i = 0;
    o->substate++;
}

/*
 * @routine 025C:0D8 StageDropFly
 * WHAT IT DOES: The flying thing: its frames stepped, moved along X and up to the top (a pixel up while its Y low byte is $30 or
 * more), slowed by $18 a frame; once its X speed is negative and it is back on the first screen at an X low byte under $E0: the
 * sound $73, its animation reset, work_i 4, work_e $B0 and the next sub-state.
 * WAITS: no.
 */
static void sub_1(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    list_ends_step(slot, BOSS_LIST_DROP_STEP);
    object_apply_velocity_x(slot);
    if (o->y_lo >= 0x30)
        o->y_lo--;
    speed = (uint16_t)((o->vx_hi << 8 | o->vx_lo) - 0x18u);
    o->vx_lo = (uint8_t)speed;
    o->vx_hi = (uint8_t)(speed >> 8);
    if ((o->vx_hi & 0x80) == 0 || o->x_hi != 0 || o->x_lo >= 0xE0)
        return;
    sound_play(0x73);
    animation_reset(o);
    o->work_i = 4;
    o->work_e = 0xB0;
    o->substate++;
}

/*
 * @routine 025C:131 StepListThenStartChannel85
 * WHAT IT DOES: Steps the animation list; when work_e counts down to zero starts list $85 on channel 5, sets work_i 5, work_e $7B,
 * the frame of the slot before this one $2F and goes to the next sub-state.
 * WAITS: no.
 */
static void sub_2(unsigned slot)
{
    Object *o = &g.objects[slot];

    list_ends_step(slot, BOSS_LIST_SPIN_STEP);
    o->work_e--;
    if (o->work_e != 0)
        return;
    list_channel_start(5, 2, 0x85);
    o->work_i = 5;
    o->work_e = 0x7B;
    g.objects[slot - 1].frame = 0x2F;
    o->substate++;
}

/*
 * @routine 025C:15D StepListThenStopAnimation
 * WHAT IT DOES: Steps the animation list; when work_e counts down to zero clears work_i and the animation and goes to the next
 * sub-state.
 * WAITS: no.
 */
static void sub_3(unsigned slot)
{
    Object *o = &g.objects[slot];

    list_ends_step(slot, BOSS_LIST_SPIN_STEP);
    o->work_e--;
    if (o->work_e != 0)
        return;
    o->work_i = 0;
    animation_reset(o);
    o->substate++;
}

/*
 * @routine 025C:17A StepListB995ThenWait
 * WHAT IT DOES: Steps its own animation list; when it ends sets work_i 6 and work_e $3A and goes to the next sub-state.
 * WAITS: no.
 */
static void sub_4(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_step_frames(slot, boss_list(BOSS_LIST_WAIT_STEP)) != FRAME_LIST_ENDED)
        return;
    o->work_i = 6;
    o->work_e = 0x3A;
    o->substate++;
}

/*
 * @routine 025C:19C StepListThenStartType2D
 * WHAT IT DOES: Steps the animation list; when work_e counts down to zero empties slot $50, starts an object of kind $2D there at
 * the object's place, sets work_i 7 and work_e $83 and goes to the next sub-state.
 * WAITS: no.
 */
static void sub_5(unsigned slot)
{
    Object *o = &g.objects[slot];

    list_ends_step(slot, BOSS_LIST_SPIN_STEP);
    o->work_e--;
    if (o->work_e != 0)
        return;
    object_clear(PICKUP_SLOT);
    object_start_at_place(0x2D, slot, PICKUP_SLOT);
    o->work_i = 7;
    o->work_e = 0x83;
    o->substate++;
}

/*
 * @routine 025C:1C4 StepListThenClearAnimation
 * WHAT IT DOES: Steps the animation list; when work_e counts down to zero clears the animation and work_i and goes to the next
 * sub-state.
 * WAITS: no.
 */
static void sub_6(unsigned slot)
{
    Object *o = &g.objects[slot];

    list_ends_step(slot, BOSS_LIST_SPIN_STEP);
    o->work_e--;
    if (o->work_e != 0)
        return;
    animation_reset(o);
    o->work_i = 0;
    o->substate++;
}

/*
 * @routine 025C:1E1 StepListThenStartType2E
 * WHAT IT DOES: Steps its own animation list; when it ends clears work_k, sets work_i 8, work_d 1 and work_e $80, goes to the next
 * sub-state, empties slot $30 and starts an object of kind $2E there at the object's place.
 * WAITS: no.
 */
static void sub_7(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_step_frames(slot, boss_list(BOSS_LIST_TYPE_2E_STEP)) != FRAME_LIST_ENDED)
        return;
    o->work_k = 0;
    o->work_i = 8;
    o->work_d = 1;
    o->work_e = 0x80;
    o->substate++;
    object_clear(0x30);
    object_start_at_place(0x2E, slot, 0x30);
}

/*
 * @routine 025C:215 StepListThenSoundAndStartChannel86
 * WHAT IT DOES: Steps the animation list; when the 16-bit timer work_d:work_e counts down to zero starts list $86 on channel 5,
 * plays sound $76, clears the animation, work_g, work_p and work_i, sets work_o 2 and goes to the next sub-state.
 * WAITS: no.
 */
static void sub_8(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t timer;

    list_ends_step(slot, BOSS_LIST_SPIN_STEP);
    timer = (uint16_t)((o->work_d << 8 | o->work_e) - 1);
    o->work_e = (uint8_t)timer;
    o->work_d = (uint8_t)(timer >> 8);
    if (timer != 0)
        return;
    list_channel_start(5, 2, 0x86);
    sound_play(0x76);
    animation_reset(o);
    o->work_g = 0;
    o->work_o = 2;
    o->work_p = 0;
    o->work_i = 0;
    o->substate++;
}

/*
 * @routine 025C:25C SpiralOutWhileStepping
 * WHAT IT DOES: Steps the animation list while moving the object by the speed made from work_g (the angle) and the radius
 * work_o:work_p; the radius shrinks by one and work_g turns on by 4; when work_g wraps it goes to the next sub-state.
 * WAITS: no.
 */
static void sub_9(unsigned slot)
{
    Object *o = &g.objects[slot];
    AngleVelocity v;
    uint16_t radius = (uint16_t)(o->work_o << 8 | o->work_p);

    list_ends_step(slot, BOSS_LIST_SPIRAL_STEP);
    v = velocity_from_angle(o->work_g, radius);
    o->vx_hi = (uint8_t)(v.x >> 8);
    o->vx_lo = (uint8_t)v.x;
    o->vy_hi = (uint8_t)(v.y >> 8);
    o->vy_lo = (uint8_t)v.y;
    object_apply_velocity(slot);
    radius--;
    o->work_p = (uint8_t)radius;
    o->work_o = (uint8_t)(radius >> 8);
    if ((unsigned)o->work_g + 4u > 0xFFu) {
        o->work_g = (uint8_t)(o->work_g + 4);
        o->substate++;
    } else {
        o->work_g = (uint8_t)(o->work_g + 4);
    }
}

/*
 * @routine 025C:2A7 MoveXUntilPastLeftEdge
 * WHAT IT DOES: Moves the object along X by its speed; once its X high byte is not 0 and its low byte is $80 or more sets work_e
 * $20 and goes to the next sub-state.
 * WAITS: no.
 */
static void sub_10(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_apply_velocity_x(slot);
    if (o->x_hi == 0 || (o->x_lo & 0x80) == 0)
        return;
    o->work_e = 0x20;
    o->substate++;
}

/*
 * @routine 025C:2BD CountDownThenClearAndAdvanceSlot10
 * WHAT IT DOES: Counts work_e down; at zero goes to the next state of the stage's sequence object (slot $10) and empties the
 * object.
 * WAITS: no.
 */
static void sub_11(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->work_e--;
    if (o->work_e != 0)
        return;
    g.objects[WATCHED_SLOT].state++;
    object_clear(slot);
}

/*
 * @routine 025C:068 JumpByPhaseTable025C068
 * WHAT IT DOES: Goes to the code the overlay's table of twelve names for the object's sub-state (a sub-state past them would run
 * bytes that are code, and does nothing here).
 * WAITS: no.
 */
void boss_substate(unsigned slot)
{
    static void (*const handlers[12])(unsigned) = {
        sub_0, sub_1, sub_2, sub_3, sub_4, sub_5, sub_6, sub_7, sub_8, sub_9, sub_10, sub_11
    };
    unsigned sub = g.objects[slot].substate;

    if (sub < 12)
        handlers[sub](slot);
}
