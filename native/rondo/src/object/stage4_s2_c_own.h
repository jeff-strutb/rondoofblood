/*
 * stage4_s2_c_own.h: the own-state view of object/stage4_s2_c.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE4_S2_C_OWN_H
#define RONDO_OBJECT_STAGE4_S2_C_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $26, the shot (SHOT_NUMBER, set by the thrower, is in stage4_s2.h): */
typedef OBJECT_OWN_VIEW {
    uint8_t steer_row;                  /* 1 when it was launched facing left: the row of the steering table */
    uint8_t number;                     /* stage4_s2.h's SHOT_NUMBER */
    uint8_t life;                       /* frames of flight left before it steers back */
} Stage4Shot;
OBJECT_OWN_FITS(Stage4Shot);

#endif
