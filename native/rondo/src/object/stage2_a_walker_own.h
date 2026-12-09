/*
 * stage2_a_walker_own.h: the own-state views of object/stage2_a_walker.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2_A_WALKER_OWN_H
#define RONDO_OBJECT_STAGE2_A_WALKER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $22's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t hurt_count;                 /* state 6: frames to wait before its throwing list */
    uint8_t unused;
    uint8_t clock;                      /* frames it has run, counted up (wraps); its low bits time the walker's looks and turns */
    uint8_t side;                       /* 0 or 1: the side it walks toward or turns to (xor its facing picks the turn's list) */
    uint8_t throw_number;               /* state 6: the thrown object it has thrown so far (the tables' row) */
} Stage2Walker;
OBJECT_OWN_FITS(Stage2Walker);

/* Kind $32's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t bounces;                    /* landings so far, to 5: the table row its speeds are */
    uint8_t count;                      /* frames left once it is hit */
} BouncingBlock;
OBJECT_OWN_FITS(BouncingBlock);

#endif
