/*
 * stage9_riser_own.h: the own-state view of object/stage9_riser.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE9_RISER_OWN_H
#define RONDO_OBJECT_STAGE9_RISER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t walk;                       /* frames of its walk */
    uint16_t long_wait;                 /* from its dive: frames before it hops (state 5) */
    uint8_t glow;                       /* frames its attribute fades after its dive */
    uint8_t weave_y;                    /* its weave's angle along Y */
    uint8_t sway;                       /* its sway's angle along X */
    uint8_t bounces;                    /* its bounces after a leap */
    uint8_t weave;                      /* frames of its weave */
} Stage9Riser;
OBJECT_OWN_FITS(Stage9Riser);

#endif
