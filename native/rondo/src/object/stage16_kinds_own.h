/*
 * stage16_kinds_own.h: the own-state views of object/stage16_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE16_KINDS_OWN_H
#define RONDO_OBJECT_STAGE16_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t delay;                      /* place 0: frames before it flickers */
} Stage16Flicker;
OBJECT_OWN_FITS(Stage16Flicker);

typedef OBJECT_OWN_VIEW {
    uint8_t heading;                    /* place 0: its angle */
    uint8_t count;                      /* place 1: frames since its start, counted every frame */
    uint16_t speed;                     /* places 2 (high) and 3 (low): 8.8 */
} Stage16Waver;
OBJECT_OWN_FITS(Stage16Waver);

typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* place 0: frames since its start, counted every frame */
} Stage16Emitter;
OBJECT_OWN_FITS(Stage16Emitter);

typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* place 0: frames since its start, counted every frame */
} Stage16Hopper;
OBJECT_OWN_FITS(Stage16Hopper);

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0: its heading */
    uint16_t speed;                     /* places 1 (high) and 2 (low): 8.8 */
} Stage16Orbiter;
OBJECT_OWN_FITS(Stage16Orbiter);

#endif
