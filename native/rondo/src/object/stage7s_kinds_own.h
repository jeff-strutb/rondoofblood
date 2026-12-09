/*
 * stage7s_kinds_own.h: the own-state views of object/stage7s_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE7S_KINDS_OWN_H
#define RONDO_OBJECT_STAGE7S_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* its frames to wait */
} Stage7sWait;
OBJECT_OWN_FITS(Stage7sWait);

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t angle;                      /* the angle it orbits the boss at */
    uint8_t turn;                       /* its angle's step */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t latched;                    /* 1 once it has met its mark */
} Stage7sHunter;
OBJECT_OWN_FITS(Stage7sHunter);

typedef OBJECT_OWN_VIEW {
    uint16_t speed;                     /* 8.8 */
    uint8_t angle;
    uint8_t wait;
} Stage7sRing;
OBJECT_OWN_FITS(Stage7sRing);

#endif
