/*
 * stage5_extra_own.h: the own-state view of object/stage5_extra.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE5_EXTRA_OWN_H
#define RONDO_OBJECT_STAGE5_EXTRA_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t throw_kind;                 /* place 0: its kind of throw (0 or 1), set by its maker */
    uint8_t wait;                       /* place 1 */
    uint8_t owner;                      /* place 2: the slot of the object it rides with, set by its maker */
} Stage5Thrown;
OBJECT_OWN_FITS(Stage5Thrown);

#endif
