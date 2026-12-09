/*
 * stage7_knight_own.h: the own-state view of object/stage7_knight.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE7_KNIGHT_OWN_H
#define RONDO_OBJECT_STAGE7_KNIGHT_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* the frames of its guard, or of its flight once beaten */
    uint8_t way;                        /* the way it steps: 0 right, 1 left */
    uint8_t phase;                      /* its attacks counted: the low two bits pick the next */
    uint8_t count;                      /* the steps before it attacks */
    int16_t slide;                      /* its slide's speed, 8.8 */
    uint8_t flight;                     /* the angle it flies at once beaten */
} Knight;
OBJECT_OWN_FITS(Knight);

#endif
