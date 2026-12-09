/*
 * stage7_hopper_own.h: the own-state view of object/stage7_hopper.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE7_HOPPER_OWN_H
#define RONDO_OBJECT_STAGE7_HOPPER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wobbles;                    /* the steps of its wobble left */
} Hopper;
OBJECT_OWN_FITS(Hopper);

#endif
