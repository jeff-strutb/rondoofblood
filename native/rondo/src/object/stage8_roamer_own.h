/*
 * stage8_roamer_own.h: the own-state views of object/stage8_roamer.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_ROAMER_OWN_H
#define RONDO_OBJECT_STAGE8_ROAMER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The roamer's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;
    uint8_t point;                      /* which of the eight points near the player it turns toward */
    uint8_t frames;                     /* frames before it picks another */
} Stage8Roamer;
OBJECT_OWN_FITS(Stage8Roamer);

/* A part's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t part;                       /* 0 to 6 */
    uint8_t owner;                      /* the roamer's slot */
    uint8_t wait;                       /* frames before it falls away, once the roamer is gone */
} Stage8RoamerPart;
OBJECT_OWN_FITS(Stage8RoamerPart);

#endif
