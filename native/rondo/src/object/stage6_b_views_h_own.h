/*
 * stage6_b_views_h_own.h: the own-state view of object/stage6_b_views.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE6_B_VIEWS_H_OWN_H
#define RONDO_OBJECT_STAGE6_B_VIEWS_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t pick;                       /* the pick of its next move, 0 to 4: the frames its walk runs on, the record of speeds its jump takes */
    uint8_t way;                        /* the way it walks: 0 left, 1 right (the player's side) */
    uint8_t attacks;                    /* attacks made, counted up (its low two bits pick the next wait) */
    uint8_t unused[4];
    uint8_t repeats;                    /* the repeats of its stand, counted down */
} Stage6Walker;
OBJECT_OWN_FITS(Stage6Walker);
OBJECT_OWN_PLACE(Stage6Walker, repeats, 7);

#endif
