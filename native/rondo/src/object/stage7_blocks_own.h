/*
 * stage7_blocks_own.h: the own-state views of object/stage7_blocks.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE7_BLOCKS_OWN_H
#define RONDO_OBJECT_STAGE7_BLOCKS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The shoved block's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t carry_left;                 /* the frames the carry has left */
} ShovedBlock;
OBJECT_OWN_FITS(ShovedBlock);

/* The swinging pair's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the angle of the swing */
    uint8_t ticks;                      /* a counter whose bit 4 picks the frame */
} SwingingPair;
OBJECT_OWN_FITS(SwingingPair);

#endif
