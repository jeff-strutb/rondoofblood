/*
 * stage11_things_own.h: the own-state view of object/stage11_things.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE11_THINGS_OWN_H
#define RONDO_OBJECT_STAGE11_THINGS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $2A's own state: the angle of its swing. */
typedef OBJECT_OWN_VIEW {
    uint8_t swing;                      /* place 0 (work_d): the angle its Y speed's cosine takes, turned on by 2 a frame */
} Stage11Passer;
OBJECT_OWN_FITS(Stage11Passer);

#endif
