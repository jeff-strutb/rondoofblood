/*
 * stage6_b_chain.c: stage 6's chain of parts (kind $2B; the record's stage06_more_c.c and leaf_c.c, 0A99:6BD to 0A9B:33F) and the
 * moves that lie with it. Six parts follow one another, each taking the place of the slot before it and moving along a direction; the last
 * swings its direction about $40 and, once it is far enough from the player, becomes a kind $2C (a walker) and sends the parts to
 * state 3, where each turns into debris. A part's states: 0 set up (part A), 1 wait, 2 follow and swing, 3 become debris.
 *
 * The kind's own bytes are named below.
 */
#include "math/math.h"
#include "data/stage6_b_tables.h"
#include "object/object.h"
#include "object/stage6_b.h"

/* A chain part's own state (kind $2B; stage6.h's Stage6RingPart is part A's view of the same places). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* state 1: frames it waits, counted down */
    uint16_t direction;                 /* the direction it moves along, 8.8: the whole part is the angle */
    uint16_t swing;                     /* the step added to its direction each frame */
    uint8_t index;                      /* its place in the chain, 0 to 5 (the last is 5) */
    uint8_t last_wait;                  /* the last part: frames before it may split off a walker */
} ChainPart;
OBJECT_OWN_FITS(ChainPart);

#define PART_WAIT(o) (OBJECT_OWN(ChainPart, o)->wait)
#define PART_INDEX(o) (OBJECT_OWN(ChainPart, o)->index)
#define LAST_PART_WAIT(o) (OBJECT_OWN(ChainPart, o)->last_wait)
static inline uint16_t part_direction(Object *o) { return OBJECT_OWN(ChainPart, o)->direction; }
static inline void set_part_direction(Object *o, uint16_t direction) { OBJECT_OWN(ChainPart, o)->direction = direction; }
static inline uint16_t part_swing(Object *o) { return OBJECT_OWN(ChainPart, o)->swing; }
static inline void set_part_swing(Object *o, uint16_t swing) { OBJECT_OWN(ChainPart, o)->swing = swing; }

/* BecomeKindInA's view of the kind it turns an object into: place 0, a count it sets to 3 (the record writes that place whatever
   the kind given; no caller of the routine is known, in the port or on the overlay's disc sectors). */
typedef OBJECT_OWN_VIEW {
    uint8_t count;
} Stage6NewKind;
OBJECT_OWN_FITS(Stage6NewKind);
#define NEW_KIND_COUNT(o) (OBJECT_OWN(Stage6NewKind, o)->count)

#define KIND_PART 0x2Bu                 /* a part of the chain */
#define KIND_WALKER 0x2Cu               /* what the last part splits into */
#define KIND_DEBRIS 0x9Bu               /* what a part ends as */
#define STATE_SPLIT 3u                  /* the state of the six parts when the walker has split off */
#define PARTS 6u                        /* parts in the chain; the last is number PARTS less one */
#define PART_LAST (PARTS - 1u)
#define SPLIT_DISTANCE 0x28u            /* the last part splits when the player is at least this far (pixels) */
#define SPLIT_WALKERS_MAX 2u            /* and fewer walkers than this are out */
#define SLOT_FIRST_FREE 0x30u           /* the free slots a walker takes: $30 to $3F */
#define SLOT_END_FREE 0x40u
#define SWING_CENTRE 0x40u              /* the direction's angle the swing is pulled back toward */
#define SWING_PULL 0x000Au
#define HIT_MARKS 0xE0u                 /* hit status bits 5 to 7: the player's attack marks */
#define TILE_FLOOR_ANY 0x01u            /* the attribute bit of a column that has floor */
#define TILE_COLUMN_LEFT_AHEAD 1u       /* the floor lookup's column ahead of an object moving left, and moving right */
#define TILE_COLUMN_RIGHT_AHEAD 2u

/*
 * @routine 0A99:6BD BecomeKindInA0A99
 * WHAT IT DOES: Turns the object into the kind given, with byte D 3 and its state back to 0.
 * WAITS: no.
 */
void stage6_become_kind_in_a(unsigned slot, uint8_t kind)
{
    Object *o = &g.objects[slot];

    o->kind = kind;
    NEW_KIND_COUNT(o) = 3;
    o->state = 0;
}

/*
 * @routine 0A9A:7B7 RunByState0A9A
 * WHAT IT DOES: A part of the chain: runs the handler of its state: 0 sets up (part A), 1 waits, 2 follows the slot before it and swings,
 * 3 turns into debris.
 * WAITS: no.
 */
void stage6_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0: stage6_load_and_arm_last_part(slot); break;
    case 1: stage6_count_down_then_state(slot); break;
    case 2: stage6_swing_direction_about_40(slot); break;
    case 3:
        o->kind = KIND_DEBRIS;
        o->state = 0;
        break;
    default: break;                             /* the table has four handlers: a later state is never reached */
    }
}

/*
 * @routine 0A9A:794 DriftWithScrollSpeed0A9A
 * WHAT IT DOES: While the scroll moves along X, moves the object's X by a step chosen by the speed's sign (a 16-bit add to its pixel).
 * WAITS: no.
 */
void stage6_drift_with_scroll_speed(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t speed = g.speed_x[0];

    if (speed == 0)
        return;
    object_set_px_x(o, (uint16_t)(object_px_x(o) + stage6_scroll_drift_step(speed >> 7)));
}

/*
 * @routine 0A9A:7F9 CountDownThenState0A9A
 * WHAT IT DOES: Counts byte D down; once it is zero, steps the object's state on.
 * WAITS: no.
 */
void stage6_count_down_then_state(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (PART_WAIT(o) != 0) {
        PART_WAIT(o)--;
        return;
    }
    o->state++;
}

/*
 * @routine 0A9B:006 SwingDirectionAbout40_0A9B
 * WHAT IT DOES: Follows the slot before it and moves, checks its partner or the hit, lets the last part split off, then swings its
 * direction: the swing is added to the direction (16 bits) and pulled back by $0A each frame toward the direction's angle $40.
 * WAITS: no.
 */
void stage6_swing_direction_about_40(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t direction;

    stage6_follow_prev_then_move(slot);
    stage6_check_partner_or_hit(slot);
    stage6_last_part_become_kind_2c(slot);
    direction = (uint16_t)(part_direction(o) + part_swing(o));
    set_part_direction(o, direction);
    if ((direction >> 8) < SWING_CENTRE)
        set_part_swing(o, (uint16_t)(part_swing(o) + SWING_PULL));
    else
        set_part_swing(o, (uint16_t)(part_swing(o) - SWING_PULL));
}

/*
 * @routine 0A9B:2D8 LastPartBecomeKind2C0A9B
 * WHAT IT DOES: For the last part: counts its wait down; at 0, when the player is $28 or more away, fewer than two walkers (kind $2C)
 * are out and a slot from $30 is free, it becomes a walker there and puts the six parts (the five slots before it and itself) in state 3.
 * WAITS: no.
 */
void stage6_last_part_become_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];
    int walker;

    if (PART_INDEX(o) != PART_LAST)
        return;
    if (LAST_PART_WAIT(o) != 0) {
        LAST_PART_WAIT(o)--;
        return;
    }
    if (object_distance_x(slot).distance < SPLIT_DISTANCE)
        return;
    if (stage6_count_kind_2c_from_30() >= SPLIT_WALKERS_MAX)
        return;
    walker = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
    if (walker < 0)
        return;
    stage6_become_kind_2c_in_y(slot, (unsigned)walker);
    for (unsigned part = slot - PART_LAST; part <= slot; part++)
        g.objects[part].state = STATE_SPLIT;
}

/*
 * @routine 0A9B:312 CountKind2CFrom30_0A9B
 * WHAT IT DOES: Counts the walkers (kind $2C) in slots $30 to $3F.
 * WAITS: no.
 */
unsigned stage6_count_kind_2c_from_30(void)
{
    unsigned count = 0;

    for (unsigned slot = SLOT_FIRST_FREE; slot < SLOT_END_FREE; slot++)
        if (g.objects[slot].kind == KIND_WALKER)
            count++;
    return count;
}

/*
 * @routine 0A9B:33F CheckPartnerOrHit0A9B
 * WHAT IT DOES: A part that is not the last goes to state 3 when the last part (the slots 5 less its number after it) is no longer a
 * part of the chain; the last part, once the player's attack has marked it, becomes a walker (kind $2C) in state 0.
 * WAITS: no.
 */
void stage6_check_partner_or_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (PART_INDEX(o) != PART_LAST) {
        if (g.objects[slot + (PART_LAST - PART_INDEX(o))].kind != KIND_PART)
            o->state = STATE_SPLIT;
        return;
    }
    if (o->hit_status & HIT_MARKS) {
        o->kind = KIND_WALKER;
        o->state = 0;
    }
}

/*
 * @routine 0A9A:33A BounceAtWalls (stage 8's copy, 0D5A:33A, is the same bytes)
 * WHAT IT DOES: Moves the object along X and asks the floor (the probe of height `height`, lifting it onto the floor); where the floor
 * under the column it is moving to has no floor, or the wall ahead is there, it turns round (the X speed negated) and moves once more.
 * Returns true when it turned round.
 * WAITS: no.
 */
bool object_bounce_at_walls(unsigned slot, uint8_t height)
{
    const Object *o = &g.objects[slot];

    object_apply_velocity_x(slot);
    (void)object_probe_terrain(PROBE_FLOOR | PROBE_FLOOR_PUSH, slot, height, PROBE_LOOK_PLAIN);
    if (g.tile_hit[o->vx < 0 ? TILE_COLUMN_LEFT_AHEAD : TILE_COLUMN_RIGHT_AHEAD] & TILE_FLOOR_ANY) {
        if ((object_probe_terrain(PROBE_WALL, slot, height, PROBE_LOOK_PLAIN) & PROBE_WALL) == 0)
            return false;
    }
    object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
    return true;
}
