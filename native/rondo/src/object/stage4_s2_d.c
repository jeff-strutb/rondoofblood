/*
 * stage4_s2_d.c: stage 4's boss's tail, the burning water, the walkers and the part that swings (the record's
 * stage04_objects_d.c, runs C25F to C543, and SparkOnFirstScreen07DD of stage04_objects_e): kinds $28 (the walker spawner), $29
 * (the walker, with its spark), $2C (the tail and the burning water by state) and the swing run by kind $2B's state 2.
 *
 * The kinds' own bytes are named by use below (PART_ANGLE and PART_WAIT, which kind $2B's swing uses, are in stage4_s2.h).
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/object_tables.h"
#include "data/stage4_s2_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage4_s2.h"

/* Kind $2C, the tail and the burning water: */
typedef OBJECT_OWN_VIEW {
    uint8_t ticks;                      /* frames it has run, counted up always: bit 2 picks the bob */
    uint8_t wait;                       /* frames to its next state, or in the burning water to its counts */
} Tail;
OBJECT_OWN_FITS(Tail);
#define TAIL_TICKS(o) (OBJECT_OWN(Tail, o)->ticks)
#define TAIL_WAIT(o) (OBJECT_OWN(Tail, o)->wait)
/* Kind $28, the walker spawner: frames to the next walker. */
typedef OBJECT_OWN_VIEW { uint8_t wait; } WalkerSpawner;
OBJECT_OWN_FITS(WalkerSpawner);
#define SPAWN_WAIT(o) (OBJECT_OWN(WalkerSpawner, o)->wait)

#define EMBER_FIRST 0x30u               /* FindFreeSlotFrom30: slots $30 to $3F */
#define EMBER_END 0x40u
#define WALKER_FIRST 0x30u              /* FindEmptyOf30to34: slots $30 to $34 */
#define WALKER_END 0x35u
#define LEADER_SLOT 0x4Du               /* the object the walkers watch */
#define LEADER_KIND 0xACu
#define HEIGHT_WALKER 0x0Cu

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 07DD:25F SwingAroundNextAndSound07DD
 * WHAT IT DOES: Steps the list and circles the object in the next slot, its height halved; each full turn sounds $4A and goes back a
 * state.
 * WAITS: no.
 */
void stage4_swing_around_next_and_sound(unsigned slot)
{
    Object *o = &g.objects[slot];
    AngleVelocity velocity;
    unsigned angle;

    (void)object_play_list(slot, stage4_water_list());
    object_copy_place(slot + 1u, slot);
    object_set_vy_whole(o, 0x23);   /* the fraction stays: live (the last frame's halved Y speed, below) */
    object_apply_velocity_y(slot);
    velocity = velocity_from_angle(PART_ANGLE(o), 0x1000);
    o->vx = (int16_t)velocity.x;
    o->vy = (int16_t)((int16_t)velocity.y >> 1);          /* the speed halved, its sign kept */
    object_apply_velocity(slot);
    angle = PART_ANGLE(o);
    PART_ANGLE(o) = (uint8_t)(angle + 0x08u);
    if (angle + 0x08u <= 0xFFu)
        return;
    sound_play(0x4A);
    o->state--;
}

/*
 * @routine 07DD:2D0 HurtTimeByHit07DD
 * WHAT IT DOES: Sets the hurt time the table gives for a hit's type and $18 frames of invulnerability.
 * WAITS: no.
 */
static void hurt_time_by_hit(Object *o)
{
    if (o->hit_taken == 0)
        return;
    o->hurt_timer = hit_hurt_frames(OBJECT_TABLES_STAGE4, o->hit_taken);
    o->invuln_timer = 0x18;
}

/*
 * @routine 07DD:2E2 DropWithoutBase07DD
 * WHAT IT DOES: Under state 2, once the slot below no longer holds kind $AB, goes to state 2 with pace bits 3 to 6 cleared, the
 * animation restarted, no hit box and a wait of $30.
 * WAITS: no.
 */
static void drop_without_base(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state >= 0x02 || g.objects[slot - 1u].kind == 0xAB)
        return;
    o->state = 0x02;
    o->pace = (uint8_t)(o->pace & 0x87);
    restart_animation(o);
    o->hitbox_on = 0;
    TAIL_WAIT(o) = 0x30;
}

/*
 * @routine 07DD:30C TailByBodyState07DD
 * WHAT IT DOES: Steps the tail's list; frame $59 unless the body two slots below is alive. While the slot below is in state 1, bobs and
 * drifts by screen side; else sits at Y $8E.
 * WAITS: no.
 */
static void tail_by_body_state(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *body = &g.objects[slot - 1u], *head = &g.objects[slot - 2u];
    uint16_t speed;

    (void)object_play_list(slot, stage4_tail_list());
    if (head->kind != 0xAA || head->state >= 0x02)
        o->frame = 0x59;
    if (body->state != 0x01) {
        object_set_px_y_in_screen(o, 0x8E);
        return;
    }
    object_set_px_y_in_screen(o, (uint8_t)(object_px_y_in_screen(o) + stage4_tail_bob((uint8_t)((TAIL_TICKS(o) >> 2) & 0x01u))));
    speed = stage4_tail_speed(object_x_screen(o) & 0x01u);
    o->vx = (int16_t)speed;
    object_apply_velocity_x(slot);
}

/*
 * @routine 07DD:36B NextStateAfterWait30_07DD
 * WHAT IT DOES: Counts the wait out, reloads $30 and goes on.
 * WAITS: no.
 */
static void next_state_after_wait30(Object *o)
{
    if (--TAIL_WAIT(o) != 0)
        return;
    TAIL_WAIT(o) = 0x30;
    o->state++;
}

/*
 * @routine 07DD:3D1 ThrowEmberOfRow07DD
 * WHAT IT DOES: Starts a kind $9E ember with the speed pair the row picks and moves it.
 * WAITS: no.
 */
static void throw_ember_of_row(unsigned slot, uint8_t row)
{
    int found = object_find_free(EMBER_FIRST, EMBER_END);
    Object *ember;
    Stage4Speed speed = stage4_ember_speed(row);

    if (found < 0)
        return;
    ember = &g.objects[found];
    object_start_at_place(0x9E, slot, (unsigned)found);
    ember->vx = speed.vx;               /* a slot just emptied: the fractions are zero */
    ember->vy = speed.vy;
    object_apply_velocity((unsigned)found);
}

/*
 * @routine 07DD:379 BurningWaterAtCounts07DD
 * WHAT IT DOES: Steps the burning list; at its end clears the water level and the object. Meanwhile flickers the water level, counts
 * down, and at one of eight counts throws embers.
 * WAITS: no.
 */
static void burning_water_at_counts(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage4_burning_list()) == FRAME_LIST_ENDED) {
        g.level_y_word = 0;
        object_clear(slot);
        return;
    }
    g.level_y_word = stage4_burning_level(TAIL_WAIT(o) & 0x07u);
    TAIL_WAIT(o)--;
    for (uint8_t row = 0; row < 0x08; row++)
        if (TAIL_WAIT(o) == stage4_burning_time(row)) {
            throw_ember_of_row(slot, row);
            return;
        }
}

/*
 * @routine 07DD:2AB CountHitsThenByState07DD
 * WHAT IT DOES: Counts, takes the hurt time, drops without the base and goes to the state's handler: 0 loads the record, 1 the tail by
 * the body's state, 2 the wait to the next state, 3 the burning water, 4 nothing (the table has no more).
 * WAITS: no.
 */
void stage4_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];

    TAIL_TICKS(o)++;
    hurt_time_by_hit(o);
    drop_without_base(slot);
    switch (o->state) {
    case 0: (void)object_load_record(slot); break;
    case 1: tail_by_body_state(slot); break;
    case 2: next_state_after_wait30(o); break;
    case 3: burning_water_at_counts(slot); break;
    case 4: break;                              /* NothingState07DD: the table's last entry */
    /* The original's table has 5 entries (0 to 4), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_2c: state %u is past its table of 5 entries\n", (unsigned)(o->state));
        exit(1);
    }
}

/* ---- the walkers ---- */

/*
 * @routine 07DD:40D SpawnWhenSlotsFree07DD
 * WHAT IT DOES: Counts its wait out, then, a slot of $30 to $34 free, starts a kind $29 object there with this argument and picks the
 * next wait from the table.
 * WAITS: no.
 */
void stage4_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (SPAWN_WAIT(o) != 0) {
        SPAWN_WAIT(o)--;
        return;
    }
    for (to = WALKER_FIRST; to < WALKER_END; to++)       /* @routine 07DD:44D FindEmptyOf30to34_07DD */
        if (g.objects[to].kind == 0)
            break;
    if (to == WALKER_END)
        return;
    object_clear(to);
    object_start_at_place(0x29, slot, to);
    g.objects[to].start_arg = o->start_arg;
    SPAWN_WAIT(o) = stage4_spawn_wait(o->start_arg, next_random(&g.random) & 0x03u);
}

/*
 * @routine 07DD:477 EnterFromRandomSide07DD
 * WHAT IT DOES: Loads the record; number 0 faces right, others at random, but half the time not at all while one of slots $14, $1C or
 * $24 holds kind $35 (then cleared). Takes the X for number and facing.
 * WAITS: no.
 */
static void enter_from_random_side(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t facing;
    uint16_t place;

    (void)object_load_record(slot);
    facing = o->start_arg;
    if (facing != 0) {
        if ((next_random(&g.random) & 0x01u) != 0 &&
            (g.objects[20].kind == 0x35 || g.objects[28].kind == 0x35 || g.objects[36].kind == 0x35)) {
            object_clear(slot);
            return;
        }
        facing = (uint8_t)(next_random(&g.random) & 0x01u);
    }
    o->facing_left = facing;
    place = stage4_enter_place(o->start_arg, facing);
    object_set_px_x(o, place);
}

/*
 * @routine 07DD:4CE WalkOnLanding07DD
 * WHAT IT DOES: On landing, takes the walking speed for the facing and goes on.
 * WAITS: no.
 */
static void walk_on_landing(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    if ((object_stop_on_landing(slot, HEIGHT_WALKER, true, false) & PROBE_FLOOR) == 0)
        return;
    speed = stage4_walk_speed(o->facing_left);
    o->vx = (int16_t)speed;
    o->state++;
}

/*
 * @routine 07DF:349 RightOfObject4DWithin
 * WHAT IT DOES: Says whether the object stands to the right of the object in slot $4D, which must be kind $AC, by less than `limit`:
 * the whole pixels' difference (its high byte less the low bytes' borrow) must be zero and the low byte under the limit.
 * WAITS: no.
 */
static bool right_of_leader_within(const Object *o, uint8_t limit)
{
    const Object *other = &g.objects[LEADER_SLOT];

    if (other->kind != LEADER_KIND)
        return false;
    return (uint16_t)(object_px_x(o) - object_px_x(other)) < limit;
}

/*
 * @routine 07DD:4EE WalkUntilNearSlot4D07DD
 * WHAT IT DOES: Within $60 of the object in slot $4D becomes kind $9C with sound $8E. Else steps the list for its argument, moves and
 * lands: a wall sends it to state 3, off the ground to state 1.
 * WAITS: no.
 */
static void walk_until_near_slot_4d(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step;
    unsigned hits;

    if (right_of_leader_within(o, 0x60)) {
        sound_play(0x8E);
        o->kind = 0x9C;
        o->state = 0;
        return;
    }
    step = object_play_list(slot, stage4_walk_list(o->start_arg));
    (void)step;
    hits = object_move_and_land(slot, HEIGHT_WALKER);
    if (hits & PROBE_WALL) {
        restart_animation(o);
        o->hitbox_on = 0;
        o->substate = 0;
        o->state = 0x03;
        return;
    }
    if (hits & PROBE_FLOOR)
        return;
    restart_animation(o);
    o->vx = 0;
    o->state = 0x01;
}

/*
 * @routine 07DD:552 SparkOnFirstScreen07DD
 * WHAT IT DOES: Clears the object off the first screen or without an argument, and when the spark's list ends.
 * WAITS: no.
 */
static void spark_on_first_screen(unsigned slot)
{
    const Object *o = &g.objects[slot];

    if (object_px_x(o) >= 0x100 || o->start_arg == 0) {
        object_clear(slot);
        return;
    }
    if (object_play_list(slot, stage4_spark_list()) == FRAME_LIST_ENDED)
        object_clear(slot);
}

/*
 * @routine 07DD:45D ByState07DAC45D
 * WHAT IT DOES: Goes to the state's handler: 0 enters from a random side, 1 walks on landing, 2 walks until the leader is near, 3 the
 * spark (the table has no more).
 * WAITS: no.
 */
void stage4_kind_29(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: enter_from_random_side(slot); break;
    case 1: walk_on_landing(slot); break;
    case 2: walk_until_near_slot_4d(slot); break;
    case 3: spark_on_first_screen(slot); break;
    /* The original's table has 4 entries (0 to 3), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_29: state %u is past its table of 4 entries\n", (unsigned)(g.objects[slot].state));
        exit(1);
    }
}
