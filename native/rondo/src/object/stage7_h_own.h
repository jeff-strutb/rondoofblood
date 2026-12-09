/*
 * stage7_h_own.h: the own-state view of object/stage7.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE7_H_OWN_H
#define RONDO_OBJECT_STAGE7_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* A thrown object's own state (kinds $3D, $3E and $3F), which its thrower (the column, kind $3C) sets. */
typedef OBJECT_OWN_VIEW {
    uint8_t pick;                       /* the pick it was thrown as: picks its speeds and lists */
    uint8_t time;                       /* its frames of waiting, or of life */
    uint8_t owner;                      /* its thrower */
} Stage7Thrown;
OBJECT_OWN_FITS(Stage7Thrown);

#endif
