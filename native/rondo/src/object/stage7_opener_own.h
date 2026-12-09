/*
 * stage7_opener_own.h: the own-state view of object/stage7_opener.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE7_OPENER_OWN_H
#define RONDO_OBJECT_STAGE7_OPENER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the angle it moves at */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t count;                      /* the frames of a back-away or of its defeat */
} Opener;
OBJECT_OWN_FITS(Opener);

#endif
