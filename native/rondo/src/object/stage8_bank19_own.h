/*
 * stage8_bank19_own.h: the own-state views of object/stage8_bank19.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_BANK19_OWN_H
#define RONDO_OBJECT_STAGE8_BANK19_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* A link's (and the head's) own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t angle;                     /* 8.8: the whole part is the angle it moves along */
    uint8_t phase;                      /* the swing's phase, whose cosine moves the angle */
    uint8_t link;                       /* 0 the bottom link to 7 the head */
    uint8_t wait;                       /* frames it follows before it swings */
} Stage8Chain;
OBJECT_OWN_FITS(Stage8Chain);

/* Its own state: the frames the player must stay, and the frames left (then of its rise). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t left;
} Stage8Hidden;
OBJECT_OWN_FITS(Stage8Hidden);

#endif
