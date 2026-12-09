/*
 * stage7_thrower_own.h: the own-state view of object/stage7_thrower.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE7_THROWER_OWN_H
#define RONDO_OBJECT_STAGE7_THROWER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* the steps it walks before it throws */
    uint8_t way;                        /* the way it walks: 0 right, 1 left */
    uint8_t turns;                      /* its throws counted; the low two bits pick its rest after one */
} Stage7Thrower;
OBJECT_OWN_FITS(Stage7Thrower);

#endif
