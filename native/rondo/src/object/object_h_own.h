/*
 * object_h_own.h: the own-state view of object/object.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_OBJECT_H_OWN_H
#define RONDO_OBJECT_OBJECT_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The hit tests' places in an object's own state, which they write whatever the kind (the original's columns $3828, $3880 and
   $38D8): on an object that hits (the player's attacks, the enemies' shots), the kind of hit it gives (from 1; 0 none); on the
   object hit, the slot of the object whose hit test found it; on an attack object, the side its hit report counts (1 or 2), which
   the stage's hit handler then turns into what it made of the strike (1 hit, 2 deflected). A kind that keeps its own state there
   shares those places with them. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused[10];
    uint8_t hit_kind;
    uint8_t hit_by_slot;
    uint8_t strike_report;
} ObjectHitOwn;
OBJECT_OWN_FITS(ObjectHitOwn);
OBJECT_OWN_PLACE(ObjectHitOwn, hit_kind, 10);
OBJECT_OWN_PLACE(ObjectHitOwn, hit_by_slot, 11);
OBJECT_OWN_PLACE(ObjectHitOwn, strike_report, 12);

#endif
