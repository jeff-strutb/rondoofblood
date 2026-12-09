/*
 * player_items_objects_own.h: the own-state views of player/player_items_objects.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_PLAYER_PLAYER_ITEMS_OBJECTS_OWN_H
#define RONDO_PLAYER_PLAYER_ITEMS_OBJECTS_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The own state of kind 3, the boomerang. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;
    uint8_t boomerang_count;            /* steps counted; it is emptied at $FF */
    uint8_t boomerang_trail;            /* frames since its last trail object */
} BoomerangOwn;
OBJECT_OWN_FITS(BoomerangOwn);

/* The own state of kind 4, the flask, and of kind $0A, its flames. */
typedef OBJECT_OWN_VIEW {
    uint8_t flask_marked;               /* kind 4: 1 once it landed on a marked floor */
    uint8_t flask_flames;               /* the flames made so far in the line */
} FlaskOwn;
OBJECT_OWN_FITS(FlaskOwn);

#endif
