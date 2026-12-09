/*
 * stage4_s2_e_own.h: the own-state views of object/stage4_s2_e.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4_S2_E_OWN_H
#define RONDO_OBJECT_STAGE4_S2_E_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $30, the emitter: its wait. */
typedef OBJECT_OWN_VIEW { uint16_t wait; } Emitter;
OBJECT_OWN_FITS(Emitter);

/* Kind $31, the part that enters, and kind $33, the rider. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the part: the angle whose cosine it bobs on; the rider: the angle it bobs on, then the angle
                                           it homes along (starts at $F0) */
    uint8_t wait;                       /* the rider: frames to its end (state 4) */
    uint8_t unused[2];
    uint8_t pulse;                      /* the rider: the angle of the cosine its homing speed pulses on, up by 2 a frame */
    uint8_t unused2;
    uint8_t bounces;                    /* the rider: the bounces it has taken, 0 to 3 */
} Rider;
OBJECT_OWN_FITS(Rider);
OBJECT_OWN_PLACE(Rider, pulse, 4);
OBJECT_OWN_PLACE(Rider, bounces, 6);

#endif
