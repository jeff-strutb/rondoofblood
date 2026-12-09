/*
 * stage4_s3_ghost_own.h: the own-state view of object/stage4_s3_ghost.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4_S3_GHOST_OWN_H
#define RONDO_OBJECT_STAGE4_S3_GHOST_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The ghost's own state (kind $2D). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused;
    uint8_t ghoul_wait;                 /* frames the ghoul rests or walks */
    uint16_t walk_life;                 /* states 1 and 2: the drift's count, an 8-bit one (a random table value at the start, counted
                                           down in 8 bits, high byte 0); from the leap on (states 3 to 7): the count of the walk, 16 bits,
                                           counted down in state 5 */
    uint8_t pale_count;                 /* the fall's count, from $40: its high digit picks the palette */
    uint8_t bob;                        /* the angle whose sine moves it up and down */
    uint8_t sway;                       /* the angle whose cosine moves it sideways */
    uint8_t ghoul_bounces;              /* the bounces of its leap taken, 0 to 2 */
} Ghost;
OBJECT_OWN_FITS(Ghost);

#endif
