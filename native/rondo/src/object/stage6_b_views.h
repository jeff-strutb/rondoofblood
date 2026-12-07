/*
 * stage6_b_views.h: the own state of stage 6's walker (the kinds $2C and $2D, whose handlers are part A's), which more than one file
 * of the second half of the stage's routines reads or writes. A kind's view used by one file only is in that file.
 */
#ifndef RONDO_OBJECT_STAGE6_B_VIEWS_H
#define RONDO_OBJECT_STAGE6_B_VIEWS_H

#include "object/object.h"

typedef OBJECT_OWN_VIEW {
    uint8_t pick;                       /* the pick of its next move, 0 to 4: the frames its walk runs on, the record of speeds its jump takes */
    uint8_t way;                        /* the way it walks: 0 left, 1 right (the player's side) */
    uint8_t attacks;                    /* attacks made, counted up (its low two bits pick the next wait) */
    uint8_t unused[4];
    uint8_t repeats;                    /* the repeats of its stand, counted down */
} Stage6Walker;
OBJECT_OWN_FITS(Stage6Walker);
OBJECT_OWN_PLACE(Stage6Walker, repeats, 7);

#define WALKER_PICK(o) (OBJECT_OWN(Stage6Walker, o)->pick)
#define WALKER_WAY(o) (OBJECT_OWN(Stage6Walker, o)->way)
#define WALKER_ATTACKS(o) (OBJECT_OWN(Stage6Walker, o)->attacks)

#endif
