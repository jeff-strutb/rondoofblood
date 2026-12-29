/*
 * sense.c: what an object can tell about the player (slot 0): how far on each axis, which side, and the sum the item
 * drops use as a roll (src/rondo/object/sensing.c, camera.c).
 */

#include <stdlib.h>

#include "object/object.h"
#include "system/fault.h"
#include "video/view.h"

#define OBJECT_NEAR_MOST 0xFF            /* the furthest that is still told apart from far away */

/* |object - player| on one axis as a byte, or FAR_AWAY when either is outside the first 256 pixels. */
static ObjectDistance axis_distance(uint16_t pixel, uint16_t player_pixel, bool seen)
{
    ObjectDistance d = { OBJECT_FAR_AWAY, true, false };

    if (seen) {
        int difference = (int)(int16_t)pixel - (int)(int16_t)player_pixel;

        if (abs(difference) > OBJECT_NEAR_MOST)
            difference = difference < 0 ? -OBJECT_NEAR_MOST : OBJECT_NEAR_MOST;

        d.far = false;
        d.further = difference >= 0;
        d.distance = (uint8_t)(difference >= 0 ? difference : -difference);
    }
    return d;
}

/*
 * @routine 0047:2CB DistanceXToPlayer
 * WHAT IT DOES: Gives how far an object is from the player along X, in pixels, as a byte: OBJECT_FAR_AWAY when either
 * lies past the first 256 pixels. `further` says the object is the further along.
 * WAITS: no.
 */
ObjectDistance object_distance_x(unsigned slot)
{
    const Object *o = &g.objects[slot], *p = the_player();

    return axis_distance(object_px_x(o), object_px_x(p), view_shows_x(object_px_x_signed(o)) && view_shows_x(object_px_x_signed(p)));
}

/*
 * @routine 0047:2E3 DistanceYToPlayer
 * WHAT IT DOES: The same along Y.
 * WAITS: no.
 */
ObjectDistance object_distance_y(unsigned slot)
{
    const Object *o = &g.objects[slot], *p = the_player();

    return axis_distance(object_px_y(o), object_px_y(p), (object_px_y(o) | object_px_y(p)) < 0x100u);
}

/* One axis of SideOfPlayer: a high byte that is not zero decides by its sign (negative is before the player); zero compares the
   low byte with the player's. The player's high byte is not looked at (reference SideOfPlayer, object/sensing.c: it reads the object's
   x_hi/y_hi and the player's x_lo/y_lo only). A pixel under 256 has a zero high byte; the sign of the high byte is the pixel's sign
   as 16 bits. */
static bool before_player(uint16_t pixel, uint16_t player_pixel)
{
    if (pixel < 0x100u)
        return (uint8_t)pixel < (uint8_t)player_pixel;
    return (int16_t)pixel < 0;
}

/*
 * @routine 0047:2FB SideOfPlayer
 * WHAT IT DOES: Says whether an object is left of the player (the original's answer bit 0).
 * WAITS: no.
 */
bool object_left_of_player(unsigned slot)
{
    return before_player(object_px_x(&g.objects[slot]), object_px_x(the_player()));
}

/*
 * @routine 0047:2FB SideOfPlayer
 * WHAT IT DOES: Says whether an object is above the player (the original's answer bit 1).
 * WAITS: no.
 */
bool object_above_player(unsigned slot)
{
    return before_player(object_px_y(&g.objects[slot]), object_px_y(the_player()));
}

/* The low byte of a position's pixel (the original's X or Y low), and its fraction byte, as the sum reads them. */
static uint8_t pixel_low(uint32_t position) { return (uint8_t)(position >> 8); }
static uint8_t fraction(uint32_t position) { return (uint8_t)position; }

#define SUM_TERMS 13u                   /* the adds that take the carry of the one before; the 14th and the last add are taken apart below */
#define SUM_NOT_REDUCED 0x100u          /* the one start that is past a byte: a far distance with the caller's carry set, or 255 and the carry */

/* The sum of the first 13 terms, as the original's chain of adds with carries gives it, in whole numbers. Let n be the accumulator a plus
   the carry c (0 to 256). Each add gives a + c + term = n + term; past 255 the accumulator is that less 256 and the carry 1, so the new n is
   n + term less 255 when n + term is past 255, else n + term. So n is the whole total of the start and the terms, taken down by 255 as
   often as the chain took it, and:
   - from a start of at most 255 n never reaches 256 (a reduction leaves at most 255 + 255 - 255), it is 0 only when the total is 0 (a
     reduction leaves at least 1), and it is congruent to the total modulo 255; the one number from 1 to 255 that is, is (total - 1) % 255 + 1;
   - from a start of 256 the first add gives term + 1, which is 256 again only for a term of 255, so n stays 256 only while every term is
     255; once any term is under 255 n is in 1 to 255 and the rule above holds for the total. */
static uint32_t chain_sum(uint32_t start, const uint8_t terms[SUM_TERMS])
{
    uint32_t added = 0;
    uint32_t total;
    unsigned i;

    for (i = 0; i < SUM_TERMS; i++)
        added += terms[i];
    if (start == SUM_NOT_REDUCED && added == SUM_TERMS * 0xFFu)
        return SUM_NOT_REDUCED;
    total = start + added;
    return total == 0 ? 0 : (total - 1u) % 0xFFu + 1u;
}

/*
 * @routine 0047:557 PlayerDistanceSum
 * WHAT IT DOES: Takes the distance to the player along X and adds and subtracts fourteen bytes of fixed object slots to
 * it, then takes off the player's hurt timer, the carry running through all of them. What the sum means is not known
 * (the reference's own comment says so); the item drops use its low nibble as a roll that depends on the state of those slots.
 * The sum starts from the distance plus the carry the distance leaves: 1 when the object is the further along. A far distance
 * leaves no carry of its own, so the sum then starts from the number the caller gives for it (`far_distance`): OBJECT_FAR_AWAY
 * where the original's caller has its carry clear, OBJECT_FAR_AWAY_CARRIED where it has it set (reference PlayerDistanceSum,
 * object/camera.c:126-134: `sum.carry = distance.far ? carry_in : distance.object_further`).
 * WAITS: no.
 */
static uint8_t distance_sum_carry(unsigned slot, unsigned far_distance, bool *carry_out)
{
    ObjectDistance d = object_distance_x(slot);
    uint32_t sum = d.far ? far_distance : (uint32_t)d.distance + (d.further ? 1u : 0u);
    const Object *s = g.objects;
    uint8_t before_last;

    if (far_distance != OBJECT_FAR_AWAY && far_distance != OBJECT_FAR_AWAY_CARRIED)
        fault("object_player_distance_sum", "far distance", far_distance, OBJECT_FAR_AWAY_CARRIED + 1u);
    const uint8_t terms[SUM_TERMS] = {
        s[0x10].anim_step,
        s[0x20].anim_timer,
        pixel_low(s[0x11].y),
        (uint8_t)~fraction(s[0x12].x),
        (uint8_t)~pixel_low(s[0x13].y),
        pixel_low(s[0x14].x),
        s[0x15].kind,
        (uint8_t)~s[0x16].kind,
        (uint8_t)~fraction(s[0x17].x),
        pixel_low(s[0x30].y),
        s[0x31].kind,
        (uint8_t)~pixel_low(s[0x32].x),
        (uint8_t)~pixel_low(s[0x33].y),
    };

    sum = chain_sum(sum, terms);
    /* the 14th term, then the last add with the carry set to 1: the hurt timer taken off, which leaves the carry set when there was no
       borrow (the byte before it at least the timer) */
    before_last = (uint8_t)(sum + s[0].animation);
    if (carry_out)
        *carry_out = before_last >= s[0].hurt_timer;
    return (uint8_t)(before_last - s[0].hurt_timer);
}

static uint8_t distance_sum(unsigned slot, unsigned far_distance)
{
    return distance_sum_carry(slot, far_distance, NULL);
}

/* The sum where the original's caller has its carry clear. */
uint8_t object_player_distance_sum(unsigned slot)
{
    return distance_sum(slot, OBJECT_FAR_AWAY);
}

/* The sum where the original's caller has a carry that is not always clear (a distance that is far then starts the sum from
   `far_distance`: OBJECT_FAR_AWAY or OBJECT_FAR_AWAY_CARRIED). */
uint8_t object_player_distance_sum_far_from(unsigned slot, unsigned far_distance)
{
    return distance_sum(slot, far_distance);
}

/* The sum for a caller whose carry is `carried` (it starts a far distance's sum), and the carry the sum leaves, for a caller that goes
   on to another sum with it. */
uint8_t object_player_distance_sum_carried(unsigned slot, bool carried, bool *carry_out)
{
    return distance_sum_carry(slot, carried ? OBJECT_FAR_AWAY_CARRIED : OBJECT_FAR_AWAY, carry_out);
}
