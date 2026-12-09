/*
 * item_views_h_own.h: the own-state view of object/item_views.h (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_ITEM_VIEWS_H_OWN_H
#define RONDO_OBJECT_ITEM_VIEWS_H_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

typedef OBJECT_OWN_VIEW {
    uint8_t first;                      /* an item: the frames its wait or its flicker has left; the score marker: the value its maker
                                           gave, an index into the pickup tables; a thrown item: the number that picks its frame */
    uint8_t second;                     /* an item: the frame it shows on the beats of its flicker (its start sets it; a kind $88
                                           object keeps its animation's frame in it); the score marker: its frames left on its rise,
                                           then of its wait; a thrown item: the row of the speed table */
    uint16_t angle;                     /* a bouncing item's angle, 8.8: the whole part is the angle the cosine is taken of */
} ItemOwn;
OBJECT_OWN_FITS(ItemOwn);

#endif
