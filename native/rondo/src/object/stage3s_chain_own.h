/*
 * stage3s_chain_own.h: the own-state views of object/stage3s_chain.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE3S_CHAIN_OWN_H
#define RONDO_OBJECT_STAGE3S_CHAIN_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The head's own state (its places 10 and 11 are the ones the hit code otherwise keeps the hit's kind and slot in). */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* counts every frame */
    uint8_t thrown;                     /* pieces thrown in this throw */
    uint8_t unused[3];
    uint8_t mode;                       /* how its segments move (0 to 7) */
    uint8_t count;                      /* the wait of the step it is in */
    uint8_t picks;                      /* moves made: picks the next */
    uint8_t angle;                      /* its orbit's angle */
    uint8_t side;                       /* the side it came on from (0 or 1) */
    uint8_t layer_mask;                 /* bit 0: behind the background falling, bit 1: rising (in the band its segments test) */
    uint8_t dissolve;                   /* its dissolve's step (0 to $3F) */
} Stage3sChainHead;
OBJECT_OWN_FITS(Stage3sChainHead);

/* A segment's and a thrown piece's own state: its number. */
typedef OBJECT_OWN_VIEW {
    uint8_t index;
} Stage3sChainPart;
OBJECT_OWN_FITS(Stage3sChainPart);

#endif
