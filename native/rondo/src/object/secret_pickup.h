/*
 * secret_pickup.h: the pickup every secret route's overlay has (the record's SubStepPickup05CA690 in stage 2's, and its copies in
 * the others): it comes on with the fade of the stage's music and its scripts, sends eight pieces, falls and rests until the player
 * strikes it, then wears its graphics away and ends the stage's sub-mode.
 */
#ifndef RONDO_OBJECT_SECRET_PICKUP_H
#define RONDO_OBJECT_SECRET_PICKUP_H

#include "object/object.h"
#include "system/state.h"

#include "object/secret_pickup_h_own.h"   /* its own state's view: SecretPickupPiece */

/* One frame of the pickup in `slot`, with the numbers of `stage` (the secret route's objects' overlay). */
void secret_pickup(unsigned slot, ObjectTablesStage stage);
/* One frame of a piece it sent (FlungObject05CB and its copies), with the numbers of `stage`. */
void secret_piece(unsigned slot, ObjectTablesStage stage);

#endif
