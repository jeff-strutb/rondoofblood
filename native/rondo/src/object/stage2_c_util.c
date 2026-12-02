/*
 * stage2_c_util.c: the small routines stage 2's slice C's kinds share (the record's stage02_objects_e.c and _f.c): the
 * facing and the place ahead, the hit that starts the chain, the clear off the first screen.
 */
#include "object/object.h"
#include "object/stage2_c.h"

#define CHAIN_FIRST 0x10u               /* the segmented creature's eight slots */
#define CHAIN_END 0x18u
#define CHAIN_EVENT_SLOT 0x10u          /* the slot whose event the first hit records */
#define BODY_HIT 0x80u                  /* hit_status bit 7: dead (hit) */
#define SCREEN_THREE 0x03u              /* the scroll's limit's high byte once the chain is hit */

/*
 * @routine 051E:6C1 NegateSpeedIfFacingLeft051B
 * WHAT IT DOES: Facing left, the X speed word is negated (two's complement, the carry running into the high byte).
 * WAITS: no.
 */
void stage2_negate_speed_if_facing_left(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    if (o->facing_left == 0)
        return;
    speed = (uint16_t)(0u - (uint16_t)(o->vx_hi << 8 | o->vx_lo));
    o->vx_lo = (uint8_t)speed;
    o->vx_hi = (uint8_t)(speed >> 8);
}

/*
 * @routine 051E:6DF CopyFacingToY051B
 * WHAT IT DOES: Gives slot `to` this object's facing.
 * WAITS: no.
 */
void stage2_copy_facing(unsigned slot, unsigned to)
{
    g.objects[to].facing_left = g.objects[slot].facing_left;
}

/*
 * @routine 051E:6E6 PlaceAheadInY051B
 * WHAT IT DOES: Gives slot `to` this object's X plus `distance`, the distance negated when the object faces left. Gives back
 * the new X high byte, which the callers test.
 * WAITS: no.
 */
uint8_t stage2_place_ahead(unsigned slot, unsigned to, uint16_t distance)
{
    const Object *o = &g.objects[slot];
    unsigned low;

    if (o->facing_left != 0)
        distance = (uint16_t)(0u - distance);
    low = o->x_lo + (distance & 0xFFu);
    g.objects[to].x_lo = (uint8_t)low;
    g.objects[to].x_hi = (uint8_t)(o->x_hi + (distance >> 8) + (low > 0xFFu));
    return g.objects[to].x_hi;
}

/*
 * @routine 051E:739 FacePlayerByPlace051B
 * WHAT IT DOES: Faces left when the object is right of the player: off the first screen to the right, or on it at the
 * player's X low byte or more; else faces right.
 * WAITS: no.
 */
void stage2_face_player_by_place(unsigned slot)
{
    Object *o = &g.objects[slot];
    bool left;

    if (o->x_hi == 0)
        left = o->x_lo >= g.objects[0].x_lo;
    else
        left = (o->x_hi & 0x80u) == 0;
    o->facing_left = left ? 1 : 0;
}

/*
 * @routine 051E:711 StartEightState2WhenHit051B
 * WHAT IT DOES: Under state 2, a hit records the event of slot $10, puts slots $10 to $17 in state 2 (substate 0) and lets the
 * camera scroll to screen 3 (the scroll limit's high byte).
 * WAITS: no.
 */
void stage2_start_eight_state2_when_hit(unsigned slot)
{
    const Object *o = &g.objects[slot];

    if (o->state >= 2u || (o->hit_status & BODY_HIT) == 0)
        return;
    (void)record_object_event(CHAIN_EVENT_SLOT);
    for (unsigned other = CHAIN_FIRST; other < CHAIN_END; other++) {
        g.objects[other].state = 2;
        g.objects[other].substate = 0;
    }
    g.scroll_x_max = (uint16_t)((g.scroll_x_max & 0x00FFu) | (SCREEN_THREE << 8));
}

/*
 * @routine 051F:342 ClearOffFirstScreen051B
 * WHAT IT DOES: Clears the object once its X or Y is off the first screen (either high byte not 0).
 * WAITS: no.
 */
void stage2_clear_off_first_screen(unsigned slot)
{
    const Object *o = &g.objects[slot];

    if ((o->y_hi | o->x_hi) != 0)
        object_clear(slot);
}
