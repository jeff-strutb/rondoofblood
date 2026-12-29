/*
 * stage2_c_util.c: the small routines stage 2's slice C's kinds share (the record's stage02_objects_e.c and _f.c): the
 * facing and the place ahead, the hit that starts the chain, the clear off the first screen.
 */
#include "object/object.h"
#include "object/stage2_c.h"
#include "system/progress.h"
#include "video/view.h"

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
    if (g.objects[slot].facing_left == 0)
        return;
    object_negate_velocity_x(slot);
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
 * WHAT IT DOES: Gives slot `to` this object's X plus `distance`, the distance negated when the object faces left (the sum
 * is 16 bits of the whole pixel; the fraction stays). Gives back the new X high byte, which the callers test.
 * WAITS: no.
 */
uint8_t stage2_place_ahead(unsigned slot, unsigned to, uint16_t distance)
{
    const Object *o = &g.objects[slot];
    uint16_t ahead;

    if (o->facing_left != 0)
        distance = (uint16_t)(0u - distance);
    ahead = (uint16_t)(object_px_x(o) + distance);
    object_set_px_x(&g.objects[to], ahead);
    return (uint8_t)(ahead >> 8);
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

    if (view_shows_x(object_px_x_signed(o)))
        left = object_px_x_signed(o) >= object_px_x_signed(the_player());
    else
        left = object_px_x_signed(o) >= 0;       /* past the first screen: right of the player unless the pixel is negative */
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
    g.scroll_x_max = scroll_limit_with_screen(g.scroll_x_max, SCREEN_THREE);   /* the limit's high byte alone (StartEightState2WhenHit051B, stage02_objects_e.c:459) */
}

/*
 * @routine 051F:342 ClearOffFirstScreen051B
 * WHAT IT DOES: Clears the object once its X or Y is off the first screen (either high byte not 0).
 * WAITS: no.
 */
void stage2_clear_off_first_screen(unsigned slot)
{
    const Object *o = &g.objects[slot];

    if (object_px_y(o) >= 0x100 || !view_shows_x(object_px_x_signed(o)))
        object_clear(slot);
}
