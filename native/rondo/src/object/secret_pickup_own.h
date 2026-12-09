/*
 * secret_pickup_own.h: the own-state view of object/secret_pickup.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_SECRET_PICKUP_OWN_H
#define RONDO_OBJECT_SECRET_PICKUP_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t timer;                      /* frames of its wait, or of its erosion */
    uint8_t count;                      /* scripts started in a round */
} SecretPickupOwn;
OBJECT_OWN_FITS(SecretPickupOwn);

#endif
