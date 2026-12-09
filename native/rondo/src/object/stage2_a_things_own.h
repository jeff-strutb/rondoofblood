/*
 * stage2_a_things_own.h: the own-state view of object/stage2_a_things.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2_A_THINGS_OWN_H
#define RONDO_OBJECT_STAGE2_A_THINGS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $24's own state; kind $25 (its count of frames to its end), kind $46 (its angle on its bob) and kind $48 (its count of frames
   to the stage's end) keep their one byte at its first place, and kind $25 its clock as kind $24 does. */
typedef OBJECT_OWN_VIEW {
    uint8_t first;                      /* kind $24: state 3: frames left of the sinking */
    uint8_t attack_wait;                /* cleared at each attack's end */
    uint8_t attack_next;                /* the attacks it has made: the order's place */
    uint8_t sway_moves;                 /* sideways moves made in this direction, to $20 */
    uint8_t sway_side;                  /* 0 or 1: the direction (the row of the sway speeds) */
    uint8_t unused;
    uint8_t clock;                      /* frames it has run, counted up (wraps) */
} Stage2Thing;
OBJECT_OWN_FITS(Stage2Thing);

#endif
