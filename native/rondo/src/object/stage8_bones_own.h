/*
 * stage8_bones_own.h: the own-state view of object/stage8_bones.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_BONES_OWN_H
#define RONDO_OBJECT_STAGE8_BONES_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t ticks;                      /* frames run, counted up */
    bool walk_left;                     /* the way it walks */
} Bones;
OBJECT_OWN_FITS(Bones);

#endif
