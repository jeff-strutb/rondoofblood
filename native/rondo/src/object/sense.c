/*
 * sense.c: what an object can tell about the player (slot 0): how far on each axis, which side, and the sum the item
 * drops use as a roll (src/rondo/object/sensing.c, camera.c).
 */
#include "object/object.h"

/* |object - player| on one axis as a byte, or FAR_AWAY when either is outside the first 256 pixels. */
static ObjectDistance axis_distance(uint16_t pixel, uint16_t player_pixel)
{
    ObjectDistance d = { OBJECT_FAR_AWAY, true, false };
    uint8_t low = (uint8_t)pixel, player_low = (uint8_t)player_pixel;

    if ((pixel | player_pixel) < 0x100u) {
        d.far = false;
        d.further = low >= player_low;
        d.distance = d.further ? (uint8_t)(low - player_low) : (uint8_t)(player_low - low);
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
    const Object *o = &g.objects[slot], *p = &g.objects[0];

    return axis_distance(object_px_x(o), object_px_x(p));
}

/*
 * @routine 0047:2E3 DistanceYToPlayer
 * WHAT IT DOES: The same along Y.
 * WAITS: no.
 */
ObjectDistance object_distance_y(unsigned slot)
{
    const Object *o = &g.objects[slot], *p = &g.objects[0];

    return axis_distance(object_px_y(o), object_px_y(p));
}

/*
 * @routine 0047:2FB SideOfPlayer
 * WHAT IT DOES: Says which side of the player an object is on: bit 0 set when it is left of the player, bit 1 when
 * above. On each axis a high byte that is not zero decides by its sign (negative is before the player); zero compares
 * the low byte with the player's. The player's high byte is not looked at. (A pixel under 256 has a zero high byte; the sign of the
 * high byte is bit 15 of the pixel.)
 * WAITS: no.
 */
uint8_t object_side_of_player(unsigned slot)
{
    const Object *o = &g.objects[slot], *p = &g.objects[0];
    uint16_t x = object_px_x(o), y = object_px_y(o);
    uint8_t sides;

    if (x < 0x100u)
        sides = (uint8_t)x < (uint8_t)object_px_x(p) ? 1 : 0;
    else
        sides = (x & 0x8000u) != 0 ? 1 : 0;
    if (y < 0x100u) {
        if ((uint8_t)y < (uint8_t)object_px_y(p))
            sides |= 2;
    } else if ((y & 0x8000u) != 0) {
        sides |= 2;
    }
    return sides;
}

/* The low byte of a position's pixel (the original's X or Y low), and its fraction byte, as the sum reads them. */
static uint8_t pixel_low(uint32_t position) { return (uint8_t)(position >> 8); }
static uint8_t fraction(uint32_t position) { return (uint8_t)position; }

/* One term of the sum. The original's chain of adds each took the carry of the one before; the accumulator and the carry together are the
   sum of everything so far with the carry brought back round, so one number holds both: adding a term and, past 255, taking 255 off.
   Proved equal to the byte-and-carry chain: for every accumulator, carry and term the new accumulator plus the new carry is this number,
   and for every accumulator, carry, term and hurt timer the last two adds give the same byte (scratch exhaustive checks, 2^25 cases), plus
   300 million random whole chains of 14 terms. */
static uint32_t add_term(uint32_t sum, uint8_t term)
{
    sum += term;
    return sum > 0xFFu ? sum - 0xFFu : sum;
}

/*
 * @routine 0047:557 PlayerDistanceSum
 * WHAT IT DOES: Takes the distance to the player along X and adds and subtracts fourteen bytes of fixed object slots to
 * it, then takes off the player's hurt timer, the carry running through all of them. What the sum means is not known
 * (the record says so); the item drops use its low nibble as a roll that depends on the state of those slots.
 * The carry starts as the distance's (the caller's when the distance is far away).
 * WAITS: no.
 */
uint8_t object_player_distance_sum(unsigned slot, bool carry_in)
{
    ObjectDistance d = object_distance_x(slot);
    uint32_t sum = d.distance + (d.far ? (carry_in ? 1u : 0u) : (d.further ? 1u : 0u));
    const Object *s = g.objects;

    sum = add_term(sum, s[0x10].anim_step);
    sum = add_term(sum, s[0x20].anim_timer);
    sum = add_term(sum, pixel_low(s[0x11].y));
    sum = add_term(sum, (uint8_t)~fraction(s[0x12].x));
    sum = add_term(sum, (uint8_t)~pixel_low(s[0x13].y));
    sum = add_term(sum, pixel_low(s[0x14].x));
    sum = add_term(sum, s[0x15].kind);
    sum = add_term(sum, (uint8_t)~s[0x16].kind);
    sum = add_term(sum, (uint8_t)~fraction(s[0x17].x));
    sum = add_term(sum, pixel_low(s[0x30].y));
    sum = add_term(sum, s[0x31].kind);
    sum = add_term(sum, (uint8_t)~pixel_low(s[0x32].x));
    sum = add_term(sum, (uint8_t)~pixel_low(s[0x33].y));
    /* the 14th term and the last add (the carry set to 1, the hurt timer's complement): one byte, the carry out of them unused */
    return (uint8_t)(sum + ANIMATION(&s[0]) + (uint8_t)~s[0].hurt_timer + 1u);
}
