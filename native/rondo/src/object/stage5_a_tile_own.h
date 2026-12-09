/*
 * stage5_a_tile_own.h: the own-state view of object/stage5_a_tile.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE5_A_TILE_OWN_H
#define RONDO_OBJECT_STAGE5_A_TILE_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t breaks;                     /* the breaks it has taken */
    uint8_t piece;                      /* its record's number in the table (the start argument) */
} BreakableTile;
OBJECT_OWN_FITS(BreakableTile);

#endif
