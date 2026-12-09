/*
 * stage9_flyers_own.h: the own-state view of object/stage9_flyers.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE9_FLYERS_OWN_H
#define RONDO_OBJECT_STAGE9_FLYERS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* frames of its current run */
    uint8_t courses;                    /* counted on with each new course */
    uint8_t frames;                     /* counted on each frame */
    uint8_t row;                        /* its course's row of speeds */
    uint8_t climb_to;                   /* the Y it climbs to */
    uint8_t facing_kept;                /* its facing as it turned back */
} Stage9Swooper;
OBJECT_OWN_FITS(Stage9Swooper);

#endif
