/*
 * stage2_b_kinds_own.h: the own-state view of object/stage2_b_kinds.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2_B_KINDS_OWN_H
#define RONDO_OBJECT_STAGE2_B_KINDS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kinds $3E and $41's own state: nonzero once they have done what they wait for. */
typedef OBJECT_OWN_VIEW { uint8_t done; } WaitsOnce;
OBJECT_OWN_FITS(WaitsOnce);

#endif
