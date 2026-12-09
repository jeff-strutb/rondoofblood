/*
 * stage9_hover_own.h: the own-state view of object/stage9_hover.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE9_HOVER_OWN_H
#define RONDO_OBJECT_STAGE9_HOVER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t phase;                      /* place 0 (work_d): its bob's angle, one on a frame */
} Stage9Hoverer;
OBJECT_OWN_FITS(Stage9Hoverer);

#endif
