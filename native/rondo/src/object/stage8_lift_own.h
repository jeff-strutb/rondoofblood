/*
 * stage8_lift_own.h: the own-state views of object/stage8_lift.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_LIFT_OWN_H
#define RONDO_OBJECT_STAGE8_LIFT_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The carrier's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t cart;                       /* the cart it waits for and takes */
    uint8_t load;                       /* the rider it carries (0 none) */
} Stage8Carrier;
OBJECT_OWN_FITS(Stage8Carrier);

/* The lift's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* its swing's angle */
    uint8_t playing;                    /* 1 while it plays its list after the swing */
    uint8_t sent;                       /* 1 once it has sent a cart on its way down */
} Stage8Lift;
OBJECT_OWN_FITS(Stage8Lift);

/* The block's own state: the frames before it falls again. */
typedef OBJECT_OWN_VIEW { uint8_t wait; } Stage8Block;
OBJECT_OWN_FITS(Stage8Block);

#endif
