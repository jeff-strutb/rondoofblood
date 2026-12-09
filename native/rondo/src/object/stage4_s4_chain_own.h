/*
 * stage4_s4_chain_own.h: the own-state view of object/stage4_s4_chain.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4_S4_CHAIN_OWN_H
#define RONDO_OBJECT_STAGE4_S4_CHAIN_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* A chain link's own state (kind $39). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused;
    uint8_t radius;                     /* the whole pixels it swings out from its pivot */
    uint8_t angle;                      /* the angle it swings at */
    uint8_t pivot;                      /* the slot it swings about */
    uint8_t count;                      /* frames of the delay before it swings, or of the shake, counted down */
    uint8_t way;                        /* its way: 0 anchor, 1 still, 2 second link, 3 end, 4 the tail */
    uint8_t last;                       /* the anchor's: the slot of the last link */
    uint8_t frame;                      /* the end's: its frame count, raised at every sixteenth angle */
    uint8_t base_y;                     /* from the swing on: the Y within the screen kept (state 4 puts its place within the screen back, less the shake) */
} Stage4ChainLink;
OBJECT_OWN_FITS(Stage4ChainLink);

#endif
