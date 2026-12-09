/*
 * stage16_shade_own.h: the own-state view of object/stage16_shade.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE16_SHADE_OWN_H
#define RONDO_OBJECT_STAGE16_SHADE_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $2B's own state: the frames of a hold. */
typedef OBJECT_OWN_VIEW {
    uint8_t hold;
} Stage16ShadeOwn;
OBJECT_OWN_FITS(Stage16ShadeOwn);

#endif
