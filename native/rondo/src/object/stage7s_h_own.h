/*
 * stage7s_h_own.h: the own-state views of object/stage7s.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE7S_H_OWN_H
#define RONDO_OBJECT_STAGE7S_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The own state of the eyes (kind $26) and the guard (kind $28): the number the boss gave them when it started them. */
typedef OBJECT_OWN_VIEW {
    uint8_t number;
} Stage7sNumbered;
OBJECT_OWN_FITS(Stage7sNumbered);

/* The own state of an orbiter (kind $2C): the number the boss gave it when it started it, the angle on its circle and its count. */
typedef OBJECT_OWN_VIEW {
    uint8_t number;
    uint8_t angle;
    uint8_t wait;
} Stage7sOrbiter;
OBJECT_OWN_FITS(Stage7sOrbiter);

#endif
