/*
 * stage7_platforms_own.h: the own-state view of object/stage7_platforms.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE7_PLATFORMS_OWN_H
#define RONDO_OBJECT_STAGE7_PLATFORMS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The sinking top's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t height;                     /* the height of the top the player stands on; it sinks while stood on */
    uint8_t stood_on;                   /* 1 while the player stands on it */
    uint8_t frames;                     /* the frames stood on, counted to the first eight */
} SinkingTop;
OBJECT_OWN_FITS(SinkingTop);

#endif
