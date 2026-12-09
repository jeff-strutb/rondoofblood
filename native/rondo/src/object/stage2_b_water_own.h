/*
 * stage2_b_water_own.h: the own-state view of object/stage2_b_water.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE2_B_WATER_OWN_H
#define RONDO_OBJECT_STAGE2_B_WATER_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The water object's own state: the camera entry's X low byte of the frame before (the wave place is picked from it). */
typedef OBJECT_OWN_VIEW { uint8_t camera_x; } Water;
OBJECT_OWN_FITS(Water);

#endif
