/*
 * stage2_tile_own.h: the own-state view of object/stage2_tile.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2_TILE_OWN_H
#define RONDO_OBJECT_STAGE2_TILE_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The tile piece's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t breaks;                     /* the breaks it has had */
    uint8_t record;                     /* its record's number in tile_piece_record: the start argument */
} Stage2TilePiece;
OBJECT_OWN_FITS(Stage2TilePiece);

#endif
