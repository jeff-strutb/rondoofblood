/*
 * stage2_h_own.h: the own-state view of object/stage2.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2_H_OWN_H
#define RONDO_OBJECT_STAGE2_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* stage2_triggers.c: the stage objects that wait for a hit. Their own state, split from the record's byte (or set by the object
   that becomes one: stage 8's kind $58). */
typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* the first trigger's pad override's place */
    uint8_t number;                     /* the number the stage is given */
    uint8_t angle;                      /* the second number the stage is given */
} Stage2Trigger;
OBJECT_OWN_FITS(Stage2Trigger);

#endif
