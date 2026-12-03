/*
 * secret_pickup.h: the pickup every secret route's overlay has (the record's SubStepPickup05CA690 in stage 2's, and its copies in
 * the others): it comes on with the fade of the stage's music and its scripts, sends eight pieces, falls and rests until the player
 * strikes it, then wears its graphics away and ends the stage's sub-mode.
 */
#ifndef RONDO_OBJECT_SECRET_PICKUP_H
#define RONDO_OBJECT_SECRET_PICKUP_H

#include "object/object.h"
#include "object/object_own.h"

/* The own state of a piece it sends: the pickup's slot (the pickup sets it), and the frames before the piece flies. */
typedef OBJECT_OWN_VIEW {
    uint8_t pickup;
    uint8_t wait;
} SecretPickupPiece;
OBJECT_OWN_FITS(SecretPickupPiece);

/* One frame of the pickup in `slot`, with the numbers of `overlay` (the secret route's objects' overlay). */
void secret_pickup(unsigned slot, ObjectOverlay overlay);
/* One frame of a piece it sent (FlungObject05CB and its copies), with the numbers of `overlay`. */
void secret_piece(unsigned slot, ObjectOverlay overlay);

#endif
