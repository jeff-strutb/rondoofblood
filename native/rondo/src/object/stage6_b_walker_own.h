/*
 * stage6_b_walker_own.h: the own-state view of object/stage6_b_walker.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE6_B_WALKER_OWN_H
#define RONDO_OBJECT_STAGE6_B_WALKER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The thrower of knives (kind $30), and the group of knives it starts: its timers (stage6.h's Stage6Thrower names its throws, and
   the same first and last slots of its group). */
typedef OBJECT_OWN_VIEW {
    uint16_t timer;                     /* frames to its next move */
    uint16_t angle_wait;                /* frames to its next turn */
} ThrowerTimers;
OBJECT_OWN_FITS(ThrowerTimers);

#endif
