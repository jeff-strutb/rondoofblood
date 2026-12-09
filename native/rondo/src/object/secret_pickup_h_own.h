/*
 * secret_pickup_h_own.h: the own-state view of object/secret_pickup.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_SECRET_PICKUP_H_OWN_H
#define RONDO_OBJECT_SECRET_PICKUP_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The own state of a piece it sends: the pickup's slot (the pickup sets it), and the frames before the piece flies. */
typedef OBJECT_OWN_VIEW {
    uint8_t pickup;
    uint8_t wait;
} SecretPickupPiece;
OBJECT_OWN_FITS(SecretPickupPiece);

#endif
