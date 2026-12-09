/*
 * stage8_leaper_own.h: the own-state view of object/stage8_leaper.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_LEAPER_OWN_H
#define RONDO_OBJECT_STAGE8_LEAPER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t leap;                       /* the leap it takes next, 0 to 4 */
    uint8_t wait;                       /* its frames of waiting */
} Leaper;
OBJECT_OWN_FITS(Leaper);

#endif
