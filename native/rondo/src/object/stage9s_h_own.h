/*
 * stage9s_h_own.h: the own-state view of object/stage9s.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE9S_H_OWN_H
#define RONDO_OBJECT_STAGE9S_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* its frame list (0 to 15) */
    uint8_t escape;                     /* the presses left before the player shakes free */
    uint8_t may_leap;                   /* nonzero once the flyer is dead: a damaging hit sends it leaping away */
    uint8_t dissolve_count;             /* its dissolve's frames left */
    uint8_t dissolve_progress;          /* its dissolve's progress through the stage's bit rows */
} Stage9sBoss;
OBJECT_OWN_FITS(Stage9sBoss);

#endif
