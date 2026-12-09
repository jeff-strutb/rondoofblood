/*
 * stage8_pillar_own.h: the own-state view of object/stage8_pillar.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_PILLAR_OWN_H
#define RONDO_OBJECT_STAGE8_PILLAR_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* A head's own state. The first head's slot and the last head's slot are at the places the original kept them, the last at the
   hit tests' place for the kind of hit an attacker gives, which a head never uses as one. */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;                      /* frames to its next turn */
    uint16_t breath_wait;               /* frames to its next breath, counted while it is on the first screen */
    uint8_t turns;                      /* its turns counted: bit 0 picks its turning list, its dying list and its breath's variant */
    uint8_t breath;                     /* the breath it chose: 0 to 2 */
    uint8_t variant;                    /* the breath's variant: 0, or 3 (the entries the turned lists are on) turned the other way */
    uint8_t repeats;                    /* the breaths it has left this time */
    uint8_t unused;
    uint8_t first;                      /* the first head's slot */
    uint8_t last;                       /* the last head's slot */
} Stage8Pillar;
OBJECT_OWN_FITS(Stage8Pillar);

#endif
