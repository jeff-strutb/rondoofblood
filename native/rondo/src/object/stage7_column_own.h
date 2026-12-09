/*
 * stage7_column_own.h: the own-state view of object/stage7_column.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE7_COLUMN_OWN_H
#define RONDO_OBJECT_STAGE7_COLUMN_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* A column thrower's own state. Its last slot stands at the hit tests' hit-kind place, which it shares with them as the original
   did. */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;                      /* its frames before it next stands */
    uint16_t steps;                     /* its frames before it next throws */
    uint8_t round;                      /* its rounds of standing: bit 0 picks its lists */
    uint8_t pick;                       /* the throw it picked */
    uint8_t way;                        /* the way its throw goes: 0 as it faces, else 3 (the entries the turned lists are on) */
    uint8_t repeats;                    /* the throws left of this pick */
    uint8_t unused;
    uint8_t leader;                     /* the first slot of its column */
    uint8_t last;                       /* the last slot of its column */
} ColumnThrower;
OBJECT_OWN_FITS(ColumnThrower);

#endif
