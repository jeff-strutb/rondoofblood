/*
 * lob_h_own.h: the own-state view of object/lob.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_LOB_H_OWN_H
#define RONDO_OBJECT_LOB_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The faller's own state, which its spawner sets. */
typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* the pick of its list */
    uint8_t wait;                       /* frames to its end: at 0 it becomes debris */
} Faller;
OBJECT_OWN_FITS(Faller);

#endif
