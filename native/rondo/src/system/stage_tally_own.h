/*
 * stage_tally_own.h: the own-state view of system/stage_tally.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_SYSTEM_STAGE_TALLY_OWN_H
#define RONDO_SYSTEM_STAGE_TALLY_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Slot $55's place 0, where the board keeps the hearts it counts away (TallyBoard12CF stores, TallyEnd12CF gives them back). */
typedef OBJECT_OWN_VIEW {
    uint8_t hearts_kept;
} TallyKept;
OBJECT_OWN_FITS(TallyKept);

#endif
