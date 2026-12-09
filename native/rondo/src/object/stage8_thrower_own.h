/*
 * stage8_thrower_own.h: the own-state views of object/stage8_thrower.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_THROWER_OWN_H
#define RONDO_OBJECT_STAGE8_THROWER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The thrower's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* its wait on its pattern; dying, its frames left */
    uint8_t unused;
    uint8_t walk_left;                  /* the way it walks, 0 right or 1 left */
    uint8_t ticks;                      /* frames run, counted up */
    uint8_t bounces;                    /* dying, its bounces */
    uint8_t count;                      /* its step in its patterns */
} Thrower;
OBJECT_OWN_FITS(Thrower);

/* The axe's own state, which the thrower sets (its throw). */
typedef OBJECT_OWN_VIEW {
    uint8_t left;                       /* 1 when thrown left */
    uint8_t throw_kind;                 /* how it was thrown: 0 and 1 straight, 2 a lob */
    uint8_t frames;                     /* its frames of straight flight */
} Axe;
OBJECT_OWN_FITS(Axe);

#endif
