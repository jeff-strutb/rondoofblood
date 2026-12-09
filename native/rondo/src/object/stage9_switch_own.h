/*
 * stage9_switch_own.h: the own-state view of object/stage9_switch.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE9_SWITCH_OWN_H
#define RONDO_OBJECT_STAGE9_SWITCH_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t ridden;                     /* place 0 (work_d): 1 while the player stands on it */
    uint8_t wait;                       /* place 1 (work_e): frames before it carries him */
    uint8_t steps;                      /* place 2 (work_f): its steps off (up to 4) */
    uint8_t switches;                   /* place 3 (work_g): the times it was switched (up to 3), kind $4A's start argument */
} Stage9Switch;
OBJECT_OWN_FITS(Stage9Switch);

#endif
