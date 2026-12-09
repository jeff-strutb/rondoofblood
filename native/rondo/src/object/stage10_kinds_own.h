/*
 * stage10_kinds_own.h: the own-state views of object/stage10_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE10_KINDS_OWN_H
#define RONDO_OBJECT_STAGE10_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $2A's own state: the bursts left, then the frames of the scatter (the original's columns $34B8 and $3510). */
typedef OBJECT_OWN_VIEW {
    uint8_t bursts_left;
    uint8_t scatter_frames;
} Stage10BurstOwn;
OBJECT_OWN_FITS(Stage10BurstOwn);

/* Kind $3B's own state: the frames the player has stood in place, its shifts made, its first tile script (the original's columns
   $34B8, $3510 and $3568). Its neighbours in the row of blocks (the slots either side) are kind $3B too and keep the same view. */
typedef OBJECT_OWN_VIEW {
    uint8_t held_frames;
    uint8_t shifts;
    uint8_t first_script;
} Stage10ShiftOwn;
OBJECT_OWN_FITS(Stage10ShiftOwn);

#endif
