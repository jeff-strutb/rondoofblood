/*
 * stage9_walkers_own.h: the own-state views of object/stage9_walkers.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE9_WALKERS_OWN_H
#define RONDO_OBJECT_STAGE9_WALKERS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames before it starts the next */
    uint8_t aim;                        /* from $80 it starts no group */
} Stage9Spawner;
OBJECT_OWN_FITS(Stage9Spawner);

typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* counted on each frame */
    uint8_t rider;                      /* the rider's slot */
    bool noted;                         /* the player came within $30 */
    bool let_go;                        /* its rider was let go (it no longer notes the player) */
} Stage9Walker;
OBJECT_OWN_FITS(Stage9Walker);

typedef OBJECT_OWN_VIEW {
    uint8_t act;                        /* its hop, 0 to 4, the row of its speeds */
} Stage9Rider;
OBJECT_OWN_FITS(Stage9Rider);

#endif
