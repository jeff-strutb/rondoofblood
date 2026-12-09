/*
 * stage6_b_kinds_own.h: the own-state views of object/stage6_b_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE6_B_KINDS_OWN_H
#define RONDO_OBJECT_STAGE6_B_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $4D's own state as its light hits count it (stage6.h's Stage6Light is its view while it rises). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* the count it starts over from */
    uint8_t count;                      /* light hits counted down to its next state */
} LightCounter;
OBJECT_OWN_FITS(LightCounter);

/* Kind $CA, the pieces kind $49 bursts into: its number, 0 to 2. */
typedef OBJECT_OWN_VIEW { uint8_t number; } BurstPiece;
OBJECT_OWN_FITS(BurstPiece);

#endif
