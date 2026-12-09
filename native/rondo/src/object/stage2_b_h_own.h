/*
 * stage2_b_h_own.h: the own-state view of object/stage2_b.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2_B_H_OWN_H
#define RONDO_OBJECT_STAGE2_B_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $4F, the rubble (the big walker starts two): frames it has left, counted down; the walker gives each its count. */
typedef OBJECT_OWN_VIEW { uint8_t count; } Rubble;
OBJECT_OWN_FITS(Rubble);

#endif
