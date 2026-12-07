/*
 * stage1_fireball.c: kind $29 of stage 1's overlay: the boss's fireball (the record's SoundWhenHurtThenByStateBADE, 025C:2C9, and
 * the six states its table at $BADE names: src/rondo/object/enemies_l8_st13.c and stage_pickups.c). It flies at the player,
 * can be hit, and when it reaches the boss's slot ($19) hurts it; hit with the order 2 it goes to state 5, which slows and flies away.
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/object_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage1_boss.h"

#define BOSS_SLOT 0x19u
#define BOSS_PIECE_SLOT 0x18u
#define RING_FIRST_SLOT 0x20u           /* the ring of seven objects: slots $20 to $26 */
#define RING_COUNT 7u

#define FIREBALL_COUNT(o) (OBJECT_OWN(Stage1Fireball, o)->count)

static void step_fly_list(unsigned slot)
{
    (void)object_play_list(slot, fireball_list(FIREBALL_LIST_FLY_STEP));
}

/*
 * @routine 025C:31B LoadRecordAimAtPlayer
 * WHAT IT DOES: Loads the object's record, sets the X speed high byte $E0 and moves it along X once, finds the angle to the player
 * (offset by 0, -$10) and sets the speed from it with the radius $0280; the count $40.
 * WAITS: no.
 */
static void state_0(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *player = &g.objects[0];
    uint8_t angle;

    object_load_record(slot);
    o->vx = (int16_t)0xE000;                /* whole: both starts (stage1_boss.c, stage1_boss_death.c) emptied the slot, the fraction is 0 */
    object_apply_velocity_x(slot);
    angle = angle_between_offset(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player), 0x0000, -0x10);
    object_set_velocity_from_angle(o, angle, 0x0280);
    FIREBALL_COUNT(o) = 0x40;
}

/*
 * @routine 025C:348 StepListThenCountdownNextState
 * WHAT IT DOES: Steps the animation list, sets hitbox_on 2, moves the object and counts its count down; at zero sets it $40 and goes
 * to the next state.
 * WAITS: no.
 */
static void state_1(unsigned slot)
{
    Object *o = &g.objects[slot];

    step_fly_list(slot);
    o->hitbox_on = 2;
    object_apply_velocity(slot);
    FIREBALL_COUNT(o)--;
    if (FIREBALL_COUNT(o) != 0)
        return;
    FIREBALL_COUNT(o) = 0x40;
    o->state++;
}

/*
 * @routine 025C:376 StepListThenSound43AtZero
 * WHAT IT DOES: Steps the animation list; when its count runs down to zero plays sound $43 and goes to the next state.
 * WAITS: no.
 */
static void state_2(unsigned slot)
{
    Object *o = &g.objects[slot];

    step_fly_list(slot);
    FIREBALL_COUNT(o)--;
    if (FIREBALL_COUNT(o) != 0)
        return;
    sound_play(0x43);
    o->state++;
}

/*
 * @routine 025C:3E9 NearObject19
 * WHAT IT DOES: Says whether the object is within 7 of the boss's slot on both axes (low bytes of the pixel).
 * WAITS: no.
 */
static bool near_boss(const Object *o)
{
    const Object *boss = &g.objects[BOSS_SLOT];
    unsigned ox = object_px_x_in_screen(o), oy = object_px_y_in_screen(o), bx = object_px_x_in_screen(boss), by = object_px_y_in_screen(boss);
    unsigned dx = ox > bx ? ox - bx : bx - ox;
    unsigned dy = oy > by ? oy - by : by - oy;

    return dx < 8 && dy < 8;
}

/*
 * @routine 025C:38F SeekObject19ThenHitAndClear
 * WHAT IT DOES: Steps the animation list while flying toward the boss's slot with the radius $0280; when near it sets the boss's
 * state 7, its mode 2, the frame of slot $18 1 and that slot's animation clear, sets the boss's phase count from the overlay's table
 * by a random pick and empties the object.
 * WAITS: no.
 */
static void state_3(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *boss = &g.objects[BOSS_SLOT];
    uint8_t angle;

    step_fly_list(slot);
    angle = angle_between(object_px_x(o), object_px_y(o), object_px_x_in_screen(boss), object_px_y_in_screen(boss));
    object_set_velocity_from_angle(o, angle, 0x0280);
    object_apply_velocity(slot);
    if (!near_boss(o))
        return;
    boss->state = 7;
    BOSS_MODE(boss) = 2;
    g.objects[BOSS_PIECE_SLOT].frame = 1;
    g.objects[BOSS_PIECE_SLOT].anim_step = 0;
    g.objects[BOSS_PIECE_SLOT].anim_timer = 0;
    BOSS_PHASE_COUNT(boss) = fireball_hit_value(next_random(&g.random) & 0x03);
    object_clear(slot);
}

/*
 * @routine 025C:425 StartRiseAndSpawnRing
 * @routine 025C:448 SpawnRingOfSeven
 * WHAT IT DOES: Empties the slots $20 to $26 and starts an object of kind $2A in each at the object's place, numbered 0 to 6 in
 * their piece number; sets the boss's spawn-held flag 1, clears hitbox_on, the animation and the X speed, gives the Y speed -$0400 and goes to the next
 * sub-state.
 * WAITS: no.
 */
static void sub_0(unsigned slot)
{
    Object *o = &g.objects[slot];

    for (unsigned n = 0; n < RING_COUNT; n++) {
        object_clear(RING_FIRST_SLOT + n);
        object_start_at_place(0x2A, slot, RING_FIRST_SLOT + n);
        PIECE_NUMBER(&g.objects[RING_FIRST_SLOT + n]) = (uint8_t)n;
    }
    BOSS_SPAWN_HELD(&g.objects[BOSS_SLOT]) = 1;
    o->hitbox_on = 0;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->vx = 0;
    o->vy = (int16_t)0xFC00;
    o->substate++;
}

/*
 * @routine 025C:461 FallAlongListUntilGround
 * WHAT IT DOES: Steps its animation list while the object falls (gravity, then its Y speed); once its pixel Y low byte reaches $B8 it takes
 * sprite set 3, frame 0, the speed X -$0400, Y -$0200, clears the animation and goes to the next sub-state.
 * WAITS: no.
 */
static void sub_1(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, fireball_list(FIREBALL_LIST_FALL_STEP));
    object_apply_gravity_unlimited(slot);
    object_apply_velocity_y(slot);
    if (object_px_y_in_screen(o) < 0xB8)
        return;
    o->sprite_set = 3;
    o->frame = 0;
    o->vx = (int16_t)0xFC00;                /* whole: sub_0 set the X speed 0 and nothing since changed it */
    o->vy = (int16_t)0xFE00;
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
    if (object_play_list(slot, fireball_list(FIREBALL_LIST_END_STEP)) == FRAME_LIST_ENDED)
        object_clear(slot);
    else
        object_apply_velocity(slot);
}

/*
 * @routine 025C:40D JumpByPhaseTable025C40D
 * WHAT IT DOES: Goes to the code the overlay's table names for the object's sub-state (three: the sub-state is 0 on entering the
 * state, only sub_0 and sub_1 raise it, and sub_2 ends in emptying the object).
 * WAITS: no.
 */
static void state_4(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: sub_0(slot); break;
    case 1: sub_1(slot); break;
    case 2: sub_2(slot); break;
    default:
        fprintf(stderr, "rondo: state_4 (fireball): sub-state %u is outside 0 to 2\n", (unsigned)(g.objects[slot].substate));
        exit(1);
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

    step_fly_list(slot);
    o->vx = (int16_t)(o->vx - 0x30);
    object_apply_velocity(slot);
}

/*
 * @routine 025C:2EA SoundWhenHurtInStatesOneToThree
 * WHAT IT DOES: In states 1 to 3, when the order is 1 or 2 or bit 7 of hit_status is set, plays sound $43 and goes to state 4 (state 5
 * when the order is 2).
 * WAITS: no.
 */
static void sound_when_hurt(Object *o)
{
    unsigned next = 4;

    if (o->state == 0 || o->state >= 4)
        return;
    if (FIREBALL_ORDER(o) != 1) {
        if (FIREBALL_ORDER(o) == 2)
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
 * six (the state is 0 at the start, state_0 moves it to 1, state_1 and state_2 raise it by one, state_3 empties the object and
 * sound_when_hurt sets 4 or 5: nothing else writes it).
 * WAITS: no.
 */
void object_kind_29(unsigned slot)
{
    static void (*const states[6])(unsigned) = { state_0, state_1, state_2, state_3, state_4, state_5 };
    Object *o = &g.objects[slot];

    sound_when_hurt(o);
    if (o->state >= 6) {
        fprintf(stderr, "rondo: object_kind_29 (fireball): state %u is past its table of 6\n", (unsigned)(o->state));
        exit(1);
    }
    states[o->state](slot);
}
