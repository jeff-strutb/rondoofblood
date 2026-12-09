/*
 * stage8_nest_own.h: the own-state views of object/stage8_nest.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_NEST_OWN_H
#define RONDO_OBJECT_STAGE8_NEST_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The nest's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t heading;                    /* the angle it moves at */
    uint8_t wait;                       /* its frames once broken */
    uint8_t sway;                       /* the angle of its speed's swing */
    uint8_t bounces;                    /* its bounces coming in from the side */
} Nest;
OBJECT_OWN_FITS(Nest);

#pragma pack(push, 1)              /* its 16-bit fields keep the original's odd column places */
/* A whip piece's own state, which the nest sets. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* its frames before it lets go */
    uint16_t angle;                     /* its angle, 8.8: the whole part is its heading */
    uint16_t phase;                     /* its swing's phase: the high byte is the angle whose cosine swings it */
    uint8_t step;                       /* its step in its phase's steps */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t nest;                       /* the nest's slot */
    uint8_t number;                     /* its number, 0 to 5 */
    uint8_t burst_wait;                 /* its frames before it bursts, once the nest is broken */
} Whip;
#pragma pack(pop)
OBJECT_OWN_FITS(Whip);

#endif
