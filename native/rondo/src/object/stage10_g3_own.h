/*
 * stage10_g3_own.h: the own-state views of object/stage10_g3.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE10_G3_OWN_H
#define RONDO_OBJECT_STAGE10_G3_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $38's own state: the wait (the original's column $34B8). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;
} Stage10RearmOwn;
OBJECT_OWN_FITS(Stage10RearmOwn);

/* Kind $39's own state (and kind $BA's below the same column): the frames left of its last state (the original's column $34B8). */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;
} Stage10FramesOwn;
OBJECT_OWN_FITS(Stage10FramesOwn);

/* Kind $3C's own state: the shifts the row's blocks have made (the original's column $3510, which kind $3B's blocks count). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_d;
    uint8_t shifts;
} Stage10GateOwn;
OBJECT_OWN_FITS(Stage10GateOwn);

/* Kind $3D's own state: the angle it orbits at, the radius (the original's two columns $3510 high and $3568 low), the frames its shove
   lasts and the side of the player it was on (columns $34B8, $3510 and $3568, $35C0, $3618). */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;
    uint16_t radius;
    uint8_t count;
    uint8_t side;
} Stage10MawOwn;
OBJECT_OWN_FITS(Stage10MawOwn);

/* Kind $3F's own state: the frames it waits before it falls (the original's column $34B8). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;
} Stage10SegmentOwn;
OBJECT_OWN_FITS(Stage10SegmentOwn);

#endif
