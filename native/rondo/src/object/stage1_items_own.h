/*
 * stage1_items_own.h: the own-state view of object/stage1_items.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE1_ITEMS_OWN_H
#define RONDO_OBJECT_STAGE1_ITEMS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The screen flash object: the frames it has left. */
typedef OBJECT_OWN_VIEW { uint8_t count; } ScreenFlash;
OBJECT_OWN_FITS(ScreenFlash);

#endif
