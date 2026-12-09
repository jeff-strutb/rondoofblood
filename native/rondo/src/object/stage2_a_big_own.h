/*
 * stage2_a_big_own.h: the own-state view of object/stage2_a_big.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2_A_BIG_OWN_H
#define RONDO_OBJECT_STAGE2_A_BIG_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $4E's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t clock;                      /* frames it has run, counted up (wraps) */
    uint8_t piece_place;                /* the place in the tables of the move it is making: its speed's row, even, by the player's side */
    uint8_t charge_count;               /* frames to wait out before it moves again */
} BigOne;
OBJECT_OWN_FITS(BigOne);

#endif
