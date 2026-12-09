/*
 * stage12s_twins_own.h: the own-state view of object/stage12s_twins.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE12S_TWINS_OWN_H
#define RONDO_OBJECT_STAGE12S_TWINS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0: its heading */
    uint16_t speed;                     /* places 1 (high) and 2 (low): 8.8 */
    uint8_t point;                      /* place 3: the point about the boss it wanders to */
    uint8_t count;                      /* place 5: its waits */
    uint16_t lunge_count;               /* its lunge's count ($0100 down) */
    uint8_t wander;                     /* place 6: frames before it picks another point */
    uint8_t phase;                      /* place 7: counts every frame */
    uint8_t pick;                       /* place 8: the attack the boss's roar picked */
} Stage12sTwin;
OBJECT_OWN_FITS(Stage12sTwin);

#endif
