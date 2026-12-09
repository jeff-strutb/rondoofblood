/*
 * stage4_s2_d_own.h: the own-state views of object/stage4_s2_d.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4_S2_D_OWN_H
#define RONDO_OBJECT_STAGE4_S2_D_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $2C, the tail and the burning water: */
typedef OBJECT_OWN_VIEW {
    uint8_t ticks;                      /* frames it has run, counted up always: bit 2 picks the bob */
    uint8_t wait;                       /* frames to its next state, or in the burning water to its counts */
} Tail;
OBJECT_OWN_FITS(Tail);

/* Kind $28, the walker spawner: frames to the next walker. */
typedef OBJECT_OWN_VIEW { uint8_t wait; } WalkerSpawner;
OBJECT_OWN_FITS(WalkerSpawner);

#endif
