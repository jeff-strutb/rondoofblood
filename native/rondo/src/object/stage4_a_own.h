/*
 * stage4_a_own.h: the own-state views of object/stage4_a.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4_A_OWN_H
#define RONDO_OBJECT_STAGE4_A_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The kinds that keep one or two counts: kind $3E, the scene of the shattering (frames left of the wait the state counts down);
   kind $3F, a shard that falls after a wait (the list it steps and falls by, frames it waits before it falls); kind $44, the
   palette swap (frames to the next swap, and bit 0: which of the two scripts runs); kind $45, a shard of the scene (frames it waits
   before it goes on); kind $48, a link of the swinging ball's chain (the angle it is placed at from the link below, and its number
   in the chain, 0 the lowest); kind $49, the picture that bobs (the angle whose cosine moves it); kind $4A, the end of the stage
   (its wait, counted down by two). */
typedef OBJECT_OWN_VIEW {
    uint8_t first;
    uint8_t second;
} Stage4Counts;
OBJECT_OWN_FITS(Stage4Counts);

/* Kind $42, the floating lanterns. */
typedef OBJECT_OWN_VIEW {
    uint8_t number;                     /* its number in the speed table: the start argument's low five bits (the original kept the
                                           argument times 8 in a byte) */
    uint16_t home_x;                    /* the whole pixel X it returns to */
    uint16_t home_y;                    /* the whole pixel Y it returns to (above the first screen) */
} Lantern;
OBJECT_OWN_FITS(Lantern);

/* Kind $47, the swinging ball. */
typedef OBJECT_OWN_VIEW {
    uint16_t phase;                     /* its angle, 8.8 */
    int16_t speed;                      /* its swing's speed, 8.8 */
    uint8_t side_before;                /* 1 when the swing speed of the frame before was negative (its sign; the original kept the speed's high byte and read only that) */
    uint8_t easing;                     /* what is taken off the speed's turn each frame (0 none; from $0A after a hit) */
    uint8_t passed_bottom;              /* 1 while the angle is on the far side of the bottom ($40) */
} SwingingBall;
OBJECT_OWN_FITS(SwingingBall);

#endif
