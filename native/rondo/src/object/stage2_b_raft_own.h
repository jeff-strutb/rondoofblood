/*
 * stage2_b_raft_own.h: the own-state view of object/stage2_b_raft.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2_B_RAFT_OWN_H
#define RONDO_OBJECT_STAGE2_B_RAFT_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The raft's own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t swing_angle;               /* the swing's angle (a turn is $10000) */
    uint16_t kept_x;                    /* its map X pixel, kept from its start: the swing's drift is corrected to it (its low byte alone is read) */
    uint8_t unused;
    uint8_t touching;                   /* 1 while the player touches it */
    uint8_t bob;                        /* the step of the bob it sinks by (0 not bobbing, to BOB_END) */
    uint8_t touch_began;                /* 1 for the frame a touch began */
    uint8_t touched_before;             /* the touch of the frame before, or 1 on a column hit */
    uint8_t pieces;                     /* the pieces thrown so far */
} Raft;
OBJECT_OWN_FITS(Raft);

#endif
