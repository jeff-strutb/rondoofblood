/*
 * stage8_h_own.h: the own-state views of object/stage8.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_H_OWN_H
#define RONDO_OBJECT_STAGE8_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The rider's own state (kind $2E): the object it rides, which its starter sets. */
typedef OBJECT_OWN_VIEW {
    uint8_t owner;
} Stage8Rider;
OBJECT_OWN_FITS(Stage8Rider);

/* The cart's own state (kind $45; the lift room and the lifts set the slot it rides). */
typedef OBJECT_OWN_VIEW {
    uint8_t shake;                      /* frames it shakes after a hard landing */
    uint8_t owner;                      /* the slot it rides */
} Stage8Cart;
OBJECT_OWN_FITS(Stage8Cart);

/* The own state kinds $53, $54 and $55 share: the pick of their list and speeds (their starter sets it), the frames they count, and
   the slot whose Y they keep to (their starter sets it). */
typedef OBJECT_OWN_VIEW {
    uint8_t pick;
    uint8_t frames;
    uint8_t owner;
} Stage8Follower;
OBJECT_OWN_FITS(Stage8Follower);

#endif
