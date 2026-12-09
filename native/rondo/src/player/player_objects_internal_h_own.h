/*
 * player_objects_internal_h_own.h: the own-state views of player/player_objects_internal.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_PLAYER_PLAYER_OBJECTS_INTERNAL_H_OWN_H
#define RONDO_PLAYER_PLAYER_OBJECTS_INTERNAL_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The own state of the whip and the thrown items (kinds 1 to 5 and $0C: charged by holding the attack). */
typedef OBJECT_OWN_VIEW {
    uint8_t out_count;                  /* frames out, the charge's count */
    uint8_t unused_1;
    uint8_t charged;                    /* 1 once the pad's press has charged it */
    uint8_t quickened;                  /* 1 once its frame was made longer (player_object_quicken) */
} RichterItemOwn;
OBJECT_OWN_FITS(RichterItemOwn);

/* Kind 7 (held out while he attacks). */
typedef OBJECT_OWN_VIEW {
    uint8_t struck;                     /* 1 once an enemy's striking hitbox tested it */
} RichterKind7Own;
OBJECT_OWN_FITS(RichterKind7Own);

/* The flash companions of slots 1 and 2 (kinds 1 and 2). */
typedef OBJECT_OWN_VIEW {
    uint8_t rise;                       /* frames it has risen */
    uint8_t companion_place;            /* its place's index in the tables (bit 1 of the frame count, the slot less 1) */
} RichterCompanionOwn;
OBJECT_OWN_FITS(RichterCompanionOwn);

#endif
