/*
 * stage4_s2_c.c: stage 4's shots and the boss's parts (the record's stage04_objects_c.c and stage04_objects_i.c, runs BE5E to
 * C219): kinds $26 and $27 (the shot and the part that leaps), $2A (the boss's parts, with the hits and the water) and $2B (the
 * part that falls once the head below is gone).
 *
 * The kinds' own bytes are named by use below (the record's piece_next, piece_place and swoop_speed_lo are the same bytes).
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage4_s2_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage4_s2.h"
#include "system/progress.h"

/* Kind $26, the shot (SHOT_NUMBER, set by the thrower, is in stage4_s2.h): */
typedef OBJECT_OWN_VIEW {
    uint8_t steer_row;                  /* 1 when it was launched facing left: the row of the steering table */
    uint8_t number;                     /* stage4_s2.h's SHOT_NUMBER */
    uint8_t life;                       /* frames of flight left before it steers back */
} Stage4Shot;
OBJECT_OWN_FITS(Stage4Shot);
#define SHOT_STEER_ROW(o) (OBJECT_OWN(Stage4Shot, o)->steer_row)
#define SHOT_LIFE(o) (OBJECT_OWN(Stage4Shot, o)->life)
/* Kinds $2A and $2B, the boss's parts: PART_ANGLE and PART_WAIT, in stage4_s2.h. */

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
    Stage4Speed start = stage4_shot_start(SHOT_NUMBER(o));

    o->vx = start.vx;                   /* whole: the shot starts in an emptied slot, the fractions are 0 */
    o->vy = start.vy;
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
    SHOT_LIFE(o) = 0x48;
    if (SHOT_NUMBER(o) == 0x02) {
        speed = stage4_shot_hop_speed(object_distance_x(slot).distance >> 5);
        o->vy = (int16_t)0xFB00;        /* whole: start_shot_by_number just set the Y speed with a 0 fraction */
    } else {
        speed = stage4_shot_level_speed(SHOT_NUMBER(o));
        o->vy = 0;
    }
    o->vx = (int16_t)speed;
    if (o->facing_left == 0)
        return;
    object_negate_velocity_x(slot);
    SHOT_STEER_ROW(o) = 0x01;
}

/*
 * @routine 07DC:6FF FlyThenNextOrFall07DB
 * WHAT IT DOES: Steps the shot's list and moves; number 2 falls by $1C, others count their life out to the next state.
 * WAITS: no.
 */
static void fly_then_next_or_fall(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage4_shot_list());
    object_apply_velocity(slot);
    if (SHOT_NUMBER(o) == 0x02) {
        o->vy = (int16_t)(o->vy + 0x1C);
        return;
    }
    if (--SHOT_LIFE(o) != 0)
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
    Stage4Steer steer = stage4_steer(SHOT_STEER_ROW(o));

    (void)object_play_list(slot, stage4_shot_list());
    object_apply_velocity(slot);
    o->vx = (int16_t)(o->vx + steer.step);
    if ((uint16_t)o->vx != steer.limit)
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
        (void)object_play_list(slot, stage4_shot_list());
        object_apply_velocity(slot);
        break;
    /* The original's table has 4 entries (0 to 3), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_26: state %u is past its table of 4 entries\n", (unsigned)(g.objects[slot].state));
        exit(1);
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
        o->vy = (int16_t)0xFE00;        /* whole: this kind writes no speed before this state, the slot was emptied: the fractions are 0 */
        o->vx = stage4_leap_vx(g.objects[slot + 1u].facing_left);
        o->state++;
        break;
    case 3:                                     /* @routine 07DD:00E FallStep07DE */
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        break;
    /* The original's table has 4 entries (0 to 3), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_27: state %u is past its table of 4 entries\n", (unsigned)(o->state));
        exit(1);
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

    if (g.boss_beaten != 0) {
        object_clear(slot);
        return;
    }
    (void)object_load_record(slot);
    place = stage4_boss_place((uint8_t)(g.section_entry - 1u));
    object_set_px_x(o, place);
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

    (void)object_play_list(slot, stage4_circle_list());
    object_copy_place(slot + 2u, slot);
    object_set_vx_whole(o, 0x34);   /* the fraction stays: live (the last frame's halved X speed, below, which has one) */
    object_apply_velocity_x(slot);
    velocity = velocity_from_angle(PART_ANGLE(o), 0x0600);
    o->vx = (int16_t)((int16_t)velocity.x >> 1);          /* the speed halved, its sign kept */
    o->vy = (int16_t)velocity.y;
    object_apply_velocity(slot);
    PART_ANGLE(o) = (uint8_t)(PART_ANGLE(o) + 2u);
}

/*
 * @routine 07DD:12C SparksAtCounts07DD
 * WHAT IT DOES: Counts its wait (PART_WAIT) down; at one of sixteen counts starts a kind $9D spark with sound $4E and that count's X
 * speed, and moves it.
 * WAITS: no.
 */
static void sparks_at_counts(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned i;
    int found;
    Object *spark;

    if (PART_WAIT(o) == 0)
        return;
    PART_WAIT(o)--;
    for (i = 0; i < 0x10u; i++)
        if (stage4_spark_time((uint8_t)i) == PART_WAIT(o))
            break;
    if (i == 0x10u)
        return;
    found = object_find_free(SPARK_FIRST, SPARK_END);
    if (found < 0)
        return;
    spark = &g.objects[found];
    object_start_at_place(0x9D, slot, (unsigned)found);
    sound_play(0x4E);
    spark->vx = stage4_spark_vx((uint8_t)i);    /* a slot just emptied: the fraction is zero */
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
    if (g.section_entry == 0x02) {
        uint16_t sum = (uint16_t)(object_px_x(o) + scroll_level_x(0));

        hit = sum >= 0xD0 && sum < 0x100;     /* the screen 0 and the place within it $D0 or more */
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
    g.boss_beaten = 0x01;
    o->hitbox_on = 0;
    one->hitbox_on = 0;
    two->hitbox_on = 0;
    o->state = 0x02;
    o->vy = 0;
    o->loop_flags = (uint8_t)(o->loop_flags & 0xFD);
    PART_WAIT(o) = 0x50;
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
    case 3: break;                              /* @routine 07DD:0A6 NothingState07DD */
    /* The original's table has 4 entries (0 to 3), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_2a: state %u is past its table of 4 entries\n", (unsigned)(g.objects[slot].state));
        exit(1);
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
    o->vy = 0;
    o->pace = (uint8_t)(o->pace & 0x87);
    o->loop_flags = (uint8_t)(o->loop_flags & 0xFD);
    PART_WAIT(o) = 0x50;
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
    unsigned entry;

    (void)object_play_list(slot, stage4_water_list());
    entry = ((object_distance_x(slot).distance >> 3) & 0x78u) + (PART_WAIT(o) & 0x07u);
    g.level_y_word = stage4_water_level(entry);
    if (--PART_WAIT(o) != 0)
        return;
    o->state++;
    PART_WAIT(o) = 0x20;
    PART_ANGLE(o) = 0x80;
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
        PART_WAIT(o) = 0x20;
        break;
    case 1: flicker_water_then_next(slot); break;
    case 2: stage4_swing_around_next_and_sound(slot); break;
    case 3: count_sparks_then_fall(slot); break;
    case 4: break;                              /* NothingState07DD: the table's last entry */
    /* The original's table has 5 entries (0 to 4), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_2b: state %u is past its table of 5 entries\n", (unsigned)(o->state));
        exit(1);
    }
}
