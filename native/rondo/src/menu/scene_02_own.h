/*
 * scene_02_own.h: the own-state view of menu/scene_02.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_MENU_SCENE_02_OWN_H
#define RONDO_MENU_SCENE_02_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The second object's bob phase: its count of frames, doubled to the sine's angle. */
typedef OBJECT_OWN_VIEW { uint8_t bob_phase; } Scene02Bob;
OBJECT_OWN_FITS(Scene02Bob);

#endif
