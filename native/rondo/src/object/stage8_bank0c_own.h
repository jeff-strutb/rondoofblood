/*
 * stage8_bank0c_own.h: the own-state views of object/stage8_bank0c.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_BANK0C_OWN_H
#define RONDO_OBJECT_STAGE8_BANK0C_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* the block list it draws next */
    uint8_t frames;                     /* frames to the next list */
    uint8_t count;                      /* the scene's count */
    uint8_t debris;                     /* the start argument its next debris takes */
    uint8_t started;                    /* set by kind $5B: the scene begins */
} Stage8Scene;
OBJECT_OWN_FITS(Stage8Scene);

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t row;                        /* the row of the wall it eats away next */
    uint8_t count;                      /* frames to the next row; then frames it throws debris */
} Stage8WeakPoint;
OBJECT_OWN_FITS(Stage8WeakPoint);

/* Its own state: frames it has left. */
typedef OBJECT_OWN_VIEW { uint8_t frames; } Stage8WallPiece;
OBJECT_OWN_FITS(Stage8WallPiece);

#endif
