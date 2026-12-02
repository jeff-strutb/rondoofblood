/*
 * stage4_s2_c.c: stage 4's shots and the boss's parts (the record's stage04_objects_c.c and stage04_objects_i.c, runs BE5E to
 * C219): kinds $26 and $27 (the shot and the part that leaps), $2A (the boss's parts, with the hits and the water) and $2B (the
 * part that falls once the head below is gone).
 *
 * The kinds' own bytes: work_d the shot's step count or the part's circle angle (the record's piece_next), work_e the shot's
 * number or a wait (piece_place), work_f the shot's life (swoop_speed_lo).
 */
#include "audio/audio.h"
#include "data/stage4_s2_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage4_s2.h"

#define NEXT(o) ((o)->work_d)
#define PLACE(o) ((o)->work_e)
#define LIFE(o) ((o)->work_f)

#define SPARK_FIRST 0x30u               /* FindFreeSlotFrom30: slots $30 to $3F */
#define SPARK_END 0x40u

/* ---- kind $26: the shot ---- */

/*
 * @routine 07DC:6DD StartShotByNumber07DB
 * WHAT IT DOES: Takes the speed high bytes the table gives for the shot's number, turned when facing left, and moves one step.
 * WAITS: no.
 */
static void start_shot_by_number(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t row = (uint8_t)(PLACE(o) << 1);

    o->vx_hi = stage4_shot_start(row, 0);
    o->vy_hi = stage4_shot_start(row, 1);
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
    object_apply_velocity(slot);
}

/*
 * @routine 07DC:678 LaunchByKindOfShot07DB
 * WHAT IT DOES: Loads the record, starts it by its number with a life of $48; numbers other than 2 fly level at the speed the
 * table gives, number 2 hops at a speed by the player's distance. Facing left turns it.
 * WAITS: no.
 */
static void launch_by_kind_of_shot(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    (void)object_load_record(slot);
    start_shot_by_number(slot);
    LIFE(o) = 0x48;
    if (PLACE(o) == 0x02) {
        speed = stage4_shot_hop_speed((uint8_t)((object_distance_x(slot).distance >> 5) << 1));
        o->vy_hi = 0xFB;
    } else {
        speed = stage4_shot_level_speed(PLACE(o));
        o->vy_hi = 0;
        o->vy_lo = 0;
    }
    o->vx_hi = (uint8_t)(speed >> 8);
    o->vx_lo = (uint8_t)speed;
    if (o->facing_left == 0)
        return;
    object_negate_velocity_x(slot);
    NEXT(o) = 0x01;
}

/*
 * @routine 07DC:6FF FlyThenNextOrFall07DB
 * WHAT IT DOES: Steps the shot's list and moves; number 2 falls by $1C, others count their life out to the next state.
 * WAITS: no.
 */
static void fly_then_next_or_fall(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned low;

    (void)object_step_frames(slot, stage4_shot_list());
    object_apply_velocity(slot);
    if (PLACE(o) == 0x02) {
        low = o->vy_lo + 0x1Cu;
        o->vy_lo = (uint8_t)low;
        o->vy_hi = (uint8_t)(o->vy_hi + (low > 0xFFu));
        return;
    }
    if (--LIFE(o) != 0)
        return;
    o->state++;
}

/*
 * @routine 07DC:740 SteerBackUntilSpeed07DB
 * WHAT IT DOES: Steps the list and moves, accelerating by the table until the speed reaches its limit, then goes on.
 * WAITS: no.
 */
static void steer_back_until_speed(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t row, hi;
    unsigned sum;

    (void)object_step_frames(slot, stage4_shot_list());
    object_apply_velocity(slot);
    row = (uint8_t)(NEXT(o) << 2);
    sum = o->vx_lo + stage4_steer(row, 0);
    o->vx_lo = (uint8_t)sum;
    hi = (uint8_t)(o->vx_hi + stage4_steer(row, 1) + (sum > 0xFFu));
    o->vx_hi = hi;
    if (hi != stage4_steer(row, 3) || o->vx_lo != stage4_steer(row, 2))
        return;
    o->state++;
}

/*
 * @routine 07DC:65E ByState07DABE5E
 * WHAT IT DOES: Goes to the state's handler: 0 launches, 1 flies and falls or counts out, 2 steers back until its speed, 3 steps and
 * moves (the table has no more).
 * WAITS: no.
 */
void stage4_kind_26(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: launch_by_kind_of_shot(slot); break;
    case 1: fly_then_next_or_fall(slot); break;
    case 2: steer_back_until_speed(slot); break;
    case 3:                                     /* @routine 07DC:780 StepAndMove07DBF80 */
        (void)object_step_frames(slot, stage4_shot_list());
        object_apply_velocity(slot);
        break;
    default: break;                             /* the original would jump into what follows the table: never reached */
    }
}

/* ---- kind $27: the part that leaps ---- */

/*
 * @routine 07DC:7A8 FollowBodyUntilHurt07DB
 * WHAT IT DOES: Takes the next slot's attribute; once its health is under 8, clears its pace bits, this loop flag bit 1 and
 * attribute, and goes on.
 * WAITS: no.
 */
static void follow_body_until_hurt(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *body = &g.objects[slot + 1u];

    o->sprite_attr = body->sprite_attr;
    if (body->health >= 0x08)
        return;
    body->pace = (uint8_t)(body->pace & 0xFC);
    o->loop_flags = (uint8_t)(o->loop_flags & 0xFD);
    o->sprite_attr = 0;
    o->state++;
}

/*
 * @routine 07DC:78E ByState07DABF8E
 * WHAT IT DOES: Goes to the state's handler: 0 loads the record, 1 follows the body until it is hurt, 2 rises at -2 with the X speed
 * the body's facing picks and goes on, 3 falls (FallStep07DE: without the speed limit, then moves).
 * WAITS: no.
 */
void stage4_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0: (void)object_load_record(slot); break;
    case 1: follow_body_until_hurt(slot); break;
    case 2:                                     /* @routine 07DC:7FA LeapByBodyFacing07DB */
        o->vy_hi = 0xFE;
        o->vx_hi = stage4_leap_speed(g.objects[slot + 1u].facing_left);
        o->state++;
        break;
    case 3:                                     /* @routine 07DD:00E FallStep07DE */
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        break;
    default: break;                             /* the original would jump into what follows the table: never reached */
    }
}

/* ---- kind $2A: the boss's parts ---- */

/*
 * @routine 07DD:0A7 BossSetUp07DD
 * WHAT IT DOES: Once the boss is beaten clears the object. Else loads the record at the X the section gives and starts a kind $AB
 * and a kind $AC object in the next two slots.
 * WAITS: no.
 */
static void boss_set_up(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t place;

    if (g.stage_field_92 != 0) {
        object_clear(slot);
        return;
    }
    (void)object_load_record(slot);
    place = stage4_boss_place((uint8_t)((uint8_t)(g.stage_field_83 - 1u) << 1));
    o->x_hi = (uint8_t)(place >> 8);
    o->x_lo = (uint8_t)place;
    object_clear(slot + 1u);
    object_start_at_place(0xAB, slot, slot + 1u);
    object_clear(slot + 2u);
    object_start_at_place(0xAC, slot, slot + 2u);
}

/*
 * @routine 07DD:0DB CircleBodyTwoBelow07DD
 * WHAT IT DOES: Steps the list and places itself on a circle around the object two slots on, its height halved: that object's place,
 * moved along X by $34, then the speed along its angle at $0600 with the X speed halved, and moves.
 * WAITS: no.
 */
static void circle_body_two_below(unsigned slot)
{
    Object *o = &g.objects[slot];
    AngleVelocity velocity;
    uint16_t vx;

    (void)object_step_frames(slot, stage4_circle_list());
    object_copy_place(slot + 2u, slot);
    o->vx_hi = 0x34;
    object_apply_velocity_x(slot);
    velocity = velocity_from_angle(NEXT(o), 0x0600);
    vx = velocity.x;
    vx = (uint16_t)((vx & 0x8000u) | (vx >> 1));          /* the sign kept, the speed halved */
    o->vx_hi = (uint8_t)(vx >> 8);
    o->vx_lo = (uint8_t)vx;
    o->vy_hi = (uint8_t)(velocity.y >> 8);
    o->vy_lo = (uint8_t)velocity.y;
    object_apply_velocity(slot);
    NEXT(o) = (uint8_t)(NEXT(o) + 2u);
}

/*
 * @routine 07DD:12C SparksAtCounts07DD
 * WHAT IT DOES: Counts its wait (work_e) down; at one of sixteen counts starts a kind $9D spark with sound $4E and that count's X
 * speed, and moves it.
 * WAITS: no.
 */
static void sparks_at_counts(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned i;
    int found;
    Object *spark;

    if (PLACE(o) == 0)
        return;
    PLACE(o)--;
    for (i = 0; i < 0x10u; i++)
        if (stage4_spark_time((uint8_t)i) == PLACE(o))
            break;
    if (i == 0x10u)
        return;
    found = object_find_free(SPARK_FIRST, SPARK_END);
    if (found < 0)
        return;
    spark = &g.objects[found];
    object_start_at_place(0x9D, slot, (unsigned)found);
    sound_play(0x4E);
    spark->vx_hi = stage4_spark_speed((uint8_t)i);
    object_apply_velocity((unsigned)found);
}

/*
 * @routine 07DD:123 CountSparksThenFall07DD
 * WHAT IT DOES: Counts out sparks, then falls without the speed limit, down only.
 * WAITS: no.
 */
static void count_sparks_then_fall(unsigned slot)
{
    sparks_at_counts(slot);
    object_apply_gravity_unlimited(slot);
    object_apply_velocity_y(slot);
}

/*
 * @routine 07DD:031 BossPartsWhenHit07DD
 * WHAT IT DOES: Under state 2: on section 2 at map X from $D0, or on status bit 7, records the event with sound $8D, drops the three
 * hit boxes, stops falling and goes to state 2 with a wait of $50. Else status bit 5 clears the water level and puts this and the
 * next two slots in states 3, 4 and 4.
 * WAITS: no.
 */
static void boss_parts_when_hit(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *one = &g.objects[slot + 1u], *two = &g.objects[slot + 2u];
    bool hit = false;

    if (o->state >= 0x02)
        return;
    if (g.stage_field_83 == 0x02) {
        unsigned low = o->x_lo + g.scroll_x_lo[0];
        uint8_t high = (uint8_t)(o->x_hi + g.x_hi_screen[0] + (low > 0xFFu));

        hit = high == 0 && (uint8_t)low >= 0xD0;
    }
    if (!hit) {
        if (o->hit_status & 0x20u) {
            g.level_y_word = 0;
            o->state = 0x03;
            one->state = 0x04;
            two->state = 0x04;
            return;
        }
        if ((o->hit_status & 0x80u) == 0)
            return;
    }
    (void)record_object_event(slot);
    sound_play(0x8D);
    g.stage_field_92 = 0x01;
    o->hitbox_on = 0;
    one->hitbox_on = 0;
    two->hitbox_on = 0;
    o->state = 0x02;
    o->vy_hi = 0;
    o->vy_lo = 0;
    o->loop_flags = (uint8_t)(o->loop_flags & 0xFD);
    PLACE(o) = 0x50;
}

/*
 * @routine 07DD:014 HitsThenByState07DC014
 * WHAT IT DOES: Takes the hits and goes to the state's handler: 0 sets the boss up, 1 circles the body two below, 2 counts sparks then
 * falls, 3 does nothing (the table has no more).
 * WAITS: no.
 */
void stage4_kind_2a(unsigned slot)
{
    boss_parts_when_hit(slot);
    switch (g.objects[slot].state) {
    case 0: boss_set_up(slot); break;
    case 1: circle_body_two_below(slot); break;
    case 2: count_sparks_then_fall(slot); break;
    default: break;                             /* @routine 07DD:0A6 NothingState07DD; later states are never reached */
    }
}

/* ---- kind $2B: the part that falls once the head below is gone ---- */

/*
 * @routine 07DD:1A5 FallWithoutHead07DD
 * WHAT IT DOES: Once the slot below no longer holds kind $AA, goes to state 3 at rest (unless there) with pace bits 3 to 6 and loop
 * flag bit 1 cleared and a wait of $50.
 * WAITS: no.
 */
static void fall_without_head(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.objects[slot - 1u].kind == 0xAA || o->state == 0x03)
        return;
    o->state = 0x03;
    o->vy_hi = 0;
    o->vy_lo = 0;
    o->pace = (uint8_t)(o->pace & 0x87);
    o->loop_flags = (uint8_t)(o->loop_flags & 0xFD);
    PLACE(o) = 0x50;
}

/*
 * @routine 07DD:1DD FlickerWaterThenNext07DD
 * WHAT IT DOES: Steps the water's list, setting the water level by the player's distance and the count; at the count's end goes on
 * with a wait of $20 and $80.
 * WAITS: no.
 */
static void flicker_water_then_next(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t row;

    (void)object_step_frames(slot, stage4_water_list());
    row = (uint8_t)((object_distance_x(slot).distance >> 2) & 0xF0u);
    row = (uint8_t)(row + ((PLACE(o) & 0x07u) << 1));
    g.level_y_word = stage4_water_level(row);
    if (--PLACE(o) != 0)
        return;
    o->state++;
    PLACE(o) = 0x20;
    NEXT(o) = 0x80;
}

/*
 * @routine 07DD:186 CheckHeadThenByState07DD
 * WHAT IT DOES: Falls away when the part below is gone and goes to the state's handler: 0 loads the record with a wait of $20, 1
 * flickers the water, 2 swings around the next and sounds, 3 counts sparks then falls, 4 does nothing (the table has no more).
 * WAITS: no.
 */
void stage4_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];

    fall_without_head(slot);
    switch (o->state) {
    case 0:                                     /* @routine 07DD:1D4 LoadWithWait20_07DD */
        (void)object_load_record(slot);
        PLACE(o) = 0x20;
        break;
    case 1: flicker_water_then_next(slot); break;
    case 2: stage4_swing_around_next_and_sound(slot); break;
    case 3: count_sparks_then_fall(slot); break;
    default: break;                             /* NothingState07DD; later states are never reached */
    }
}
