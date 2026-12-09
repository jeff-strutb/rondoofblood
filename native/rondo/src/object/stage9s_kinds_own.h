/*
 * stage9s_kinds_own.h: the own-state views of object/stage9s_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE9S_KINDS_OWN_H
#define RONDO_OBJECT_STAGE9S_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* the kinds here that step a list read it by their own place 0 (@routine 0F6B:711) and count with place 1 */
typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* place 0: the list (0 to 6) it steps */
    uint8_t count;                      /* place 1: its wait */
} Stage9sListed;
OBJECT_OWN_FITS(Stage9sListed);

typedef OBJECT_OWN_VIEW {
    uint16_t start_x;                   /* where it started on the screen (the original's places 0 and 1, low byte first) */
} Stage9sParallax;
OBJECT_OWN_FITS(Stage9sParallax);

typedef OBJECT_OWN_VIEW {
    uint8_t unused;                     /* place 0 */
    uint8_t count;                      /* place 1: its wait */
    uint8_t unused_2_to_7[6];
    uint16_t angle;                     /* places 8 (high) and 9 (low): its sway's angle, 8.8 */
} Stage9sSway;
OBJECT_OWN_FITS(Stage9sSway);

#endif
