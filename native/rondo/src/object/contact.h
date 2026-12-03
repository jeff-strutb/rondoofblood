/*
 * contact.h: the stage overlays' test of whether the player touches a block, which carries or bars him (the record's
 * ContactWithPlayer, 072A:235, the same bytes in every stage's object overlay).
 */
#ifndef RONDO_CONTACT_H
#define RONDO_CONTACT_H

#include <stdbool.h>
#include <stdint.h>

/*
 * @routine 072A:235 ContactWithPlayer
 * Tests whether the object, a block of `width` by `height` (a 12 by 16 pixel box's half sizes as the stage's kinds give them),
 * touches the player (slot 0). Returns true when the player stands on its top; sets the player's push (g.player_push bits,
 * g.player_push_depth, g.push_floor_depth, g.anchor_object) for the side or the top touched.
 */
bool object_contact_with_player(unsigned slot, uint8_t width, uint8_t height);

#endif
