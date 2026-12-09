/*
 * stage5s_kinds_own.h: the own-state views of object/stage5s_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE5S_KINDS_OWN_H
#define RONDO_OBJECT_STAGE5S_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t speed;                      /* its swing: speed (whole pixels), angle, the speed's fall, the angle's step */
    uint8_t angle;
    uint8_t slow;
    uint8_t turn;
} Stage5sWaker;
OBJECT_OWN_FITS(Stage5sWaker);

typedef OBJECT_OWN_VIEW {
    uint8_t heading;                    /* 1: it swims left */
    uint8_t phase;                      /* its list and speed (0 to 2) */
    uint8_t wait;
    uint8_t base_y;
    uint8_t angle;                      /* its bob's angle */
} Stage5sSwimmer;
OBJECT_OWN_FITS(Stage5sSwimmer);

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint16_t angle;                     /* its high byte the angle it follows at (the original's high byte came first) */
    uint16_t sway;                      /* its high byte the angle its sway's cosine is taken at */
    uint8_t step;                       /* its sway's step (its low three bits pick the step's size) */
} Stage5sTail;
OBJECT_OWN_FITS(Stage5sTail);

#endif
