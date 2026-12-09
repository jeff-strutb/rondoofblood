/*
 * scene_0a_own.h: the own-state view of menu/scene_0a.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_MENU_SCENE_0A_OWN_H
#define RONDO_MENU_SCENE_0A_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The orbit's and the swoop's object: its angle count (the angle, then the waits). */
typedef OBJECT_OWN_VIEW { uint8_t angle_count; } Scene0AOrbit;
OBJECT_OWN_FITS(Scene0AOrbit);

#endif
