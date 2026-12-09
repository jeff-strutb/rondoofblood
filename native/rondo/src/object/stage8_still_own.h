/*
 * stage8_still_own.h: the own-state view of object/stage8_still.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_STILL_OWN_H
#define RONDO_OBJECT_STAGE8_STILL_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* A plank's own state (kinds $3D and $33). */
typedef OBJECT_OWN_VIEW {
    uint8_t held_rest;                  /* the held block's Y (pixel low byte) at rest */
    uint8_t count;                      /* frames counted, wrapping */
    uint16_t sag;                       /* the sagging plank's sag, 8.8 */
} Plank;
OBJECT_OWN_FITS(Plank);

#endif
