/*
 * sense.c: what an object can tell about the player (slot 0): how far on each axis, which side, and the sum the item
 * drops use as a roll (src/rondo/object/sensing.c, camera.c).
 */
#include "object/object.h"

/* |object - player| on one axis as a byte, or FAR_AWAY when either is outside the first 256 pixels. */
static ObjectDistance axis_distance(uint8_t high, uint8_t player_high, uint8_t low, uint8_t player_low)
{
    ObjectDistance d = { OBJECT_FAR_AWAY, true, false };

    if ((high | player_high) == 0) {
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

    return axis_distance(o->x_hi, p->x_hi, o->x_lo, p->x_lo);
}

/*
 * @routine 0047:2E3 DistanceYToPlayer
 * WHAT IT DOES: The same along Y.
 * WAITS: no.
 */
ObjectDistance object_distance_y(unsigned slot)
{
    const Object *o = &g.objects[slot], *p = &g.objects[0];

    return axis_distance(o->y_hi, p->y_hi, o->y_lo, p->y_lo);
}

/*
 * @routine 0047:2FB SideOfPlayer
 * WHAT IT DOES: Says which side of the player an object is on: bit 0 set when it is left of the player, bit 1 when
 * above. On each axis a high byte that is not zero decides by its sign (negative is before the player); zero compares
 * the low byte with the player's. The player's high byte is not looked at.
 * WAITS: no.
 */
uint8_t object_side_of_player(unsigned slot)
{
    const Object *o = &g.objects[slot], *p = &g.objects[0];
    uint8_t sides;

    if (o->x_hi == 0)
        sides = o->x_lo < p->x_lo ? 1 : 0;
    else
        sides = (o->x_hi & 0x80) != 0 ? 1 : 0;
    if (o->y_hi == 0) {
        if (o->y_lo < p->y_lo)
            sides |= 2;
    } else if ((o->y_hi & 0x80) != 0) {
        sides |= 2;
    }
    return sides;
}

/* One add of the sum: the byte, with the carry running on. */
static uint8_t add_carry(uint8_t value, uint8_t other, unsigned *carry)
{
    unsigned sum = (unsigned)value + other + *carry;

    *carry = sum >> 8;
    return (uint8_t)sum;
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
    unsigned carry = d.far ? (carry_in ? 1u : 0u) : (d.further ? 1u : 0u);
    uint8_t sum = d.distance;
    const Object *s = g.objects;

    sum = add_carry(sum, s[0x10].anim_step, &carry);
    sum = add_carry(sum, s[0x20].anim_timer, &carry);
    sum = add_carry(sum, s[0x11].y_lo, &carry);
    sum = add_carry(sum, (uint8_t)~s[0x12].x_frac, &carry);
    sum = add_carry(sum, (uint8_t)~s[0x13].y_lo, &carry);
    sum = add_carry(sum, s[0x14].x_lo, &carry);
    sum = add_carry(sum, s[0x15].kind, &carry);
    sum = add_carry(sum, (uint8_t)~s[0x16].kind, &carry);
    sum = add_carry(sum, (uint8_t)~s[0x17].x_frac, &carry);
    sum = add_carry(sum, s[0x30].y_lo, &carry);
    sum = add_carry(sum, s[0x31].kind, &carry);
    sum = add_carry(sum, (uint8_t)~s[0x32].x_lo, &carry);
    sum = add_carry(sum, (uint8_t)~s[0x33].y_lo, &carry);
    sum = add_carry(sum, s[0].work_a, &carry);
    carry = 1;
    return add_carry(sum, (uint8_t)~s[0].hurt_timer, &carry);
}
