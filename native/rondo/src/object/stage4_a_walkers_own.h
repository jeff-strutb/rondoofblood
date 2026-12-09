/*
 * stage4_a_walkers_own.h: the own-state views of object/stage4_a_walkers.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4_A_WALKERS_OWN_H
#define RONDO_OBJECT_STAGE4_A_WALKERS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $20, the bat that charges. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames it waits or hovers */
    uint8_t beats;                      /* the speeds it has taken (counted up; nothing reads it) */
    uint8_t unused[2];
    uint8_t ticks;                      /* frames it has run, counted up always; its low bits time the sound */
    uint8_t speed_row;                  /* the row of the table its speeds come from (the distance sum's low nibble) */
    uint8_t rise_to;                    /* the Y, in whole pixels, where it stops rising */
    uint8_t facing_kept;                /* its facing when it sprang away */
} ChargingBat;
OBJECT_OWN_FITS(ChargingBat);
OBJECT_OWN_PLACE(ChargingBat, ticks, 4);

/* Kind $21, the piece it throws, and kind $22, the walker: three counts each. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* the piece: frames it holds before it circles; the walker: frames to the next move */
    uint8_t second;                     /* the piece: frames to its end, counted down from the start; the walker: which way it goes,
                                           its facing or the other (indexes the speed tables) */
    uint8_t third;                      /* the piece: the angle it circles at; the walker: the shots it has fired (the low two bits
                                           pick the next wait) */
} Stage4Walker;
OBJECT_OWN_FITS(Stage4Walker);

#endif
