/*
 * stage2_c_pieces_own.h: the own-state view of object/stage2_c_pieces.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2_C_PIECES_OWN_H
#define RONDO_OBJECT_STAGE2_C_PIECES_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The own state of a piece and of a bubble. */
typedef OBJECT_OWN_VIEW {
    uint8_t next;                       /* a piece: the tile script step; a bubble: its life */
    uint8_t place;                      /* a piece: its record number (the start argument) */
    uint16_t drift;                     /* a bubble: its drift to the left, 8.8, taken off X each frame */
    uint8_t unused;
    uint8_t swing_angle;                /* a bubble: the swing's angle */
    uint16_t swing;                     /* a bubble: its swing's size, 8.8 */
} Stage2cPiece;
OBJECT_OWN_FITS(Stage2cPiece);

#endif
