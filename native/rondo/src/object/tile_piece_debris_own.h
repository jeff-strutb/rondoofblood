/*
 * tile_piece_debris_own.h: the own-state view of object/tile_piece_debris.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_TILE_PIECE_DEBRIS_OWN_H
#define RONDO_OBJECT_TILE_PIECE_DEBRIS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t breaks;                     /* the breaks it has taken */
    uint8_t piece;                      /* its record's number in the table (the start argument) */
} TilePiece;
OBJECT_OWN_FITS(TilePiece);

#endif
