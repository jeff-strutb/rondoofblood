/*
 * stage2_c_misc_own.h: the own-state views of object/stage2_c_misc.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2_C_MISC_OWN_H
#define RONDO_OBJECT_STAGE2_C_MISC_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The emitter's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t timer;
    uint8_t point;                      /* the emitter's point counter */
} Stage2Emitter;
OBJECT_OWN_FITS(Stage2Emitter);

/* The sinking object's (kind $2D) own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t rest_row;                   /* the row within its screen it starts at and returns to when its list ends */
} Stage2Sinker;
OBJECT_OWN_FITS(Stage2Sinker);

#endif
