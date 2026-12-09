/*
 * gate_own.h: the own-state view of object/gate.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_GATE_OWN_H
#define RONDO_OBJECT_GATE_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The gate's own state: the frames before its next step, and the step of its opening, 0 to 3 (the fall counts it down through 0 to -1). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    int8_t step;
} Gate;
OBJECT_OWN_FITS(Gate);

#endif
