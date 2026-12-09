/*
 * stage4_s2_b_own.h: the own-state view of object/stage4_s2_b.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4_S2_B_OWN_H
#define RONDO_OBJECT_STAGE4_S2_B_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $25's own state (the shot's number is stage4_s2.h's). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames to its next attack; burning, frames to its end (and to the sparks) */
    uint8_t unused;
    uint8_t way;                        /* the way it walks: its facing, or the other (indexes the speed table) */
    uint8_t ticks;                      /* frames it has run, counted up always */
    uint8_t bounces;                    /* burning: the bounces taken, 0 to 6 (indexes the table of bounce speeds) */
    uint8_t moves;                      /* the moves it has chosen: its low bits pick the wait and the move */
} Stage4Thrower;
OBJECT_OWN_FITS(Stage4Thrower);

#endif
