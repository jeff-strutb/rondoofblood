/*
 * stage7_walls_own.h: the own-state views of object/stage7_walls.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE7_WALLS_OWN_H
#define RONDO_OBJECT_STAGE7_WALLS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* its frames before it falls */
} SinkingBlock;
OBJECT_OWN_FITS(SinkingBlock);

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t held;                       /* 2 the frame of a hit, 1 while hit, 0 not */
} SwappedTiles;
OBJECT_OWN_FITS(SwappedTiles);

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* its fade's frames, counted down by 2 */
} StageFade;
OBJECT_OWN_FITS(StageFade);

#endif
