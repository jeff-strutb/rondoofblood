/*
 * stage5_c_own.h: the own-state view of object/stage5_c.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE5_C_OWN_H
#define RONDO_OBJECT_STAGE5_C_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* the flames */
typedef OBJECT_OWN_VIEW { uint8_t number; /* its number in the volley (0 to 6) */ } VolleyFlame;
OBJECT_OWN_FITS(VolleyFlame);

#endif
