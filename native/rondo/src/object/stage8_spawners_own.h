/*
 * stage8_spawners_own.h: the own-state view of object/stage8_spawners.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE8_SPAWNERS_OWN_H
#define RONDO_OBJECT_STAGE8_SPAWNERS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* Kind $51's own state: the frames to its next send. */
typedef OBJECT_OWN_VIEW { uint16_t wait; } Stage8Sender4F;
OBJECT_OWN_FITS(Stage8Sender4F);

#endif
