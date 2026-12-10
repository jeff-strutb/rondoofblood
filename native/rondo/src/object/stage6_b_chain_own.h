/*
 * stage6_b_chain_own.h: the own-state view of object/stage6_b_chain.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE6_B_CHAIN_OWN_H
#define RONDO_OBJECT_STAGE6_B_CHAIN_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

#pragma pack(push, 1)              /* its 16-bit fields keep the original's odd column places */
/* A chain part's own state (kind $2B; stage6.h's Stage6RingPart is part A's view of the same places, which sets them). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* state 1: frames it waits, counted down */
    uint16_t direction;                 /* the direction it moves along, 8.8: the whole part is the angle */
    uint16_t swing;                     /* the step added to its direction each frame */
    uint8_t index;                      /* its place in the chain, 0 to 5 (the last is 5) */
    uint8_t last_wait;                  /* the last part: frames before it may split off a walker */
} ChainPart;
#pragma pack(pop)
OBJECT_OWN_FITS(ChainPart);
OBJECT_OWN_PLACE(ChainPart, wait, 0);
OBJECT_OWN_PLACE(ChainPart, direction, 1);
OBJECT_OWN_PLACE(ChainPart, swing, 3);
OBJECT_OWN_PLACE(ChainPart, index, 5);
OBJECT_OWN_PLACE(ChainPart, last_wait, 6);

#endif
