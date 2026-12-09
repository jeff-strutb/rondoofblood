/*
 * stage4s_h_own.h: the own-state view of object/stage4s.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4S_H_OWN_H
#define RONDO_OBJECT_STAGE4S_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t mode;
    uint8_t n;
} Stage4sEcho;
OBJECT_OWN_FITS(Stage4sEcho);

#endif
