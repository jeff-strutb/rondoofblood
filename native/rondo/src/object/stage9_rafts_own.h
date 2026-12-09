/*
 * stage9_rafts_own.h: the own-state view of object/stage9_rafts.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE9_RAFTS_OWN_H
#define RONDO_OBJECT_STAGE9_RAFTS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    bool ridden;                        /* whether the player rides it this frame */
    bool ridden_before;                 /* and the frame before (kind $43) */
    bool dipping;                       /* its dip runs (kind $43) */
    uint8_t dip_step;                   /* the dip's step */
    uint16_t frames;                    /* its frames, counted on */
    uint8_t wave;                       /* its wave's step (kind $23) */
    uint16_t swing;                     /* its swing's angle and fraction, 8.8 (kind $43) */
    uint16_t anchor_x;                  /* its X in the level, about which it swings */
} Stage9Raft;
OBJECT_OWN_FITS(Stage9Raft);

#endif
