/*
 * stage8_swing_own.h: the own-state view of object/stage8_swing.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_SWING_OWN_H
#define RONDO_OBJECT_STAGE8_SWING_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* A link's own state (the anchor's too, which uses only its role). Only this file reads it, so its fields need not stand at the
   original's places; none is at the hit tests' places. */
typedef OBJECT_OWN_VIEW {
    uint8_t role;                       /* 0 the anchor; 1 a link; 2 the end of the short chain; 3 the end of the long one */
    uint8_t from;                       /* the slot it hangs from */
    uint8_t length;                     /* its length from the one before, growing to $0F */
    uint16_t angle;                     /* its angle, 8.8: the whole part is the heading it hangs at */
} SwingLink;
OBJECT_OWN_FITS(SwingLink);

#endif
