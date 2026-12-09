/*
 * stage_ending_own.h: the own-state view of system/stage_ending.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_SYSTEM_STAGE_ENDING_OWN_H
#define RONDO_SYSTEM_STAGE_ENDING_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The two objects' own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t step;                       /* the step in the tables of speeds and timers */
    uint8_t timer;                      /* frames left of the step */
    uint8_t blend;                      /* the fade's blend value, taken from the other object's timer */
    uint8_t started;                    /* the first step has run (the track started again) */
} StageEndingOwn;
OBJECT_OWN_FITS(StageEndingOwn);

#endif
