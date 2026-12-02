/*
 * contact.c: the object that carries or bars the player (the record's ContactWithPlayer, the copy in every overlay: 072A:235 and
 * the others): a raft, a lift, a block.
 */
#include "object/object.h"

#define FALLING_SPEED_RISING 0x80u      /* the player's Y speed high bit: he is rising and nothing touches him */
#define TOP_BAND_BELOW 4u               /* the band the top reaches: from the height less 4 to the height plus 5 */
#define TOP_BAND_ABOVE 5u
#define PUSH_ON_TOP 0x01u
#define PUSH_LEFT 0x02u
#define PUSH_RIGHT 0x04u
#define NARROW_PLAYER 4u                /* the width the second character's body takes off */

/* |a - b| of two 16-bit places, as the original made it: negated in two bytes when the high byte came out negative. */
static void distance16(uint8_t hi_a, uint8_t lo_a, uint8_t hi_b, uint8_t lo_b, uint8_t *hi, uint8_t *lo)
{
    unsigned diff = (unsigned)((hi_a << 8 | lo_a) - (hi_b << 8 | lo_b)) & 0xFFFFu;

    if (diff & 0x8000u)
        diff = (0x10000u - diff) & 0xFFFFu;
    *hi = (uint8_t)(diff >> 8);
    *lo = (uint8_t)diff;
}

/*
 * @routine 072A:235 ContactWithPlayer
 * WHAT IT DOES: Tests whether the object, a block that carries or bars the player, touches him: `width` and `height` are its half
 * size. Returns true when he stands on its top. It sets the player's push: bit 0 on the top (with the anchor object and how far
 * he is below the top), bit 1 from the left side, bit 2 from the right side, with the push depth. Nothing while he rises.
 * WAITS: no.
 */
bool object_contact_with_player(unsigned slot, uint8_t width, uint8_t height)
{
    const Object *o = &g.objects[slot];
    const Object *player = &g.objects[0];
    uint8_t sides = object_side_of_player(slot);
    uint8_t offset, band_high, band_low, dx_hi, dx_lo, dy_hi, dy_lo, w;

    if (g.character != 0)
        width = (uint8_t)(width - NARROW_PLAYER);
    if (player->vy_hi & FALLING_SPEED_RISING)
        return false;
    offset = o->hitbox_dx;
    if (o->facing_left != 0)
        offset = (uint8_t)(0u - offset);
    band_high = (uint8_t)(height + TOP_BAND_ABOVE);
    band_low = (uint8_t)(height - TOP_BAND_BELOW);
    distance16(o->x_hi, (uint8_t)(o->x_lo + offset), player->x_hi, player->x_lo, &dx_hi, &dx_lo);
    if (dx_hi != 0 || width < dx_lo)
        return false;
    distance16(o->y_hi, o->y_lo, player->y_hi, player->y_lo, &dy_hi, &dy_lo);
    if (dy_hi != 0)
        return false;
    if (sides & 0x02u) {
        if (dy_lo >= height)
            return false;
    } else if (dy_lo >= band_low) {
        if (dy_lo >= band_high || dx_lo == width)
            return false;
        g.anchor_object = (uint8_t)slot;
        g.player_push |= PUSH_ON_TOP;
        g.player_field_ca = (uint8_t)(height - (uint8_t)(o->y_lo - player->y_lo));
        return true;
    }
    w = (uint8_t)(width - dx_lo);
    if ((sides & 0x01u) == 0) {
        g.player_push |= PUSH_LEFT;
        g.player_push_depth = w >= 3 ? 2 : w;
        return false;
    }
    g.player_push |= PUSH_RIGHT;
    g.player_push_depth = w >= 3 ? 5 : (uint8_t)(7 - w);
    return false;
}
