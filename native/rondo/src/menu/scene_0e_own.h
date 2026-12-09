/*
 * scene_0e_own.h: the own-state view of menu/scene_0e.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_MENU_SCENE_0E_OWN_H
#define RONDO_MENU_SCENE_0E_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The scene's objects' own state. The two pieces: the frames they have left to swing. The raster bands' object: its hold in
   frames. */
typedef OBJECT_OWN_VIEW {
    uint8_t piece_count;
    uint16_t hold;
} Scene0EObject;
OBJECT_OWN_FITS(Scene0EObject);

#endif
