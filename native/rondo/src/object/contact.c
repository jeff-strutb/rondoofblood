/*
 * contact.c: the block's contact with the player, shared by the stage overlays' kinds that carry or bar him (the rafts, the
 * lifts). Written from src/rondo/object/enemies_stage06_temp.c (072A:235), its curated cases traced arms of the original.
 */
#include "object/contact.h"
#include "object/object.h"

#define PUSH_TOP 0x01u                  /* g.player_push: the player is on the block's top */
#define PUSH_BLOCK_RIGHT 0x02u          /* the block, to his right (not left of him), bars his way */
#define PUSH_BLOCK_LEFT 0x04u           /* the block, left of him, bars his way */
#define SIDE_LEFT_OF_PLAYER 0x01u       /* object_side_of_player: bit 0 the object is left of the player, bit 1 it is above */
#define SIDE_ABOVE_PLAYER 0x02u
#define CHARACTER_NARROWING 4u          /* a character other than Richter is four pixels narrower */
#define BAND_BELOW 4u                   /* the band under the block's top that still counts as its side */
#define BAND_ABOVE 5u                   /* and the band over it that counts as standing */

/* The distance between two 16-bit places as a magnitude: false when it is 256 or more, else `low` is it. */
static bool near_distance(uint16_t from, uint16_t to, uint8_t *low)
{
    uint16_t d = (uint16_t)(from - to);

    if (d & 0x8000u)
        d = (uint16_t)(0u - d);
    *low = (uint8_t)d;
    return (d >> 8) == 0;
}

/*
 * @routine 072A:235 ContactWithPlayer
 * WHAT IT DOES: Tests whether the object, a block that carries or bars the player, touches the player (slot 0): the width and
 * height are given. Says touching only when the player stands on its top; and sets the player's push: g.player_push bits for the
 * side or top touched, the push depth, the way the player is pushed and the anchor object. The player must not be rising; the
 * horizontal distance (the object's hitbox offset turned by its facing) must be within the width; the vertical distance is
 * compared against the height band above and below the top; the first match decides the side.
 * WAITS: no.
 */
bool object_contact_with_player(unsigned slot, uint8_t width, uint8_t height)
{
    const Object *o = &g.objects[slot];
    const Object *player = &g.objects[0];
    unsigned sides = object_side_of_player(slot);
    uint8_t x_offset, across, up, band_above, band_below, inside;

    if (g.character != 0)
        width = (uint8_t)(width - CHARACTER_NARROWING);
    if (player->vy < 0)
        return false;
    x_offset = o->hitbox_dx;
    if (o->facing_left)
        x_offset = (uint8_t)(0u - x_offset);
    band_above = (uint8_t)(height + BAND_ABOVE);
    band_below = (uint8_t)(height - BAND_BELOW);
    /* the offset is added to the pixel in the screen alone: its carry does not reach the screen */
    if (!near_distance((uint16_t)(object_px_x(o) - object_px_x_in_screen(o) + (uint8_t)(object_px_x_in_screen(o) + x_offset)), object_px_x(player), &across))
        return false;
    if (width < across)
        return false;
    if (!near_distance(object_px_y(o), object_px_y(player), &up))
        return false;
    if (sides & SIDE_ABOVE_PLAYER) {
        if (up >= height)
            return false;
    } else if (up >= band_below) {
        if (up >= band_above || across == width)
            return false;
        g.anchor_object = (uint8_t)slot;
        g.player_push |= PUSH_TOP;
        g.push_floor_depth = (uint8_t)(height - (uint8_t)(object_px_y(o) - object_px_y(player)));
        return true;
    }
    inside = (uint8_t)(width - across);
    if (!(sides & SIDE_LEFT_OF_PLAYER)) {
        g.player_push |= PUSH_BLOCK_RIGHT;
        g.player_push_depth = inside >= 3 ? 2 : inside;
    } else {
        g.player_push |= PUSH_BLOCK_LEFT;
        g.player_push_depth = inside >= 3 ? 5 : (uint8_t)(7 - inside);
    }
    return false;
}
