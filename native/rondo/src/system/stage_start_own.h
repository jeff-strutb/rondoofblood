/*
 * stage_start_own.h: the own-state view of system/stage_start.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_SYSTEM_STAGE_START_OWN_H
#define RONDO_SYSTEM_STAGE_START_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* An anchor object's own state: the frames it holds (its second place). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused;
    uint8_t hold;                       /* $3510 (OBJ_WORK_E) */
    uint8_t unused_2;
    uint8_t angle;                      /* $35C0 (OBJ_WORK_G, the original's angle_lo) */
} AnchorOwn;
OBJECT_OWN_FITS(AnchorOwn);
OBJECT_OWN_PLACE(AnchorOwn, hold, 1);
OBJECT_OWN_PLACE(AnchorOwn, angle, 3);

#endif
