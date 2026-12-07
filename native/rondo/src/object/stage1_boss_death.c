/*
 * stage1_boss_death.c: the boss's state $0B, which goes by the object's sub-state to twelve routines of the overlay at sector 025C
 * (the record's JumpByPhaseTable025C068, its table at $B87A read from the disc; the routines are in
 * src/rondo/object/stage_pickups.c and enemies_l8_st13.c): the drop of the pickup, the flight, the spin out and the end of the
 * boss, which hands the stage on.
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/object_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage1_boss.h"
#include "system/channels.h"

#define PICKUP_SLOT 0x50u
#define PICKUP_KIND 0x29u
#define WATCHED_SLOT 0x10u

static void list_ends_step(unsigned slot, BossList list)
{
    (void)object_play_list(slot, boss_list(list));
}

static void animation_reset(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 025C:0B6 StageDropPickup
 * WHAT IT DOES: Orders the pickup in slot $50: if one of kind $29 is there, order 2 (FIREBALL_ORDER); else, unless this object has its
 * spawn-held byte (BOSS_SPAWN_HELD) set, a kind $29 started at this object's place with order 1.
 * WAITS: no.
 */
static void drop_pickup(unsigned slot)
{
    if (g.objects[PICKUP_SLOT].kind == PICKUP_KIND) {
        FIREBALL_ORDER(&g.objects[PICKUP_SLOT]) = 2;
        return;
    }
    if (BOSS_SPAWN_HELD(&g.objects[slot]) != 0)
        return;
    object_clear(PICKUP_SLOT);
    object_start_at_place(PICKUP_KIND, slot, PICKUP_SLOT);
    FIREBALL_ORDER(&g.objects[PICKUP_SLOT]) = 1;
}

/*
 * @routine 025C:092 StageDropStart
 * WHAT IT DOES: Starts the thing flying: the pickup ordered, list $83 on channel 5, no hitbox, its animation reset, speed 3 along X
 * (high byte 3, low byte 0), the mode 0 and the next sub-state.
 * WAITS: no.
 */
static void sub_0(unsigned slot)
{
    Object *o = &g.objects[slot];

    drop_pickup(slot);
    list_channel_start(5, LIST_KIND_ONCE, 0x83);
    o->hitbox_on = 0;
    animation_reset(o);
    o->vx = 0x0300;
    BOSS_MODE(o) = 0;
    o->substate++;
}

/*
 * @routine 025C:0D8 StageDropFly
 * @routine 025C:126 StageObjectRiseToTop
 * WHAT IT DOES: The flying thing: its frames stepped, moved along X and up to the top (a pixel up while its Y low byte is $30 or
 * more), slowed by $18 a frame; once its X speed is negative and it is back on the first screen at an X low byte under $E0: the
 * sound $73, its animation reset, the mode 4, the count $B0 and the next sub-state.
 * WAITS: no.
 */
static void sub_1(unsigned slot)
{
    Object *o = &g.objects[slot];

    list_ends_step(slot, BOSS_LIST_DROP_STEP);
    object_apply_velocity_x(slot);
    if (object_px_y_in_screen(o) >= 0x30)
        o->y = (o->y - 0x100u) & OBJ_POS_MASK;     /* a pixel up: the low byte is $30 or more, so no borrow reaches the screen and the whole pixel less one is the same */
    o->vx = (int16_t)(o->vx - 0x18);
    if (o->vx >= 0 || object_px_x(o) >= 0x100 || object_px_x_in_screen(o) >= 0xE0)
        return;
    sound_play(0x73);
    animation_reset(o);
    BOSS_MODE(o) = 4;
    BOSS_COUNT(o) = 0xB0;
    o->substate++;
}

/*
 * @routine 025C:131 StepListThenStartChannel85
 * WHAT IT DOES: Steps the animation list; when the count runs down to zero starts list $85 on channel 5, sets the mode 5, the count $7B,
 * the frame of the slot before this one $2F and goes to the next sub-state.
 * WAITS: no.
 */
static void sub_2(unsigned slot)
{
    Object *o = &g.objects[slot];

    list_ends_step(slot, BOSS_LIST_SPIN_STEP);
    BOSS_COUNT(o)--;
    if (BOSS_COUNT(o) != 0)
        return;
    list_channel_start(5, LIST_KIND_ONCE, 0x85);
    BOSS_MODE(o) = 5;
    BOSS_COUNT(o) = 0x7B;
    g.objects[slot - 1].frame = 0x2F;
    o->substate++;
}

/*
 * @routine 025C:15D StepListThenStopAnimation
 * WHAT IT DOES: Steps the animation list; when the count runs down to zero clears the mode and the animation and goes to the next
 * sub-state.
 * WAITS: no.
 */
static void sub_3(unsigned slot)
{
    Object *o = &g.objects[slot];

    list_ends_step(slot, BOSS_LIST_SPIN_STEP);
    BOSS_COUNT(o)--;
    if (BOSS_COUNT(o) != 0)
        return;
    BOSS_MODE(o) = 0;
    animation_reset(o);
    o->substate++;
}

/*
 * @routine 025C:17A StepListB995ThenWait
 * WHAT IT DOES: Steps its own animation list; when it ends sets the mode 6 and the count $3A and goes to the next sub-state.
 * WAITS: no.
 */
static void sub_4(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, boss_list(BOSS_LIST_WAIT_STEP)) != FRAME_LIST_ENDED)
        return;
    BOSS_MODE(o) = 6;
    BOSS_COUNT(o) = 0x3A;
    o->substate++;
}

/*
 * @routine 025C:19C StepListThenStartType2D
 * WHAT IT DOES: Steps the animation list; when the count runs down to zero empties slot $50, starts an object of kind $2D there at
 * the object's place, sets the mode 7 and the count $83 and goes to the next sub-state.
 * WAITS: no.
 */
static void sub_5(unsigned slot)
{
    Object *o = &g.objects[slot];

    list_ends_step(slot, BOSS_LIST_SPIN_STEP);
    BOSS_COUNT(o)--;
    if (BOSS_COUNT(o) != 0)
        return;
    object_clear(PICKUP_SLOT);
    object_start_at_place(0x2D, slot, PICKUP_SLOT);
    BOSS_MODE(o) = 7;
    BOSS_COUNT(o) = 0x83;
    o->substate++;
}

/*
 * @routine 025C:1C4 StepListThenClearAnimation
 * WHAT IT DOES: Steps the animation list; when the count runs down to zero clears the animation and the mode and goes to the next
 * sub-state.
 * WAITS: no.
 */
static void sub_6(unsigned slot)
{
    Object *o = &g.objects[slot];

    list_ends_step(slot, BOSS_LIST_SPIN_STEP);
    BOSS_COUNT(o)--;
    if (BOSS_COUNT(o) != 0)
        return;
    animation_reset(o);
    BOSS_MODE(o) = 0;
    o->substate++;
}

/*
 * @routine 025C:1E1 StepListThenStartType2E
 * WHAT IT DOES: Steps its own animation list; when it ends clears the scripts flag, sets the mode 8 and the timer $0180, goes to the next
 * sub-state, empties slot $30 and starts an object of kind $2E there at the object's place.
 * WAITS: no.
 */
static void sub_7(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, boss_list(BOSS_LIST_TYPE_2E_STEP)) != FRAME_LIST_ENDED)
        return;
    BOSS_SCRIPTS_ON(o) = 0;
    BOSS_MODE(o) = 8;
    boss_set_timer(o, 0x0180);
    o->substate++;
    object_clear(0x30);
    object_start_at_place(0x2E, slot, 0x30);
}

/*
 * @routine 025C:215 StepListThenSoundAndStartChannel86
 * WHAT IT DOES: Steps the animation list; when the 16-bit timer counts down to zero starts list $86 on channel 5,
 * plays sound $76, clears the animation, the angle and the mode, sets the radius $0200 and goes to the next sub-state.
 * WAITS: no.
 */
static void sub_8(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t timer;

    list_ends_step(slot, BOSS_LIST_SPIN_STEP);
    timer = (uint16_t)(boss_timer(o) - 1);
    boss_set_timer(o, timer);
    if (timer != 0)
        return;
    list_channel_start(5, LIST_KIND_ONCE, 0x86);
    sound_play(0x76);
    animation_reset(o);
    BOSS_ANGLE(o) = 0;
    boss_set_radius(o, 0x0200);
    BOSS_MODE(o) = 0;
    o->substate++;
}

/*
 * @routine 025C:25C SpiralOutWhileStepping
 * WHAT IT DOES: Steps the animation list while moving the object by the speed made from its angle and its radius;
 * the radius shrinks by one and the angle turns on by 4; when the angle wraps it goes to the next sub-state.
 * WAITS: no.
 */
static void sub_9(unsigned slot)
{
    Object *o = &g.objects[slot];
    AngleVelocity v;

    list_ends_step(slot, BOSS_LIST_SPIRAL_STEP);
    v = velocity_from_angle(BOSS_ANGLE(o), boss_radius(o));
    o->vx = (int16_t)v.x;
    o->vy = (int16_t)v.y;
    object_apply_velocity(slot);
    boss_set_radius(o, (uint16_t)(boss_radius(o) - 1));
    BOSS_ANGLE(o) = (uint8_t)(BOSS_ANGLE(o) + 4);
    if (BOSS_ANGLE(o) < 4)                          /* the angle turned past its last value (the original's carry out of the add) */
        o->substate++;
}

/*
 * @routine 025C:2A7 MoveXUntilPastLeftEdge
 * WHAT IT DOES: Moves the object along X by its speed; once its pixel X is $100 or more and its low byte is $80 or more sets the count
 * $20 and goes to the next sub-state.
 * WAITS: no.
 */
static void sub_10(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_apply_velocity_x(slot);
    if (object_px_x(o) < 0x100 || (object_px_x_in_screen(o) & 0x80) == 0)
        return;
    BOSS_COUNT(o) = 0x20;
    o->substate++;
}

/*
 * @routine 025C:2BD CountDownThenClearAndAdvanceSlot10
 * WHAT IT DOES: Counts the count down; at zero goes to the next state of the stage's sequence object (slot $10) and empties the
 * object.
 * WAITS: no.
 */
static void sub_11(unsigned slot)
{
    Object *o = &g.objects[slot];

    BOSS_COUNT(o)--;
    if (BOSS_COUNT(o) != 0)
        return;
    g.objects[WATCHED_SLOT].state++;
    object_clear(slot);
}

/*
 * @routine 025C:068 JumpByPhaseTable025C068
 * WHAT IT DOES: Goes to the code the overlay's table of twelve names for the object's sub-state (it starts at 0 or 2, goes up by one
 * in the routines' own code and ends in the last (index 11), which empties the object: only the table's twelve are reached).
 * WAITS: no.
 */
void boss_substate(unsigned slot)
{
    static void (*const handlers[12])(unsigned) = {
        sub_0, sub_1, sub_2, sub_3, sub_4, sub_5, sub_6, sub_7, sub_8, sub_9, sub_10, sub_11
    };
    if (g.objects[slot].substate >= 12) {
        fprintf(stderr, "rondo: boss_substate: sub-state %u is past its table of 12\n", (unsigned)(g.objects[slot].substate));
        exit(1);
    }
    handlers[g.objects[slot].substate](slot);
}
