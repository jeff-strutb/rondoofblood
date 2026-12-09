/*
 * stage6_b_cave_own.h: the own-state views of object/stage6_b_cave.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE6_B_CAVE_OWN_H
#define RONDO_OBJECT_STAGE6_B_CAVE_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $24, the cave object's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* frames it has run */
    uint8_t beat;                       /* frames left before its walk turns round, counted down (from $B0) */
    uint8_t wait;                       /* frames left of its state's wait, counted down */
    uint8_t unused;
    uint8_t way;                        /* the way it walks: a facing (1 left) */
    uint8_t above;                      /* 1 when it is above the player: the list its shout plays */
    uint8_t unused2;
    uint8_t attack;                     /* the attack it chose: 1 when the player is near in Y, 2 near in X */
    uint8_t broken_frames;              /* once broken: frames it has left, counted down */
    uint8_t moves;                      /* moves chosen, counted up (its low three bits pick the next) */
} Cave;
OBJECT_OWN_FITS(Cave);

/* Kind $26, the starter of kind $27: its frames to the next start. */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;
} CaveStarter;
OBJECT_OWN_FITS(CaveStarter);

#endif
