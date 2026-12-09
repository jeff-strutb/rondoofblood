/*
 * player_internal_h_own.h: the own-state view of player/player_internal.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_PLAYER_PLAYER_INTERNAL_H_OWN_H
#define RONDO_PLAYER_PLAYER_INTERNAL_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

#pragma pack(push, 1)              /* its 16-bit fields keep the original's odd column places */
/* An object's angle in Richter's objects' use (the flames of the flask, the leaves' nudge): a 16.8 value (24 bits), one native field at the
   original's column $3568, which the original split over $3568 (the whole part's low byte), $35C0 and $3618 (the fraction). The field is
   four bytes and reaches the column $3670. Used only by kinds 4 and $0A (the flask and its flames) and the leaves' nudge; the views
   those kinds use are ThrownItemOwn (player_items_objects.c: columns 0 to 2; kind 4 and $0A use the first two, the third is kind 3's)
   and ObjectHitOwn (columns $3828 to $38D8): nothing of them is at $3670. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused[2];
    uint32_t angle;                     /* 24 bits: bits 8 to 23 the whole part, bits 0 to 7 the fraction */
} PlayerObjectAngle;
#pragma pack(pop)
OBJECT_OWN_FITS(PlayerObjectAngle);
OBJECT_OWN_PLACE(PlayerObjectAngle, angle, 2);

#endif
