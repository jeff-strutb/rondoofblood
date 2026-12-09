/*
 * stage7_guards_own.h: the own-state views of object/stage7_guards.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE7_GUARDS_OWN_H
#define RONDO_OBJECT_STAGE7_GUARDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The guard's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t fall;                       /* the frames of its fall left */
} Guard;
OBJECT_OWN_FITS(Guard);

/* The orbiting guard's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the angle it moves at, a step of 2 a frame */
    uint8_t pulse;                      /* the angle of the sine that swells its speed */
} OrbitGuard;
OBJECT_OWN_FITS(OrbitGuard);

/* The spawner's own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;                      /* its frames to the next spawn */
} Spawner;
OBJECT_OWN_FITS(Spawner);

#endif
