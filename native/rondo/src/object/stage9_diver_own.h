/*
 * stage9_diver_own.h: the own-state view of object/stage9_diver.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE9_DIVER_OWN_H
#define RONDO_OBJECT_STAGE9_DIVER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames before it turns to throw */
    uint8_t side;                       /* which way it drifts (0 right, 1 left) */
    uint8_t throws;                     /* counted on as it throws; its low two bits pick its next wait */
    uint8_t paces;                      /* its paces before it turns (with a start argument) */
    uint8_t hop;                        /* its hop's step */
} Stage9Diver;
OBJECT_OWN_FITS(Stage9Diver);

#endif
