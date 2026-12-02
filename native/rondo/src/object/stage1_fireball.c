/*
 * stage1_fireball.c: kind $29 of stage 1's overlay: the boss's fireball (the record's SoundWhenHurtThenByStateBADE, 025C:2C9, and
 * the six states its table at $BADE names: src/rondo/object/enemies_l8_st13.c and stage_pickups.c). It flies at the player,
 * can be hit, and when it reaches the boss's slot ($19) hurts it; hit with work_f 2 it goes to state 5, which slows and flies away.
 */
#include "audio/audio.h"
#include "data/object_tables.h"
#include "math/math.h"
#include "object/object.h"

#define BOSS_SLOT 0x19u
#define BOSS_PIECE_SLOT 0x18u
#define RING_FIRST_SLOT 0x20u           /* the ring of seven objects: slots $20 to $26 */
#define RING_COUNT 7u

static void set_velocity_from_angle(Object *o, uint8_t angle, uint16_t speed)
{
    AngleVelocity v = velocity_from_angle(angle, speed);

    o->vx_hi = (uint8_t)(v.x >> 8);
    o->vx_lo = (uint8_t)v.x;
    o->vy_hi = (uint8_t)(v.y >> 8);
    o->vy_lo = (uint8_t)v.y;
}

static uint16_t position_x(const Object *o)
{
    return (uint16_t)(o->x_hi << 8 | o->x_lo);
}

static uint16_t position_y(const Object *o)
{
    return (uint16_t)(o->y_hi << 8 | o->y_lo);
}

static void step_fly_list(unsigned slot)
{
    (void)object_step_frames(slot, fireball_list(FIREBALL_LIST_FLY_STEP));
}

/*
 * @routine 025C:31B LoadRecordAimAtPlayer
 * WHAT IT DOES: Loads the object's record, sets the X speed high byte $E0 and moves it along X once, finds the angle to the player
 * (offset by 0, -$10) and sets the speed from it with the radius $0280; work_e $40.
 * WAITS: no.
 */
static void state_0(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *player = &g.objects[0];
    uint8_t angle;

    object_load_record(slot);
    o->vx_hi = 0xE0;
    object_apply_velocity_x(slot);
    angle = angle_between_offset(position_x(o), position_y(o), position_x(player), position_y(player), 0x0000, 0xFFF0);
    set_velocity_from_angle(o, angle, 0x0280);
    o->work_e = 0x40;
}

/*
 * @routine 025C:348 StepListThenCountdownNextState
 * WHAT IT DOES: Steps the animation list, sets hitbox_on 2, moves the object and counts work_e down; at zero sets it $40 and goes
 * to the next state.
 * WAITS: no.
 */
static void state_1(unsigned slot)
{
    Object *o = &g.objects[slot];

    step_fly_list(slot);
    o->hitbox_on = 2;
    object_apply_velocity(slot);
    o->work_e--;
    if (o->work_e != 0)
        return;
    o->work_e = 0x40;
    o->state++;
}

/*
 * @routine 025C:376 StepListThenSound43AtZero
 * WHAT IT DOES: Steps the animation list; when work_e counts down to zero plays sound $43 and goes to the next state.
 * WAITS: no.
 */
static void state_2(unsigned slot)
{
    Object *o = &g.objects[slot];

    step_fly_list(slot);
    o->work_e--;
    if (o->work_e != 0)
        return;
    sound_play(0x43);
    o->state++;
}

/*
 * @routine 025C:3E9 NearObject19
 * WHAT IT DOES: Says whether the object is within 7 of the boss's slot on both axes (low bytes).
 * WAITS: no.
 */
static bool near_boss(const Object *o)
{
    const Object *boss = &g.objects[BOSS_SLOT];
    unsigned dx = o->x_lo > boss->x_lo ? o->x_lo - boss->x_lo : boss->x_lo - o->x_lo;
    unsigned dy = o->y_lo > boss->y_lo ? o->y_lo - boss->y_lo : boss->y_lo - o->y_lo;

    return dx < 8 && dy < 8;
}

/*
 * @routine 025C:38F SeekObject19ThenHitAndClear
 * WHAT IT DOES: Steps the animation list while flying toward the boss's slot with the radius $0280; when near it sets the boss's
 * state 7, its work_i 2, the frame of slot $18 1 and that slot's animation clear, sets the boss's work_j from the overlay's table
 * by a random pick and empties the object.
 * WAITS: no.
 */
static void state_3(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *boss = &g.objects[BOSS_SLOT];
    uint8_t angle;

    step_fly_list(slot);
    angle = angle_between(position_x(o), position_y(o), boss->x_lo, boss->y_lo);
    set_velocity_from_angle(o, angle, 0x0280);
    object_apply_velocity(slot);
    if (!near_boss(o))
        return;
    boss->state = 7;
    boss->work_i = 2;
    g.objects[BOSS_PIECE_SLOT].frame = 1;
    g.objects[BOSS_PIECE_SLOT].anim_step = 0;
    g.objects[BOSS_PIECE_SLOT].anim_timer = 0;
    boss->work_j = fireball_hit_value(next_random(g.random) & 0x03);
    object_clear(slot);
}

/*
 * @routine 025C:425 StartRiseAndSpawnRing
 * @routine 025C:448 SpawnRingOfSeven
 * WHAT IT DOES: Empties the slots $20 to $26 and starts an object of kind $2A in each at the object's place, numbered 0 to 6 in
 * work_d; sets the boss's work_m 1, clears hitbox_on, the animation and the X speed, gives the Y speed -$0400 and goes to the next
 * sub-state.
 * WAITS: no.
 */
static void sub_0(unsigned slot)
{
    Object *o = &g.objects[slot];

    for (unsigned n = 0; n < RING_COUNT; n++) {
        object_clear(RING_FIRST_SLOT + n);
        object_start_at_place(0x2A, slot, RING_FIRST_SLOT + n);
        g.objects[RING_FIRST_SLOT + n].work_d = (uint8_t)n;
    }
    g.objects[BOSS_SLOT].work_m = 1;
    o->hitbox_on = 0;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->vx_hi = 0;
    o->vx_lo = 0;
    o->vy_hi = 0xFC;
    o->vy_lo = 0;
    o->substate++;
}

/*
 * @routine 025C:461 FallAlongListUntilGround
 * WHAT IT DOES: Steps its animation list while the object falls (gravity, then its Y speed); once its Y low byte reaches $B8 it takes
 * sprite set 3, frame 0, the speed X -$0400, Y -$0200, clears the animation and goes to the next sub-state.
 * WAITS: no.
 */
static void sub_1(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_step_frames(slot, fireball_list(FIREBALL_LIST_FALL_STEP));
    object_apply_gravity_unlimited(slot);
    object_apply_velocity_y(slot);
    if (o->y_lo < 0xB8)
        return;
    o->sprite_set = 3;
    o->frame = 0;
    o->vx_hi = 0xFC;
    o->vy_hi = 0xFE;
    o->vy_lo = 0;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->substate++;
}

/*
 * @routine 025C:4B9 StepListCCThenMoveOrClear
 * WHAT IT DOES: Steps its animation list; while it runs the object moves by its speed, when it ends the object is emptied.
 * WAITS: no.
 */
static void sub_2(unsigned slot)
{
    if (object_step_frames(slot, fireball_list(FIREBALL_LIST_END_STEP)) == FRAME_LIST_ENDED)
        object_clear(slot);
    else
        object_apply_velocity(slot);
}

/*
 * @routine 025C:40D JumpByPhaseTable025C40D
 * WHAT IT DOES: Goes to the code the overlay's table names for the object's sub-state (three; a sub-state past them runs bytes
 * that are code, and does nothing here).
 * WAITS: no.
 */
static void state_4(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: sub_0(slot); break;
    case 1: sub_1(slot); break;
    case 2: sub_2(slot); break;
    default: break;
    }
}

/*
 * @routine 025C:4FD StageFlyerSlow
 * WHAT IT DOES: A flyer's frames stepped, its X speed less $30 (16 bits), and moved.
 * WAITS: no.
 */
static void state_5(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    step_fly_list(slot);
    speed = (uint16_t)((o->vx_hi << 8 | o->vx_lo) - 0x30u);
    o->vx_lo = (uint8_t)speed;
    o->vx_hi = (uint8_t)(speed >> 8);
    object_apply_velocity(slot);
}

/*
 * @routine 025C:2EA SoundWhenHurtInStatesOneToThree
 * WHAT IT DOES: In states 1 to 3, when work_f is 1 or 2 or bit 7 of hit_status is set, plays sound $43 and goes to state 4 (state 5
 * when work_f is 2).
 * WAITS: no.
 */
static void sound_when_hurt(Object *o)
{
    unsigned next = 4;

    if (o->state == 0 || o->state >= 4)
        return;
    if (o->work_f != 1) {
        if (o->work_f == 2)
            next = 5;
        else if ((o->hit_status & 0x80) == 0)
            return;
    }
    sound_play(0x43);
    o->state = (uint8_t)next;
}

/*
 * @routine 025C:2C9 SoundWhenHurtThenByStateBADE
 * WHAT IT DOES: Plays the hurt sound in states 1 to 3 (see sound_when_hurt), then goes to the state's handler: the overlay's table of
 * six (a state past them runs bytes that are code, and does nothing here).
 * WAITS: no.
 */
void object_kind_29(unsigned slot)
{
    static void (*const states[6])(unsigned) = { state_0, state_1, state_2, state_3, state_4, state_5 };
    Object *o = &g.objects[slot];

    sound_when_hurt(o);
    if (o->state < 6)
        states[o->state](slot);
}
