/*
 * stage14_walker_own.h: the own-state views of object/stage14_walker.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE14_WALKER_OWN_H
#define RONDO_OBJECT_STAGE14_WALKER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $47's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames of its stepping before it acts */
    uint8_t side;                       /* the X speed's pick: 1 when it steps right */
    uint8_t alternate;                  /* counts its acts: the low bit picks the act (stage0e_objects_c.c:654) */
    uint8_t frames;                     /* counts every frame */
    uint8_t spat;                       /* what it has spat, counted on; its low three bits are the spit's number (calls_b31.c:139-141) */
    uint8_t turn_wait;                  /* frames before it may turn at the screen's edge */
    uint8_t row;                        /* the row of pieces it starts (0 or 1), and its hit's sound */
} Stage14WalkerOwn;
OBJECT_OWN_FITS(Stage14WalkerOwn);

/* What kind $47 starts in kinds $49: the number of the spit. */
typedef OBJECT_OWN_VIEW {
    uint8_t number;
} Stage14SpitOwn;
OBJECT_OWN_FITS(Stage14SpitOwn);

#endif
